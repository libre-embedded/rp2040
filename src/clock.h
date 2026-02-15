#pragma once

#include <cstdint>

namespace RP2040
{

void clock_init(void);

using us_tick_t = uint64_t;
us_tick_t microseconds(void);

} // namespace RP2040
