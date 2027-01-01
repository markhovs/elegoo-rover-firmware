"""Talks to a connected board over USB."""

import math
import time
from collections.abc import Iterator
from contextlib import contextmanager
from typing import Protocol

import serial

from rover.errors import RoverError
from rover.messages import crc16, parse_fields, seal, unseal

BAUD = 115200
ASK_EVERY = 0.1  # seconds; the car stops after 0.3 without a command


class Stream(Protocol):
    def readline(self) -> bytes: ...
    def read(self, size: int, /) -> bytes: ...
    def write(self, data: bytes, /) -> int | None: ...


@contextmanager
def open_port(port: str, timeout: float = 0.25) -> Iterator[serial.Serial]:
    """Opens the port, and turns serial errors into clear ones for as long as it is open."""
    connection = serial.Serial(baudrate=BAUD, timeout=timeout, write_timeout=2)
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


def read_sensors(stream: Stream, timeout: float = 3) -> dict[str, str]:
    for name, fields in _messages(stream, timeout):
        if name == "sensors":
            return fields
    raise RoverError("no sensor readings from the uno; is our program on it?")


def stop(stream: Stream, timeout: float = 2) -> None:
    stream.write(seal("stop"))
    for name, fields in _messages(stream, timeout):
        if name == "sensors" and fields.get("left") == fields.get("right") == "0":
            return
    raise RoverError("the car did not confirm that it stopped; switch its battery off if it moves")


def drive(stream: Stream, left: int, right: int, seconds: float) -> list[str]:
    """Asks for a movement and returns what the safety layer made of it, in order.

    Needs a port with a short read timeout, so that the commands go out in time.
    """
    reasons: list[str] = []
    command = seal(f"drive {left} {right}")
    start = time.monotonic()
    try:
        for turn in range(math.ceil(seconds / ASK_EVERY)):
            stream.write(command)
            ends = start + min(seconds, (turn + 1) * ASK_EVERY)
            for name, fields in _messages(stream, ends - time.monotonic()):
                reason = fields.get("reason")
                if name == "sensors" and reason and reasons[-1:] != [reason]:
                    reasons.append(reason)
    finally:
        stream.write(seal("stop"))
    if not reasons:
        read_sensors(stream)  # an error when the car isn't answering at all
    return reasons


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
