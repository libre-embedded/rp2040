#include "Core.h"
#include "coral/buffer/MessageBuffer.h"
#include "core1.h"
#include "interrupts.h"
#include "pin.h"
#include "platform.h"
#include <cassert>

namespace RP2040
{

using LedPin = RP2040::SioPin<25>;

using Core0 = Core<0, 1>;
using Core1 = Core<2, 3>;
Core0 core0;
Core1 core1;

inline void core0_init(Core0::Log &console, CommandProcessor &commands)
{
    (void)commands;
    console.log("1| %d - %s", __LINE__, __func__);
}

static constexpr auto buf_siz = 64;
Coral::MessageBuffer<buf_siz, 1> buffer;
byte_array<buf_siz> raw;

inline void core0_loop(Core0::Log &console, uint32_t tick)
{
    if (!(tick % 333))
    {
        LedPin::toggle();

        // send cobs decoder stats
    }

    if (!(tick % 500))
    {
        console.log("0| Hello, world! %lu.%lus", tick / 1000, tick % 1000);
    }

    if (core0.decoder.stats(&core0.receiver.mcu_decoder.buffer_bytes,
                            &core0.receiver.mcu_decoder.dropped_bytes,
                            &core0.receiver.mcu_decoder.message_count))
    {
        {
            auto ctx = buffer.context();
            ctx.point<default_endian>(&core0.receiver.mcu_decoder);
        }
        std::size_t size;
        buffer.get_message(raw.data(), size);
        while (!core0.uart.encoder.stage(raw.data(), size))
        {
            core0.uart.poll();
        }
        bool encoded = false;
        while (!encoded)
        {
            encoded = core0.uart.encoder.encode<Core0::Uart::TxBuffer, char>(
                core0.uart.tx);
            core0.uart.poll();
        }
    }
}

inline void core1_init(Core1::Log &console, CommandProcessor &commands)
{
    (void)commands;
    (void)console;
    // console.log("1| %d - %s", __LINE__, __func__);
}

inline void core1_loop(Core1::Log &console, uint32_t tick)
{
    if (!(tick % 250))
    {
        LedPin::toggle();
    }

    (void)console;
    /*
    if (!(tick % 750))
    {
        console.log("1| Hello, world! %lu.%lus", tick / 1000, tick % 1000);
    }
    */
}

void uart0_isr(void)
{
    // Core0::Uart::RxLock lock;
    uint8_t data;
    while (!UART0->get_UARTFR_RXFE())
    {
        data = UART0->get_UARTDR_DATA();
    }
    (void)data;
    UART0->UARTICR = UART0->UARTMIS;
}

void uart1_isr(void)
{
    // Core1::Uart::RxLock lock;
    uint8_t data;
    while (!UART1->get_UARTFR_RXFE())
    {
        data = UART1->get_UARTDR_DATA();
    }
    (void)data;
    UART1->UARTICR = UART1->UARTMIS;
}

void core1_run(void)
{
    /* Install core1 handlers. */
    Interrupts::install_systick(128000);
    Interrupts::singleton().set_handler(
        []() {
            core0.uart.poll_interrupt();
            core0.uart.poll();
        },
        Interrupts::IRQ::DMA0);

    Interrupts::singleton().set_handler(uart0_isr, Interrupts::IRQ::UART0);
    UART0->set_UARTIMSC(false, false, false, false, false, false, false, true,
                        true, true, true);

    auto console = core1.uart.logger();

    core1.processor.handler = [&console](const char **words,
                                         std::size_t count) {
        console.log("1| %u words", count);
        for (std::size_t i = 0; i < count; i++)
        {
            console.log("1| [%u]%s", i, words[i]);
        }
    };

    core1.uart.rx.pop_all();

    core1_init(console, core1.processor);
    uint32_t prev_tick = 0;
    while (true)
    {
        core1.uart.poll();
        // core1.poll();
        auto tick = core0.ticks();
        if (tick > prev_tick)
        {
            core1_loop(console, core1.ticks());
            prev_tick = tick;
        }
    }
}

inline void app_init(void)
{
    LedPin::initialize();
}

inline void runtime_init(void)
{
    platform_init();
    core0.initialize(false);
    core1.initialize(true);
    app_init();

    /* Install core0 handlers. */
    Interrupts::singleton().set_handler(
        []() {
            core1.uart.poll_interrupt();
            core1.uart.poll();
        },
        Interrupts::IRQ::DMA1);

    Interrupts::singleton().set_handler(uart1_isr, Interrupts::IRQ::UART1);
    UART1->set_UARTIMSC(false, false, false, false, false, false, false, true,
                        true, true, true);

    launch_core1(core1_run);
}

} // namespace RP2040

int main(void)
{
    using namespace RP2040;

    runtime_init();

    auto console = core0.uart.logger();

    core0.processor.handler = [&console](const char **words,
                                         std::size_t count) {
        console.log("0| %u words", count);
        for (std::size_t i = 0; i < count; i++)
        {
            console.log("0| [%u]%s", i, words[i]);
        }
    };

    core0.uart.rx.pop_all();

    /*
    core0.decoder.callback = [&console](const Core0::Decoder::Array &message,
                                        std::size_t len) {
        (void)message;
        (void)len;
        console.log("COBS");
    };
    */

    core0_init(console, core0.processor);
    uint32_t prev_tick = 0;
    while (true)
    {
        core0.uart.poll();
        core0.poll();

        /*
        while (!core0.uart.rx.empty())
        {
            char val;
            core0.uart.rx.pop(val);
            console.log("Got char '%c' 0x%0x.", val, (uint8_t)val);
        }
        */

        auto tick = core0.ticks();
        if (tick > prev_tick)
        {
            core0_loop(console, tick);
            prev_tick = tick;
        }
    }

    return 0;
}
