#include "bootrom.h"
#include "core1.h"
#include "hal-rp2040/generated/structs/ppb.h"
#include "hal-rp2040/generated/structs/psm.h"
#include "hal-rp2040/generated/structs/sio.h"
#include <stdint.h>

namespace RP2040
{

#define ROM_TABLE_CODE(c1, c2) ((c1) | ((c2) << 8))
#define ROM_FUNC_RESET_USB_BOOT ROM_TABLE_CODE('U', 'B')
#define rom_hword_as_ptr(rom_address)                                         \
    (void *)(uintptr_t)(*(uint16_t *)(uintptr_t)(rom_address))

#define BOOTROM_FUNC_TABLE_OFFSET 0x14
#define BOOTROM_TABLE_LOOKUP_OFFSET 0x18

typedef void *(*rom_table_lookup_fn)(uint16_t *table, uint32_t code);
typedef void
    __attribute__((noreturn)) (*rom_reset_usb_boot_fn)(uint32_t, uint32_t);

static inline void *rom_func_lookup(uint32_t code)
{
    rom_table_lookup_fn rom_table_lookup =
        (rom_table_lookup_fn)rom_hword_as_ptr(BOOTROM_TABLE_LOOKUP_OFFSET);
    uint16_t *func_table =
        (uint16_t *)rom_hword_as_ptr(BOOTROM_FUNC_TABLE_OFFSET);
    return rom_table_lookup(func_table, code);
}

void reset(bool bootloader)
{
    if (bootloader)
    {
        // need to test from core1
        rom_reset_usb_boot_fn func =
            (rom_reset_usb_boot_fn)rom_func_lookup(ROM_FUNC_RESET_USB_BOOT);
        func(0, 0);
    }
    else
    {
        if (!SIO->CPUID)
        {
            reset_core1();
        }
        else
        {
            PSM->set_FRCE_OFF_proc0();
            while (!PSM->get_FRCE_OFF_proc0())
            {
                ;
            }
            PSM->clear_FRCE_OFF_proc0();
            while (!PSM->get_DONE_proc0())
            {
                ;
            }
        }

        PPB->set_AIRCR(false, true, 0x05FA);
    }

    while (true)
    {
        ;
    }
}

} // namespace RP2040
