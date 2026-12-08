// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include "smp.h"
#include <thread.h>
#include <atexit.h>
#include <mem.h>

struct xxc_thread __xxc_main_thread = { .tid = 1 };

static inline size_t align_up_sz(size_t v, size_t a) { return (v + a - 1) & ~(a - 1); }

void *__uefi_thread_body(void *p)
{
    struct xxc_thread *t = (struct xxc_thread *)p;
    t->retval = t->start(t->arg);
    __xxc_tls_thread_exit(t);
    return nullptr;
}

void __uefi_thread_post(struct xxc_thread *t)
{
    const u64 pat = 0x0101010101010101ull * XXC_THREAD_GUARD_BYTE;
    const u64 *g = (const u64 *)t->guard;
    for (size_t i = 0; i < XXC_THREAD_GUARD / sizeof(u64); i++)
    {
        if (g[i] != pat)
        {
            __uefi_write("xxc: a worker thread overflowed its stack\n", 43, 1);
            break;
        }
    }

    i32 expect = XXC_THREAD_JOINABLE;
    if (atomic_i32_cas(&t->state, &expect, XXC_THREAD_EXITED))
        return;
    __uefi_smp_pool_free(t->mem, t->mem_size);
}

int thread_create(thread_t *out, thread_fn_t fn, void *arg, const thread_attr_t *attr)
{
    if (out == nullptr || fn == nullptr) return THREAD_INVAL;

    bool detached = attr && attr->detached;
    size_t stack = (attr && attr->stack_size) ? attr->stack_size : XXC_UEFI_THREAD_STACK_DEFAULT;
    if (stack < XXC_THREAD_MINSTK) stack = XXC_THREAD_MINSTK;
    if (stack > ((size_t)1 << 30)) return THREAD_NOMEM;

    if (!__uefi_smp_start()) return THREAD_ERROR;

    size_t desc  = align_up_sz(sizeof(struct xxc_thread), 64);
    size_t total = align_up_sz(desc + XXC_THREAD_GUARD + stack, 4096);

    u8 *mem = (u8 *)__uefi_smp_pool_alloc(total);
    if (mem == nullptr) return THREAD_NOMEM;

    struct xxc_thread *t = (struct xxc_thread *)mem;
    memset(t, 0, sizeof(*t));
    t->mem      = mem;
    t->mem_size = total;
    t->guard    = mem + desc;
    memset(t->guard, XXC_THREAD_GUARD_BYTE, XXC_THREAD_GUARD);
    t->stack_lo = t->guard + XXC_THREAD_GUARD;
    t->stack_hi = mem + total;
    t->start    = fn;
    t->arg      = arg;
    t->tid      = __uefi_smp_next_tid();
    atomic_i32_init(&t->state, detached ? XXC_THREAD_DETACHED : XXC_THREAD_JOINABLE);

    *out = detached ? nullptr : t;
    if (!__uefi_smp_submit(t))
    {
        *out = nullptr;
        __uefi_smp_pool_free(mem, total);
        return THREAD_ERROR;
    }
    return THREAD_SUCCESS;
}

static void service(bool on_ap)
{
    if (!on_ap) __uefi_smp_poll();
    cpu_relax();
}

int thread_join(thread_t t, void **retval)
{
    if (t == nullptr) return THREAD_INVAL;
    if (t == __uefi_smp_current()) return THREAD_DEADLK;
    if (atomic_i32_load(&t->state) == XXC_THREAD_DETACHED) return THREAD_INVAL;

    bool ap = __uefi_smp_on_ap();
    while (atomic_i32_load_explicit(&t->state, ATOMIC_ACQUIRE) != XXC_THREAD_EXITED)
        service(ap);

    if (retval) *retval = t->retval;
    __uefi_smp_pool_free(t->mem, t->mem_size);
    return THREAD_SUCCESS;
}

int thread_detach(thread_t t)
{
    if (t == nullptr || t == &__xxc_main_thread) return THREAD_INVAL;

    i32 expect = XXC_THREAD_JOINABLE;
    if (atomic_i32_cas(&t->state, &expect, XXC_THREAD_DETACHED))
        return THREAD_SUCCESS;
    if (expect == XXC_THREAD_EXITED)
    {
        __uefi_smp_pool_free(t->mem, t->mem_size);
        return THREAD_SUCCESS;
    }
    return THREAD_INVAL;
}

thread_t thread_self(void) { return __uefi_smp_current(); }
bool     thread_equal(thread_t a, thread_t b) { return a == b; }
u32      thread_current_id(void) { return __uefi_smp_current()->tid; }
u32      thread_id(thread_t t) { return t ? t->tid : 0; }
u32      thread_processor_count(void) { return __uefi_smp_cpu_count(); }

void thread_exit(void *retval)
{
    struct xxc_thread *t = __uefi_smp_current();
    if (t == &__xxc_main_thread)
        exit(0);

    t->retval = retval;
    __xxc_tls_thread_exit(t);
    __uefi_smp_leave();
}

void thread_yield(void)
{
    service(__uefi_smp_on_ap());
}

void thread_sleep_ms(u32 ms)
{
    bool ap = __uefi_smp_on_ap();
    u64 hz = __uefi_tsc_hz();
    if (hz == 0)
    {
        if (!ap) { __uefi_smp_poll(); __uefi_stall_us((u64)ms * 1000u); }
        return;
    }

    u64 ticks = (hz / 1000u) * ms;
    u64 start;
    { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); start = ((u64)hi << 32) | lo; }
    for (;;)
    {
        u32 lo, hi;
        __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
        if ((((u64)hi << 32) | lo) - start >= ticks) break;
        service(ap);
    }
}