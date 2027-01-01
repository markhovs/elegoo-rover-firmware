"""The `rover` command."""

import argparse
import io
import json
import sys
from collections.abc import Sequence
from datetime import datetime

from rover.board import drive, open_port, read_sensors, read_snapshot, read_status, stop
from rover.checks import run_checks
from rover.errors import RoverError
from rover.firmware import BOARDS, ROOT, build, flash
from rover.ports import find_port

DIRECTIONS = {"forward": (1, 1), "back": (-1, -1), "left": (-1, 1), "right": (1, -1)}


def _speed(text: str) -> int:
    speed = int(text)
    if not 1 <= speed <= 255:
        raise argparse.ArgumentTypeError("must be 1 to 255")
    return speed


def _seconds(text: str) -> float:
    seconds = float(text)
    if not 0 < seconds <= 5:
        raise argparse.ArgumentTypeError("must be more than 0 and at most 5")
    return seconds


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
    commands.add_parser("sensors", help="read the sensors of the uno")
    commands.add_parser("stop", help="stop the car")
    driving = commands.add_parser("drive", help="move the car for a short time")
    driving.add_argument("direction", choices=DIRECTIONS)
    driving.add_argument("--speed", type=_speed, default=120, help="1 to 255")
    driving.add_argument("--seconds", type=_seconds, default=1.0, help="at most 5")
    driving.add_argument("--allow-movement", action="store_true", help="needed to move the car")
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
        case "sensors":
            with open_port(find_port("uno")) as stream:
                return {"ok": True, **read_sensors(stream)}
        case "stop":
            with open_port(find_port("uno")) as stream:
                stop(stream)
                return {"ok": True}
        case "drive":
            if not options.allow_movement:
                raise RoverError("this moves the car; add --allow-movement if that is safe")
            left, right = (sign * options.speed for sign in DIRECTIONS[options.direction])
            with open_port(find_port("uno"), 0.02) as stream:
                reasons = drive(stream, left, right, options.seconds)
            moved = not reasons or not {"moving", "slowed"}.isdisjoint(reasons)
            return {"ok": moved, "reasons": reasons}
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
    except KeyboardInterrupt:
        result = {"ok": False, "error": "interrupted"}
    if options.json:
        print(json.dumps(result))
    else:
        for key, value in result.items():
            print(f"{key}: {value}")
    return 0 if result["ok"] else 1
