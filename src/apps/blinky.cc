#include "hal-rp2040/generated/structs/clocks.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/sio.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "picolibc-semihost/App.h"

extern volatile bool enable_semihosting;

void do_toggle(CommandLine &cli)
{
    (void)cli;
    RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
}

void register_commands(CommandLineApp &app)
{
    app.add_handler("toggle", do_toggle, "toggle board LED");
}

int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    App app(register_commands);

    /* Boot peripheral. */
    RESETS->clear_RESET_io_bank0();
    while (!RESETS->get_RESET_DONE_io_bank0())
    {
        ;
    }

    /* Set pin to SIO mux and enable via SIO. */
    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(IO_BANK_GPIO25_CTRL_FUNCSEL::sio_25);
    IO_BANK0->set_GPIO16_CTRL_FUNCSEL(IO_BANK_GPIO16_CTRL_FUNCSEL::sio_16);
    SIO->GPIO_OE_SET = (1u << 25u) | (1 << 16u);

    /* Setup external oscillator. */
    // 12 MHz crystal xosc
    XOSC->set_CTRL_ENABLE(XOSC_CTRL_ENABLE::ENABLE);
    while (!XOSC->get_STATUS_STABLE())
    {
        ;
    }
    IO_BANK0->set_GPIO21_CTRL_FUNCSEL(
        IO_BANK_GPIO21_CTRL_FUNCSEL::clocks_gpout_0);
    CLOCKS->set_CLK_GPOUT0_CTRL_AUXSRC(
        CLOCKS_CLK_GPOUT0_CTRL_AUXSRC::xosc_clksrc);
    CLOCKS->set_CLK_GPOUT0_CTRL_ENABLE();

    // configure (clock to gpio and measure on saleae)

    // first step print info about current clock config
    // RP2040::CLOCKS->get_CLK_SYS_CTRL(bool &SRC, CLOCKS_CLK_SYS_CTRL_AUXSRC
    // &AUXSRC)

    // switch sys clk to rosc expiclity (from ref)
    // switch ref clk to xosc
    // measure ref clk (+ print) 12 MHz explicit pass/fail via reg feature

    while (true)
    {
        // app.poll_stdin();
        RP2040::SIO->GPIO_OUT_XOR = 1u << 16u;
    }

    return 0;
}
