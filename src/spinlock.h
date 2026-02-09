#pragma once

#include "hal-rp2040/generated/structs/sio.h"

namespace RP2040
{

template <uint8_t lock> class Spinlock
{
    static_assert(lock < sio::SPINLOCKS_length);

  public:
    Spinlock()
    {
        while (!SIO->SPINLOCKS[lock])
        {
            ;
        }
    }

    ~Spinlock()
    {
        __asm volatile("dmb" : : : "memory");
        SIO->SPINLOCKS[lock] = 1;
    }
};

} // namespace RP2040
