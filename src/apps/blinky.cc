#include "hal-rp2040/generated/structs/clocks.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/pll_sys.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/sio.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "picolibc-semihost/App.h"

extern volatile bool enable_semihosting;

void do_toggle(CommandLine &cli)
{
    (void)cli;
    RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
}

void do_clocks(CommandLine &cli)
{
    (void)cli;
    // 2.15.6.2 p190
    cli.log(nullptr, "wip\n");
}

static void uart_write_blocking(const uint8_t *src, size_t len)
{
    using namespace RP2040;

    for (size_t i = 0; i < len; ++i)
    {
        while (UART0->get_UARTFR_TXFF())
        {
            ;
        }
        UART0->set_UARTDR_DATA(*src++);
    }
}

void do_uart(CommandLine &cli)
{
    (void)cli;
    const char *message = "Hello, world!\n";
    uart_write_blocking((const uint8_t *)message, strlen(message));
}

void register_commands(CommandLineApp &app)
{
    app.add_handler("toggle", do_toggle, "toggle board LED");
    app.add_handler("clocks", do_clocks, "print clock speeds");
    app.add_handler("uart", do_uart, "UART testing");
}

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

void enable_sys_pll(void)
{
    using namespace RP2040;
    RESETS->set_RESET_pll_sys();
    RESETS->clear_RESET_pll_sys();
    while (!RESETS->get_RESET_DONE_pll_sys())
    {
        ;
    }
}

static void enable_xosc(void)
{
    using namespace RP2040;
    XOSC->set_CTRL_ENABLE(XOSC_CTRL_ENABLE::ENABLE);
    while (!XOSC->get_STATUS_STABLE())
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

static void clock_init(void)
{
    using namespace RP2040;

    /* Disable peripheral clock. */
    CLOCKS->clear_CLK_PERI_CTRL_ENABLE();

    /* Setup external oscillator. */
    enable_xosc();

    /* Switch reference clock to external oscillator. */
    CLOCKS->set_CLK_REF_CTRL_SRC(CLOCKS_CLK_REF_CTRL_SRC::xosc_clksrc);
    while (CLOCKS->CLK_REF_SELECTED !=
           (1 << std::to_underlying(CLOCKS_CLK_REF_CTRL_SRC::xosc_clksrc)))
    {
        ;
    }

    /* Ensure system clock is using reference clock. */
    CLOCKS->clear_CLK_SYS_CTRL_SRC();
    while (CLOCKS->CLK_SYS_SELECTED != 1)
    {
        ;
    }

    /* Configure system PLL. */
    enable_sys_pll();
    PLL_SYS->set_CS_REFDIV(1);
    PLL_SYS->set_FBDIV_INT(128);

    /* Turn on power and VCO. */
    PLL_SYS->set_PWR(false /* PD */, true /* DSMPD */, true /* POSTDIVPD */,
                     false /* VCOPD */);
    while (!PLL_SYS->get_CS_LOCK())
    {
        ;
    }

    /* Set up post dividers. */
    PLL_SYS->set_PRIM_POSTDIV1(6);
    PLL_SYS->set_PRIM_POSTDIV2(2);
    PLL_SYS->clear_PWR_POSTDIVPD();

    /* Expose reference clock to GPIO21. */
    /*
    IO_BANK0->set_GPIO21_CTRL_FUNCSEL(
        IO_BANK_GPIO21_CTRL_FUNCSEL::clocks_gpout_0);
    CLOCKS->set_CLK_GPOUT0_CTRL_AUXSRC(
        CLOCKS_CLK_GPOUT0_CTRL_AUXSRC::clksrc_pll_sys);
    CLOCKS->set_CLK_GPOUT0_DIV(0, 6400);
    CLOCKS->set_CLK_GPOUT0_CTRL_ENABLE();
    */

    /* Switch system clock to PLL. */
    CLOCKS->set_CLK_SYS_CTRL_AUXSRC(
        CLOCKS_CLK_SYS_CTRL_AUXSRC::clksrc_pll_sys);
    CLOCKS->set_CLK_SYS_CTRL_SRC();
    while (CLOCKS->CLK_SYS_SELECTED != 2)
    {
        ;
    }

    /* Enable peripheral clock. */
    CLOCKS->set_CLK_PERI_CTRL_AUXSRC(CLOCKS_CLK_PERI_CTRL_AUXSRC::clk_sys);
    CLOCKS->set_CLK_PERI_CTRL_ENABLE();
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

    // 4.2.7
    // set baudrate (need params)
    // set format
    // enable fifos
    // enable uart + tx/rx
    // enable DREQ

    io_pin_init();
}

int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    platform_init();

    App app(register_commands);
    while (true)
    {
        app.poll_stdin();
        // RP2040::SIO->GPIO_OUT_XOR = 1u << 16u;
    }

    return 0;
}
