// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef UEFI_ARCH_H
#define UEFI_ARCH_H

#include <def.h>

#if defined(__x86_64__)

#define XXC_UEFI_ARCH_NAME "x86_64"
#define XXC_UEFI_BOOT_FILE "BOOTX64.EFI"

static inline u64 __uefi_arch_counter(void)
{
    u32 lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((u64)hi << 32) | lo;
}

static inline u64 __uefi_arch_counter_freq(void) { return 0; }

static inline void __uefi_arch_halt(void) { __asm__ volatile("hlt"); }

static inline u64 __uefi_arch_irq_save(void)
{
    u64 f;
    __asm__ volatile("pushfq; popq %0; cli" : "=r"(f) :: "memory");
    return f;
}

static inline void __uefi_arch_irq_restore(u64 f)
{
    if (f & (1u << 9)) __asm__ volatile("sti" ::: "memory");
}

static inline void __uefi_arch_cpuid(u32 leaf, u32 sub, u32 *a, u32 *b, u32 *c, u32 *d)
{
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(sub));
}

static inline u64 __uefi_arch_cpu_id(void)
{
    u32 a, b, c, d;
    __uefi_arch_cpuid(0, 0, &a, &b, &c, &d);
    if (a >= 0x0B)
    {
        __uefi_arch_cpuid(0x0B, 0, &a, &b, &c, &d);
        if (b & 0xFFFF) return d;
    }
    __uefi_arch_cpuid(1, 0, &a, &b, &c, &d);
    return b >> 24;
}

static inline void __uefi_arch_flush_tlb(void)
{
    u64 cr3;
    __asm__ volatile("movq %%cr3, %0; movq %0, %%cr3" : "=r"(cr3) :: "memory");
}

#elif defined(__i386__)

#define XXC_UEFI_ARCH_NAME "i386"
#define XXC_UEFI_BOOT_FILE "BOOTIA32.EFI"

static inline u64 __uefi_arch_counter(void)
{
    u32 lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((u64)hi << 32) | lo;
}

static inline u64 __uefi_arch_counter_freq(void) { return 0; }

static inline void __uefi_arch_halt(void) { __asm__ volatile("hlt"); }

static inline u64 __uefi_arch_irq_save(void)
{
    u32 f;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(f) :: "memory");
    return f;
}

static inline void __uefi_arch_irq_restore(u64 f)
{
    if (f & (1u << 9)) __asm__ volatile("sti" ::: "memory");
}

static inline void __uefi_arch_cpuid(u32 leaf, u32 sub, u32 *a, u32 *b, u32 *c, u32 *d)
{
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(sub));
}

static inline u64 __uefi_arch_cpu_id(void)
{
    u32 a, b, c, d;
    __uefi_arch_cpuid(0, 0, &a, &b, &c, &d);
    if (a >= 0x0B)
    {
        __uefi_arch_cpuid(0x0B, 0, &a, &b, &c, &d);
        if (b & 0xFFFF) return d;
    }
    __uefi_arch_cpuid(1, 0, &a, &b, &c, &d);
    return b >> 24;
}

static inline void __uefi_arch_flush_tlb(void)
{
    u32 cr3;
    __asm__ volatile("movl %%cr3, %0; movl %0, %%cr3" : "=r"(cr3) :: "memory");
}

#elif defined(__aarch64__)

#define XXC_UEFI_ARCH_NAME "aarch64"
#define XXC_UEFI_BOOT_FILE "BOOTAA64.EFI"

static inline u64 __uefi_arch_counter(void)
{
    u64 v;
    __asm__ volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(v) :: "memory");
    return v;
}

static inline u64 __uefi_arch_counter_freq(void)
{
    u64 v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v & 0xFFFFFFFFull;
}

static inline void __uefi_arch_halt(void) { __asm__ volatile("wfi" ::: "memory"); }

static inline u64 __uefi_arch_irq_save(void)
{
    u64 f;
    __asm__ volatile("mrs %0, daif\n\tmsr daifset, #3" : "=r"(f) :: "memory");
    return f;
}

static inline void __uefi_arch_irq_restore(u64 f)
{
    __asm__ volatile("msr daif, %0" :: "r"(f) : "memory");
}

static inline u64 __uefi_arch_cpu_id(void)
{
    u64 v;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(v));
    return v & 0xFF00FFFFFFull;
}

static inline u64 __uefi_arch_current_el(void)
{
    u64 v;
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(v));
    return (v >> 2) & 3;
}

static inline void __uefi_arch_flush_tlb(void)
{
    __asm__ volatile("dsb ishst" ::: "memory");
    if (__uefi_arch_current_el() == 2) __asm__ volatile("tlbi alle2is" ::: "memory");
    else                               __asm__ volatile("tlbi vmalle1is" ::: "memory");
    __asm__ volatile("dsb ish\n\tisb" ::: "memory");
}

#else
#error "platform/uefi/arch.h: unsupported architecture (x86_64, i386 and aarch64 only)"
#endif

void *__uefi_call_on_stack(void *(*fn)(void *), void *arg, void *stack_top, void **save);
void  __uefi_stack_unwind(void *save, void *value);

#endif /* UEFI_ARCH_H */
