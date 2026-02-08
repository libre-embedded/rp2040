#pragma once

#include <array>
#include <cstddef>
#include <stdint.h>

namespace RP2040
{

void reset_core1(void);
typedef void (*core1_entry_t)(void);
void multicore_launch_core1_with_stack(core1_entry_t entry,
                                       uint32_t *stack_bottom,
                                       std::size_t stack_size_bytes);

} // namespace RP2040

inline void launch_core1(RP2040::core1_entry_t entry)
{
    alignas(4) static std::array<std::byte, 4096> __attribute__((
        section(".stack1"))) core1_stack;

    extern uint32_t __StackOneBottom;
    RP2040::multicore_launch_core1_with_stack(
        entry, (uint32_t *)&__StackOneBottom, core1_stack.size());
}
