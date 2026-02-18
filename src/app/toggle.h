#pragma once

#include "Core2.h"
#include "Periodic.h"
#include "Pio.h"
#include "pin.h"

namespace RP2040
{

template <uint32_t millis, uint8_t pin, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, pin, _core>>
{
  public:
    using TogglePin = SioPin<pin>;

    inline void initialize(us_tick_t tick, Core<_core> &core)
    {
        toggler.current = tick;
        logger.current = tick;
        TogglePin::initialize();

        if (!_core)
        {
            core.peer.decoder.callback =
                [&core](const Core<_core>::Sio::Decoder::Array &message,
                        std::size_t len) {
                    core.uart.blocking_write((const char *)message.data(),
                                             len);
                };

            core.uart.log("0x%04x", Pio::jmp<0, Pio::JmpOp::NOT_OSRE>(5));
            core.uart.log("0x%04x",
                          Pio::wait<3, true, Pio::WaitSrc::IRQ, 3>());
            core.uart.log("0x%04x", Pio::in<2, Pio::InSrc::ZERO, 1>());
        }
    }

    inline void loop(us_tick_t tick, Core<_core> &core)
    {
        if (toggler.poll(tick))
        {
            TogglePin::toggle();
        }
        if (logger.poll(tick))
        {
            if (_core)
            {
                core.peer.log("(toggle) %lu.%06lus",
                              (uint32_t)(tick / 1000000),
                              (uint32_t)(tick % 1000000));
            }
            else
            {
                core.uart.log("(toggle) %lu.%06lus",
                              (uint32_t)(tick / 1000000),
                              (uint32_t)(tick % 1000000));
            }
        }
    }

    Millis<millis> toggler;
    Millis<millis * 10> logger;
};

} // namespace RP2040
