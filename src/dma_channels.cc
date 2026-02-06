#include "dma_channels.h"
#include "hal-rp2040/generated/structs/resets.h"

namespace RP2040
{

static DmaChannels inst;
DmaChannels &DmaChannels::singleton()
{
    return inst;
}

struct DmaChannels::Channel *DmaChannels::get_channel(void)
{
    struct DmaChannels::Channel *result = nullptr;

    for (auto i = 0; i < num_channels; i++)
    {
        if (not allocated[i])
        {
            result = &channels[i];
            allocated[i] = true;
            break;
        }
    }

    return result;
}

DmaChannels::DmaChannels()
{
    /* Enable DMA. */
    RESETS->set_RESET_dma();
    RESETS->clear_RESET_dma();
    while (!RESETS->get_RESET_DONE_dma())
    {
        ;
    }

    num_channels = DMA->N_CHANNELS;

    for (auto i = 0; i < num_channels; i++)
    {
        channels[i].mask = 1 << i;
        channels[i].control = &DMA->CONTROL[i];
        channels[i].debug = &DMA->DEBUG[i];
        channels[i].index = 1;
        allocated[i] = false;
    }
}

} // namespace RP2040
