#pragma once

#include <array>
#include <functional>
#include <stdint.h>

namespace RP2040
{

class Interrupts
{
  public:
    Interrupts();
    static Interrupts &singleton(void);

    static void install_systick(uint32_t count);

    /* Could make template parameters. */
    static constexpr auto irq_offset = 16;
    static constexpr auto num_irqs = 32;

    enum class SYS_IRQ : uint8_t
    {
        NMI = 2,
        HARDFAULT = 3,
        SVCALL = 11,
        PENDSV = 14,
        SYSTICK = 15
    };

    /* 2.3.2 (p60) */
    enum class IRQ : uint8_t
    {
        TIMER0,
        TIMER1 = 1,
        TIMER2 = 2,
        TIMER3 = 3,
        PWM_WRAP = 4,
        USBCTRL = 5,
        XIP = 6,
        PIO0_0 = 7,
        PIO0_1 = 8,
        PIO1_0 = 9,
        PIO1_1 = 10,
        DMA0 = 11,
        DMA1 = 12,
        IO_BANK0 = 13,
        IO_QSPI = 14,
        SIO_PROC0 = 15,
        SIO_PROC1 = 16,
        CLOCKS = 17,
        SPI0 = 18,
        SPI1 = 19,
        UART0 = 20,
        UART1 = 21,
        ADC_FIFO = 22,
        I2C0 = 23,
        I2C1 = 24,
        RTC = 25,
        USER0 = 26,
        USER1 = 27,
        USER2 = 28,
        USER3 = 29,
        USER4 = 30,
        USER5 = 31
    };

    using InterruptHandler = std::function<void(void)>;

    void set_handler(InterruptHandler handler, IRQ irq, bool enable = true);
    void set_sys_handler(InterruptHandler handler, SYS_IRQ irq);

    void try_call_handler(IRQ irq);
    void try_call_sys_handler(SYS_IRQ irq);

    typedef void (*irq_handler_t)(void);

  protected:
    /* Lowest 8 bits of address are masked so ensure alignment. */
    alignas(256) std::array<irq_handler_t, irq_offset + num_irqs> vtable;
    std::array<InterruptHandler, num_irqs> handlers;
    std::array<InterruptHandler, irq_offset> sys_handlers;
};

} // namespace RP2040
