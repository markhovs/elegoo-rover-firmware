#pragma once

#include <stdint.h>

#include "readings.h"

namespace rover {

// Finds bumps and tilts in accelerometer samples taken every 10 ms at 8192 per g,
// with z pointing up.
class MotionWatch {
 public:
  Motion update(int16_t x, int16_t y, int16_t z);

  // The hardest sideways shock since the last call, for tuning.
  uint16_t takeKnock();

 private:
  int32_t x_ = 0;  // slow averages, times 16
  int32_t y_ = 0;
  int32_t z_ = 0;
  uint16_t knock_ = 0;
  bool started_ = false;
};

}  // namespace rover
