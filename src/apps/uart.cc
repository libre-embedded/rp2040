#include "Core2.h"
#include "Periodic.h"
#include "core1.h"
#include "macros.h"
#include "pin.h"
#include "platform.h"

namespace RP2040
{

using LedPin = SioPin<25>;

/* Store in separate banks. */
alignas(65536) Core<0> core0;
alignas(65536) Core<1> core1;

template <uint32_t millis, uint8_t _core> void toggler_run(Core<_core> &core)
{
    core.initialize();

    auto tick = microseconds();
    auto toggler = Millis<millis>(tick);

    core.uart.log("%s %lums", __func__, millis);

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
    }
}

void core1_run(void)
{
    /* Use timer's timebase now. */
    // Interrupts::install_systick(128000);

    toggler_run<333>(core1);
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    platform_init();

    LedPin::initialize();

    launch_core1(core1_run);

    toggler_run<500>(core0);

    return 0;
}
