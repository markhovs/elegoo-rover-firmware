#pragma once

#include <stddef.h>
#include <stdint.h>

namespace rover {

// CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF.
uint16_t crc16(const uint8_t *data, size_t length);

}  // namespace rover
