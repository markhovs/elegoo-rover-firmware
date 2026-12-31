#pragma once

#include <stdint.h>

#include "readings.h"

namespace rover {

// Finds bumps, tilts and lifts in accelerometer samples taken every 10 ms at 8192 per g,
// with z pointing up. A slow, level lift can't be told from standing still.
class MotionWatch {
 public:
  Motion update(int16_t x, int16_t y, int16_t z);

 private:
  int32_t x_ = 0;  // slow averages, times 16
  int32_t y_ = 0;
  int32_t z_ = 0;
  uint8_t rising_ = 0;
  bool started_ = false;
};

}  // namespace rover
