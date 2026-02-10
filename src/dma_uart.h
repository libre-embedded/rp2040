#pragma once

#include "coral/buffer/PcBuffer.h"
#include "dma_channels.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "macros.h"
#include "spinlock.h"

namespace RP2040
{

template <uint8_t _tx_lock, uint8_t _rx_lock, auto _num_bits = 8,
          typename element_t = char>
class DmaUart
{
  public:
    using Buffer =
        Coral::PcBuffer<1u << _num_bits, element_t, 1u << _num_bits>;
    using TxLock = Spinlock<_tx_lock>;
    using RxLock = Spinlock<_rx_lock>;

    static inline uint8_t num_bits(void)
    {
        return _num_bits;
    }

    DmaUart(volatile uart *UART = UART0) : tx(), rx()
    {
        tx.clear();
        rx.clear();
        tx_dma = DmaChannels::singleton().get_channel();
        rx_dma = DmaChannels::singleton().get_channel();

        /* Configure DMA transmit channel. */
        tx_dma->control->set_AL1_CTRL(true, false, DMA_DATA_SIZE::BYTE, true,
                                      false, num_bits(), false, tx_dma->index,
                                      (UART == UART0) ? DMA_TREQ_SEL::UART0_TX
                                                      : DMA_TREQ_SEL::UART1_TX,
                                      false, false, false, false, false);
        tx_dma->control->READ_ADDR =
            reinterpret_cast<decltype(tx_dma->control->READ_ADDR)>(tx.head());
        tx_dma->control->WRITE_ADDR =
            reinterpret_cast<decltype(tx_dma->control->WRITE_ADDR)>(
                &UART->UARTDR);

        /* Configure DMA receive channel. */
        rx_dma->control->set_AL1_CTRL(true, false, DMA_DATA_SIZE::BYTE, false,
                                      true, num_bits(), true, rx_dma->index,
                                      (UART == UART0) ? DMA_TREQ_SEL::UART0_RX
                                                      : DMA_TREQ_SEL::UART1_RX,
                                      false, false, false, false, false);
        rx_dma->control->READ_ADDR =
            reinterpret_cast<decltype(rx_dma->control->READ_ADDR)>(
                &UART->UARTDR);
        rx_dma->control->WRITE_ADDR =
            reinterpret_cast<decltype(rx_dma->control->WRITE_ADDR)>(rx.head());

        /* Enable interrupt signals. */
        if (UART == UART0)
        {
            DMA->INTE0 = tx_dma->mask | rx_dma->mask;
            BOUNCE(uart0);
            status = &DMA->INTS0;
        }
        else
        {
            DMA->INTE1 = tx_dma->mask | rx_dma->mask;
            BOUNCE(uart1);
            status = &DMA->INTS1;
        }

        tx_pending = false;
    }

    Buffer tx;
    Buffer rx;
    struct DmaChannels::Channel *tx_dma;
    struct DmaChannels::Channel *rx_dma;
    volatile uint32_t *status;
    bool tx_pending;

    inline void poll(void)
    {
        poll_interrupt();
        poll_tx();
        poll_rx();
    }

  protected:
    inline void poll_interrupt(void)
    {
        auto current = *status;
        decltype(current) status_w = 0;

        if (current & tx_dma->mask)
        {
            {
                TxLock tx_lock;
                tx.pop_n(nullptr, tx_dma->debug->DBG_TCR);
            }
            status_w |= tx_dma->mask;
            tx_pending = false;
        }
        if (current & rx_dma->mask)
        {
            {
                RxLock rx_lock;
                rx.push_n(nullptr, rx_dma->debug->DBG_TCR);
            }
            status_w |= rx_dma->mask;
        }
        if (status_w)
        {
            *status = status_w;
        }
    }

    inline void poll_tx(void)
    {
        if (!tx_pending and !tx.empty() and
            !tx_dma->control->get_CTRL_TRIG_BUSY())
        {
            {
                TxLock tx_lock;
                tx_dma->control->AL1_TRANS_COUNT_TRIG =
                    tx.state.data_available();
            }
            tx_pending = true;
        }
    }

    inline void poll_rx(void)
    {
        if (!rx.full() and !rx_dma->control->get_CTRL_TRIG_BUSY())
        {
            // max(1, rx fifo depth)
            // could set RXIFLSEL and check fifo interrupt status
            rx_dma->control->AL1_TRANS_COUNT_TRIG = 1;
        }
    }
};

} // namespace RP2040
