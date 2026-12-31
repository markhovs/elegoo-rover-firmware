import pytest

from rover.errors import RoverError
from rover.firmware import check_budget

OUTPUT = """\
RAM:   [=         ]  10.2% (used {ram} bytes from 2048 bytes)
Flash: [=         ]  11.2% (used {flash} bytes from 32256 bytes)
"""


def test_within_budget_returns_the_sizes() -> None:
    assert check_budget("uno", OUTPUT.format(ram=1536, flash=28672)) == {
        "ram": 1536,
        "flash": 28672,
    }


@pytest.mark.parametrize(("ram", "flash", "name"), [(1537, 100, "RAM"), (100, 28673, "flash")])
def test_over_budget_fails(ram: int, flash: int, name: str) -> None:
    with pytest.raises(RoverError, match=name):
        check_budget("uno", OUTPUT.format(ram=ram, flash=flash))


def test_missing_sizes_fail_instead_of_passing() -> None:
    with pytest.raises(RoverError, match="size"):
        check_budget("uno", "SUCCESS")
