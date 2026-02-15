#pragma once

#include "coral/ContextLock.h"
#include "hal-rp2040/generated/structs/sio.h"

namespace RP2040
{

template <uint8_t lock_num>
class Spinlock : public Coral::ContextLock<Spinlock<lock_num>>
{
    static_assert(lock_num < sio::SPINLOCKS_length);

  public:
    static inline bool trylock(void)
    {
        return SIO->SPINLOCKS[lock_num];
    }

    inline void lock(void)
    {
        while (!trylock())
        {
            ;
        }
    }

    static inline void release(void)
    {
        __asm volatile("dmb" : : : "memory");
        SIO->SPINLOCKS[lock_num] = 1;
    }

    inline void unlock(void)
    {
        release();
    }
};

/* System allocations. */
using TickLock = Spinlock<0>;

} // namespace RP2040
