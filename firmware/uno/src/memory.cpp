#include "memory.h"

#include <avr/io.h>

extern uint8_t _end;

namespace {

constexpr int kPaint = 0xC5;
constexpr uint16_t kMarker = 0x5AFE;

// Not cleared at the start, so they survive everything except a power loss.
__attribute__((section(".noinit"))) uint16_t marker;
__attribute__((section(".noinit"))) uint8_t count;

// Runs before main and before the stack is in use.
__attribute__((naked, used, section(".init3"))) void paintStack() {
  __asm__ volatile(
      "ldi r30, lo8(_end)\n"
      "ldi r31, hi8(_end)\n"
      "ldi r24, %0\n"
      "ldi r25, hi8(%1)\n"
      "1: st Z+, r24\n"
      "cpi r30, lo8(%1)\n"
      "cpc r31, r25\n"
      "brlo 1b\n"
      :
      : "M"(kPaint), "i"(RAMEND)
      : "r24", "r25", "r30", "r31", "memory");
}

__attribute__((constructor)) void countRestart() {
  count = marker == kMarker ? static_cast<uint8_t>(count + 1) : uint8_t{0};
  marker = kMarker;
}

}  // namespace

namespace memory {

uint16_t neverUsed() {
  const uint8_t *byte = &_end;
  while (byte < reinterpret_cast<uint8_t *>(RAMEND) && *byte == kPaint) ++byte;
  return static_cast<uint16_t>(byte - &_end);
}

uint8_t restarts() { return count; }

}  // namespace memory
