#include "bootrom.h"
#include "clock.h"
#include "coral/buffer/MessageBuffer.h"
#include "coral/buffer/cobs/Decoder.h"
#include "coral/buffer/cobs/Encoder.h"
#include "core1.h"
#include "dma_uart.h"
#include "generated/custom/struct_receiver.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "interrupts.h"
#include "macros.h"
#include "picolibc-semihost/App.h"
#include "pin.h"
#include "platform.h"
#include "spinlock.h"

using LedPin = RP2040::SioPin<25>;

void do_toggle(CommandLine &cli)
{
    (void)cli;
    LedPin::toggle();
}

void do_reset(CommandLine &cli)
{
    (void)cli;
    RP2040::reset(false);
}

void do_reset_boot(CommandLine &cli)
{
    (void)cli;
    RP2040::reset(true);
}

using ConsoleUart = RP2040::DmaUart<0, 1>;
using CobsUart = RP2040::DmaUart<2, 3>;
static ConsoleUart *stdio = nullptr;
static CobsUart *cobs_out = nullptr;
RP2040::StructReceiver receiver;

namespace RP2040
{
extern volatile uint32_t systick;
};

void do_print(CommandLine &cli)
{
    (void)cli;

    auto val = RP2040::systick;
    printf("Hello, world! (%lu.%lus)\n", val / 1000, val % 1000);
    if (cobs_out)
    {

        static constexpr auto buf_siz = 64;
        Coral::MessageBuffer<buf_siz, 1> buffer;
        RP2040::byte_array<buf_siz> raw;
        std::size_t len;
        {
            auto ctx = buffer.context();
            ctx.custom<RP2040::default_endian, RP2040::struct_id_t>(
                (const std::byte *)"Hello, world!", strlen("Hello, world!"));
        }
        buffer.get_message(raw.data(), len);

        /*
        Coral::Cobs::MessageEncoder encoder("Hello, world!",
                                            strlen("Hello, world!"));
        */
        Coral::Cobs::MessageEncoder encoder(raw.data(), len);

        bool encoded = false;
        while (!encoded)
        {
            CobsUart::TxLock tx_lock;
            encoded = encoder.encode<CobsUart::Buffer, char>(cobs_out->tx);
        }
    }
}

void register_commands(CommandLineApp &app)
{
    app.add_handler("toggle", do_toggle, "toggle board LED");
    app.add_handler("r", do_reset, "system reset");
    app.add_handler("rb", do_reset_boot, "USB bootloader reset");
    app.add_handler("print", do_print, "print test output");
}

extern volatile bool enable_semihosting;
int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    stdio = nullptr;
    platform_init();

    ConsoleUart console(UART0);
    stdio = &console;
    CobsUart cobs(UART1);
    cobs_out = &cobs;

    // (128 * 10^6)/(16 * 4000000) = 2
    UART0->set_UARTIBRD(2);
    UART0->set_UARTFBRD(0);
    UART0->set_UARTLCR_H(false, false, false, false, true, 3, false);
    UART0->set_UARTCR(true, false, false, false, true, true, false, false,
                      false, false, false, false);
    UART0->set_UARTDMACR(true, true, false);

    /* Set up uart0 pins. */
    IO_BANK0->set_GPIO0_CTRL_FUNCSEL(IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
    IO_BANK0->set_GPIO1_CTRL_FUNCSEL(IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);

    UART1->set_UARTIBRD(2);
    UART1->set_UARTFBRD(0);
    UART1->set_UARTLCR_H(false, false, false, false, true, 3, false);
    UART1->set_UARTCR(true, false, false, false, true, true, false, false,
                      false, false, false, false);
    UART1->set_UARTDMACR(true, true, false);

    /* Set up uart1 pins. */
    IO_BANK0->set_GPIO4_CTRL_FUNCSEL(IO_BANK_GPIO4_CTRL_FUNCSEL::uart1_tx);
    IO_BANK0->set_GPIO5_CTRL_FUNCSEL(IO_BANK_GPIO5_CTRL_FUNCSEL::uart1_rx);

    /* Set pin to SIO mux and enable via SIO. */
    LedPin::initialize();

    launch_core1([&console, &cobs]() {
        Interrupts::install_systick(128000);

        uint32_t toggles = 0;
        while (true)
        {
            console.poll();
            cobs.poll();

            if (toggles < systick / 500)
            {
                LedPin::toggle();
                toggles++;
            }
        }
    });

    receiver.non_struct = [](const std::byte *data, std::size_t len) {
        printf("Custom message: '");
        for (decltype(len) i = 0; i < len; i++)
        {
            putc((char)data[i], stdout);
        }
        printf("'.\n");

        return len;
    };

    using Decoder = Coral::Cobs::MessageDecoder<256, char>;
    Decoder decoder([](const Decoder::Array &message, std::size_t len) {
        /*
        printf("\nCOBS message: '");
        for (decltype(len) i = 0; i < len; i++)
        {
            putc(message[i], stdout);
        }
        printf("'.\n");
        */
        receiver.handle_message<>((const std::byte *)message.data(), len);
    });

    App app(register_commands);
    char elem;
    while (true)
    {
        app.poll_stdin();

        /* Handle input data. */
        while (!console.rx.empty())
        {
            {
                ConsoleUart::RxLock rx_lock;
                console.rx.pop(elem);
            }

            if (elem == '\r')
            {
                putc('\n', stdout);
                app.buf.push('\n');
                putc('$', stdout);
                putc(' ', stdout);
            }
            else
            {
                putc(elem, stdout);
                app.buf.push(elem);
            }
        }

        if (!cobs.rx.empty())
        {
            CobsUart::RxLock rx_lock;
            decoder.dispatch(cobs.rx);
        }
    }

    return 0;
}

extern "C" int putc_extra(char c, FILE *file, bool semihosting_enabled)
{
    (void)file;
    (void)semihosting_enabled;

    if (stdio)
    {
        ConsoleUart::TxLock tx_lock;

        if (c == '\n')
        {
            // should push into an intermediate buffer until here
            stdio->tx.push_n("\r\n", 2);
        }
        else
        {
            stdio->tx.push(c);
        }
    }

    return 0;
}
