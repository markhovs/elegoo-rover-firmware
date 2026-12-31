#include "nec.h"

namespace rover {

namespace {

constexpr uint32_t kForgetUs = 200000;

bool between(uint32_t us, uint16_t low, uint16_t high) { return us >= low && us <= high; }

}  // namespace

bool NecDecoder::onInterval(uint32_t us) {
  if (us > kForgetUs) held_ = false;
  if (between(us, 12400, 14600)) {
    receiving_ = true;
    held_ = false;
    count_ = 0;
    return false;
  }
  if (between(us, 10500, 12399)) {
    receiving_ = false;
    return held_;
  }
  const bool one = between(us, 1900, 2700);
  if (!receiving_ || (!one && !between(us, 800, 1600))) {
    receiving_ = false;
    return false;
  }
  bits_ = (bits_ >> 1) | (one ? 0x80000000UL : 0);
  if (++count_ < 32) return false;

  receiving_ = false;
  const uint8_t key = static_cast<uint8_t>(bits_ >> 16);
  const uint8_t inverse = static_cast<uint8_t>(bits_ >> 24);
  if ((bits_ & 0xFFFF) != 0xFF00 || (key ^ inverse) != 0xFF) return false;
  key_ = key;
  held_ = true;
  return true;
}

}  // namespace rover
