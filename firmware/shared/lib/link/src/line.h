#pragma once

#include <stddef.h>

namespace rover {

// Characters that sealLine adds: '*', four hex digits and the final zero.
constexpr size_t kSealSize = 6;

// Appends "*XXXX", the CRC-16 of the text, so the reader can drop damaged lines.
// Returns false and leaves the text unchanged if it does not fit in `capacity`.
bool sealLine(char *text, size_t capacity);

}  // namespace rover
