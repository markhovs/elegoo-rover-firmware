#include "line.h"

#include <string.h>

#include "crc16.h"

namespace rover {

bool sealLine(char *text, size_t capacity) {
  const size_t length = strlen(text);
  if (length + kSealSize > capacity) return false;

  const uint16_t crc = crc16(reinterpret_cast<const uint8_t *>(text), length);
  char *end = text + length;
  *end++ = '*';
  for (int shift = 12; shift >= 0; shift -= 4) *end++ = "0123456789ABCDEF"[(crc >> shift) & 0xF];
  *end = '\0';
  return true;
}

}  // namespace rover
