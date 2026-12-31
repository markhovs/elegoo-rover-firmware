#pragma once

#include <stdint.h>

namespace rover {

enum class CommandType : uint8_t { Unknown, Stop, Drive };

struct Command {
  CommandType type;
  int16_t left;
  int16_t right;
};

// Reads "stop" or "drive LEFT RIGHT" from a line that openLine accepted.
Command parseCommand(const char *text);

}  // namespace rover
