#ifndef MMIO_H
#define MMIO_H

#include "hal/hal_types.h"

#if !defined(KYX1_CPU_H) && !defined(JH7110_CPU_H)

static inline void dmb(void) { HAL_DMB(); }
static inline void dsb(void) { HAL_DSB(); }
static inline void isb(void) { HAL_ISB(); }

static inline void wfe(void) { HAL_WFE(); }
static inline void wfi(void) { HAL_WFI(); }
static inline void sev(void) { HAL_SEV(); }

static inline void cpu_relax(void)
{
#if defined(__aarch64__)
    __asm__ volatile("yield" ::: "memory");
#elif defined(__riscv)
    __asm__ volatile("nop"   ::: "memory");
#elif defined(__x86_64__)
    __asm__ volatile("pause" ::: "memory");
#endif
}

#endif

#ifndef HAL_CPU_H
static inline void     mmio_write(uintptr_t addr, uint32_t v) { hal_mmio_write32(addr, v); }
static inline uint32_t mmio_read (uintptr_t addr)             { return hal_mmio_read32(addr); }
static inline void     mmio_write8(uintptr_t addr, uint8_t v) { hal_mmio_write8(addr, v); }
static inline uint8_t  mmio_read8 (uintptr_t addr)            { return hal_mmio_read8(addr); }
#endif

#ifdef __aarch64__

#define PERIPHERAL_BASE     0x3F000000UL
#define ARM_LOCAL_BASE      0x40000000UL
#define SYSTIMER_BASE       (PERIPHERAL_BASE + 0x00003000UL)
#define SYSTIMER_CLO        (SYSTIMER_BASE + 0x04UL)
#define SYSTIMER_CHI        (SYSTIMER_BASE + 0x08UL)

#endif

#define CACHE_LINE_SIZE     64

#ifdef __aarch64__

static inline uint32_t micros(void)
{
    return mmio_read(SYSTIMER_CLO);
}

static inline uint64_t micros64(void)
{
    uint32_t hi = mmio_read(SYSTIMER_CHI);
    uint32_t lo = mmio_read(SYSTIMER_CLO);
    if (mmio_read(SYSTIMER_CHI) != hi) {
        hi = mmio_read(SYSTIMER_CHI);
        lo = mmio_read(SYSTIMER_CLO);
    }
    return ((uint64_t)hi << 32) | lo;
}

static inline void delay_us(uint32_t us)
{
    uint32_t start = micros();
    while ((micros() - start) < us);
}

static inline void delay_ms(uint32_t ms)
{
    delay_us(ms * 1000);
}

#else

extern uint32_t micros(void);
extern uint64_t micros64(void);
extern void     delay_us(uint32_t us);
extern void     delay_ms(uint32_t ms);

#endif


#if defined(__aarch64__)

static inline void clean_dcache_range(uintptr_t start, size_t len)
{
    uintptr_t addr = start & ~((uintptr_t)(CACHE_LINE_SIZE - 1));
    uintptr_t end  = start + len;
    while (addr < end) {
        __asm__ volatile("dc cvac, %0" :: "r"(addr));
        addr += CACHE_LINE_SIZE;
    }
    dsb();
}

static inline void invalidate_dcache_range(uintptr_t start, size_t len)
{
    uintptr_t addr = start & ~((uintptr_t)(CACHE_LINE_SIZE - 1));
    uintptr_t end  = start + len;
    while (addr < end) {
        __asm__ volatile("dc ivac, %0" :: "r"(addr));
        addr += CACHE_LINE_SIZE;
    }
    dsb();
}

static inline void flush_dcache_range(uintptr_t start, size_t len)
{
    uintptr_t addr = start & ~((uintptr_t)(CACHE_LINE_SIZE - 1));
    uintptr_t end  = start + len;
    while (addr < end) {
        __asm__ volatile("dc civac, %0" :: "r"(addr));
        addr += CACHE_LINE_SIZE;
    }
    dsb();
}

#elif defined(__riscv)

extern void clean_dcache_range(uintptr_t start, size_t len);
extern void invalidate_dcache_range(uintptr_t start, size_t len);
extern void flush_dcache_range(uintptr_t start, size_t len);

#elif defined(__x86_64__)

static inline void clean_dcache_range(uintptr_t start, size_t len)
{
    (void)start; (void)len;
}
static inline void invalidate_dcache_range(uintptr_t start, size_t len)
{
    (void)start; (void)len;
}
static inline void flush_dcache_range(uintptr_t start, size_t len)
{
    (void)start; (void)len;
}

#endif

#ifdef __x86_64__

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1"
                     :
                     : "a"(val), "Nd"(port)
                     : "memory");
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t val;
    __asm__ volatile("inb %1, %0"
                     : "=a"(val)
                     : "Nd"(port)
                     : "memory");
    return val;
}

static inline void outw(uint16_t port, uint16_t val)
{
    __asm__ volatile("outw %0, %1"
                     :
                     : "a"(val), "Nd"(port)
                     : "memory");
}

static inline uint16_t inw(uint16_t port)
{
    uint16_t val;
    __asm__ volatile("inw %1, %0"
                     : "=a"(val)
                     : "Nd"(port)
                     : "memory");
    return val;
}

static inline void outl(uint16_t port, uint32_t val)
{
    __asm__ volatile("outl %0, %1"
                     :
                     : "a"(val), "Nd"(port)
                     : "memory");
}

static inline uint32_t inl(uint16_t port)
{
    uint32_t val;
    __asm__ volatile("inl %1, %0"
                     : "=a"(val)
                     : "Nd"(port)
                     : "memory");
    return val;
}

static inline void io_delay(void)
{
    outb(0x80, 0x00);
}

#endif


#endif