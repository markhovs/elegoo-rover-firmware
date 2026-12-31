import io
from binascii import crc_hqx

import pytest
import serial

from rover.board import open_port, read_snapshot, read_status
from rover.errors import RoverError

JPEG = b"\xff\xd8" + bytes(range(256)) * 4 + b"\xff\xd9"


def seal(text: str) -> bytes:
    return f"{text}*{crc_hqx(text.encode(), 0xFFFF):04X}\n".encode()


class FakePort(io.BytesIO):
    """Serial port that has already received `incoming`; reads past the end time out empty."""

    def __init__(self, incoming: bytes) -> None:
        super().__init__(incoming)
        self.sent = b""

    def write(self, data: bytes) -> int:  # type: ignore[override]  # narrower than BytesIO
        self.sent += data
        return len(data)


def snapshot(picture: bytes, crc: int | None = None) -> bytes:
    checksum = crc_hqx(picture, 0xFFFF) if crc is None else crc
    return seal(f"snapshot bytes={len(picture)} crc={checksum:04X}")


def test_status_skips_boot_noise_and_damaged_lines() -> None:
    port = FakePort(
        b"\x00\xffboot\n" + b"rover-uno version=9*0000\n" + seal("rover-uno version=0.1.0")
    )
    assert read_status(port, "uno", timeout=0.2) == {"version": "0.1.0"}


def test_status_from_other_software_is_an_error() -> None:
    with pytest.raises(RoverError, match="no status"):
        read_status(FakePort(b"factory text\n"), "uno", timeout=0.05)


def test_snapshot_returns_the_picture_after_status_lines() -> None:
    port = FakePort(seal("rover-camera version=0.1.0") + snapshot(JPEG) + JPEG)
    assert read_snapshot(port, timeout=0.2) == JPEG
    assert port.sent == b"s"


def test_cut_off_picture_is_an_error() -> None:
    with pytest.raises(RoverError, match="cut off"):
        read_snapshot(FakePort(snapshot(JPEG) + JPEG[:100]), timeout=0.05)


def test_damaged_picture_is_an_error() -> None:
    with pytest.raises(RoverError, match="damaged"):
        read_snapshot(FakePort(snapshot(JPEG, crc=0) + JPEG), timeout=0.2)


def test_camera_fault_is_reported() -> None:
    with pytest.raises(RoverError, match="no_camera"):
        read_snapshot(FakePort(seal("snapshot error=no_camera")), timeout=0.2)


def test_busy_port_says_what_to_close(monkeypatch: pytest.MonkeyPatch) -> None:
    def refuse(*_args: object, **_kwargs: object) -> None:
        raise serial.SerialException("could not open port 'COM5': PermissionError(13)")

    monkeypatch.setattr(serial, "Serial", refuse)
    with pytest.raises(RoverError, match=r"COM5.*serial monitor"):
        open_port("COM5")
