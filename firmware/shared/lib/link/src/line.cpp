#include "line.h"

#include <string.h>

#include "crc16.h"
#include "flash_text.h"

namespace rover {

namespace {

void writeSeal(const char *text, size_t length, char *seal) {
  const uint16_t crc = crc16(reinterpret_cast<const uint8_t *>(text), length);
  *seal++ = '*';
  for (int8_t shift = 12; shift >= 0; shift = static_cast<int8_t>(shift - 4)) {
    const uint8_t digit = (crc >> shift) & 0xF;
    *seal++ = static_cast<char>(digit < 10 ? '0' + digit : 'A' + digit - 10);
  }
  *seal = '\0';
}

}  // namespace

bool sealLine(char *text, size_t capacity) {
  const size_t length = strlen(text);
  if (length + kSealSize > capacity) return false;
  writeSeal(text, length, text + length);
  return true;
}

bool openLine(char *text) {
  const size_t length = strlen(text);
  if (length < kSealSize) return false;  // no text before the seal
  char *seal = text + length - (kSealSize - 1);
  char wanted[kSealSize];
  writeSeal(text, static_cast<size_t>(seal - text), wanted);
  if (strcmp(seal, wanted) != 0) return false;
  *seal = '\0';
  return true;
}

void LineWriter::put(char c) {
  if (length_ + 1 >= capacity_) {
    full_ = true;
    return;
  }
  buffer_[length_++] = c;
}

void LineWriter::putText(const char *text) {
  for (char c; (c = static_cast<char>(pgm_read_byte(text))) != '\0'; ++text) put(c);
}

void LineWriter::putKey(const char *key) {
  put(' ');
  putText(key);
  put('=');
}

void LineWriter::begin(const char *name) {
  length_ = 0;
  full_ = false;
  putText(name);
}

void LineWriter::add(const char *key, int32_t value) {
  putKey(key);
  uint32_t rest = static_cast<uint32_t>(value);
  if (value < 0) {
    put('-');
    rest = 0 - rest;
  }
  char digits[10];
  uint8_t count = 0;
  do {
    digits[count++] = static_cast<char>('0' + rest % 10);
    rest /= 10;
  } while (rest != 0);
  while (count > 0) put(digits[--count]);
}

void LineWriter::addText(const char *key, const char *value) {
  putKey(key);
  putText(value);
}

bool LineWriter::seal() {
  if (full_) return false;
  buffer_[length_] = '\0';
  return sealLine(buffer_, capacity_);
}

}  // namespace rover
