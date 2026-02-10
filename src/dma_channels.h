#pragma once

#include "hal-rp2040/generated/structs/dma.h"
#include <array>

namespace RP2040
{

class DmaChannels
{
  public:
    DmaChannels();
    static DmaChannels &singleton(void);

    struct Channel
    {
        uint32_t mask;
        uint8_t index;
        volatile dma_control *control;
        volatile dma_debug *debug;
    };

    struct Channel *get_channel(void);

  protected:
    static constexpr auto max_channels = 12;
    uint8_t num_channels;
    std::array<Channel, max_channels> channels;
    std::array<bool, max_channels> allocated;
};

} // namespace RP2040
