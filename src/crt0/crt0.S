// clang-format off

.syntax unified
.cpu cortex-m0plus
.thumb

.section .binary_info_header, "a"

#define BINARY_INFO_MARKER_START 0x7188ebf2
#define BINARY_INFO_MARKER_END 0xe71aa390

binary_info_header:
.word BINARY_INFO_MARKER_START
.word __binary_info_start
.word __binary_info_end
.word data_cpy_table
.word BINARY_INFO_MARKER_END

.p2align 2
data_cpy_table:
.word __etext
.word __data_start
.word __data_end
.word 0
