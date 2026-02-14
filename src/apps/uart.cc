#include "hal-rp2040/generated/structs/uart.h"
#include "coral/buffer/PcBuffer.h"
#include "core1.h"
#include "dma_channels.h"
#include "interrupts.h"
#include "macros.h"
#include "pin.h"
#include "platform.h"

namespace RP2040
{

using LedPin = SioPin<25>;

extern volatile uint32_t systick;

void core1_run(void)
{
    Interrupts::install_systick(128000);

    uint32_t prev_tick = 0;
    while (true)
    {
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

    /* Configure DMA transmit channel. */
    /*
    static constexpr auto num_bits = 8;
    using TxBuffer = Coral::PcBuffer<1u << num_bits, char, 1u << num_bits>;
    TxBuffer tx;
    auto tx_dma = DmaChannels::singleton().get_channel();
    tx_dma->control->set_AL1_CTRL(true, false, DMA_DATA_SIZE::BYTE, true,
                                  false, num_bits, false, tx_dma->index,
                                  DMA_TREQ_SEL::UART0_TX, false, false, false,
                                  false, false);
    tx_dma->control->READ_ADDR =
        reinterpret_cast<decltype(tx_dma->control->READ_ADDR)>(tx.head());
    tx_dma->control->WRITE_ADDR =
        reinterpret_cast<decltype(tx_dma->control->WRITE_ADDR)>(
            &UART0->UARTDR);
    DMA->INTE0 = tx_dma->mask;
    */

    // bring up uart0
    BOUNCE(uart0);
    UART0->set_UARTIBRD(2);
    UART0->set_UARTFBRD(0);
    UART0->set_UARTLCR_H(false, false, false, false, true, 3, false);
    UART0->set_UARTCR(true, false, false, false, true, true, false, false,
                      false, false, false, false);
    UART0->set_UARTDMACR(true, true, true);
    IO_BANK0->set_GPIO0_CTRL_FUNCSEL(IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
    IO_BANK0->set_GPIO1_CTRL_FUNCSEL(IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);

    launch_core1(core1_run);
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        if (systick > prev_tick)
        {
            if (!(systick % 500))
            {
                LedPin::toggle();
            }
            prev_tick = systick;
        }
    }
}
