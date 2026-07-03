#ifndef NCE_FW_HAL_CSR_H
#define NCE_FW_HAL_CSR_H

#include <stdint.h>

static inline uint64_t nce_csr_read_cycle(void)
{
#if defined(__riscv)
    unsigned long value;
    __asm__ volatile("csrr %0, cycle" : "=r"(value));
    return (uint64_t)value;
#else
    return 0u;
#endif
}

static inline uint64_t nce_csr_read_time(void)
{
#if defined(__riscv)
    unsigned long value;
    __asm__ volatile("csrr %0, time" : "=r"(value));
    return (uint64_t)value;
#else
    return 0u;
#endif
}

static inline void nce_csr_disable_interrupts(void)
{
#if defined(__riscv)
    __asm__ volatile("csrci mstatus, 8" ::: "memory");
#else
    __asm__ volatile("" ::: "memory");
#endif
}

static inline void nce_csr_wait_for_interrupt(void)
{
#if defined(__riscv)
    __asm__ volatile("wfi" ::: "memory");
#else
    __asm__ volatile("" ::: "memory");
#endif
}

#endif
