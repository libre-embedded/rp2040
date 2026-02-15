#pragma once

#include "DmaChannel.h"
#include "coral/buffer/cobs/Decoder.h"
#include "core1.h"
#include "generated/custom/struct_receiver.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "interrupts.h"
#include "macros.h"

namespace RP2040
{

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

    static constexpr uint8_t dma_channel_offset =
        (num_dma_channels / 2) * _core;

    struct CobsUart
    {
        using TxDma = DmaChannel<dma_channel_offset, _core>;
        using RxDma = DmaChannel<dma_channel_offset + 1, _core>;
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

            *stat = status_w;

            if (status_w & TxDma::mask)
            {
                poll_tx_raw();
            }
            if (status_w & RxDma::mask)
            {
                poll_rx_raw();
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

            // configure baud
            auto *instance = _core ? UART1 : UART0;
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

} // namespace RP2040
