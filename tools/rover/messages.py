"""Reads and writes the checksummed lines that both boards use (see firmware/shared/lib/link)."""

from binascii import crc_hqx


def crc16(data: bytes) -> int:
    """CRC-16/CCITT-FALSE, the same as rover::crc16."""
    return crc_hqx(data, 0xFFFF)


def seal(text: str) -> bytes:
    data = text.encode("ascii")
    return b"%s*%04X\n" % (data, crc16(data))


def unseal(line: bytes) -> str | None:
    """Returns the text of a "text*XXXX" line, or None if it is damaged."""
    text, separator, checksum = line.rstrip(b"\r\n").rpartition(b"*")
    if not separator or checksum != b"%04X" % crc16(text):
        return None
    try:
        return text.decode("ascii")
    except UnicodeDecodeError:
        return None


def parse_fields(text: str) -> tuple[str, dict[str, str]] | None:
    """Splits "name key=value key=value", or returns None for any other text."""
    name, *fields = text.split(" ")
    if not all("=" in field for field in fields):
        return None
    return name, dict(field.split("=", 1) for field in fields)
