#!/bin/bash

TOOLCHAIN=arm-picolibc-eabi
test $TOOLCHAIN

TARGET=RP2040
test $TARGET

APP=blinky2
test $APP

source ./.env

# GDB=./toolchains/$TOOLCHAIN/bin/$TOOLCHAIN-gdb
# GDB=gdb
GDB=gdb-multiarch
test $GDB

APP_ELF=./build/$TARGET/apps/$APP.elf
test $APP_ELF

set -e
set -x
