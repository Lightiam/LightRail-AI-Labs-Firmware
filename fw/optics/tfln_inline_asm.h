#ifndef NCE_FW_TFLN_INLINE_ASM_H
#define NCE_FW_TFLN_INLINE_ASM_H

#include <stdint.h>

static inline void nce_tfln_delay_cycles(uint32_t cycles)
{
#if defined(__riscv)
    __asm__ volatile(
        "1:\n"
        "addi %0, %0, -1\n"
        "bnez %0, 1b\n"
        : "+r"(cycles)
        :
        : "memory");
#else
    volatile uint32_t i;
    for (i = 0u; i < cycles; ++i) {
        __asm__ volatile("" ::: "memory");
    }
#endif
}

static inline void nce_tfln_doorbell_fence(void)
{
#if defined(__riscv)
    __asm__ volatile("fence ow, ow" ::: "memory");
#else
    __asm__ volatile("" ::: "memory");
#endif
}

#endif
