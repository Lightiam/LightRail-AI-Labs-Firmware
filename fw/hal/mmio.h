#ifndef NCE_FW_HAL_MMIO_H
#define NCE_FW_HAL_MMIO_H

#include <stdint.h>

typedef uintptr_t nce_mmio_addr_t;

static inline uint8_t nce_mmio_read8(nce_mmio_addr_t addr)
{
    return *(volatile const uint8_t *)addr;
}

static inline uint16_t nce_mmio_read16(nce_mmio_addr_t addr)
{
    return *(volatile const uint16_t *)addr;
}

static inline uint32_t nce_mmio_read32(nce_mmio_addr_t addr)
{
    return *(volatile const uint32_t *)addr;
}

static inline uint64_t nce_mmio_read64(nce_mmio_addr_t addr)
{
    return *(volatile const uint64_t *)addr;
}

static inline void nce_mmio_write8(nce_mmio_addr_t addr, uint8_t value)
{
    *(volatile uint8_t *)addr = value;
}

static inline void nce_mmio_write16(nce_mmio_addr_t addr, uint16_t value)
{
    *(volatile uint16_t *)addr = value;
}

static inline void nce_mmio_write32(nce_mmio_addr_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

static inline void nce_mmio_write64(nce_mmio_addr_t addr, uint64_t value)
{
    *(volatile uint64_t *)addr = value;
}

static inline void nce_mmio_fence_io(void)
{
#if defined(__riscv)
    __asm__ volatile("fence iorw, iorw" ::: "memory");
#else
    __asm__ volatile("" ::: "memory");
#endif
}

static inline void nce_mmio_set_bits32(nce_mmio_addr_t addr, uint32_t mask)
{
    nce_mmio_write32(addr, nce_mmio_read32(addr) | mask);
}

static inline void nce_mmio_clear_bits32(nce_mmio_addr_t addr, uint32_t mask)
{
    nce_mmio_write32(addr, nce_mmio_read32(addr) & ~mask);
}

#endif
