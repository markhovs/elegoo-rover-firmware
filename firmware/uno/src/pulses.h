#pragma once

#include <readings.h>
#include <stdint.h>

// The remote and the distance sensor. Both are timed by one pin interrupt, so nothing waits.
namespace pulses {

void begin();

// Call often. Starts a measurement every 60 ms and returns the latest trusted distance.
rover::Distance distance(uint32_t now);

// The last raw echo, for finding faults. Zero means that the sensor was silent.
uint16_t rawEchoUs();

// Returns true once per signal from the remote, about every 110 ms while a key is held.
bool remoteKey(uint8_t &key);

}  // namespace pulses
