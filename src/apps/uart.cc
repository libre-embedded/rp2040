#include "Core2.h"
#include "core1.h"
#include "hal-rp2040/generated/structs/timer.h"
#include "hal-rp2040/generated/structs/watchdog.h"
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

    auto &core = core1;

    core.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core.uart.poll();

        if (systick > prev_tick)
        {
            if (!(systick % 333))
            {
                LedPin::toggle();
                /*
                core.uart.log("Hello, world! %lu.%03lus", systick / 1000,
                              systick % 1000);
                              */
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

    auto &core = core0;

    core.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core.uart.poll();

        if (systick > prev_tick)
        {
            if (!(systick % 500))
            {
                LedPin::toggle();
                auto val = TIMER->TIMERAWL;
                core.uart.log("\t%lu.%06lu\t|\t%lu.%03lu", val / 1000000,
                              val % 1000000, systick / 1000, systick % 1000);
            }
            prev_tick = systick;
        }
    }
}
