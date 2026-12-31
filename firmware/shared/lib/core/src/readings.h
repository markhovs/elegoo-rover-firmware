#pragma once

#include <stdint.h>

namespace rover {

enum class DistanceState : uint8_t { Fault, NoEcho, TooClose, Valid };

struct Distance {
  DistanceState state;
  uint16_t cm;  // only meaningful when Valid
};

enum class Motion : uint8_t { Fault, Steady, Bump, Tilt };

enum class Battery : uint8_t { Low, Warn, Good };

struct Readings {
  Distance distance;
  Motion motion;
  Battery battery;
  bool lifted;
};

}  // namespace rover
