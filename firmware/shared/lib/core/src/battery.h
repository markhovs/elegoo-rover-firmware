#pragma once

#include <stdint.h>

#include "readings.h"

namespace rover {

constexpr uint16_t kBatteryWarnMv = 7000;
constexpr uint16_t kBatteryLowMv = 6600;
constexpr uint16_t kBatteryRecoverMv = 6900;

// Call it every 100 ms. Averages about two seconds, so a motor start doesn't look like an
// empty battery.
class BatteryWatch {
 public:
  Battery update(uint16_t adc);
  uint16_t millivolts() const;

 private:
  uint16_t average_ = 0;  // times 16
  bool started_ = false;
  bool low_ = false;
};

}  // namespace rover
