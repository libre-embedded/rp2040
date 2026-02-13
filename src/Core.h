#include "coral/buffer/cobs/Decoder.h"
#include "coral/cli/StringCommandProcessor.h"
#include "dma_uart.h"
#include "generated/custom/struct_receiver.h"
#include "hal-rp2040/generated/structs/io_bank.h"

namespace RP2040
{

extern volatile uint32_t systick;

using CommandProcessor = Coral::StringCommandProcessor<128>;

template <uint8_t _tx_lock, uint8_t _rx_lock> class Core
{
  public:
    using Uart = DmaUart<_tx_lock, _rx_lock>;
    using Decoder = Coral::Cobs::MessageDecoder<Uart::Depth, char>;
    using Log = Uart::template Logger<>;

    Core()
        : uart(), receiver(), processor(command_buffer), decoder(),
          command_buffer()
    {
        /* Set up command handling. */
        receiver.non_struct = [this](const std::byte *data, std::size_t len) {
            command_buffer.push_n((char *)data, len);
            processor.poll();
            return len;
        };

        /* Connect struct receiver. */
        decoder.callback = [this](const Decoder::Array &message,
                                  std::size_t len) {
            receiver.handle_message<>((const std::byte *)message.data(), len);
        };
    }

    inline uint32_t ticks(void)
    {
        return systick;
    }

    inline void poll(void)
    {
        decoder.dispatch(uart.rx);
    }

    inline void initialize(bool core)
    {
        auto uart_inst = core ? UART1 : UART0;
        uart.initialize(uart_inst);

        // slow down for pi?
        uart_inst->set_UARTIBRD(2);
        uart_inst->set_UARTFBRD(0);
        uart_inst->set_UARTLCR_H(false, false, false, false, true, 3, false);
        uart_inst->set_UARTCR(true, false, false, false, true, true, false,
                              false, false, false, false, false);
        uart_inst->set_UARTDMACR(true, true,
                                 false /* true - need to handle errors */);

        /* Pins. */
        if (core)
        {
            IO_BANK0->set_GPIO4_CTRL_FUNCSEL(
                IO_BANK_GPIO4_CTRL_FUNCSEL::uart1_tx);
            IO_BANK0->set_GPIO5_CTRL_FUNCSEL(
                IO_BANK_GPIO5_CTRL_FUNCSEL::uart1_rx);
        }
        else
        {
            IO_BANK0->set_GPIO0_CTRL_FUNCSEL(
                IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
            IO_BANK0->set_GPIO1_CTRL_FUNCSEL(
                IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);
        }
    }

    Uart uart;
    StructReceiver receiver;
    CommandProcessor processor;

    // protected:
    Decoder decoder;
    CommandProcessor::Buffer command_buffer;
};

} // namespace RP2040
