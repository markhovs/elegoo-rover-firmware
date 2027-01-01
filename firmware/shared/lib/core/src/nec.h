#pragma once

#include <stdint.h>

namespace rover {

// Decodes the NEC remote from the time between falling edges of the receiver.
class NecDecoder {
 public:
  // Returns true when a key was pressed or is still held; key() says which one.
  bool onInterval(uint32_t us);
  uint8_t key() const { return key_; }

 private:
  uint32_t bits_ = 0;
  uint32_t unheardUs_ = 0;  // time since the key was last heard
  uint8_t count_ = 0;
  uint8_t key_ = 0;
  bool receiving_ = false;
  bool held_ = false;
};

}  // namespace rover
