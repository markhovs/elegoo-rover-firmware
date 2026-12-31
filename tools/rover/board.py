"""Talks to a connected board over USB."""

import time
from collections.abc import Iterator
from typing import Protocol

import serial

from rover.errors import RoverError
from rover.messages import crc16, parse_fields, unseal

BAUD = 115200


class Stream(Protocol):
    def readline(self) -> bytes: ...
    def read(self, size: int, /) -> bytes: ...
    def write(self, data: bytes, /) -> int | None: ...


def open_port(port: str) -> serial.Serial:
    try:
        return serial.Serial(port, BAUD, timeout=0.25, write_timeout=2)
    except serial.SerialException as error:
        raise RoverError(
            f"cannot open {port}; close any serial monitor that uses it ({error})"
        ) from error


def _messages(stream: Stream, timeout: float) -> Iterator[tuple[str, dict[str, str]]]:
    deadline = time.monotonic() + timeout
    pending = b""
    while time.monotonic() < deadline:
        pending += stream.readline()
        if not pending.endswith(b"\n"):
            continue  # the read timed out in the middle of a line
        text = unseal(pending)
        pending = b""
        if text is not None:
            yield parse_fields(text)


def read_status(stream: Stream, board: str, timeout: float = 6) -> dict[str, str]:
    for name, fields in _messages(stream, timeout):
        if name == f"rover-{board}":
            return fields
    raise RoverError(f"no status from the {board}; is our program on it?")


def read_snapshot(stream: Stream, timeout: float = 10) -> bytes:
    stream.write(b"s")
    for name, fields in _messages(stream, timeout):
        if name != "snapshot":
            continue
        if "error" in fields:
            raise RoverError(f"the camera board could not take a picture: {fields['error']}")
        return _read_picture(stream, int(fields["bytes"]), int(fields["crc"], 16), timeout)
    raise RoverError("the camera board did not answer; is our program on it?")


def _read_picture(stream: Stream, size: int, checksum: int, timeout: float) -> bytes:
    deadline = time.monotonic() + timeout
    picture = b""
    while len(picture) < size and time.monotonic() < deadline:
        picture += stream.read(size - len(picture))
    if len(picture) < size:
        raise RoverError(f"the picture was cut off after {len(picture)} of {size} bytes")
    if crc16(picture) != checksum:
        raise RoverError("the picture was damaged on the way (wrong checksum)")
    return picture
