// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef UEFI_SMP_H
#define UEFI_SMP_H

#include <def.h>
#include <atomic.h>
#include <thread.h>

#ifndef XXC_UEFI_THREAD_POOL_KB
#define XXC_UEFI_THREAD_POOL_KB 16384
#endif
#ifndef XXC_UEFI_THREAD_STACK_DEFAULT
#define XXC_UEFI_THREAD_STACK_DEFAULT ((size_t)256 * 1024)
#endif

#define XXC_THREAD_MINSTK       ((size_t)16384)
#define XXC_THREAD_GUARD        ((size_t)4096)
#define XXC_THREAD_GUARD_BYTE   0xA5

enum {
    XXC_THREAD_JOINABLE = 0,
    XXC_THREAD_DETACHED = 1,
    XXC_THREAD_EXITED   = 2
};

struct xxc_thread {
    struct xxc_thread *next;
    thread_fn_t        start;
    void              *arg;
    void              *retval;
    atomic_i32_t       state;
    u32                tid;
    u32                cpu;
    u32                reserved;
    void              *mem;
    size_t             mem_size;
    u8                *guard;
    u8                *stack_lo;
    u8                *stack_hi;
    void              *tls_values[TLS_KEYS_MAX];
    u32                tls_gens[TLS_KEYS_MAX];
};

extern struct xxc_thread __xxc_main_thread;

bool   __uefi_smp_start(void);
void   __uefi_smp_shutdown(void);
long   __uefi_smp_status(void);
u32    __uefi_smp_cpu_count(void);
u32    __uefi_smp_worker_count(void);
bool   __uefi_smp_on_ap(void);
void   __uefi_smp_poll(void);
u32    __uefi_smp_cpu_index(void);

bool   __uefi_smp_submit(struct xxc_thread *t);
u32    __uefi_smp_next_tid(void);
void  *__uefi_smp_pool_alloc(size_t bytes);
void   __uefi_smp_pool_free(void *p, size_t bytes);
struct xxc_thread *__uefi_smp_current(void);
void   XXC_NORETURN __uefi_smp_leave(void);

u64    __uefi_tsc_hz(void);

void  *__uefi_thread_body(void *t);
void   __uefi_thread_post(struct xxc_thread *t);
void   __xxc_tls_thread_exit(struct xxc_thread *t);

#endif /* UEFI_SMP_H */