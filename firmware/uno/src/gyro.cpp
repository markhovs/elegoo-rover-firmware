#include "gyro.h"

#include <Arduino.h>
#include <util/twi.h>

namespace gyro {

namespace {

constexpr uint8_t kAddress = 0x68;
constexpr uint8_t kRegisterConfig = 0x1A;
constexpr uint8_t kRegisterRange = 0x1C;
constexpr uint8_t kRegisterAcceleration = 0x3B;
constexpr uint8_t kRegisterPower = 0x6B;
constexpr uint8_t kRegisterIdentity = 0x75;
constexpr uint16_t kRetryMs = 1000;

bool working = false;

// One step on the I2C bus. A byte takes 25 us; give up after about 200 us.
bool step(uint8_t control, uint8_t wantedStatus) {
  TWCR = static_cast<uint8_t>(control | _BV(TWINT) | _BV(TWEN));
  for (uint16_t tries = 400; tries > 0; --tries) {
    if (TWCR & _BV(TWINT)) return TW_STATUS == wantedStatus;
  }
  return false;
}

bool send(uint8_t value, uint8_t wantedStatus) {
  TWDR = value;
  return step(0, wantedStatus);
}

bool finish(bool good) {
  TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);
  if (!good) TWCR = 0;  // let go of the bus
  return good;
}

bool select(uint8_t reg) {
  return step(_BV(TWSTA), TW_START) && send(kAddress << 1, TW_MT_SLA_ACK) &&
         send(reg, TW_MT_DATA_ACK);
}

bool write(uint8_t reg, uint8_t value) {
  return finish(select(reg) && send(value, TW_MT_DATA_ACK));
}

bool readBytes(uint8_t reg, uint8_t *bytes, uint8_t count) {
  if (!select(reg) || !step(_BV(TWSTA), TW_REP_START) ||
      !send((kAddress << 1) | 1, TW_MR_SLA_ACK)) {
    return finish(false);
  }
  for (uint8_t i = 0; i < count; ++i) {
    const bool more = i + 1 < count;
    if (!step(more ? _BV(TWEA) : 0, more ? TW_MR_DATA_ACK : TW_MR_DATA_NACK)) return finish(false);
    bytes[i] = TWDR;
  }
  return finish(true);
}

void pullLow(uint8_t pin) {
  digitalWrite(pin, LOW);  // INPUT_PULLUP left it high
  pinMode(pin, OUTPUT);
  delayMicroseconds(5);
}

// A sensor that was interrupted in the middle of a byte can hold the bus. Clock it free.
void freeBus() {
  TWCR = 0;
  pinMode(SDA, INPUT_PULLUP);
  for (uint8_t i = 0; i < 9; ++i) {
    pullLow(SCL);
    pinMode(SCL, INPUT_PULLUP);
    delayMicroseconds(5);
  }
  // End with a stop signal, so that it waits for a new start.
  pullLow(SCL);
  pullLow(SDA);
  pinMode(SCL, INPUT_PULLUP);
  delayMicroseconds(5);
  pinMode(SDA, INPUT_PULLUP);
  delayMicroseconds(5);
}

bool start() {
  freeBus();
  TWSR = 0;
  TWBR = (F_CPU / 400000UL - 16) / 2;
  uint8_t identity = 0;
  return readBytes(kRegisterIdentity, &identity, 1) && identity == kAddress &&
         write(kRegisterPower, 0x01) &&   // wake up
         write(kRegisterConfig, 0x03) &&  // 44 Hz filter against motor vibration
         write(kRegisterRange, 0x08);     // 4 g
}

int16_t join(uint8_t high, uint8_t low) { return static_cast<int16_t>((high << 8) | low); }

}  // namespace

bool read(uint32_t now, Sample &sample) {
  static uint32_t triedAt;
  static bool tried = false;
  if (!working) {
    if (tried && now - triedAt < kRetryMs) return false;
    tried = true;
    triedAt = now;
    working = start();
    return false;  // the first sample needs a moment
  }
  uint8_t bytes[6];
  working = readBytes(kRegisterAcceleration, bytes, sizeof bytes);
  if (!working) return false;
  sample = {join(bytes[0], bytes[1]), join(bytes[2], bytes[3]), join(bytes[4], bytes[5])};
  // All zeros means that it restarted and went back to sleep.
  working = sample.x != 0 || sample.y != 0 || sample.z != 0;
  return working;
}

}  // namespace gyro
