"""Talks to a connected board over USB."""

import time
from collections.abc import Iterator
from contextlib import contextmanager
from typing import Protocol

import serial

from rover.errors import RoverError
from rover.messages import crc16, parse_fields, unseal

BAUD = 115200


class Stream(Protocol):
    def readline(self) -> bytes: ...
    def read(self, size: int, /) -> bytes: ...
    def write(self, data: bytes, /) -> int | None: ...


@contextmanager
def open_port(port: str) -> Iterator[serial.Serial]:
    """Opens the port, and turns serial errors into clear ones for as long as it is open."""
    connection = serial.Serial(baudrate=BAUD, timeout=0.25, write_timeout=2)
    connection.port = port
    # With these lines on, opening or closing the port can restart the board.
    connection.dtr = False
    connection.rts = False
    try:
        connection.open()
    except serial.SerialException as error:
        raise RoverError(
            f"cannot open {port}; close any serial monitor that uses it ({error})"
        ) from error
    try:
        yield connection
    except serial.SerialException as error:
        raise RoverError(f"lost the connection on {port} ({error})") from error
    finally:
        connection.close()


def _messages(stream: Stream, timeout: float) -> Iterator[tuple[str, dict[str, str]]]:
    deadline = time.monotonic() + timeout
    pending = b""
    while time.monotonic() < deadline:
        pending += stream.readline()
        if not pending.endswith(b"\n"):
            continue  # the read timed out in the middle of a line
        text = unseal(pending)
        pending = b""
        message = None if text is None else parse_fields(text)
        if message is not None:
            yield message


def _discard_stored(stream: Stream) -> None:
    """The camera board keeps unread output, so an old answer could pass for a new one."""
    deadline = time.monotonic() + 3
    while stream.read(4096) and time.monotonic() < deadline:
        pass


def read_status(stream: Stream, board: str, timeout: float = 6) -> dict[str, str]:
    """The Uno reports every second. The camera board answers "?"."""
    if board == "camera":
        _discard_stored(stream)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if board == "camera":
            stream.write(b"?")  # asked again each round, in case the board is still starting
        for name, fields in _messages(stream, min(2, timeout)):
            if name == f"rover-{board}":
                return fields
    raise RoverError(f"no status from the {board}; is our program on it?")


def read_snapshot(stream: Stream, timeout: float = 10) -> bytes:
    _discard_stored(stream)
    stream.write(b"s")
    for name, fields in _messages(stream, timeout):
        if name != "snapshot":
            continue
        if "error" in fields:
            raise RoverError(f"the camera board could not take a picture: {fields['error']}")
        try:
            size, checksum = int(fields["bytes"]), int(fields["crc"], 16)
        except (KeyError, ValueError) as error:
            raise RoverError(f"unexpected answer from the camera board: {fields}") from error
        return _read_picture(stream, size, checksum, timeout)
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
