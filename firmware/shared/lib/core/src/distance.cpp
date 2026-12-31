#include "distance.h"

namespace rover {

namespace {

constexpr uint16_t kUsPerCm = 58;
constexpr uint16_t kTooCloseUs = 2 * kUsPerCm;
constexpr uint16_t kFarthestCm = 400;
constexpr uint16_t kNoEcho = 0xFFFF;
// Only jumps nearby matter: far echoes come and go even with a good sensor.
constexpr uint16_t kNearCm = 100;
constexpr uint8_t kJumpCm = 5;
constexpr uint8_t kMaxJumps = 2;
constexpr uint8_t kMaxSilent = 2;

uint16_t toCm(uint16_t echoUs) {
  if (echoUs < kTooCloseUs) return 0;
  const uint16_t cm = echoUs / kUsPerCm;
  return cm > kFarthestCm ? kNoEcho : cm;
}

bool isJump(uint16_t a, uint16_t b) {
  if (a > kNearCm) a = kNearCm;
  if (b > kNearCm) b = kNearCm;
  return (a > b ? a - b : b - a) > kJumpCm;
}

uint8_t countBits(uint8_t bits) {
  uint8_t count = 0;
  for (; bits != 0; bits = static_cast<uint8_t>(bits & (bits - 1))) ++count;
  return count;
}

uint16_t median(uint16_t a, uint16_t b, uint16_t c) {
  if ((a <= b) == (b <= c)) return b;
  return (b <= a) == (a <= c) ? a : c;
}

}  // namespace

Distance DistanceFilter::update(bool answered, uint16_t echoUs) {
  if (answered) {
    const uint16_t cm = toCm(echoUs);
    const bool jump = count_ > 0 && isJump(cm, recent_[0]);
    jumps_ = static_cast<uint8_t>((jumps_ << 1) | (jump ? 1 : 0));
    recent_[2] = recent_[1];
    recent_[1] = recent_[0];
    recent_[0] = cm;
    if (count_ < 3) ++count_;
    silent_ = 0;
  } else if (silent_ <= kMaxSilent) {
    ++silent_;
  }

  if (silent_ > kMaxSilent || countBits(jumps_) > kMaxJumps) {
    faulty_ = true;
  } else if (jumps_ == 0) {
    faulty_ = false;
  }
  if (faulty_ || count_ < 3) return {DistanceState::Fault, 0};

  const uint16_t cm = median(recent_[0], recent_[1], recent_[2]);
  if (cm == 0) return {DistanceState::TooClose, 0};
  if (cm == kNoEcho) return {DistanceState::NoEcho, 0};
  return {DistanceState::Valid, cm};
}

}  // namespace rover
