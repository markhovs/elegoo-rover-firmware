#pragma once

#include <stdint.h>

namespace rover {

// Notices a lifted car: none of the three floor sensors sees the floor. Call it every 20 ms.
// Sensor values are about 40 over a light floor and close to 1000 in the air.
class LiftWatch {
 public:
  bool update(uint16_t left, uint16_t middle, uint16_t right);

 private:
  uint8_t count_ = 0;
};

}  // namespace rover
