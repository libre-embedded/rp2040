#include "Core2.h"
#include "Periodic.h"
#include "core1.h"
#include "macros.h"
#include "pin.h"
#include "platform.h"

namespace RP2040
{

using LedPin = SioPin<25>;

Core<0> core0;
Core<1> core1;

void core1_run(void)
{
    /* Use timer's timebase now. */
    // Interrupts::install_systick(128000);

    auto &core = core1;
    core.initialize();

    auto tick = microseconds();
    auto toggler = Millis<333>(tick);

    while (true)
    {
        core.uart.poll();

        tick = microseconds();
        if (toggler.poll(tick))
        {
            LedPin::toggle();
            core.uart.log("(toggle) %lu.%06lus", (uint32_t)(tick / 1000000),
                          (uint32_t)(tick % 1000000));
        }
        // poll more things
    }
}

void initialize(void)
{
    platform_init();

    LedPin::initialize();

    launch_core1(core1_run);
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    initialize();

    auto &core = core0;
    core.initialize();

    auto tick = microseconds();
    auto toggler = Millis<500>(tick);

    while (true)
    {
        core.uart.poll();

        tick = microseconds();
        if (toggler.poll(tick))
        {
            LedPin::toggle();
            core.uart.log("(toggle) %lu.%06lus", (uint32_t)(tick / 1000000),
                          (uint32_t)(tick % 1000000));
        }
        // poll more things
    }
}
