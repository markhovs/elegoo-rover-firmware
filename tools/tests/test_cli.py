import io
import json
import sys
from contextlib import nullcontext

import pytest

from rover import cli
from rover.errors import RoverError


def test_errors_as_json(
    monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    def missing(_name: str) -> str:
        raise RoverError("uno is not connected")

    monkeypatch.setattr(cli, "find_port", missing)
    assert cli.main(["--json", "status", "uno"]) == 1
    assert json.loads(capsys.readouterr().out) == {"ok": False, "error": "uno is not connected"}


def test_failed_check_fails_the_command(
    monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    monkeypatch.setattr(cli, "run_checks", lambda: {"ruff": "passed", "pytest": "failed"})
    assert cli.main(["--json", "check"]) == 1
    assert json.loads(capsys.readouterr().out)["ok"] is False


def test_status_fails_when_the_camera_did_not_start(
    monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    monkeypatch.setattr(cli, "find_port", lambda _board: "COM6")
    monkeypatch.setattr(cli, "open_port", lambda _port: nullcontext())
    monkeypatch.setattr(cli, "read_status", lambda _stream, _board: {"camera": "0x20002"})
    assert cli.main(["--json", "status", "camera"]) == 1
    assert json.loads(capsys.readouterr().out)["camera"] == "0x20002"


def test_errors_print_on_a_console_without_unicode(monkeypatch: pytest.MonkeyPatch) -> None:
    def fail(_board: str) -> str:
        raise RoverError("compiler said \ufffd")

    console = io.TextIOWrapper(io.BytesIO(), encoding="cp1252")
    monkeypatch.setattr(cli, "find_port", fail)
    monkeypatch.setattr(sys, "stdout", console)
    assert cli.main(["status", "uno"]) == 1
    console.seek(0)
    assert "compiler said \\ufffd" in console.read()


def test_drive_needs_permission_to_move(
    monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    def touched(_board: str) -> str:
        raise AssertionError("looked for the car without permission")

    monkeypatch.setattr(cli, "find_port", touched)
    assert cli.main(["--json", "drive", "forward"]) == 1
    assert "--allow-movement" in json.loads(capsys.readouterr().out)["error"]


@pytest.mark.parametrize(
    "option", [("--seconds", "6"), ("--seconds", "0"), ("--seconds", "nan"), ("--speed", "256")]
)
def test_drive_has_limits(option: tuple[str, str]) -> None:
    with pytest.raises(SystemExit):
        cli.main(["drive", "forward", "--allow-movement", *option])


@pytest.mark.parametrize(
    ("direction", "speeds"),
    [("forward", (90, 90)), ("back", (-90, -90)), ("left", (-90, 90)), ("right", (90, -90))],
)
def test_drive_directions(
    monkeypatch: pytest.MonkeyPatch, direction: str, speeds: tuple[int, int]
) -> None:
    asked: list[tuple[int, int, float]] = []

    def record(_stream: object, left: int, right: int, seconds: float) -> list[str]:
        asked.append((left, right, seconds))
        return ["moving"]

    monkeypatch.setattr(cli, "find_port", lambda _board: "COM5")
    monkeypatch.setattr(cli, "open_port", lambda _port, _timeout: nullcontext())
    monkeypatch.setattr(cli, "drive", record)
    options = ["--allow-movement", "--speed", "90", "--seconds", "0.5"]
    assert cli.main(["drive", direction, *options]) == 0
    assert asked == [(*speeds, 0.5)]


@pytest.mark.parametrize(
    ("reasons", "moved"),
    [
        (["idle", "slowed"], True),
        (["moving", "obstacle"], True),
        (["idle", "battery_low"], False),
        ([], True),  # too short for a report, but the car did answer
    ],
)
def test_drive_fails_when_the_car_refused(
    monkeypatch: pytest.MonkeyPatch, reasons: list[str], moved: bool
) -> None:
    monkeypatch.setattr(cli, "find_port", lambda _board: "COM5")
    monkeypatch.setattr(cli, "open_port", lambda _port, _timeout: nullcontext())
    monkeypatch.setattr(cli, "drive", lambda *_arguments: reasons)
    assert cli.main(["drive", "forward", "--allow-movement"]) == (0 if moved else 1)


def test_interrupting_gives_a_result(
    monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    def interrupted(_board: str) -> str:
        raise KeyboardInterrupt

    monkeypatch.setattr(cli, "find_port", interrupted)
    assert cli.main(["--json", "stop"]) == 1
    assert json.loads(capsys.readouterr().out) == {"ok": False, "error": "interrupted"}
