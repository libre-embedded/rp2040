#include "Core.h"
#include "core1.h"
#include "interrupts.h"
#include "pin.h"
#include "platform.h"
#include <cassert>

namespace RP2040
{

using LedPin = RP2040::SioPin<25>;

using Core0 = Core<0, 1>;
using Core1 = Core<2, 3>;
Core0 core0;
Core1 core1;

inline void core0_init(Core0::Log &console, CommandProcessor &commands)
{
    (void)commands;
    console.log("1| %d - %s", __LINE__, __func__);
}

inline void core0_loop(Core0::Log &console, uint32_t tick)
{
    if (!(tick % 333))
    {
        LedPin::toggle();
    }

    if (!(tick % 500))
    {
        console.log("0| Hello, world! %lu.%lus", tick / 1000, tick % 1000);
    }
}

inline void core1_init(Core1::Log &console, CommandProcessor &commands)
{
    (void)commands;
    console.log("1| %d - %s", __LINE__, __func__);
}

inline void core1_loop(Core1::Log &console, uint32_t tick)
{
    if (!(tick % 250))
    {
        LedPin::toggle();
    }

    if (!(tick % 750))
    {
        console.log("1| Hello, world! %lu.%lus", tick / 1000, tick % 1000);
    }
}

void core1_run(void)
{
    /* Install core1 handlers. */
    Interrupts::install_systick(128000);
    Interrupts::singleton().set_handler(
        []() {
            core0.uart.poll_interrupt();
            core0.uart.poll();
        },
        Interrupts::IRQ::DMA0);

    auto console = core1.uart.logger();

    core1.processor.handler = [&console](const char **words,
                                         std::size_t count) {
        console.log("1| %u words", count);
        for (std::size_t i = 0; i < count; i++)
        {
            console.log("1| [%u]%s", i, words[i]);
        }
    };

    core1.uart.rx.pop_all();

    core1_init(console, core1.processor);
    uint32_t prev_tick = 0;
    while (true)
    {
        core1.uart.poll();
        core1.poll();
        auto tick = core0.ticks();
        if (tick > prev_tick)
        {
            core1_loop(console, core1.ticks());
            prev_tick = tick;
        }
    }
}

inline void app_init(void)
{
    LedPin::initialize();
}

inline void runtime_init(void)
{
    platform_init();
    core0.initialize(false);
    core1.initialize(true);
    app_init();

    /* Install core0 handlers. */
    Interrupts::singleton().set_handler(
        []() {
            core1.uart.poll_interrupt();
            core1.uart.poll();
        },
        Interrupts::IRQ::DMA1);

    launch_core1(core1_run);
}

} // namespace RP2040

int main(void)
{
    using namespace RP2040;

    runtime_init();

    auto console = core0.uart.logger();

    core0.processor.handler = [&console](const char **words,
                                         std::size_t count) {
        console.log("0| %u words", count);
        for (std::size_t i = 0; i < count; i++)
        {
            console.log("0| [%u]%s", i, words[i]);
        }
    };

    core0.uart.rx.pop_all();

    core0_init(console, core0.processor);
    uint32_t prev_tick = 0;
    while (true)
    {
        core0.uart.poll();
        core0.poll();

        auto tick = core0.ticks();
        if (tick > prev_tick)
        {
            core0_loop(console, tick);
            prev_tick = tick;
        }
    }

    return 0;
}
