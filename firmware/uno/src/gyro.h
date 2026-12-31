#pragma once

#include <stdint.h>

// The accelerometer of the MPU6050, at 8192 per g. Every wait has a limit, so a board that
// stops answering can't freeze the car.
namespace gyro {

struct Sample {
  int16_t x, y, z;
};

// Returns false when there is no good sample. Starts the sensor again if needed.
bool read(uint32_t now, Sample &sample);

}  // namespace gyro
