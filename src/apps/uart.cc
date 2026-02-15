#include "DmaChannel.h"
#include "coral/buffer/cobs/Decoder.h"
#include "coral/cli/StringCommandProcessor.h"
#include "core1.h"
#include "generated/custom/struct_receiver.h"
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

static inline void uart_isr(volatile uart *instance)
{
    uint8_t data;
    while (!instance->get_UARTFR_RXFE())
    {
        data = instance->get_UARTDR_DATA();
    }
    (void)data;
    instance->UARTICR = instance->UARTMIS;
}
void uart0_isr(void)
{
    uart_isr(UART0);
}
void uart1_isr(void)
{
    uart_isr(UART1);
}

using CommandProcessor = Coral::StringCommandProcessor<128>;

template <uint8_t _core> struct Core
{
    static inline volatile uint32_t *dma_status(void)
        requires(_core == 0)
    {
        return &DMA->INTS0;
    }
    static inline volatile uint32_t *dma_status(void)
        requires(_core == 1)
    {
        return &DMA->INTS1;
    }

    struct CobsUart
    {
        static constexpr uint8_t channel_offset =
            (num_dma_channels / 2) * _core;
        using TxDma = DmaChannel<channel_offset, _core>;
        using RxDma = DmaChannel<channel_offset + 1, _core>;
        using TxBuffer = TxDma::template Buffer<>;
        using RxBuffer = RxDma::template Buffer<>;

        using Decoder = Coral::Cobs::MessageDecoder<RxBuffer::Depth, char>;

        TxBuffer tx;
        RxBuffer rx;
        Decoder decoder;

        inline void poll_interrupt(void)
        {
            auto *stat = dma_status();
            auto current = *stat;
            decltype(current) status_w = 0;

            if (current & TxDma::mask)
            {
                tx.pop_n(nullptr, TxDma::debug()->DBG_TCR);
                status_w |= TxDma::mask;
            }
            if (current & RxDma::mask)
            {
                rx.push_n(nullptr, 1, true);
                status_w |= RxDma::mask;
            }
            if (status_w)
            {
                *stat = status_w;
                poll_rx_raw();
                poll_tx_raw();
            }
        }

        inline void poll_rx_raw(void)
        {
            auto *ctl = RxDma::control();
            if (!rx.full() and !ctl->get_CTRL_TRIG_BUSY())
            {
                ctl->AL1_TRANS_COUNT_TRIG = 1;
            }
        }

        inline void poll_tx_raw(void)
        {
            auto count = tx.state.data_available();
            auto *ctl = TxDma::control();
            if (count and !ctl->get_CTRL_TRIG_BUSY())
            {
                ctl->AL1_TRANS_COUNT_TRIG = count;
            }
        }

        inline void poll(void)
        {
            /* Check Transmit. */
            {
                typename TxDma::Lock lock;
                poll_tx_raw();
            }

            /* Check receive. */
            {
                typename RxDma::Lock lock;
                poll_rx_raw();
            }

            // decoder.dispatch(rx);
        }

        inline void initialize(void)
        {
            if (_core)
            {
                BOUNCE(uart1);
                IO_BANK0->set_GPIO4_CTRL_FUNCSEL(
                    IO_BANK_GPIO4_CTRL_FUNCSEL::uart1_tx);
                IO_BANK0->set_GPIO5_CTRL_FUNCSEL(
                    IO_BANK_GPIO5_CTRL_FUNCSEL::uart1_rx);
            }
            else
            {
                BOUNCE(uart0);
                IO_BANK0->set_GPIO0_CTRL_FUNCSEL(
                    IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
                IO_BANK0->set_GPIO1_CTRL_FUNCSEL(
                    IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);
            }

            auto &interrupts = Interrupts::singleton();

            interrupts.set_handler([this]() { poll_interrupt(); },
                                   _core ? Interrupts::IRQ::DMA1
                                         : Interrupts::IRQ::DMA0);
            interrupts.set_handler(_core ? uart1_isr : uart0_isr,
                                   _core ? Interrupts::IRQ::UART1
                                         : Interrupts::IRQ::UART0);

            // configure baud
            auto *instance = (_core) ? UART1 : UART0;
            instance->set_UARTIBRD(2);
            instance->set_UARTFBRD(0);
            instance->set_UARTLCR_H(false, false, false, false, true, 3,
                                    false);
            instance->set_UARTCR(true, false, false, false, true, true, false,
                                 false, false, false, false, false);
            instance->set_UARTDMACR(true, true, true);
            instance->set_UARTIMSC(false, false, false, false, false, false,
                                   false, true, true, true, true);

            TxDma::configure_uart_tx(tx);
            RxDma::configure_uart_rx(rx);

            TxDma::enable_interrupt();
            RxDma::enable_interrupt();
        }
    };

    CobsUart uart;
    StructReceiver receiver;
};

void initialize(void)
{
    platform_init();

    LedPin::initialize();

    launch_core1(core1_run);
}

Core<0> core0;

inline void echo(void)
{
    while (!core0.uart.rx.empty())
    {
        char val;
        core0.uart.rx.pop(val);
        core0.uart.tx.push(val);
    }
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    initialize();

    core0.uart.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core0.uart.poll();

        echo();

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
