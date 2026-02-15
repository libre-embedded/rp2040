#pragma once

#include "hal-rp2040/generated/structs/timer.h"

namespace RP2040
{

using us_tick_t = uint64_t;

template <uint32_t count_us> struct Periodic
{
    static inline us_tick_t microseconds(void)
    {
        // Need to make sure that the upper 32 bits of the timer
        // don't change, so read that first
        uint32_t hi = TIMER->TIMERAWH;
        uint32_t lo;
        do
        {
            // Read the lower 32 bits
            lo = TIMER->TIMERAWL;
            // Now read the upper 32 bits again and
            // check that it hasn't incremented. If it has loop around
            // and read the lower 32 bits again to get an accurate value
            uint32_t next_hi = TIMER->TIMERAWH;
            if (hi == next_hi)
                break;
            hi = next_hi;
        } while (true);
        return ((us_tick_t)hi << 32u) | lo;
    }

    Periodic()
    {
        current = microseconds();
    }

    inline bool poll(void)
    {
        auto curr = microseconds();
        auto result = curr >= current + count_us;
        if (result)
        {
            current = curr;
        }
        return result;
    }

    us_tick_t current;
};
template <uint32_t count_ms> using Millis = Periodic<count_ms * 1000>;
template <uint32_t count_s> using Seconds = Millis<count_s * 1000>;

} // namespace RP2040
