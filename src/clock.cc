#include "clock.h"
#include "hal-rp2040/generated/structs/clocks.h"
#include "hal-rp2040/generated/structs/pll_sys.h"
#include "hal-rp2040/generated/structs/timer.h"
#include "hal-rp2040/generated/structs/watchdog.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include "macros.h"
#include "spinlock.h"
#include <utility>

namespace RP2040
{

us_tick_t microseconds(void)
{
    uint32_t lo;
    uint32_t hi;
    {
        TickLock lock;
        lo = TIMER->TIMELR;
        hi = TIMER->TIMEHR;
    }
    return ((us_tick_t)hi << 32u) | lo;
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

void clock_init(void)
{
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

    /* Start 1us timer tick. */
    WATCHDOG->set_TICK_CYCLES(12);
    BOUNCE(timer);

    /* Ensure system clock is using reference clock. */
    CLOCKS->clear_CLK_SYS_CTRL_SRC();
    while (CLOCKS->CLK_SYS_SELECTED != 1)
    {
        ;
    }

    /* Configure system PLL. */
    BOUNCE(pll_sys);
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

    /* Configure USB PLL. */
    BOUNCE(pll_usb);
    PLL_USB->set_CS_REFDIV(1);
    PLL_USB->set_FBDIV_INT(100);

    /* Turn on power and VCO. */
    PLL_USB->set_PWR(false /* PD */, true /* DSMPD */, true /* POSTDIVPD */,
                     false /* VCOPD */);
    while (!PLL_USB->get_CS_LOCK())
    {
        ;
    }

    /* Set up post dividers. */
    PLL_USB->set_PRIM_POSTDIV1(5);
    PLL_USB->set_PRIM_POSTDIV2(5);
    PLL_USB->clear_PWR_POSTDIVPD();

    /* Switch ADC to USB PLL. */
    CLOCKS->set_CLK_ADC_CTRL_AUXSRC(
        CLOCKS_CLK_ADC_CTRL_AUXSRC::clksrc_pll_usb);
    CLOCKS->set_CLK_ADC_CTRL_ENABLE();
}

} // namespace RP2040
