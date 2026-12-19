"""Lock MCU control. create_lock_link picks the link named by lock.backend."""


def create_lock_link(lock_cfg):
    backend = lock_cfg.get("backend", "mock")
    if backend == "mock":
        from src.arduino.lock_control.mock_link import MockLink
        return MockLink()
    if backend == "usb":
        from src.arduino.lock_control.usb_link import UsbLink
        usb_cfg = lock_cfg.get("usb", {})
        return UsbLink(
            port=usb_cfg.get("port", "auto"),
            baud=usb_cfg.get("baud", 115200),
            reconnect_s=usb_cfg.get("reconnect_s", 1.5),
            boot_wait_s=usb_cfg.get("boot_wait_s", 2.0),
        )
    raise ValueError("Unknown lock backend: {!r}".format(backend))
