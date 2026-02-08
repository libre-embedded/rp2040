#pragma once

#include <array>
#include <cstddef>
#include <stdint.h>

namespace RP2040
{

void reset_core1(void);
typedef void (*core1_entry_t)(void);
using core1_stack_t = std::array<std::byte, 4096>;
void launch_core1_with_stack(core1_entry_t entry, core1_stack_t &stack);

} // namespace RP2040
