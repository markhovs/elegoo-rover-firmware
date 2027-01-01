#include "ramp.h"

namespace rover {

namespace {

constexpr uint8_t kMsPerStep = 3;  // crawl speed after 240 ms
constexpr uint8_t kMaxGapMs = 30;  // after a longer gap, don't catch up with a jump

int16_t size(int16_t speed) { return speed < 0 ? static_cast<int16_t>(-speed) : speed; }

}  // namespace

int16_t Ramp::next(int16_t target, uint32_t now) {
  const bool turnsAround = (target > 0 && speed_ < 0) || (target < 0 && speed_ > 0);
  if (turnsAround) speed_ = 0;
  if (turnsAround || size(target) <= size(speed_)) {
    if (!turnsAround) speed_ = target;
    steppedAt_ = now;
    return speed_;
  }

  if (now - steppedAt_ > kMaxGapMs) steppedAt_ = now - kMaxGapMs;
  while (now - steppedAt_ >= kMsPerStep && speed_ != target) {
    steppedAt_ += kMsPerStep;
    speed_ = static_cast<int16_t>(speed_ + (target > 0 ? 1 : -1));
  }
  return speed_;
}

}  // namespace rover
