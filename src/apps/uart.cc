#include "Core2.h"
#include "coral/cli/StringCommandProcessor.h"
#include "core1.h"
#include "macros.h"
#include "pin.h"
#include "platform.h"

namespace RP2040
{

using LedPin = SioPin<25>;

extern volatile uint32_t systick;

Core<0> core0;
Core<1> core1;

void core1_run(void)
{
    Interrupts::install_systick(128000);

    uint32_t prev_tick = 0;
    while (true)
    {
        if (systick > prev_tick)
        {
            if (!(systick % 333))
            {
                LedPin::toggle();
            }
            prev_tick = systick;
        }
    }
}

static inline void uart_isr(volatile uart *instance)
{
    uint8_t data;
    while (!instance->get_UARTFR_RXFE())
    {
        data = instance->get_UARTDR_DATA();
    }
    (void)data;
    instance->UARTICR = instance->UARTMIS;
}
void uart0_isr(void)
{
    uart_isr(UART0);
}
void uart1_isr(void)
{
    uart_isr(UART1);
}

// using CommandProcessor = Coral::StringCommandProcessor<128>;

void initialize(void)
{
    platform_init();

    LedPin::initialize();

    launch_core1(core1_run);
}

inline void echo(void)
{
    while (!core0.uart.rx.empty())
    {
        char val;
        core0.uart.rx.pop(val);
        core0.uart.tx.push(val);
    }
}

}; // namespace RP2040

int main(void)
{
    using namespace RP2040;

    initialize();

    auto &interrupts = Interrupts::singleton();

    /*
    interrupts.set_handler(_core ? uart1_isr : uart0_isr,
                           _core ? Interrupts::IRQ::UART1
                                 : Interrupts::IRQ::UART0);
                                 */
    interrupts.set_handler(uart0_isr, Interrupts::IRQ::UART0);

    core0.uart.initialize();

    uint32_t prev_tick = 0;
    while (true)
    {
        core0.uart.poll();

        echo();

        if (systick > prev_tick)
        {
            if (!(systick % 500))
            {
                LedPin::toggle();
            }
            prev_tick = systick;
        }
    }
}
