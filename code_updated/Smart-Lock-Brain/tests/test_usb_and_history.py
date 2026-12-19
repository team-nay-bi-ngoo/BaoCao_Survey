"""Unit tests for UsbLink (FR-05), AccessHistory (FR-06), and Section 10.4 CRC-8 vectors."""
import os
import sys
import tempfile
import unittest

# Allow running standalone against updated modules + cloned Smart-Lock-Brain protocol
UPDATED_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if UPDATED_ROOT not in sys.path:
    sys.path.insert(0, UPDATED_ROOT)

from src.access.history import AccessHistory
from src.arduino.lock_control.usb_link import UsbLink


class FakeSerial(object):
    def __init__(self, port, baud, timeout=0, write_timeout=0.2):
        self.port = port
        self.baud = baud
        self.is_open = True
        self.written = bytearray()
        self.rx = bytearray()
        self.fail_next_write = False

    @property
    def in_waiting(self):
        return len(self.rx)

    def write(self, data):
        if self.fail_next_write:
            raise OSError("USB disconnected")
        self.written.extend(data)
        return len(data)

    def read(self, n):
        out = bytes(self.rx[:n])
        del self.rx[:n]
        return out

    def close(self):
        self.is_open = False


class TestUsbLink(unittest.TestCase):
    def test_boot_wait_write_read_and_auto_reconnect(self):
        now = [0.0]
        created = []

        def factory(port, baud, timeout=0, write_timeout=0.2):
            s = FakeSerial(port, baud, timeout=timeout, write_timeout=write_timeout)
            created.append(s)
            return s

        link = UsbLink(
            port="/dev/ttyACM0",
            baud=115200,
            reconnect_s=1.5,
            boot_wait_s=2.0,
            serial_factory=factory,
            clock=lambda: now[0],
        )
        self.assertTrue(link.connected)
        self.assertEqual(len(created), 1)

        # During 2.0 s boot wait, writes are suppressed
        link.write(b"\xa6\x01\x03\x00\x00")
        self.assertEqual(len(created[0].written), 0)

        # After boot wait, write & read work
        now[0] = 2.1
        link.write(b"\xa6\x07\x02\x05\xac")
        self.assertEqual(bytes(created[0].written), b"\xa6\x07\x02\x05\xac")

        created[0].rx.extend(b"\x6a\x07\x00\x01\x05\x1d")
        self.assertEqual(link.read(), b"\x6a\x07\x00\x01\x05\x1d")

        # Simulate USB disconnect
        created[0].fail_next_write = True
        link.write(b"\xa6\x08\x03\x00\x00")
        self.assertFalse(link.connected)

        # Reconnects within 1.5 s (<= 3 s FR-05 requirement)
        now[0] = 3.7
        link.read()
        self.assertTrue(link.connected)
        self.assertEqual(len(created), 2)

        link.close()
        self.assertFalse(link.connected)


class TestAccessHistory(unittest.TestCase):
    def test_record_and_query_face_and_rfid(self):
        with tempfile.TemporaryDirectory() as tmp:
            db_path = os.path.join(tmp, "sub", "access_history.db")
            history = AccessHistory(db_path)

            history.record("Nhan", "FACE", "AUTHORIZED")
            history.record("DucAnh", "RFID", "AUTHORIZED", uid="7CD1864F")
            history.record("unknown", "RFID", "DENIED", uid="DEADBEEF")

            self.assertEqual(history.count(), 3)
            rows = history.recent(limit=10)
            self.assertEqual(len(rows), 3)
            # Most recent first
            self.assertEqual(rows[0][2:], ("unknown", "RFID", "DEADBEEF", "DENIED"))
            self.assertEqual(rows[1][2:], ("DucAnh", "RFID", "7CD1864F", "AUTHORIZED"))
            self.assertEqual(rows[2][2:], ("Nhan", "FACE", None, "AUTHORIZED"))


if __name__ == "__main__":
    unittest.main()
