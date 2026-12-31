"""The `rover` command."""

import argparse
import io
import json
import sys
from collections.abc import Sequence
from datetime import datetime

from rover.board import open_port, read_snapshot, read_status
from rover.checks import run_checks
from rover.errors import RoverError
from rover.firmware import BOARDS, ROOT, build, flash
from rover.ports import find_port


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="rover", description=__doc__)
    parser.add_argument("--json", action="store_true", help="print the result as JSON")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("check", help="run every check that needs no hardware")
    commands.add_parser("build", help="build the programs for both boards")
    flashing = commands.add_parser("flash", help="build a program and put it on its board")
    flashing.add_argument("board", choices=BOARDS)
    status = commands.add_parser("status", help="read a board's status line")
    status.add_argument("board", choices=BOARDS)
    commands.add_parser("snapshot", help="save a picture from the camera to snapshots/")
    return parser


def _run(options: argparse.Namespace) -> dict[str, object]:
    match options.command:
        case "check":
            checks = run_checks()
            return {"ok": all(result == "passed" for result in checks.values()), **checks}
        case "build":
            return {"ok": True, **{board: build(board) for board in BOARDS}}
        case "flash":
            port = find_port(options.board)
            flash(options.board, port)
            return {"ok": True, "board": options.board, "port": port}
        case "status":
            port = find_port(options.board)
            with open_port(port) as stream:
                fields = read_status(stream, options.board)
            return {"ok": fields.get("camera", "ok") == "ok", "port": port, **fields}
        case _:
            with open_port(find_port("camera")) as stream:
                picture = read_snapshot(stream)
            path = ROOT / "snapshots" / f"{datetime.now():%Y%m%d-%H%M%S}.jpg"
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(picture)
            return {"ok": True, "path": str(path), "bytes": len(picture)}


def main(arguments: Sequence[str] | None = None) -> int:
    # Compiler output can hold characters that a Windows console cannot print.
    if isinstance(sys.stdout, io.TextIOWrapper):
        sys.stdout.reconfigure(errors="backslashreplace")
    options = _parser().parse_args(arguments)
    try:
        result = _run(options)
    except RoverError as error:
        result = {"ok": False, "error": str(error)}
    if options.json:
        print(json.dumps(result))
    else:
        for key, value in result.items():
            print(f"{key}: {value}")
    return 0 if result["ok"] else 1
