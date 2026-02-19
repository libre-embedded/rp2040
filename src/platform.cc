#include "platform.h"
#include "clock.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/sio.h"
#include "macros.h"

namespace RP2040
{

void platform_init(void)
{
    using namespace RP2040;

    clock_init();

    BOUNCE(io_bank0);

    /* Reset spinlocks. */
    for (std::size_t i = 0; i < sio::SPINLOCKS_length; i++)
    {
        SIO->SPINLOCKS[i] = 1;
    }

    BOUNCE(dma);
    BOUNCE(uart0);
    BOUNCE(uart1);
    BOUNCE(adc);
    BOUNCE(pio0);
    BOUNCE(pio1);
}

} // namespace RP2040
