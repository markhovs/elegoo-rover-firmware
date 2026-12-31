"""Builds and flashes the firmware with PlatformIO."""

import re
import subprocess
import sys
from pathlib import Path

from rover.errors import RoverError

ROOT = Path(__file__).parents[2]
BOARDS = ("uno", "camera")

# Bytes. The Uno has 32256 of flash and 2048 of RAM; the rest of its RAM is for the stack.
# PlatformIO itself only warns when the RAM is over its limit.
BUDGETS = {"uno": {"ram": 1536, "flash": 28672}}
LABELS = {"ram": "RAM", "flash": "flash"}


def run_tool(*arguments: str) -> str:
    """Runs a Python tool from our locked environment and returns its output."""
    result = subprocess.run(  # noqa: S603  # fixed commands, no shell
        [sys.executable, "-m", *arguments],
        cwd=ROOT,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    output = result.stdout + result.stderr
    if result.returncode != 0:
        raise RoverError(f"{' '.join(arguments)} failed:\n{output}")
    return output


def check_budget(board: str, output: str) -> dict[str, int]:
    sizes = {
        label.lower(): int(used)
        for label, used in re.findall(r"^(RAM|Flash): .*\(used (\d+) bytes", output, re.MULTILINE)
    }
    if sizes.keys() != {"ram", "flash"}:
        raise RoverError(f"the {board} build did not report its size")
    for kind, limit in BUDGETS.get(board, {}).items():
        if sizes[kind] > limit:
            raise RoverError(
                f"the {board} program uses {sizes[kind]} bytes of {LABELS[kind]}, "
                f"over our limit of {limit}"
            )
    return sizes


def build(board: str) -> dict[str, int]:
    return check_budget(board, run_tool("platformio", "run", "-d", f"firmware/{board}"))


def flash(board: str, port: str) -> None:
    build(board)
    run_tool("platformio", "run", "-d", f"firmware/{board}", "-t", "upload", "--upload-port", port)
