#include "bootrom.h"
#include "clock.h"
#include "core1.h"
#include "dma_channels.h"
#include "dma_uart.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/ppb.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "interrupts.h"
#include "picolibc-semihost/App.h"
#include "spinlock.h"

static void enable_io_bank(void)
{
    using namespace RP2040;
    RESETS->set_RESET_io_bank0();
    RESETS->clear_RESET_io_bank0();
    while (!RESETS->get_RESET_DONE_io_bank0())
    {
        ;
    }
}

static void io_pin_init(void)
{
    using namespace RP2040;

    enable_io_bank();

    /* Set pin to SIO mux and enable via SIO. */
    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(IO_BANK_GPIO25_CTRL_FUNCSEL::sio_25);
    // IO_BANK0->set_GPIO16_CTRL_FUNCSEL(IO_BANK_GPIO16_CTRL_FUNCSEL::sio_16);
    SIO->GPIO_OE_SET = (1u << 25u); // | (1 << 16u);

    /* Set up uart0 pins. */
    // IO_BANK0->set_GPIO16_CTRL_FUNCSEL(IO_BANK_GPIO16_CTRL_FUNCSEL::uart0_tx);
    // IO_BANK0->set_GPIO17_CTRL_FUNCSEL(IO_BANK_GPIO17_CTRL_FUNCSEL::uart0_rx);
    IO_BANK0->set_GPIO0_CTRL_FUNCSEL(IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
    IO_BANK0->set_GPIO1_CTRL_FUNCSEL(IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);
}

static void platform_init(void)
{
    using namespace RP2040;

    clock_init();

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

    io_pin_init();

    /* Reset spinlocks. */
    for (std::size_t i = 0; i < sio::SPINLOCKS_length; i++)
    {
        SIO->SPINLOCKS[i] = 1;
    }
}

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

static RP2040::DmaUart<> *stdio = nullptr;

namespace RP2040
{
extern volatile uint32_t systick;
};

void core1_main(void)
{
    using namespace RP2040;

    /* Set up systick. */
    PPB->clear_SYST_CSR_ENABLE();
    PPB->set_SYST_CSR_CLKSOURCE();
    PPB->set_SYST_CSR_TICKINT();
    PPB->set_SYST_RVR(128000 - 1);
    PPB->set_SYST_CSR_ENABLE();

    uint32_t toggles = 0;
    while (true)
    {
        if (toggles < systick / 500)
        {
            RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
            toggles++;
        }
    }
}

static RP2040::core1_stack_t __attribute__((section(".stack1"))) core1_stack;

extern volatile bool enable_semihosting;
int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    stdio = nullptr;
    platform_init();

    RP2040::launch_core1_with_stack(core1_main, core1_stack);

    RP2040::DmaUart<> uart;
    stdio = &uart;

    App app(register_commands);
    char elem;
    uint32_t prints = 0;
    while (true)
    {
        app.poll_stdin();

        uart.poll();

        if (prints < systick / 2000)
        {
            printf("Hello, world! %lu\n", prints);
            prints++;
        }

        // after UART and DMA cleanup: set up systick interrupt and get
        // a timer-based blinky working (basis for booting core1)
        // ideally at first make core1 the "wake for interrupt" handler

        // to migrate handling to ISR: use different cores for main thread
        // and interrupt context, use spinlocks to guard buffers
        // the PcBuffer may need hooks exposed for lock acquire and release
        // logic

        /* Handle input data. */
        while (!uart.rx.empty())
        {
            {
                RP2040::Spinlock<1> rx_lock;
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
        RP2040::Spinlock<0> tx_lock;

        if (c == '\n')
        {
            stdio->tx.push_n("\r\n", 2);
        }
        else
        {
            stdio->tx.push(c);
        }
    }

    return 0;
}
