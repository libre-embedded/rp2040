#pragma once

#include "CobsUart.h"
#include "bootrom.h"
#include "clock.h"
#include "coral/cli/StringCommandProcessor.h"
#include "core1.h"
#include "generated/custom/struct_receiver.h"

namespace RP2040
{

template <uint8_t _core> struct Core;
Core<0> &get_core0(void);
Core<1> &get_core1(void);
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 0)
{
    return get_core0();
}
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 1)
{
    return get_core1();
}

template <uint8_t _core> struct Core
{
    using Uart = CobsUart<_core>;
    using CommandProcessor = Coral::StringCommandProcessor<128>;

    Core() : processor(command_buffer)
    {
    }

    template <class T> class App
    {
      public:
        App()
        {
            auto &core = get_core<_core>();
            core.initialize();

            /* App initialization. */
            auto tick = microseconds();
            static_cast<T *>(this)->initialize(tick, core);
            auto delta = microseconds() - tick;
            core.uart.log("initialization: %lu.%06lus",
                          (uint32_t)(delta / 1000000),
                          (uint32_t)(delta % 1000000));

            /* App loop. */
            while (true)
            {
                core.uart.poll();
                tick = microseconds();
                static_cast<T *>(this)->loop(tick, core);
            }
        }
    };

    inline void initialize(void)
    {
        uart.initialize();

        /* Set up command handling. */
        receiver.non_struct = [this](const std::byte *data, std::size_t len) {
            command_buffer.push_n((char *)data, len);
            processor.poll();
            return len;
        };

        /* Connect struct receiver. */
        uart.decoder.callback = [this](const Uart::Decoder::Array &message,
                                       std::size_t len) {
            receiver.handle_message<>((const std::byte *)message.data(), len);
        };

        processor.handler = [this](const char **words, std::size_t count) {
            if (!strcmp(words[0], "reset"))
            {
                reset(false);
            }
            else if (!strcmp(words[0], "bootloader"))
            {
                reset(true);
            }
            else
            {
                uart.log("%u words", count);
                for (std::size_t i = 0; i < count; i++)
                {
                    uart.log("[%u]%s", i, words[i]);
                }
            }
        };
    }

    Uart uart;
    StructReceiver receiver;
    CommandProcessor::Buffer command_buffer;
    CommandProcessor processor;
};

} // namespace RP2040
