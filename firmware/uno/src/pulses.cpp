#include "pulses.h"

#include <distance.h>
#include <nec.h>
#include <util/atomic.h>

#include "pins.h"

namespace pulses {

namespace {

constexpr uint8_t kRemoteBit = _BV(PB1);
constexpr uint8_t kEchoBit = _BV(PB4);
constexpr uint16_t kMeasureEveryMs = 60;
// A sensor without an echo ends its pulse by itself, within 200 ms at the latest.
constexpr uint8_t kMaxHighRounds = 4;

rover::NecDecoder decoder;
rover::DistanceFilter filter;
rover::Distance latest = {rover::DistanceState::Fault, 0};
uint16_t rawEcho = 0;

volatile uint8_t remoteKeyCode;
volatile bool remotePending;
volatile bool echoRose;
volatile bool echoFell;
volatile uint32_t echoStart;
volatile uint32_t echoUs;

void trigger() {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { echoRose = echoFell = false; }
  digitalWrite(kPinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(kPinTrigger, LOW);
}

void handleEdge(uint8_t pins, uint32_t now) {
  static uint8_t before = kRemoteBit;
  static uint32_t remoteFell;
  const uint8_t changed = pins ^ before;
  before = pins;
  if ((changed & kRemoteBit) && !(pins & kRemoteBit)) {
    if (decoder.onInterval(now - remoteFell)) {
      remoteKeyCode = decoder.key();
      remotePending = true;
    }
    remoteFell = now;
  }
  if (changed & kEchoBit) {
    if (pins & kEchoBit) {
      echoStart = now;
      echoRose = true;
    } else if (echoRose) {
      echoUs = now - echoStart;
      echoFell = true;
    }
  }
}

}  // namespace

void begin() {
  pinMode(kPinTrigger, OUTPUT);
  // Pulled up, so an unplugged sensor stays silent instead of picking up noise.
  pinMode(kPinEcho, INPUT_PULLUP);
  pinMode(kPinRemote, INPUT_PULLUP);
  PCMSK0 = kRemoteBit | kEchoBit;
  PCICR |= _BV(PCIE0);
}

rover::Distance distance(uint32_t now) {
  static uint32_t startedAt;
  static uint8_t highRounds;
  static bool started = false;
  if (started && now - startedAt < kMeasureEveryMs) return latest;
  startedAt = now;
  if (!started) {
    started = true;
    trigger();
    return latest;
  }

  bool rose, fell;
  uint32_t us;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    rose = echoRose;
    fell = echoFell;
    us = echoUs;
  }
  if (rose && !fell && highRounds < kMaxHighRounds) {
    ++highRounds;  // still waiting for an echo
    return latest;
  }
  const bool answered = rose && fell;
  highRounds = 0;
  rawEcho = !answered ? 0 : us > 0xFFFF ? 0xFFFF : static_cast<uint16_t>(us);
  latest = filter.update(answered, rawEcho);
  trigger();
  return latest;
}

uint16_t rawEchoUs() { return rawEcho; }

bool remoteKey(uint8_t &key) {
  bool pending;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    pending = remotePending;
    key = remoteKeyCode;
    remotePending = false;
  }
  return pending;
}

}  // namespace pulses

ISR(PCINT0_vect) { pulses::handleEdge(PINB, micros()); }
