#pragma once

#include "coral/buffer/PcBuffer.h"
#include "coral/buffer/cobs/Encoder.h"
#include "coral/logging/LogInterface.h"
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
    static constexpr auto Depth = 1u << _num_bits;
    using TxLock = Spinlock<_tx_lock>;
    using RxLock = Spinlock<_rx_lock>;
    using TxBuffer = Coral::PcBuffer<Depth, element_t, Depth, TxLock>;
    using RxBuffer = Coral::PcBuffer<Depth, element_t, Depth, RxLock>;

    template <std::endian endianness = default_endian,
              std::integral T = struct_id_t>
    class Logger : public Coral::LogInterface<Logger<endianness, T>>
    {
      public:
        Logger(DmaUart *_uart) : buf(), uart(_uart)
        {
            /* Custom message header. */
            buf.template write<T, endianness>(0);

            // add interface for log prefix for '0| ' and '1| '
        }

        void vlog_impl(const char *fmt, va_list args)
        {
            auto n = vsnprintf((char *)(buf.head() + sizeof(T)),
                               Depth - sizeof(T), fmt, args);
            if (n > 0)
            {
                while (!ToBool(uart->encoder.stage(buf.head(), n + sizeof(T))))
                {
                    uart->poll();
                }
                bool encoded = false;
                while (!encoded)
                {
                    encoded =
                        uart->encoder.encode<TxBuffer, element_t>(uart->tx);
                    uart->poll();
                }
            }
        }

      protected:
        Coral::CircularBuffer<Depth, char> buf;
        DmaUart *uart;
    };

    static inline uint8_t num_bits(void)
    {
        return _num_bits;
    }

    DmaUart() : tx(), rx(), tx_dma(nullptr), rx_dma(nullptr), encoder()
    {
    }

    void initialize(volatile uart *UART = UART0)
    {
        tx.clear();
        rx.clear();

        if (!tx_dma)
        {
            tx_dma = DmaChannels::singleton().get_channel();
        }
        if (!rx_dma)
        {
            rx_dma = DmaChannels::singleton().get_channel();
        }

        // could check that tx_dma and rx_dma are not null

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
        rx_pending = false;
    }

    TxBuffer tx;
    RxBuffer rx;
    struct DmaChannels::Channel *tx_dma;
    struct DmaChannels::Channel *rx_dma;
    volatile uint32_t *status;
    volatile bool tx_pending;
    volatile bool rx_pending;
    Coral::Cobs::MessageEncoder encoder;

    template <std::endian endianness = default_endian,
              std::integral T = struct_id_t>
    Logger<endianness, T> logger(void)
    {
        return Logger<endianness, T>(this);
    }

    inline void poll(void)
    {
        if (!tx_pending)
        {
            TxLock lock;
            auto count = tx.state.data_available();
            if (count and !tx_dma->control->get_CTRL_TRIG_BUSY())
            {
                tx_dma->control->AL1_TRANS_COUNT_TRIG = count;
                tx_pending = true;
            }
        }
        if (!rx_pending)
        {
            RxLock lock;
            if (!rx.full() and !rx_dma->control->get_CTRL_TRIG_BUSY())
            {
                // max(1, rx fifo depth)
                // could set RXIFLSEL and check fifo interrupt status
                rx_dma->control->AL1_TRANS_COUNT_TRIG = 1;
                rx_pending = true;
            }
        }
    }

    inline void poll_interrupt(void)
    {
        auto current = *status;
        decltype(current) status_w = 0;
        auto new_tx_pending = tx_pending;
        auto new_rx_pending = rx_pending;

        if (current & tx_dma->mask)
        {
            tx.pop_n(nullptr, tx_dma->debug->DBG_TCR);
            status_w |= tx_dma->mask;
            new_tx_pending = false;
        }
        if (current & rx_dma->mask)
        {
            rx.push_n(nullptr, rx_dma->debug->DBG_TCR);
            status_w |= rx_dma->mask;
            rx_pending = false;
        }
        if (status_w)
        {
            *status = status_w;
            tx_pending = new_tx_pending;
            rx_pending = new_rx_pending;
        }
    }
};

} // namespace RP2040
