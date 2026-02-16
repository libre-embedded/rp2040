#pragma once

#include "Core2.h"
#include "pin.h"

namespace RP2040
{

template <uint32_t millis, uint8_t pin, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, pin, _core>>
{
  public:
    using TogglePin = SioPin<pin>;

    static inline void board_init(void)
    {
        TogglePin::initialize();
    }

    inline void initialize(us_tick_t tick, Core<_core> &core)
    {
        toggler.current = tick;

        core.uart.log("app init %lu.%06lus", (uint32_t)(tick / 1000000),
                      (uint32_t)(tick % 1000000));
    }

    inline void loop(us_tick_t tick, Core<_core> &core)
    {
        if (toggler.poll(tick))
        {
            TogglePin::toggle();
            core.uart.log("(toggle) %lu.%06lus", (uint32_t)(tick / 1000000),
                          (uint32_t)(tick % 1000000));
        }
    }

    Millis<millis> toggler;
};

} // namespace RP2040
