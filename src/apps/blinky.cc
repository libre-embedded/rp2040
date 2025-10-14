#include "hal-rp2040/generated/structs/sio.h"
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
    (void)enable_semihosting;

    App app(register_commands);

    RP2040::SIO->GPIO_OE_SET = 1u << 25u;

    // configure (clock to gpio and measure on saleae)

    // 12 MHz crystal xosc
    // first step print info about current clock config
    // RP2040::CLOCKS->get_CLK_SYS_CTRL(bool &SRC, CLOCKS_CLK_SYS_CTRL_AUXSRC
    // &AUXSRC)

    // switch sys clk to rosc expiclity (from ref)
    // switch ref clk to xosc
    // measure ref clk (+ print) 12 MHz explicit pass/fail via reg feature

    while (true)
    {
        app.poll_stdin();
    }

    return 0;
}
