#include "bootrom.h"
#include "clock.h"
#include "core1.h"
#include "dma_uart.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/ppb.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "interrupts.h"
#include "picolibc-semihost/App.h"
#include "platform.h"
#include "spinlock.h"

void do_toggle(CommandLine &cli)
{
    (void)cli;
    RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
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

void register_commands(CommandLineApp &app)
{
    app.add_handler("toggle", do_toggle, "toggle board LED");
    app.add_handler("r", do_reset, "system reset");
    app.add_handler("rb", do_reset_boot, "USB bootloader reset");
}

using DevUart = RP2040::DmaUart<0, 1>;
static DevUart *stdio = nullptr;

namespace RP2040
{
extern volatile uint32_t systick;
};

static void uart_init(void)
{
    using namespace RP2040;

    /* Enable uart0. */
    RESETS->set_RESET_uart0();
    RESETS->clear_RESET_uart0();
    while (!RESETS->get_RESET_DONE_uart0())
    {
        ;
    }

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

    /* Set pin to SIO mux and enable via SIO. */
    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(IO_BANK_GPIO25_CTRL_FUNCSEL::sio_25);
    SIO->GPIO_OE_SET = (1u << 25u);
}

extern volatile bool enable_semihosting;
int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    stdio = nullptr;
    platform_init();
    uart_init();

    DevUart uart;
    stdio = &uart;

    launch_core1([&uart]() {
        /* Set up systick. */
        PPB->clear_SYST_CSR_ENABLE();
        PPB->set_SYST_CSR_CLKSOURCE();
        PPB->set_SYST_CSR_TICKINT();
        PPB->set_SYST_RVR(128000 - 1);
        PPB->set_SYST_CSR_ENABLE();

        uint32_t toggles = 0;
        while (true)
        {
            uart.poll();

            if (toggles < systick / 500)
            {
                RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
                toggles++;
            }
        }
    });

    App app(register_commands);
    char elem;
    while (true)
    {
        app.poll_stdin();

        /* Handle input data. */
        while (!uart.rx.empty())
        {
            {
                DevUart::RxLock rx_lock;
                uart.rx.pop(elem);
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
    }

    return 0;
}

extern "C" int putc_extra(char c, FILE *file, bool semihosting_enabled)
{
    (void)file;
    (void)semihosting_enabled;

    if (stdio)
    {
        DevUart::TxLock tx_lock;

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
