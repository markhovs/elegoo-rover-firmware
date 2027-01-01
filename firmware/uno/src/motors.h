#pragma once

#include <safety.h>

namespace motors {

void begin();

// Takes only what the safety layer decided.
// Speeds build up gradually; slowing down and stopping are immediate.
void apply(const rover::Decision &decision, uint32_t now);

}  // namespace motors
