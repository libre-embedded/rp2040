#pragma once

#include "Core.h"
#include "Periodic.h"
#include "Pio.h"
#include "PioWriter.h"
#include "pin.h"

namespace RP2040
{

static constexpr uint8_t sm_index = 0;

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
            /* Forward messages from core1. */
            core.peer.decoder.callback =
                [&core](const Core<_core>::Sio::Decoder::Array &message,
                        std::size_t len) {
                    core.uart.blocking_write((const char *)message.data(),
                                             len);
                };

            IO_BANK0->set_GPIO15_CTRL_FUNCSEL(
                IO_BANK_GPIO15_CTRL_FUNCSEL::pio0_15);

            auto *instance = PIO0;
            auto writer = PioProgramWriter(instance);

            static constexpr uint8_t T1 = 3u;
            static constexpr uint8_t T2 = 2u;
            static constexpr uint8_t T3 = 5u;

            auto base =
                writer.write_instr(Pio::out<1, Pio::OutDst::X, T3 - 1>());
            writer.write_instr(
                Pio::jmp<Pio::JmpOp::NOT_X, ((1u << 4u) | (T1 - 1))>(base +
                                                                     3));
            writer.write_instr(
                Pio::jmp<Pio::JmpOp::ALWAYS, ((1u << 4u) | (T2 - 1))>(base));
            auto wrap = writer.write_instr(Pio::nop<T2 - 1>());

            auto &sm = instance->SM[sm_index];
            sm.set_CLKDIV(0, 16); // 128M / (800k * (T1 + T2 + T3))
            sm.set_EXECCTRL(0, false, base, wrap, false, false, 0, 0, false,
                            false);
            sm.set_SHIFTCTRL(false, true, false, false, 0, 24, true, false);
            sm.set_PINCTRL(15, 15, 15, 0, 1, 1, 1);

            /* Enable state machine. */
            instance->set_CTRL_SM_ENABLE(1u << sm_index);

            /* Set pin to output. */
            sm.INSTR = Pio::set<Pio::SetDst::PINDIRS, 1>();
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
                PIO0->TXF[sm_index] = 0x04040400;
                PIO0->TXF[sm_index] = 0x00040400;
                PIO0->TXF[sm_index] = 0x00000400;
                PIO0->TXF[sm_index] = 0x00040000;
                PIO0->TXF[sm_index] = 0x04000000;
            }
        }
    }

    Millis<millis> toggler;
    Millis<millis * 10> logger;
};

} // namespace RP2040
