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
