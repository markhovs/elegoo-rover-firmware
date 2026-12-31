from dataclasses import dataclass

import pytest

from rover.errors import RoverError
from rover.ports import find_port


@dataclass
class Port:
    device: str
    vid: int | None
    pid: int | None


UNO = Port("COM5", 0x1A86, 0x7523)
CAMERA = Port("COM6", 0x303A, 0x1001)
BLUETOOTH = Port("COM3", None, None)


def test_finds_each_board_by_usb_id() -> None:
    ports = [BLUETOOTH, CAMERA, UNO]
    assert find_port("uno", ports) == "COM5"
    assert find_port("camera", ports) == "COM6"


def test_no_board_says_what_to_check() -> None:
    with pytest.raises(RoverError, match="uno is not connected"):
        find_port("uno", [BLUETOOTH, CAMERA])


def test_two_matching_boards_are_never_guessed_between() -> None:
    with pytest.raises(RoverError, match="COM5, COM9"):
        find_port("uno", [UNO, Port("COM9", 0x1A86, 0x7523)])
