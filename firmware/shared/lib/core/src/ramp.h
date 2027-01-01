#pragma once

#include <stdint.h>

namespace rover {

// Builds up the speed of one side gradually, so that starting doesn't feel like a bump.
// It never goes above the target, and slows down or stops immediately.
class Ramp {
 public:
  int16_t next(int16_t target, uint32_t now);

 private:
  int16_t speed_ = 0;
  uint32_t steppedAt_ = 0;
};

}  // namespace rover
