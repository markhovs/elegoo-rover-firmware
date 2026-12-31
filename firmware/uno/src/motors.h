#pragma once

#include <safety.h>

namespace motors {

void begin();

// Takes only what the safety layer decided.
void apply(const rover::Decision &decision);

}  // namespace motors
