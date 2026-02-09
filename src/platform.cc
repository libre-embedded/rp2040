#include "platform.h"
#include "clock.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/sio.h"

namespace RP2040
{

static void enable_io_bank(void)
{
    using namespace RP2040;
    RESETS->set_RESET_io_bank0();
    RESETS->clear_RESET_io_bank0();
    while (!RESETS->get_RESET_DONE_io_bank0())
    {
        ;
    }
}

void platform_init(void)
{
    using namespace RP2040;

    clock_init();

    enable_io_bank();

    /* Reset spinlocks. */
    for (std::size_t i = 0; i < sio::SPINLOCKS_length; i++)
    {
        SIO->SPINLOCKS[i] = 1;
    }
}

} // namespace RP2040
