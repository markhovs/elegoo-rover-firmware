#pragma once

#include <stdint.h>

namespace memory {

// Bytes of RAM that the stack has never reached since the start.
uint16_t neverUsed();

// Restarts since the power came on: a hang, the reset button or a flash.
uint8_t restarts();

}  // namespace memory
