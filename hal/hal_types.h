#ifndef HAL_TYPES_H
#define HAL_TYPES_H

typedef signed char         int8_t;
typedef unsigned char       uint8_t;
typedef signed short        int16_t;
typedef unsigned short      uint16_t;
typedef signed int          int32_t;
typedef unsigned int        uint32_t;
typedef __INT64_TYPE__      int64_t;
typedef __UINT64_TYPE__     uint64_t;

typedef __UINTPTR_TYPE__    uintptr_t;
typedef __INTPTR_TYPE__     intptr_t;
typedef __SIZE_TYPE__       size_t;

typedef _Bool bool;
#define true  1
#define false 0

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef enum {

    HAL_SUCCESS             = 0x0000,

    HAL_ERROR               = 0x0001,
    HAL_ERROR_NOT_INIT      = 0x0002,
    HAL_ERROR_ALREADY_INIT  = 0x0003,
    HAL_ERROR_INVALID_ARG   = 0x0004,
    HAL_ERROR_NULL_PTR      = 0x0005,
    HAL_ERROR_TIMEOUT       = 0x0006,
    HAL_ERROR_BUSY          = 0x0007,
    HAL_ERROR_NOT_SUPPORTED = 0x0008,
    HAL_ERROR_NO_MEMORY     = 0x0009,
    HAL_ERROR_HARDWARE      = 0x000A,

    HAL_ERROR_DISPLAY_INIT      = 0x0100,
    HAL_ERROR_DISPLAY_MODE      = 0x0101,
    HAL_ERROR_DISPLAY_NO_FB     = 0x0102,
    HAL_ERROR_DISPLAY_MAILBOX   = 0x0103,

    HAL_ERROR_GPIO_INVALID_PIN  = 0x0200,
    HAL_ERROR_GPIO_INVALID_MODE = 0x0201,

    HAL_ERROR_TIMER_INVALID     = 0x0300,

    HAL_ERROR_UART_INVALID      = 0x0400,
    HAL_ERROR_UART_BAUD         = 0x0401,
    HAL_ERROR_UART_OVERFLOW     = 0x0402,

    HAL_ERROR_USB_INIT          = 0x0500,
    HAL_ERROR_USB_NO_DEVICE     = 0x0501,
    HAL_ERROR_USB_ENUM          = 0x0502,
    HAL_ERROR_USB_TRANSFER      = 0x0503,
    HAL_ERROR_USB_STALL         = 0x0504,

    HAL_ERROR_STORAGE_INIT      = 0x0600,
    HAL_ERROR_STORAGE_NO_CARD   = 0x0601,
    HAL_ERROR_STORAGE_READ      = 0x0602,
    HAL_ERROR_STORAGE_WRITE     = 0x0603,
    HAL_ERROR_STORAGE_CRC       = 0x0604,
    HAL_ERROR_AUDIO_INIT        = 0x0700,
    HAL_ERROR_AUDIO_FORMAT      = 0x0701,

} hal_error_t;

#define HAL_SUCCEEDED(e)    ((e) == HAL_SUCCESS)
#define HAL_FAILED(e)       ((e) != HAL_SUCCESS)
#define HAL_OK(x)           ((x) == HAL_SUCCESS)

typedef enum {
    HAL_PLATFORM_RPI_ZERO2W     = 0x0001,
    HAL_PLATFORM_RPI_3B         = 0x0002,
    HAL_PLATFORM_RPI_3BP        = 0x0003,
    HAL_PLATFORM_RPI_4B         = 0x0010,
    HAL_PLATFORM_RPI_CM4        = 0x0011,
    HAL_PLATFORM_RPI_5          = 0x0020,
    HAL_PLATFORM_RPI_CM5        = 0x0021,

    /* Other ARM64 boards */
    HAL_PLATFORM_RADXA_ROCK2A   = 0x0200,

    /* RISC-V boards */
    HAL_PLATFORM_ORANGEPI_RV2   = 0x1000,
    HAL_PLATFORM_MILKV_MARS     = 0x1001,

    /* x86_64 boards */
    HAL_PLATFORM_LATTEPANDA_MU  = 0x2000,
    HAL_PLATFORM_LATTEPANDA_IOTA = 0x2001,

    HAL_PLATFORM_UNKNOWN        = 0xFFFF,
} hal_platform_id_t;

typedef enum {
    HAL_ARCH_ARM64      = 0x01,
    HAL_ARCH_ARM32      = 0x02,
    HAL_ARCH_RISCV64    = 0x03,
    HAL_ARCH_X86_64     = 0x04,
    HAL_ARCH_UNKNOWN    = 0xFF,
} hal_arch_t;

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr)     (sizeof(arr) / sizeof((arr)[0]))
#endif

#ifndef UNUSED
#define UNUSED(x)           ((void)(x))
#endif

