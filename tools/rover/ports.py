"""Finds the boards by USB ID, because port numbers change."""

from collections.abc import Iterable
from typing import Protocol

from serial.tools import list_ports

from rover.errors import RoverError

USB_IDS = {"uno": (0x1A86, 0x7523), "camera": (0x303A, 0x1001)}


class UsbPort(Protocol):
    device: str
    vid: int | None
    pid: int | None


def find_port(board: str, ports: Iterable[UsbPort] | None = None) -> str:
    vid, pid = USB_IDS[board]
    available = list_ports.comports() if ports is None else ports
    matches = sorted(port.device for port in available if (port.vid, port.pid) == (vid, pid))
    if not matches:
        raise RoverError(f"{board} is not connected (no USB device {vid:04X}:{pid:04X})")
    if len(matches) > 1:
        raise RoverError(f"more than one {board} is connected: {', '.join(matches)}")
    return matches[0]
