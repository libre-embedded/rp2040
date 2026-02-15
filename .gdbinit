set pagination off

# target remote localhost:2331
target extended-remote localhost:3333

# monitor arm semihosting enable
# monitor arm semihosting_fileio enable

# Load the program.
monitor reset halt
load

# Get to main.
break main
break hardfault_irq
# break dma0_irq
# break uart0_irq
# break uart1_isr
# break _start
# break __libc_init_array
# break dma1_irq
# break core1_dma
# break core0_init
continue
# set var enable_semihosting = true
# continue

# Enable semihosting (for the debugger).
# monitor semihosting breakOnError
# monitor semihosting enable
# monitor semihosting IOClient 2

# Enable semihosting (in the program).
# set var enable_semihosting = true

# Enable the command-line interface (in the program).
# set var enable_cli = true
