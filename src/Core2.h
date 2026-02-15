#pragma once

#include "CobsUart.h"
#include "core1.h"
#include "generated/custom/struct_receiver.h"

namespace RP2040
{

template <uint8_t _core> struct Core
{
    inline void initialize(void)
    {
        uart.initialize();
    }

    CobsUart<_core> uart;
    StructReceiver receiver;
};

} // namespace RP2040
