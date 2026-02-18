#pragma once

#include "CobsSio.h"
#include "CobsUart.h"
#include "bootrom.h"
#include "clock.h"
#include "coral/buffer/MessageBuffer.h"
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
    using Sio = CobsSio<Uart::TxBuffer::Depth>;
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
            // some constructor-destructor based logging would be useful
            auto tick = microseconds();
            static_cast<T *>(this)->initialize(tick, core);
            auto delta = microseconds() - tick;
            core.uart.log("initialization: %lu.%06lus",
                          (uint32_t)(delta / 1000000),
                          (uint32_t)(delta % 1000000));

            /* App loop. */
            while (true)
            {
                if (core.uart.decoder.stats(
                        &core.receiver.mcu_decoder.buffer_bytes,
                        &core.receiver.mcu_decoder.dropped_bytes,
                        &core.receiver.mcu_decoder.message_count))
                {
                    {
                        auto ctx = core.tx_data_buffer.context();
                        ctx.template point<default_endian>(
                            &core.receiver.mcu_decoder);
                    }
                    std::size_t size;
                    core.tx_data_buffer.get_message(core.tx_data_raw.data(),
                                                    size);
                    while (!core.uart.encoder.stage(core.tx_data_raw.data(),
                                                    size))
                    {
                        core.uart.poll_tx();
                    }
                    bool encoded = false;
                    while (!encoded)
                    {
                        encoded = core.uart.encoder.encode(core.uart.tx);
                        core.uart.poll_tx();
                    }
                }

                tick = microseconds();
                static_cast<T *>(this)->loop(tick, core);

                core.uart.poll();
                core.peer.poll();
            }
        }
    };

    inline void initialize(void)
    {
        uart.initialize();
        peer.initialize();
        tx_data_buffer.clear();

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
                uart.log("Handling 'reset'.");
                uart.flush_tx();
                reset(false);
            }
            else if (!strcmp(words[0], "bootloader"))
            {
                uart.log("Handling 'bootloader'.");
                uart.flush_tx();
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
    Sio peer;
    StructReceiver receiver;
    CommandProcessor::Buffer command_buffer;
    CommandProcessor processor;

    /* telemetry */
    Coral::MessageBuffer<Uart::TxBuffer::Depth, 1> tx_data_buffer;
    byte_array<Uart::TxBuffer::Depth> tx_data_raw;
};

} // namespace RP2040
