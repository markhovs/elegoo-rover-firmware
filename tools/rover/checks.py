"""Every check that needs no hardware."""

import sys
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from functools import partial

from rover.errors import RoverError
from rover.firmware import BOARDS, build, run_tool

TOOLS = {
    "ruff": ("ruff", "check", "."),
    "format": ("ruff", "format", "--check", "."),
    "mypy": ("mypy",),
    "pytest": ("pytest", "-q"),
    "shared": ("platformio", "test", "-d", "firmware/shared"),
}


def _passes(name: str, action: Callable[[], object]) -> str:
    try:
        action()
    except RoverError as error:
        print(f"{name}: {error}", file=sys.stderr)
        return "failed"
    return "passed"


def run_checks() -> dict[str, str]:
    """Runs the quick checks side by side, then the builds, which use every core themselves."""
    with ThreadPoolExecutor() as pool:
        running = {
            name: pool.submit(_passes, name, partial(run_tool, *arguments))
            for name, arguments in TOOLS.items()
        }
        results = {name: future.result() for name, future in running.items()}
    for board in BOARDS:
        name = f"build {board}"
        results[name] = _passes(name, partial(build, board))
    return results
