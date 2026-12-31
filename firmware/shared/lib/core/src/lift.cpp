#include "lift.h"

namespace rover {

namespace {

constexpr uint16_t kNoFloor = 950;
constexpr uint8_t kSamples = 3;

}  // namespace

bool LiftWatch::update(uint16_t left, uint16_t middle, uint16_t right) {
  if (left < kNoFloor || middle < kNoFloor || right < kNoFloor) {
    count_ = 0;
  } else if (count_ < kSamples) {
    ++count_;
  }
  return count_ == kSamples;
}

}  // namespace rover
