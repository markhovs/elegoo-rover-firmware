#include "battery.h"

namespace rover {

uint16_t BatteryWatch::millivolts() const {
  // 40.5 mV per step: the 10K / 1.5K divider with ELEGOO's 8% correction.
  return static_cast<uint16_t>(static_cast<uint32_t>(average_) * 81 / 32);
}

Battery BatteryWatch::update(uint16_t adc) {
  if (!started_) {
    started_ = true;
    average_ = static_cast<uint16_t>(adc * 16);
  }
  average_ = static_cast<uint16_t>(average_ - average_ / 16 + adc);

  const uint16_t now = millivolts();
  if (now < kBatteryLowMv) low_ = true;
  if (now >= kBatteryRecoverMv) low_ = false;
  if (low_) return Battery::Low;
  return now < kBatteryWarnMv ? Battery::Warn : Battery::Good;
}

}  // namespace rover