#ifndef MIN
#define MIN(a, b)   ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b)   ((a) > (b) ? (a) : (b))
#endif

#define CLAMP(x, lo, hi)    MIN(MAX(x, lo), hi)

#ifndef BIT
#define BIT(n)              (1UL << (n))
#endif

#define BIT_SET(x, n)       ((x) |= BIT(n))
#define BIT_CLEAR(x, n)     ((x) &= ~BIT(n))
#define BIT_TEST(x, n)      (((x) & BIT(n)) != 0)
#define BIT_TOGGLE(x, n)    ((x) ^= BIT(n))

#ifndef ALIGN_UP
#define ALIGN_UP(x, align)  (((x) + (align) - 1) & ~((align) - 1))
#endif

#define ALIGN_DOWN(x, align)    ((x) & ~((align) - 1))
#define IS_ALIGNED(x, align)    (((x) & ((align) - 1)) == 0)

#define HAL_UNUSED              __attribute__((unused))
#define HAL_PACKED              __attribute__((packed))
#define HAL_ALIGNED(n)          __attribute__((aligned(n)))
#define HAL_WEAK                __attribute__((weak))
#define HAL_NORETURN            __attribute__((noreturn))
#define HAL_SECTION(s)          __attribute__((section(s)))

#define HAL_INLINE              static inline __attribute__((always_inline))

#if defined(__aarch64__)
    #define HAL_DMB()   __asm__ volatile("dmb sy"   ::: "memory")
    #define HAL_DSB()   __asm__ volatile("dsb sy"   ::: "memory")
    #define HAL_ISB()   __asm__ volatile("isb"      ::: "memory")
    #define HAL_WFE()   __asm__ volatile("wfe")
    #define HAL_WFI()   __asm__ volatile("wfi")
    #define HAL_SEV()   __asm__ volatile("sev")
    #define HAL_NOP()   __asm__ volatile("nop")

#elif defined(__riscv)
    #define HAL_DMB()   __asm__ volatile("fence iorw, iorw" ::: "memory")
    #define HAL_DSB()   __asm__ volatile("fence iorw, iorw" ::: "memory")
    #define HAL_ISB()   __asm__ volatile("fence.i"          ::: "memory")
    #define HAL_WFE()   __asm__ volatile("wfi")
    #define HAL_WFI()   __asm__ volatile("wfi")
    #define HAL_SEV()
    #define HAL_NOP()   __asm__ volatile("nop")

#elif defined(__x86_64__)
    #define HAL_DMB()   __asm__ volatile("mfence" ::: "memory")
    #define HAL_DSB()   __asm__ volatile("mfence" ::: "memory")
    #define HAL_ISB()   __asm__ volatile(""       ::: "memory")
    #define HAL_WFE()   __asm__ volatile("hlt")
    #define HAL_WFI()   __asm__ volatile("hlt")
    #define HAL_SEV()
    #define HAL_NOP()   __asm__ volatile("nop")

#else
    #error "Unsupported architecture: add barrier definitions for this target."
#endif

HAL_INLINE void hal_mmio_write32(uintptr_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

HAL_INLINE uint32_t hal_mmio_read32(uintptr_t addr)
{
    return *(volatile uint32_t *)addr;
}

HAL_INLINE void hal_mmio_write64(uintptr_t addr, uint64_t value)
{
    *(volatile uint64_t *)addr = value;
}

HAL_INLINE uint64_t hal_mmio_read64(uintptr_t addr)
{
    return *(volatile uint64_t *)addr;
}

HAL_INLINE void hal_mmio_write16(uintptr_t addr, uint16_t value)
{
    *(volatile uint16_t *)addr = value;
}

HAL_INLINE uint16_t hal_mmio_read16(uintptr_t addr)
{
    return *(volatile uint16_t *)addr;
}

HAL_INLINE void hal_mmio_write8(uintptr_t addr, uint8_t value)
{
    *(volatile uint8_t *)addr = value;
}

HAL_INLINE uint8_t hal_mmio_read8(uintptr_t addr)
{
    return *(volatile uint8_t *)addr;
}

HAL_INLINE void hal_mmio_write32_mb(uintptr_t addr, uint32_t value)
{
    HAL_DMB();
    hal_mmio_write32(addr, value);
    HAL_DMB();
}

HAL_INLINE uint32_t hal_mmio_read32_mb(uintptr_t addr)
{
    HAL_DMB();
    uint32_t val = hal_mmio_read32(addr);
    HAL_DMB();
    return val;
}

#define READ_VOLATILE(ptr)          (*(volatile typeof(*(ptr)) *)(ptr))
#define WRITE_VOLATILE(ptr, val)    (*(volatile typeof(*(ptr)) *)(ptr) = (val))


#endif