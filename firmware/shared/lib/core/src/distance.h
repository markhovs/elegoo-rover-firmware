#pragma once

#include <stdint.h>

#include "readings.h"

namespace rover {

// Turns raw echoes into a distance to trust, or a fault. Call it once per measurement.
class DistanceFilter {
 public:
  // `answered` is false when the sensor never raised its echo line.
  Distance update(bool answered, uint16_t echoUs);

 private:
  uint16_t recent_[3] = {};
  uint8_t count_ = 0;
  uint8_t silent_ = 0;
  uint8_t jumps_ = 0;  // one bit per recent measurement
  bool faulty_ = false;
};

}  // namespace rover
