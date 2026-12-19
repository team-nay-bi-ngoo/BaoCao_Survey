"""USB serial link to the Arduino Uno lock MCU (Phase L4, PLAN.md section 10.4).

Implements the same non-blocking interface as MockLink:
  - write(frame: bytes)
  - read() -> bytes
  - close()

Includes automatic reconnect (default every 1.5 s, meeting FR-05 <= 3 s) if the USB
cable is unplugged and replugged. Python 3.6+ compatible for Jetson Nano.
"""
import logging
import time

import serial
from serial.tools import list_ports

log = logging.getLogger(__name__)


def detect_arduino_port():
    """Auto-detect a single /dev/ttyACM* or /dev/ttyUSB* (or COM* on Windows) port."""
    candidates = [
        p.device for p in list_ports.comports()
        if p.device.startswith(("/dev/ttyACM", "/dev/ttyUSB", "COM"))
    ]
    if len(candidates) == 1:
        return candidates[0]
    if not candidates:
        raise serial.SerialException("No Arduino serial port found")
    raise serial.SerialException("Multiple serial ports found: {}".format(", ".join(candidates)))


class UsbLink(object):
    """Non-blocking pyserial link to the Arduino Uno with auto-reconnect."""

    def __init__(
        self,
        port="auto",
        baud=115200,
        reconnect_s=1.5,
        boot_wait_s=2.0,
        serial_factory=serial.Serial,
        clock=time.monotonic,
    ):
        self._port_cfg = port
        self._baud = int(baud)
        self._reconnect_s = float(reconnect_s)
        self._boot_wait_s = float(boot_wait_s)
        self._serial_factory = serial_factory
        self._clock = clock

        self._ser = None
        self._last_attempt = None
        self._ready_at = 0.0
        self._closed = False

        self._try_open()

    @property
    def connected(self):
        return self._ser is not None and bool(getattr(self._ser, "is_open", True))

    def _try_open(self):
        if self._closed:
            return False
        now = self._clock()
        if self._last_attempt is not None and (now - self._last_attempt) < self._reconnect_s:
            return False
        self._last_attempt = now

        try:
            port = detect_arduino_port() if self._port_cfg == "auto" else self._port_cfg
            self._ser = self._serial_factory(port, self._baud, timeout=0, write_timeout=0.2)
            self._ready_at = now + self._boot_wait_s
            log.info("Opened Arduino USB link on %s at %d baud", port, self._baud)
            return True
        except Exception as exc:
            log.warning("Cannot open Arduino USB link (%s): %s", self._port_cfg, exc)
            self._drop_connection()
            return False

    def _drop_connection(self):
        if self._ser is not None:
            try:
                self._ser.close()
            except Exception:
                pass
            self._ser = None

    def write(self, frame):
        if self._closed:
            return
        if not self.connected and not self._try_open():
            return
        if self._clock() < self._ready_at:
            return  # Uno is still booting after DTR reset
        try:
            self._ser.write(frame)
        except Exception as exc:
            log.warning("USB write failed, will reconnect: %s", exc)
            self._drop_connection()

    def read(self):
        if self._closed:
            return b""
        if not self.connected and not self._try_open():
            return b""
        try:
            waiting = getattr(self._ser, "in_waiting", 0)
            if waiting > 0:
                return bytes(self._ser.read(waiting))
            return b""
        except Exception as exc:
            log.warning("USB read failed, will reconnect: %s", exc)
            self._drop_connection()
            return b""

    def close(self):
        self._closed = True
        self._drop_connection()
