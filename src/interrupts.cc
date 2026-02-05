#include "interrupts.h"
#include "hal-rp2040/generated/structs/ppb.h"

namespace RP2040
{

static inline Interrupts::irq_handler_t add_thumb_bit(
    Interrupts::irq_handler_t addr)
{
    return (Interrupts::irq_handler_t)(((uintptr_t)addr) | 0x1);
}

void Interrupts::set_handler(irq_handler_t handler, IRQ irq, bool enable)
{
    vtable[irq_offset + std::to_underlying(irq)] = add_thumb_bit(handler);
    if (enable)
    {
        PPB->NVIC_ISER |= 1 << std::to_underlying(irq);
    }
}

static Interrupts inst;

Interrupts &Interrupts::singleton()
{
    return inst;
}

Interrupts::Interrupts() : vtable()
{
    decltype(PPB->VTOR) vtor_value =
        reinterpret_cast<decltype(PPB->VTOR)>(&vtable);

    if (PPB->VTOR != vtor_value)
    {
        const irq_handler_t *existing = (const irq_handler_t *)PPB->VTOR;
        for (std::size_t i = 0; i < vtable.size(); i++)
        {
            vtable[i] = existing[i];
        }
        PPB->VTOR = vtor_value;
    }
}

}; // namespace RP2040
