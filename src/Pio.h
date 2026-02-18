#pragma once

#include <cstdint>
#include <utility>

namespace RP2040
{

using pio_instr_t = uint16_t;

#define PIO_SIDE_SET(val) ((val & 0x1fu) << 8u)
#define PIO_COND_SRC_DST(op) (std::to_underlying(op) << 5u)
#define PIO_ADDR_IND_DAT(val) (val & 0x1fu)
#define PIO_OPCODE(op) (std::to_underlying(op) << 13u)

struct Pio
{
    enum class OpCode : uint8_t
    {
        JMP,
        WAIT = 1,
        IN = 2,
        OUT = 3,
        PUSH_PULL = 4,
        MOV = 5,
        IRQ = 6,
        SET = 7,
    };

    enum class JmpOp : uint8_t
    {
        ALWAYS,
        NOT_X = 1,
        X_MINUS = 2,
        NOT_Y = 3,
        Y_MINUS = 4,
        X_NE_Y = 5,
        PIN = 6,
        NOT_OSRE = 7,
    };
    template <uint8_t delay_side_set, JmpOp op>
    static inline pio_instr_t jmp(uint8_t addr)
    {
        return PIO_OPCODE(OpCode::JMP) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(op) | PIO_ADDR_IND_DAT(addr);
    }

    enum class WaitSrc : uint8_t
    {
        GPIO,
        PIN = 1,
        IRQ = 2,
    };
    template <uint8_t delay_side_set, bool polarity, WaitSrc src,
              uint8_t index>
    static inline pio_instr_t wait(void)
    {
        return PIO_OPCODE(OpCode::WAIT) | PIO_SIDE_SET(delay_side_set) |
               ((polarity ? 1u : 0u) << 7u) | (std::to_underlying(src) << 5u) |
               PIO_ADDR_IND_DAT(index);
    }

    enum class InSrc : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        ZERO = 3,
        ISR = 6,
        OSR = 7,
    };
    template <uint8_t delay_side_set, InSrc src, uint8_t bit_count>
    static inline pio_instr_t in(void)
    {
        return PIO_OPCODE(OpCode::IN) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(src) | PIO_ADDR_IND_DAT(bit_count);
    }
};

}; // namespace RP2040
