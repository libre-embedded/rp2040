#include "Core2.h"
#include "core1.h"
#include "macros.h"
#include "pin.h"
#include "platform.h"

namespace RP2040
{

using LedPin = SioPin<25>;

extern volatile uint32_t systick;

Core<0> core0;
Core<1> core1;

void core1_run(void)
{
    Interrupts::install_systick(128000);

    core1.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core1.uart.poll();

        if (systick > prev_tick)
        {
            if (!(systick % 333))
            {
                LedPin::toggle();
            }
            prev_tick = systick;
        }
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

    core0.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core0.uart.poll();

        if (systick > prev_tick)
        {
            if (!(systick % 500))
            {
                LedPin::toggle();
                core0.uart.log("Hello, world! %lu", systick);
            }
            prev_tick = systick;
        }
    }
}
