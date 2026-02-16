#include "interrupts.h"
#include "hal-rp2040/generated/structs/ppb.h"

namespace RP2040
{

static Interrupts inst;
Interrupts &Interrupts::singleton()
{
    return inst;
}

void Interrupts::install_systick(uint32_t count)
{
    PPB->clear_SYST_CSR_ENABLE();
    PPB->set_SYST_CSR_CLKSOURCE();
    PPB->set_SYST_CSR_TICKINT();
    PPB->set_SYST_RVR(count - 1);
    PPB->set_SYST_CSR_ENABLE();
}

volatile uint32_t systick = 0;

void systick_irq(void)
{
    // inst.try_call_sys_handler(Interrupts::SYS_IRQ::SYSTICK);
    systick += 1;
}

void nmi_irq(void)
{
    while (1)
    {
        ;
    }
}

void hardfault_irq(void)
{
    while (1)
    {
        ;
    }
}

void svcall_irq(void)
{
    while (1)
    {
        ;
    }
}

void pendsv_irq(void)
{
    while (1)
    {
        ;
    }
}

const Interrupts::irq_handler_t sys_irq_handlers[Interrupts::irq_offset] = {
    nullptr, nullptr, nmi_irq,    hardfault_irq, nullptr, nullptr,
    nullptr, nullptr, nullptr,    nullptr,       nullptr, nullptr,
    nullptr, nullptr, pendsv_irq, systick_irq};

void timer0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::TIMER0);
}
void timer1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::TIMER1);
}
void timer2_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::TIMER2);
}
void timer3_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::TIMER3);
}
void pwm_wrap_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::PWM_WRAP);
}
void usbctrl_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USBCTRL);
}
void xip_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::XIP);
}
void pio0_0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::PIO0_0);
}
void pio0_1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::PIO0_1);
}
void pio1_0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::PIO1_0);
}
void pio1_1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::PIO1_1);
}
void dma0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::DMA0);
}
void dma1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::DMA1);
}
void io_bank0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::IO_BANK0);
}
void io_qspi_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::IO_QSPI);
}
void sio_proc0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::SIO_PROC0);
}
void sio_proc1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::SIO_PROC1);
}
void clocks_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::CLOCKS);
}
void spi0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::SPI0);
}
void spi1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::SPI1);
}
void uart0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::UART0);
}
void uart1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::UART1);
}
void adc_fifo_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::ADC_FIFO);
}
void i2c0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::I2C0);
}
void i2c1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::I2C1);
}
void rtc_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::RTC);
}
void user0_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER0);
}
void user1_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER1);
}
void user2_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER2);
}
void user3_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER3);
}
void user4_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER4);
}
void user5_irq(void)
{
    inst.try_call_handler(Interrupts::IRQ::USER5);
}

const Interrupts::irq_handler_t irq_handlers[Interrupts::num_irqs] = {
    timer0_irq,    timer1_irq,    timer2_irq,   timer3_irq,   pwm_wrap_irq,
    usbctrl_irq,   xip_irq,       pio0_0_irq,   pio0_1_irq,   pio1_0_irq,
    pio1_1_irq,    dma0_irq,      dma1_irq,     io_bank0_irq, io_qspi_irq,
    sio_proc0_irq, sio_proc1_irq, clocks_irq,   spi0_irq,     spi1_irq,
    uart0_irq,     uart1_irq,     adc_fifo_irq, i2c0_irq,     i2c1_irq,
    rtc_irq,       user0_irq,     user1_irq,    user2_irq,    user3_irq,
    user4_irq,     user5_irq};

static inline Interrupts::irq_handler_t add_thumb_bit(
    Interrupts::irq_handler_t addr)
{
    return (Interrupts::irq_handler_t)(((uintptr_t)addr) | 0x1);
}

void Interrupts::set_handler(InterruptHandler handler, IRQ irq, bool enable)
{
    auto raw = std::to_underlying(irq);

    if (irq_handlers[raw])
    {
        handlers[raw] = handler;
        vtable[irq_offset + raw] = add_thumb_bit(irq_handlers[raw]);
        if (enable)
        {
            PPB->NVIC_ISER |= 1 << raw;
        }
    }
}
void Interrupts::set_sys_handler(InterruptHandler handler, SYS_IRQ irq)
{
    switch (irq)
    {
    case SYS_IRQ::SYSTICK:
        break;
    default:
        auto raw = std::to_underlying(irq);
        if (sys_irq_handlers[raw])
        {
            sys_handlers[raw] = handler;
            vtable[raw] = add_thumb_bit(sys_irq_handlers[raw]);
        }
    }
}

void Interrupts::try_call_handler(Interrupts::IRQ irq)
{
    auto handler = handlers[std::to_underlying(irq)];
    if (handler)
    {
        handler();
    }
}
void Interrupts::try_call_sys_handler(Interrupts::SYS_IRQ irq)
{
    auto handler = sys_handlers[std::to_underlying(irq)];
    if (handler)
    {
        handler();
    }
}

Interrupts::Interrupts() : vtable(), handlers(), sys_handlers()
{
    decltype(PPB->VTOR) vtor_value =
        reinterpret_cast<decltype(PPB->VTOR)>(&vtable);

    PPB->NVIC_ISER = 0;

    if (PPB->VTOR != vtor_value)
    {
        const irq_handler_t *existing = (const irq_handler_t *)PPB->VTOR;
        for (std::size_t i = 0; i < vtable.size(); i++)
        {
            vtable[i] = existing[i];
        }
        PPB->VTOR = vtor_value;
    }

    // lower priority of systick

    /* System handlers. */
    systick = 0;
    vtable[std::to_underlying(SYS_IRQ::SYSTICK)] = add_thumb_bit(systick_irq);
    vtable[std::to_underlying(SYS_IRQ::NMI)] = add_thumb_bit(nmi_irq);
    vtable[std::to_underlying(SYS_IRQ::HARDFAULT)] =
        add_thumb_bit(hardfault_irq);
    vtable[std::to_underlying(SYS_IRQ::SVCALL)] = add_thumb_bit(svcall_irq);
    vtable[std::to_underlying(SYS_IRQ::PENDSV)] = add_thumb_bit(pendsv_irq);
}

}; // namespace RP2040
