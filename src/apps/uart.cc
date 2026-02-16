#include "Periodic.h"
#include "app/toggle.h"
#include "core1.h"
#include "macros.h"
#include "platform.h"

namespace RP2040
{

static constexpr uint8_t led_pin = 25;
using Core0App = ToggleApp<500, led_pin, 0>;
using Core1App = ToggleApp<333, led_pin, 1>;

void core1_run(void)
{
    /* Use timer's timebase now. */
    // Interrupts::install_systick(128000);
    Core1App app;
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    platform_init();
    Core0App::board_init();

    launch_core1(core1_run);

    Core0App app;

    return 0;
}
