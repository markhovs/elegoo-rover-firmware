import json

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
