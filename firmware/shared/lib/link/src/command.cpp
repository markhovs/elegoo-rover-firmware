#include "command.h"

namespace rover {

namespace {

constexpr int16_t kFastest = 255;

// Moves `text` past `word`, or returns false.
bool skip(const char *&text, const char *word) {
  const char *rest = text;
  for (; *word != '\0'; ++word, ++rest) {
    if (*rest != *word) return false;
  }
  text = rest;
  return true;
}

bool readSpeed(const char *&text, int16_t &speed) {
  if (!skip(text, " ")) return false;
  const bool negative = skip(text, "-");
  if (*text < '0' || *text > '9') return false;
  int16_t value = 0;
  for (; *text >= '0' && *text <= '9'; ++text) {
    value = static_cast<int16_t>(value * 10 + (*text - '0'));
    if (value > kFastest) return false;
  }
  speed = negative ? static_cast<int16_t>(-value) : value;
  return true;
}

}  // namespace

Command parseCommand(const char *text) {
  constexpr Command unknown = {CommandType::Unknown, 0, 0};
  if (skip(text, "stop")) return *text == '\0' ? Command{CommandType::Stop, 0, 0} : unknown;
  Command drive = {CommandType::Drive, 0, 0};
  if (skip(text, "drive") && readSpeed(text, drive.left) && readSpeed(text, drive.right) &&
      *text == '\0') {
    return drive;
  }
  return unknown;
}

}  // namespace rover
