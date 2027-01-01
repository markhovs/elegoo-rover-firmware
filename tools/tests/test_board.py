import io
from binascii import crc_hqx

import pytest
import serial

from rover.board import drive, open_port, read_sensors, read_snapshot, read_status, stop
from rover.errors import RoverError
from rover.messages import seal

JPEG = b"\xff\xd8" + bytes(range(256)) * 4 + b"\xff\xd9"


class FakePort:
    """A board: `stored` waits in its buffer, and each command it receives adds its reply."""

    def __init__(self, stored: bytes = b"", replies: dict[bytes, bytes] | None = None) -> None:
        self.incoming = io.BytesIO(stored)
        self.replies = replies or {}
        self.sent: list[bytes] = []

    def readline(self) -> bytes:
        return self.incoming.readline()

    def read(self, size: int, /) -> bytes:
        return self.incoming.read(size)

    def write(self, data: bytes, /) -> int:
        self.sent.append(data)
        self.incoming = io.BytesIO(self.incoming.read() + self.replies.get(data, b""))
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
    answer = seal("rover-camera version=0.1.0") + snapshot(JPEG) + JPEG
    assert read_snapshot(FakePort(replies={b"s": answer}), timeout=0.2) == JPEG


def test_cut_off_picture_is_an_error() -> None:
    with pytest.raises(RoverError, match="cut off"):
        read_snapshot(FakePort(replies={b"s": snapshot(JPEG) + JPEG[:100]}), timeout=0.05)


def test_damaged_picture_is_an_error() -> None:
    with pytest.raises(RoverError, match="damaged"):
        read_snapshot(FakePort(replies={b"s": snapshot(JPEG, crc=0) + JPEG}), timeout=0.2)


def test_camera_fault_is_reported() -> None:
    with pytest.raises(RoverError, match="no_camera"):
        read_snapshot(FakePort(replies={b"s": seal("snapshot error=no_camera")}), timeout=0.2)


def test_snapshot_header_without_a_checksum_is_an_error() -> None:
    with pytest.raises(RoverError, match="unexpected"):
        read_snapshot(FakePort(replies={b"s": seal("snapshot bytes=4")}), timeout=0.2)


def test_snapshot_ignores_the_rest_of_an_interrupted_one() -> None:
    port = FakePort(stored=JPEG[50:], replies={b"s": snapshot(JPEG) + JPEG})
    assert read_snapshot(port, timeout=0.2) == JPEG


def test_camera_status_is_fresh_not_a_stored_line() -> None:
    port = FakePort(
        stored=seal("rover-camera uptime_ms=1197"),
        replies={b"?": seal("rover-camera uptime_ms=90000")},
    )
    assert read_status(port, "camera", timeout=0.2) == {"uptime_ms": "90000"}


def test_line_with_a_malformed_field_is_skipped() -> None:
    port = FakePort(seal("rover-uno state=UNKNOWN ERROR") + seal("rover-uno version=0.1.0"))
    assert read_status(port, "uno", timeout=0.2) == {"version": "0.1.0"}


class FakeSerial:
    """Opens, then fails on use, like a pulled cable or a board that stopped reading."""

    error = serial.SerialException("device disconnected")
    refuses_to_open = False
    lines_when_opened: tuple[bool, bool] | None = None

    def __init__(self, *_args: object, **_kwargs: object) -> None:
        self.port: str | None = None
        self.dtr = self.rts = True

    def open(self) -> None:
        if self.refuses_to_open:
            raise serial.SerialException("could not open port 'COM5': PermissionError(13)")
        type(self).lines_when_opened = (self.dtr, self.rts)

    def close(self) -> None: ...

    def readline(self) -> bytes:
        raise self.error


@pytest.fixture(autouse=True)
def fake_serial(monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(serial, "Serial", FakeSerial)


def test_opening_a_port_does_not_restart_the_board() -> None:
    with open_port("COM5"):
        pass
    assert FakeSerial.lines_when_opened == (False, False)


@pytest.mark.parametrize(
    "error", [serial.SerialException("gone"), serial.SerialTimeoutException("Write timeout")]
)
def test_lost_connection_is_a_clear_error(
    monkeypatch: pytest.MonkeyPatch, error: serial.SerialException
) -> None:
    monkeypatch.setattr(FakeSerial, "error", error)
    with pytest.raises(RoverError, match="lost the connection on COM5"), open_port("COM5") as port:
        read_status(port, "uno")


def test_busy_port_says_what_to_close(monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(FakeSerial, "refuses_to_open", True)
    with pytest.raises(RoverError, match=r"COM5.*serial monitor"), open_port("COM5"):
        pass


def test_sensors_reads_the_sensor_line() -> None:
    port = FakePort(seal("rover-uno version=0.2.0") + seal("sensors distance=30"))
    assert read_sensors(port, timeout=0.2) == {"distance": "30"}


def test_stop_waits_until_the_car_says_it_stopped() -> None:
    lines = seal("sensors left=80 right=80") + seal("sensors left=0 right=0")
    port = FakePort(replies={seal("stop"): lines})
    stop(port, timeout=0.2)
    assert port.sent == [seal("stop")]


@pytest.mark.parametrize("answer", [b"", seal("sensors left=80 right=80")])
def test_stop_without_confirmation_is_an_error(answer: bytes) -> None:
    with pytest.raises(RoverError, match="did not confirm"):
        stop(FakePort(replies={seal("stop"): answer}), timeout=0.05)


def test_drive_keeps_asking_then_stops() -> None:
    moving = seal("sensors reason=moving")
    port = FakePort(replies={seal("drive 100 -100"): moving, seal("stop"): b""})
    assert drive(port, 100, -100, seconds=0.35) == ["moving"]
    assert port.sent[-1] == seal("stop")
    assert port.sent[:-1] == [seal("drive 100 -100")] * 4


def test_drive_without_any_answer_is_an_error_and_still_stops() -> None:
    port = FakePort()
    with pytest.raises(RoverError, match="no sensor readings"):
        drive(port, 100, 100, seconds=0.05)
    assert port.sent[-1] == seal("stop")


def test_drive_on_a_lost_port_is_a_clear_error(monkeypatch: pytest.MonkeyPatch) -> None:
    def write(_self: FakeSerial, _data: bytes) -> int:
        raise serial.SerialException("gone")

    monkeypatch.setattr(FakeSerial, "write", write, raising=False)
    with pytest.raises(RoverError, match="lost the connection"), open_port("COM5") as port:
        drive(port, 100, 100, seconds=0.05)


def test_drive_reports_why_the_car_stopped() -> None:
    lines = [seal("sensors reason=slowed"), seal("sensors reason=obstacle")]
    port = FakePort(stored=b"".join(lines))
    assert drive(port, 100, 100, seconds=0.05) == ["slowed", "obstacle"]


def test_drive_stops_when_interrupted() -> None:
    class Interrupted(FakePort):
        def readline(self) -> bytes:
            raise KeyboardInterrupt

    port = Interrupted()
    with pytest.raises(KeyboardInterrupt):
        drive(port, 100, 100, seconds=1)
    assert port.sent[-1] == seal("stop")
