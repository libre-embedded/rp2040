#include "clock.h"
#include "hal-rp2040/generated/structs/clocks.h"
#include "hal-rp2040/generated/structs/pll_sys.h"
#include "hal-rp2040/generated/structs/resets.h"
#include "hal-rp2040/generated/structs/xosc.h"
#include <utility>

namespace RP2040
{

static void enable_xosc(void)
{
    using namespace RP2040;
    XOSC->set_CTRL_ENABLE(XOSC_CTRL_ENABLE::ENABLE);
    while (!XOSC->get_STATUS_STABLE())
    {
        ;
    }
}

static void enable_sys_pll(void)
{
    using namespace RP2040;
    RESETS->set_RESET_pll_sys();
    RESETS->clear_RESET_pll_sys();
    while (!RESETS->get_RESET_DONE_pll_sys())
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

} // namespace RP2040
