#include "coral/buffer/cobs/Decoder.h"
#include "core1.h"
#include "dma_uart.h"
#include "generated/custom/struct_receiver.h"
#include "interrupts.h"
#include "pin.h"
#include "platform.h"
#include <cassert>

namespace RP2040
{

using LedPin = RP2040::SioPin<25>;

class App
{
  public:
    App()
        : core0_uart(), core1_uart(), core0_receiver(), core1_receiver(),
          core0_decoder(), core1_decoder()
    {
        // each core needs a string-command app unique to it
        // need a structure that has everything for one core, use array
        // of 2 of them for this class
        // struct method to "cross strap" with another instance
        core0_receiver.non_struct = [&](const std::byte *data,
                                        std::size_t len) {
            // handle string commands
            (void)data;
            return len;
        };
        core0_decoder.callback = [&](const Decoder::Array &message,
                                     std::size_t len) {
            core0_receiver.handle_message<>((const std::byte *)message.data(),
                                            len);
        };

        core1_receiver.non_struct = [&](const std::byte *data,
                                        std::size_t len) {
            // handle string commands
            (void)data;
            return len;
        };
        core1_decoder.callback = [&](const Decoder::Array &message,
                                     std::size_t len) {
            core1_receiver.handle_message<>((const std::byte *)message.data(),
                                            len);
        };
    }

    using Core0Uart = DmaUart<0, 1>;
    using Decoder = Coral::Cobs::MessageDecoder<Core0Uart::Depth, char>;
    using Core0Logger = Core0Uart::Logger<>;
    using Core1Uart = DmaUart<2, 3>;
    using Core1Logger = Core1Uart::Logger<>;

    void run(void)
    {
        if (!SIO->CPUID)
        {
            runtime_init();

            Interrupts::singleton().set_handler(
                [&]() {
                    core1_uart.poll_interrupt();
                    core1_uart.poll();
                },
                Interrupts::IRQ::DMA1);

            auto console = core0_uart.logger();

            core0_init(console);
            while (true)
            {
                core1_uart.poll();
                core0_decoder.dispatch(core0_uart.rx);
                core0_loop(console);
            }
        }
        else
        {
            Interrupts::install_systick(128000);

            Interrupts::singleton().set_handler(
                [&]() {
                    core0_uart.poll_interrupt();
                    core0_uart.poll();
                },
                Interrupts::IRQ::DMA0);

            auto console = core1_uart.logger();

            core1_init(console);
            while (true)
            {
                core0_uart.poll();
                core1_decoder.dispatch(core1_uart.rx);
                core1_loop(console);
            }
        }
    }

  protected:
    inline void core0_init(Core0Logger &console)
    {
        console.log("%d - %s", __LINE__, __func__);
    }

    inline void core0_loop(Core0Logger &console)
    {
        (void)console;
    }

    inline void core1_init(Core1Logger &console)
    {
        console.log("%d - %s", __LINE__, __func__);
    }

    inline void core1_loop(Core1Logger &console)
    {
        (void)console;
    }

    inline void app_init(void)
    {
        LedPin::initialize();
    }

    inline void runtime_init(void)
    {
        platform_init();

        core0_uart.initialize(UART0);
        core1_uart.initialize(UART1);

        // finish configuring uarts

        app_init();

        launch_core1([&]() { run(); });
    }

    Core0Uart core0_uart;
    Core1Uart core1_uart;
    StructReceiver core0_receiver;
    StructReceiver core1_receiver;
    Decoder core0_decoder;
    Decoder core1_decoder;
};

} // namespace RP2040

RP2040::App app;

int main(void)
{
    app.run();
    return 0;
}
