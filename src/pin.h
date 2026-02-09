#pragma once

#include "hal-rp2040/generated/structs/io_bank.h"
#include "hal-rp2040/generated/structs/sio.h"

namespace RP2040
{

template <uint8_t pin> class SioPin
{
    static_assert(pin <= 29);

  public:
    static inline void initialize(bool output = true)
    {
        switch (pin)
        {
        case 0:
            IO_BANK0->set_GPIO0_CTRL_FUNCSEL(
                IO_BANK_GPIO0_CTRL_FUNCSEL::sio_0);
            break;
        case 1:
            IO_BANK0->set_GPIO1_CTRL_FUNCSEL(
                IO_BANK_GPIO1_CTRL_FUNCSEL::sio_1);
            break;
        case 2:
            IO_BANK0->set_GPIO2_CTRL_FUNCSEL(
                IO_BANK_GPIO2_CTRL_FUNCSEL::sio_2);
            break;
        case 3:
            IO_BANK0->set_GPIO3_CTRL_FUNCSEL(
                IO_BANK_GPIO3_CTRL_FUNCSEL::sio_3);
            break;
        case 4:
            IO_BANK0->set_GPIO4_CTRL_FUNCSEL(
                IO_BANK_GPIO4_CTRL_FUNCSEL::sio_4);
            break;
        case 5:
            IO_BANK0->set_GPIO5_CTRL_FUNCSEL(
                IO_BANK_GPIO5_CTRL_FUNCSEL::sio_5);
            break;
        case 6:
            IO_BANK0->set_GPIO6_CTRL_FUNCSEL(
                IO_BANK_GPIO6_CTRL_FUNCSEL::sio_6);
            break;
        case 7:
            IO_BANK0->set_GPIO7_CTRL_FUNCSEL(
                IO_BANK_GPIO7_CTRL_FUNCSEL::sio_7);
            break;
        case 8:
            IO_BANK0->set_GPIO8_CTRL_FUNCSEL(
                IO_BANK_GPIO8_CTRL_FUNCSEL::sio_8);
            break;
        case 9:
            IO_BANK0->set_GPIO9_CTRL_FUNCSEL(
                IO_BANK_GPIO9_CTRL_FUNCSEL::sio_9);
            break;
        case 10:
            IO_BANK0->set_GPIO10_CTRL_FUNCSEL(
                IO_BANK_GPIO10_CTRL_FUNCSEL::sio_10);
            break;
        case 11:
            IO_BANK0->set_GPIO11_CTRL_FUNCSEL(
                IO_BANK_GPIO11_CTRL_FUNCSEL::sio_11);
            break;
        case 12:
            IO_BANK0->set_GPIO12_CTRL_FUNCSEL(
                IO_BANK_GPIO12_CTRL_FUNCSEL::sio_12);
            break;
        case 13:
            IO_BANK0->set_GPIO13_CTRL_FUNCSEL(
                IO_BANK_GPIO13_CTRL_FUNCSEL::sio_13);
            break;
        case 14:
            IO_BANK0->set_GPIO14_CTRL_FUNCSEL(
                IO_BANK_GPIO14_CTRL_FUNCSEL::sio_14);
            break;
        case 15:
            IO_BANK0->set_GPIO15_CTRL_FUNCSEL(
                IO_BANK_GPIO15_CTRL_FUNCSEL::sio_15);
            break;
        case 16:
            IO_BANK0->set_GPIO16_CTRL_FUNCSEL(
                IO_BANK_GPIO16_CTRL_FUNCSEL::sio_16);
            break;
        case 17:
            IO_BANK0->set_GPIO17_CTRL_FUNCSEL(
                IO_BANK_GPIO17_CTRL_FUNCSEL::sio_17);
            break;
        case 18:
            IO_BANK0->set_GPIO18_CTRL_FUNCSEL(
                IO_BANK_GPIO18_CTRL_FUNCSEL::sio_18);
            break;
        case 19:
            IO_BANK0->set_GPIO19_CTRL_FUNCSEL(
                IO_BANK_GPIO19_CTRL_FUNCSEL::sio_19);
            break;
        case 20:
            IO_BANK0->set_GPIO20_CTRL_FUNCSEL(
                IO_BANK_GPIO20_CTRL_FUNCSEL::sio_20);
            break;
        case 21:
            IO_BANK0->set_GPIO21_CTRL_FUNCSEL(
                IO_BANK_GPIO21_CTRL_FUNCSEL::sio_21);
            break;
        case 22:
            IO_BANK0->set_GPIO22_CTRL_FUNCSEL(
                IO_BANK_GPIO22_CTRL_FUNCSEL::sio_22);
            break;
        case 23:
            IO_BANK0->set_GPIO23_CTRL_FUNCSEL(
                IO_BANK_GPIO23_CTRL_FUNCSEL::sio_23);
            break;
        case 24:
            IO_BANK0->set_GPIO24_CTRL_FUNCSEL(
                IO_BANK_GPIO24_CTRL_FUNCSEL::sio_24);
            break;
        case 25:
            IO_BANK0->set_GPIO25_CTRL_FUNCSEL(
                IO_BANK_GPIO25_CTRL_FUNCSEL::sio_25);
            break;
        case 26:
            IO_BANK0->set_GPIO26_CTRL_FUNCSEL(
                IO_BANK_GPIO26_CTRL_FUNCSEL::sio_26);
            break;
        case 27:
            IO_BANK0->set_GPIO27_CTRL_FUNCSEL(
                IO_BANK_GPIO27_CTRL_FUNCSEL::sio_27);
            break;
        case 28:
            IO_BANK0->set_GPIO28_CTRL_FUNCSEL(
                IO_BANK_GPIO28_CTRL_FUNCSEL::sio_28);
            break;
        case 29:
            IO_BANK0->set_GPIO29_CTRL_FUNCSEL(
                IO_BANK_GPIO29_CTRL_FUNCSEL::sio_29);
            break;
        }
        if (output)
        {
            SIO->GPIO_OE_SET = 1u << pin;
        }
    }

    static inline void toggle(void)
    {
        SIO->GPIO_OUT_XOR = 1u << pin;
    }
};

} // namespace RP2040
