import pytest

from rover.messages import parse_fields, seal, unseal


def test_unseals_the_published_check_value() -> None:
    assert unseal(b"123456789*29B1\r\n") == "123456789"


@pytest.mark.parametrize(
    "line",
    [
        b"",
        b"\r\n",
        b"123456789",
        b"123456788*29B1",
        b"123456789*29B",
        b"123456789*ZZZZ",
        b"\xff*29B1",
    ],
)
def test_drops_damaged_lines(line: bytes) -> None:
    assert unseal(line) is None


def test_parses_fields() -> None:
    assert parse_fields("rover-uno version=0.1.0 uptime_ms=1000") == (
        "rover-uno",
        {"version": "0.1.0", "uptime_ms": "1000"},
    )


def test_seals_the_published_check_value() -> None:
    assert seal("123456789") == b"123456789*29B1\n"
