#include "platform.h"
#include "binary_info.h"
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

extern "C"
{
    extern char __flash_binary_end;
}
bi_decl(bi_binary_end((intptr_t)&__flash_binary_end));
bi_decl(bi_program_build_date_string(__DATE__));
bi_decl(bi_program_url("https://libre-embedded.com"));
// bi_decl(bi_program_build_attribute("Debug"));

} // namespace RP2040
