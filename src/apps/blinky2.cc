#include "hal-rp2040/generated/structs/clocks.h"
#include "hal-rp2040/generated/structs/dma.h"
#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/pll_sys.h"
#include "hal-rp2040/generated/structs/ppb.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/sio.h"
#include "hal-rp2040/generated/structs/uart.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "interrupts.h"
#include "picolibc-semihost/App.h"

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

    /* Enable DMA. */
    RESETS->set_RESET_dma();
    RESETS->clear_RESET_dma();
    while (!RESETS->get_RESET_DONE_dma())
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
}

void do_toggle(CommandLine &cli)
{
    (void)cli;
    RP2040::SIO->GPIO_OUT_XOR = 1u << 25u;
}

void register_commands(CommandLineApp &app)
{
    app.add_handler("toggle", do_toggle, "toggle board LED");
}

static constexpr auto num_bits = 8;
using DmaBuffer = Coral::PcBuffer<1u << num_bits, char, 1u << num_bits>;
static DmaBuffer tx_buffer;
static DmaBuffer rx_buffer;

extern volatile bool enable_semihosting;
int main(void)
{
    using namespace RP2040;
    (void)enable_semihosting;

    platform_init();

    static constexpr auto tx_chan_idx = 0;
    static constexpr auto rx_chan_idx = 1;
    static constexpr uint32_t tx_mask = 1 << tx_chan_idx;
    static constexpr uint32_t rx_mask = 1 << rx_chan_idx;

    /* Configure DMA transmit channel. */
    auto &tx_chan = DMA->CONTROL[tx_chan_idx];
    tx_chan.set_AL1_CTRL(true, false, DMA_DATA_SIZE::BYTE, true, false,
                         num_bits, false, tx_chan_idx, DMA_TREQ_SEL::UART0_TX,
                         false, false, false, false, false);
    tx_chan.READ_ADDR =
        reinterpret_cast<decltype(tx_chan.READ_ADDR)>(tx_buffer.head());
    tx_chan.WRITE_ADDR =
        reinterpret_cast<decltype(tx_chan.WRITE_ADDR)>(&UART0->UARTDR);

    /* Configure DMA receive channel. */
    auto &rx_chan = DMA->CONTROL[rx_chan_idx];
    rx_chan.set_AL1_CTRL(true, false, DMA_DATA_SIZE::BYTE, false, true,
                         num_bits, true, rx_chan_idx, DMA_TREQ_SEL::UART0_RX,
                         false, false, false, false, false);
    rx_chan.READ_ADDR =
        reinterpret_cast<decltype(rx_chan.READ_ADDR)>(&UART0->UARTDR);
    rx_chan.WRITE_ADDR =
        reinterpret_cast<decltype(rx_chan.WRITE_ADDR)>(rx_buffer.head());

    rx_buffer.clear();
    tx_buffer.clear();

    DMA->INTE0 = tx_mask | rx_mask;

    App app(register_commands);
    decltype(DMA->INTS0) status;
    decltype(DMA->INTS0) status_w;
    char elem;
    bool tx_pending = false;
    while (true)
    {
        app.poll_stdin();

        /* Handle completed DMA transactions. */
        status = DMA->INTS0;
        status_w = 0;
        if (status & tx_mask)
        {
            tx_buffer.pop_n(nullptr, DMA->DEBUG[tx_chan_idx].DBG_TCR);
            status_w |= tx_mask;
            tx_pending = false;
        }
        if (status & rx_mask)
        {
            rx_buffer.push_n(nullptr, DMA->DEBUG[rx_chan_idx].DBG_TCR);
            status_w |= rx_mask;
        }
        if (status_w)
        {
            DMA->INTS0 = status_w;
        }

        /* Handle input data. */
        while (!rx_buffer.empty())
        {
            rx_buffer.pop(elem);
            if (elem == '\r')
            {
                tx_buffer.push_n("\r\n", 2);
                app.buf.push('\n');
                tx_buffer.push_n("$ ", 2);
            }
            else
            {
                tx_buffer.push(elem);
                app.buf.push(elem);
            }
        }

        /* Handle starting new DMA transactions. */
        if (!tx_buffer.empty() and !tx_pending and
            !tx_chan.get_CTRL_TRIG_BUSY())
        {
            tx_chan.AL1_TRANS_COUNT_TRIG = tx_buffer.state.data_available();
            tx_pending = true;
        }
        if (!rx_buffer.full() and !rx_chan.get_CTRL_TRIG_BUSY())
        {
            // max(1, rx fifo depth)
            // could set RXIFLSEL and check fifo interrupt status
            rx_chan.AL1_TRANS_COUNT_TRIG = 1;
        }
    }

    return 0;
}

extern "C" int putc_extra(char c, FILE *file, bool semihosting_enabled)
{
    (void)file;
    (void)semihosting_enabled;

    if (c == '\n')
    {
        tx_buffer.push_n("\r\n", 2);
    }
    else
    {
        tx_buffer.push(c);
    }

    return 0;
}
