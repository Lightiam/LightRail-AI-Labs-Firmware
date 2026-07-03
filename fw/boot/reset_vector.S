    .section .text.reset, "ax", @progbits
    .globl _start
    .type _start, @function

_start:
    la sp, __stack_top
    call nce_fw_reset_entry

1:
    wfi
    j 1b
