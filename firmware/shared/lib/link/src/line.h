#pragma once

#include <stddef.h>
#include <stdint.h>

namespace rover {

// Characters that sealLine adds: '*', four hex digits and the final zero.
constexpr size_t kSealSize = 6;

// Appends "*XXXX", the CRC-16 of the text, so the reader can drop damaged lines.
// Returns false and leaves the text unchanged if it does not fit in `capacity`.
bool sealLine(char *text, size_t capacity);

// Checks the "*XXXX" at the end and cuts it off. Returns false if the line is damaged.
bool openLine(char *text);

// Builds "name key=value key=value" without printf, which would cost 1.5 KB on the Uno.
// `name` and `key` are ROVER_TEXT. Text that does not fit makes seal() return false.
class LineWriter {
 public:
  LineWriter(char *buffer, size_t capacity) : buffer_(buffer), capacity_(capacity) {}

  void begin(const char *name);
  void add(const char *key, int32_t value);
  void addText(const char *key, const char *value);  // value is ROVER_TEXT too
  bool seal();

 private:
  void put(char c);
  void putText(const char *text);
  void putKey(const char *key);

  char *buffer_;
  size_t capacity_;
  size_t length_ = 0;
  bool full_ = false;
};

}  // namespace rover
