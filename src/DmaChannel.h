#pragma once

#include "coral/ContextLock.h"
#include "coral/buffer/PcBuffer.h"
#include "hal-rp2040/generated/structs/dma.h"
#include "hal-rp2xxx/generated/structs/uart.h"

namespace RP2040
{

/* Better than checking num_channels at runtime. */
static constexpr uint8_t num_dma_channels = 12;

template <uint8_t _index, uint8_t _core> struct DmaChannel
{
    static_assert(_index < num_dma_channels);
    static_assert(_core < 2);
    static constexpr uint32_t mask = 1u << _index;
    static constexpr uint8_t index = _index;

    static inline volatile dma_control *control(void)
    {
        return &DMA->CONTROL[_index];
    }

    static inline volatile dma_debug *debug(void)
    {
        return &DMA->DEBUG[_index];
    }

    static inline void enable_interrupt(void)
        requires(_core == 0)
    {
        DMA->INT0.E |= mask;
    }
    static inline void enable_interrupt(void)
        requires(_core == 1)
    {
        DMA->INT1.E |= mask;
    }

    class Lock : public Coral::ContextLock<Lock>
    {
      public:
        inline void lock(void)
            requires(_core == 0)
        {
            DMA->INT0.E &= ~mask;
        }
        inline void lock(void)
            requires(_core == 1)
        {
            DMA->INT1.E &= ~mask;
        }
        inline void unlock(void)
        {
            enable_interrupt();
        }
    };

    static constexpr uint8_t default_dma_depth = 8;
    template <uint8_t num_bits = default_dma_depth>
    using Buffer = Coral::PcBuffer<1u << num_bits, char, 1u << num_bits, Lock>;

    template <uint8_t num_bits = default_dma_depth>
    static inline void configure_uart_tx(Buffer<num_bits> &tx)
    {
        auto *ctl = control();
        ctl->set_AL1_CTRL(
            true, false, DMA_DATA_SIZE::BYTE, true, false, num_bits, false,
            index, _core ? DMA_TREQ_SEL::UART1_TX : DMA_TREQ_SEL::UART0_TX,
            false, false, false, false, false);
        ctl->READ_ADDR = reinterpret_cast<decltype(ctl->READ_ADDR)>(tx.head());
        ctl->WRITE_ADDR = reinterpret_cast<decltype(ctl->WRITE_ADDR)>(
            &(_core ? RP2XXX::UART1_2040 : RP2XXX::UART0_2040)->UARTDR);
    }

    template <uint8_t num_bits = default_dma_depth>
    static inline void configure_uart_rx(Buffer<num_bits> &rx)
    {
        auto *ctl = control();
        ctl->set_AL1_CTRL(
            true, false, DMA_DATA_SIZE::BYTE, false, true, num_bits, true,
            index, _core ? DMA_TREQ_SEL::UART1_RX : DMA_TREQ_SEL::UART0_RX,
            false, false, false, false, false);
        ctl->READ_ADDR = reinterpret_cast<decltype(ctl->READ_ADDR)>(
            &(_core ? RP2XXX::UART1_2040 : RP2XXX::UART0_2040)->UARTDR);
        ctl->WRITE_ADDR =
            reinterpret_cast<decltype(ctl->WRITE_ADDR)>(rx.head());
    }
};

} // namespace RP2040
