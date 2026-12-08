// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include "smp.h"
#include <atomic.h>
#include <mem.h>
#include <atexit.h>

#define POOL_PAGES      ((size_t)XXC_UEFI_THREAD_POOL_KB / 4)
#define CON_RING_SIZE   32768u
#define CON_REC_MAX     4096u
#define START_WAIT_US   1000000u
#define STOP_WAIT_US    3000000u

typedef struct { atomic_u32_t v; } smp_lock_t;

static inline void sl_lock(smp_lock_t *l)
{
    for (;;)
    {
        u32 zero = 0;
        if (atomic_u32_cas_explicit(&l->v, &zero, 1, ATOMIC_ACQUIRE, ATOMIC_RELAXED)) return;
        while (atomic_u32_load_explicit(&l->v, ATOMIC_RELAXED)) cpu_relax();
    }
}

static inline void sl_unlock(smp_lock_t *l)
{
    atomic_u32_store_explicit(&l->v, 0, ATOMIC_RELEASE);
}

static inline void cpuid_count(u32 leaf, u32 sub, u32 *a, u32 *b, u32 *c, u32 *d)
{
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(sub));
}

static u32 apic_id_now(void)
{
    u32 a, b, c, d;
    cpuid_count(0, 0, &a, &b, &c, &d);
    if (a >= 0x0B)
    {
        cpuid_count(0x0B, 0, &a, &b, &c, &d);
        if (b & 0xFFFF) return d;
    }
    cpuid_count(1, 0, &a, &b, &c, &d);
    return b >> 24;
}

static inline u64 save_flags_cli(void)
{
    u64 f;
    __asm__ volatile("pushfq; popq %0; cli" : "=r"(f) :: "memory");
    return f;
}

static inline void restore_flags(u64 f)
{
    if (f & (1u << 9)) __asm__ volatile("sti" ::: "memory");
}

void *__uefi_call_on_stack(void *(*fn)(void *), void *arg, void *stack_top, void **save);
void  __uefi_stack_unwind(void *save, void *value);

__asm__(
    ".text\n"
    ".globl __uefi_call_on_stack\n"
    ".def __uefi_call_on_stack; .scl 2; .type 32; .endef\n"
    ".globl __uefi_stack_unwind\n"
    ".def __uefi_stack_unwind; .scl 2; .type 32; .endef\n"
    "__uefi_call_on_stack:\n"
    "    pushq %rbp\n"
    "    pushq %rbx\n"
    "    pushq %rsi\n"
    "    pushq %rdi\n"
    "    pushq %r12\n"
    "    pushq %r13\n"
    "    pushq %r14\n"
    "    pushq %r15\n"
    "    subq  $160, %rsp\n"
    "    movups %xmm6,    0(%rsp)\n"
    "    movups %xmm7,   16(%rsp)\n"
    "    movups %xmm8,   32(%rsp)\n"
    "    movups %xmm9,   48(%rsp)\n"
    "    movups %xmm10,  64(%rsp)\n"
    "    movups %xmm11,  80(%rsp)\n"
    "    movups %xmm12,  96(%rsp)\n"
    "    movups %xmm13, 112(%rsp)\n"
    "    movups %xmm14, 128(%rsp)\n"
    "    movups %xmm15, 144(%rsp)\n"
    "    movq  %rsp, (%r9)\n"
    "    movq  %r9, %r15\n"
    "    movq  %r8, %rsp\n"
    "    subq  $32, %rsp\n"
    "    movq  %rcx, %rax\n"
    "    movq  %rdx, %rcx\n"
    "    callq *%rax\n"
    "    movq  (%r15), %rsp\n"
    "    jmp   1f\n"
    "__uefi_stack_unwind:\n"
    "    movq  %rcx, %rsp\n"
    "    movq  %rdx, %rax\n"
    "1:\n"
    "    movups   0(%rsp), %xmm6\n"
    "    movups  16(%rsp), %xmm7\n"
    "    movups  32(%rsp), %xmm8\n"
    "    movups  48(%rsp), %xmm9\n"
    "    movups  64(%rsp), %xmm10\n"
    "    movups  80(%rsp), %xmm11\n"
    "    movups  96(%rsp), %xmm12\n"
    "    movups 112(%rsp), %xmm13\n"
    "    movups 128(%rsp), %xmm14\n"
    "    movups 144(%rsp), %xmm15\n"
    "    addq  $160, %rsp\n"
    "    popq  %r15\n"
    "    popq  %r14\n"
    "    popq  %r13\n"
    "    popq  %r12\n"
    "    popq  %rdi\n"
    "    popq  %rsi\n"
    "    popq  %rbx\n"
    "    popq  %rbp\n"
    "    retq\n"
);

enum { CPU_NONE = 0, CPU_STARTING, CPU_IDLE, CPU_BUSY, CPU_DONE };
enum { SMP_OFF = 0, SMP_STARTING, SMP_READY, SMP_STOPPING, SMP_DEAD };

typedef struct xxc_cpu {
    atomic_u32_t        state;
    u32                 index;
    EFI_EVENT           done;
    bool                launched;
    struct xxc_thread  *current;
    uintptr_t           stack_lo, stack_hi;
    void               *unwind_sp;
} __attribute__((aligned(64))) xxc_cpu_t;

static struct {
    atomic_u32_t                state;
    bool                        discovered;
    EFI_MP_SERVICES_PROTOCOL   *mp;
    u32                         total;
    u32                         enabled;
    u32                         bsp;
    u32                         bsp_apic;
    long                        status;
    xxc_cpu_t                  *cpus;
    size_t                      cpus_pages;
    u32                         workers;

    atomic_u32_t                stop;
    atomic_u32_t                outstanding;
    atomic_u32_t                next_tid;

    atomic_u32_t                exit_req;
    atomic_u32_t                fatal;
} g_smp;

static struct {
    smp_lock_t           lock;
    struct xxc_thread   *head;
    struct xxc_thread   *tail;
} g_q;

static struct {
    smp_lock_t  lock;
    u8         *base;
    u32         pages;
    u64         bitmap[(POOL_PAGES + 63) / 64];
} g_pool;

static struct {
    smp_lock_t  lock;
    u32         head, tail;
    u32         dropped;
    u8          buf[CON_RING_SIZE];
} g_con;

static u8 g_drain[CON_REC_MAX];

static inline bool bm_get(u32 i) { return (g_pool.bitmap[i >> 6] >> (i & 63)) & 1; }
static inline void bm_set(u32 i) { g_pool.bitmap[i >> 6] |= (u64)1 << (i & 63); }
static inline void bm_clr(u32 i) { g_pool.bitmap[i >> 6] &= ~((u64)1 << (i & 63)); }

void *__uefi_smp_pool_alloc(size_t bytes)
{
    if (bytes == 0 || g_pool.base == nullptr) return nullptr;
    size_t need = (bytes + EFI_PAGE_MASK) >> 12;
    if (need > g_pool.pages) return nullptr;

    void *out = nullptr;
    sl_lock(&g_pool.lock);
    size_t run = 0, start = 0;
    for (u32 i = 0; i < g_pool.pages; i++)
    {
        if (bm_get(i)) { run = 0; start = (size_t)i + 1; continue; }
        if (++run == need)
        {
            for (size_t k = start; k < start + need; k++) bm_set((u32)k);
            out = g_pool.base + (start << 12);
            break;
        }
    }
    sl_unlock(&g_pool.lock);
    return out;
}

void __uefi_smp_pool_free(void *p, size_t bytes)
{
    if (p == nullptr || g_pool.base == nullptr) return;
    size_t off = (size_t)((u8 *)p - g_pool.base);
    size_t first = off >> 12, n = (bytes + EFI_PAGE_MASK) >> 12;
    if ((u8 *)p < g_pool.base || first + n > g_pool.pages) return;

    sl_lock(&g_pool.lock);
    for (size_t k = first; k < first + n; k++) bm_clr((u32)k);
    sl_unlock(&g_pool.lock);
}

static void ring_put(u32 pos, const u8 *src, u32 n)
{
    for (u32 i = 0; i < n; i++) g_con.buf[(pos + i) % CON_RING_SIZE] = src[i];
}

static void ring_get(u32 pos, u8 *dst, u32 n)
{
    for (u32 i = 0; i < n; i++) dst[i] = g_con.buf[(pos + i) % CON_RING_SIZE];
}

static void ap_write(const char *s, size_t n, unsigned int stream)
{
    u64 hz = __uefi_tsc_hz();
    while (n)
    {
        u32 chunk = n > CON_REC_MAX ? CON_REC_MAX : (u32)n;
        u32 need  = chunk + 3;
        u64 limit = hz ? __builtin_ia32_rdtsc() + hz / 20 : 0;
        u32 spins = 0;

        for (;;)
        {
            sl_lock(&g_con.lock);
            if (CON_RING_SIZE - (g_con.head - g_con.tail) >= need)
            {
                u8 hdr[3] = { (u8)(stream ? 1 : 0), (u8)(chunk & 0xFF), (u8)(chunk >> 8) };
                ring_put(g_con.head, hdr, 3);
                ring_put(g_con.head + 3, (const u8 *)s, chunk);
                g_con.head += need;
                sl_unlock(&g_con.lock);
                break;
            }
            bool expired = hz ? (__builtin_ia32_rdtsc() > limit) : (++spins > 2000000u);
            if (expired) g_con.dropped += chunk;
            sl_unlock(&g_con.lock);
            if (expired) break;
            cpu_relax();
        }
        s += chunk;
        n -= chunk;
    }
}

static void drain_console(void)
{
    for (;;)
    {
        if (__atomic_load_n(&g_con.head, __ATOMIC_RELAXED) == __atomic_load_n(&g_con.tail, __ATOMIC_RELAXED) &&
            __atomic_load_n(&g_con.dropped, __ATOMIC_RELAXED) == 0)
            return;

        u32 len = 0, dropped = 0;
        u8 stream = 0;

        sl_lock(&g_con.lock);
        dropped = g_con.dropped;
        g_con.dropped = 0;
        if (g_con.head != g_con.tail)
        {
            u8 hdr[3];
            ring_get(g_con.tail, hdr, 3);
            stream = hdr[0];
            len = (u32)hdr[1] | ((u32)hdr[2] << 8);
            ring_get(g_con.tail + 3, g_drain, len);
            g_con.tail += 3 + len;
        }
        sl_unlock(&g_con.lock);

        if (len) __uefi_write_direct((const char *)g_drain, len, stream);
        if (dropped)
        {
            static const char msg[] = "\n[console output from worker threads was dropped]\n";
            __uefi_write_direct(msg, sizeof(msg) - 1, 1);
        }
    }
}

static void ap_say(const char *msg)
{
    size_t n = 0;
    while (msg[n]) n++;
    ap_write(msg, n, 1);
}

static struct xxc_thread *q_pop(void)
{
    if (__atomic_load_n(&g_q.head, __ATOMIC_RELAXED) == nullptr) return nullptr;
    sl_lock(&g_q.lock);
    struct xxc_thread *t = g_q.head;
    if (t != nullptr)
    {
        g_q.head = t->next;
        if (g_q.head == nullptr) g_q.tail = nullptr;
        t->next = nullptr;
    }
    sl_unlock(&g_q.lock);
    return t;
}

static inline void flush_tlb(void)
{
    u64 cr3;
    __asm__ volatile("movq %%cr3, %0; movq %0, %%cr3" : "=r"(cr3) :: "memory");
}

static void run_thread(xxc_cpu_t *c, struct xxc_thread *t)
{
    t->cpu = c->index;
    c->unwind_sp = nullptr;
    c->current   = t;
    c->stack_lo  = (uintptr_t)t->stack_lo;
    c->stack_hi  = (uintptr_t)t->stack_hi;
    atomic_u32_store_explicit(&c->state, CPU_BUSY, ATOMIC_RELEASE);

    flush_tlb();

    __uefi_call_on_stack(__uefi_thread_body, t, t->stack_hi, &c->unwind_sp);

    c->stack_lo = c->stack_hi = 0;
    c->current  = nullptr;
    __uefi_thread_post(t);
    atomic_u32_fetch_sub_explicit(&g_smp.outstanding, 1, ATOMIC_RELEASE);
    atomic_u32_store_explicit(&c->state, CPU_IDLE, ATOMIC_RELEASE);
}

static void ap_main(xxc_cpu_t *c)
{
    u64 flags = save_flags_cli();

    atomic_u32_store_explicit(&c->state, CPU_IDLE, ATOMIC_RELEASE);
    for (;;)
    {
        struct xxc_thread *t = q_pop();
        if (t != nullptr) { run_thread(c, t); continue; }
        if (atomic_u32_load_explicit(&g_smp.stop, ATOMIC_ACQUIRE)) break;
        cpu_relax();
    }
    atomic_u32_store_explicit(&c->state, CPU_DONE, ATOMIC_RELEASE);

    restore_flags(flags);
}

static void EFIAPI ap_entry(void *arg)
{
    ap_main((xxc_cpu_t *)arg);
}

static xxc_cpu_t *cpu_by_sp(void)
{
    if (atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE) != SMP_READY &&
        atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE) != SMP_STOPPING) return nullptr;

    uintptr_t sp = (uintptr_t)__builtin_frame_address(0);
    for (u32 i = 0; i < g_smp.total; i++)
    {
        xxc_cpu_t *c = &g_smp.cpus[i];
        if (sp >= c->stack_lo && sp < c->stack_hi && c->stack_hi != 0) return c;
    }
    return nullptr;
}

struct xxc_thread *__uefi_smp_current(void)
{
    xxc_cpu_t *c = cpu_by_sp();
    return (c != nullptr && c->current != nullptr) ? c->current : &__xxc_main_thread;
}

bool __uefi_smp_on_ap(void)
{
    u32 s = atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE);
    if (s != SMP_READY && s != SMP_STOPPING && s != SMP_STARTING) return false;
    return apic_id_now() != g_smp.bsp_apic;
}

u32 __uefi_smp_cpu_index(void)
{
    xxc_cpu_t *c = cpu_by_sp();
    if (c != nullptr) return c->index;
    return g_smp.bsp;
}

void __uefi_smp_leave(void)
{
    xxc_cpu_t *c = cpu_by_sp();
    if (c == nullptr || c->unwind_sp == nullptr) __uefi_halt_msg("thread_exit() outside a worker thread");
    __uefi_stack_unwind(c->unwind_sp, nullptr);
    __NORETURN__
}

u32 __uefi_smp_next_tid(void)
{
    return atomic_u32_fetch_add(&g_smp.next_tid, 1);
}

long __uefi_smp_status(void) { return g_smp.status; }

u32 __uefi_smp_worker_count(void) { return g_smp.workers; }

static bool discover(void)
{
    if (g_smp.discovered) return g_smp.mp != nullptr;
    g_smp.discovered = true;
    g_smp.enabled = 1;

    EFI_GUID guid = EFI_MP_SERVICES_PROTOCOL_GUID;
    EFI_MP_SERVICES_PROTOCOL *mp = nullptr;
    if (__uefi_st->BootServices->LocateProtocol(&guid, nullptr, (void **)&mp) != EFI_SUCCESS || mp == nullptr)
    {
        g_smp.status = (long)EFI_NOT_FOUND;
        return false;
    }

    UINTN total = 0, enabled = 0, me = 0;
    if (mp->GetNumberOfProcessors(mp, &total, &enabled) != EFI_SUCCESS || total == 0 || enabled == 0)
    {
        g_smp.status = (long)EFI_DEVICE_ERROR;
        return false;
    }
    if (mp->WhoAmI(mp, &me) != EFI_SUCCESS) me = 0;

    g_smp.mp       = mp;
    g_smp.total    = (u32)total;
    g_smp.enabled  = (u32)enabled;
    g_smp.bsp      = (u32)me;
    g_smp.bsp_apic = apic_id_now();
    return true;
}

u32 __uefi_smp_cpu_count(void)
{
    if (!g_smp.discovered && !__uefi_smp_on_ap()) discover();
    return g_smp.enabled ? g_smp.enabled : 1;
}

static void wait_us(u32 us) { __uefi_stall_us(us); }

static void release_memory(void)
{
    EFI_BOOT_SERVICES *bs = __uefi_st->BootServices;
    if (g_pool.base != nullptr)
    {
        bs->FreePages((EFI_PHYSICAL_ADDRESS)(uintptr_t)g_pool.base, g_pool.pages);
        g_pool.base = nullptr;
        g_pool.pages = 0;
    }
    if (g_smp.cpus != nullptr)
    {
        for (u32 i = 0; i < g_smp.total; i++)
            if (g_smp.cpus[i].done != nullptr) bs->CloseEvent(g_smp.cpus[i].done);
        bs->FreePages((EFI_PHYSICAL_ADDRESS)(uintptr_t)g_smp.cpus, g_smp.cpus_pages);
        g_smp.cpus = nullptr;
    }
}

static bool stop_workers(void)
{
    atomic_u32_store_explicit(&g_smp.stop, 1, ATOMIC_RELEASE);

    bool clean = true;
    for (u32 i = 0; i < g_smp.total; i++)
    {
        xxc_cpu_t *c = &g_smp.cpus[i];
        if (!c->launched) continue;

        bool done = false;
        for (u32 waited = 0; waited < STOP_WAIT_US; waited += 500)
        {
            if (__uefi_st->BootServices->CheckEvent(c->done) == EFI_SUCCESS) { done = true; break; }
            wait_us(500);
        }
        if (!done) clean = false;
        c->launched = false;
    }
    return clean;
}

bool __uefi_smp_start(void)
{
    u32 s = atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE);
    if (s == SMP_READY) return true;
    if (s == SMP_STARTING || s == SMP_STOPPING || s == SMP_DEAD) return false;
    if (__uefi_smp_on_ap()) return false;

    g_smp.status = (long)EFI_SUCCESS;
    if (!discover()) return false;
    if (g_smp.enabled < 2) { g_smp.status = (long)EFI_NOT_FOUND; return false; }

    atomic_u32_store(&g_smp.state, SMP_STARTING);
    EFI_BOOT_SERVICES *bs = __uefi_st->BootServices;

    g_smp.cpus_pages = ((size_t)g_smp.total * sizeof(xxc_cpu_t) + EFI_PAGE_MASK) >> 12;
    EFI_PHYSICAL_ADDRESS a = 0;
    if (bs->AllocatePages(AllocateAnyPages, EfiLoaderData, g_smp.cpus_pages, &a) != EFI_SUCCESS)
    {
        g_smp.status = (long)EFI_OUT_OF_RESOURCES;
        atomic_u32_store(&g_smp.state, SMP_OFF);
        return false;
    }
    g_smp.cpus = (xxc_cpu_t *)(uintptr_t)a;
    memset(g_smp.cpus, 0, g_smp.cpus_pages << 12);

    a = 0;
    if (bs->AllocatePages(AllocateAnyPages, EfiLoaderData, POOL_PAGES, &a) != EFI_SUCCESS)
    {
        g_smp.status = (long)EFI_OUT_OF_RESOURCES;
        release_memory();
        atomic_u32_store(&g_smp.state, SMP_OFF);
        return false;
    }
    g_pool.base  = (u8 *)(uintptr_t)a;
    g_pool.pages = (u32)POOL_PAGES;
    memset(g_pool.bitmap, 0, sizeof(g_pool.bitmap));
    memset(&g_pool.lock, 0, sizeof(g_pool.lock));
    memset(&g_q, 0, sizeof(g_q));
    memset(&g_con, 0, sizeof(g_con));
    atomic_u32_store(&g_smp.stop, 0);
    atomic_u32_store(&g_smp.outstanding, 0);
    atomic_u32_store(&g_smp.exit_req, 0);
    atomic_u32_store(&g_smp.fatal, 0);
    if (atomic_u32_load(&g_smp.next_tid) == 0) atomic_u32_store(&g_smp.next_tid, 2);
    g_smp.workers = 0;

    for (u32 i = 0; i < g_smp.total; i++)
    {
        xxc_cpu_t *c = &g_smp.cpus[i];
        c->index = i;
        if (i == g_smp.bsp) continue;

        EFI_PROCESSOR_INFORMATION info;
        memset(&info, 0, sizeof(info));
        if (g_smp.mp->GetProcessorInfo(g_smp.mp, i, &info) != EFI_SUCCESS) continue;
        if (!(info.StatusFlag & PROCESSOR_ENABLED_BIT) || (info.StatusFlag & PROCESSOR_AS_BSP_BIT)) continue;

        if (bs->CreateEvent(0, TPL_CALLBACK, nullptr, nullptr, &c->done) != EFI_SUCCESS) continue;

        atomic_u32_store(&c->state, CPU_STARTING);
        EFI_STATUS st = g_smp.mp->StartupThisAP(g_smp.mp, ap_entry, i, c->done, 0, c, nullptr);
        if (st != EFI_SUCCESS)
        {
            bs->CloseEvent(c->done);
            c->done = nullptr;
            atomic_u32_store(&c->state, CPU_NONE);
            g_smp.status = (long)st;
            if (st == EFI_UNSUPPORTED) break;
            continue;
        }
        c->launched = true;
    }

    for (u32 waited = 0; waited < START_WAIT_US; waited += 500)
    {
        bool all = true;
        for (u32 i = 0; i < g_smp.total; i++)
            if (g_smp.cpus[i].launched && atomic_u32_load_explicit(&g_smp.cpus[i].state, ATOMIC_ACQUIRE) == CPU_STARTING)
                all = false;
        if (all) break;
        wait_us(500);
    }
    for (u32 i = 0; i < g_smp.total; i++)
        if (g_smp.cpus[i].launched && atomic_u32_load_explicit(&g_smp.cpus[i].state, ATOMIC_ACQUIRE) >= CPU_IDLE)
            g_smp.workers++;

    if (g_smp.workers == 0)
    {
        if (g_smp.status == (long)EFI_SUCCESS) g_smp.status = (long)EFI_TIMEOUT;
        if (stop_workers()) release_memory();
        else atomic_u32_store(&g_smp.state, SMP_DEAD);
        if (atomic_u32_load(&g_smp.state) != SMP_DEAD) atomic_u32_store(&g_smp.state, SMP_OFF);
        return false;
    }

    atomic_u32_store_explicit(&g_smp.state, SMP_READY, ATOMIC_RELEASE);
    __uefi_smp_hooks_install();
    return true;
}

bool __uefi_smp_submit(struct xxc_thread *t)
{
    if (atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE) != SMP_READY) return false;

    atomic_u32_fetch_add_explicit(&g_smp.outstanding, 1, ATOMIC_ACQ_REL);
    t->next = nullptr;
    sl_lock(&g_q.lock);
    if (g_q.tail != nullptr) g_q.tail->next = t; else g_q.head = t;
    g_q.tail = t;
    sl_unlock(&g_q.lock);
    return true;
}

void __uefi_smp_poll(void)
{
    if (atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE) < SMP_READY) return;

    drain_console();

    if (atomic_u32_load_explicit(&g_smp.fatal, ATOMIC_ACQUIRE))
        __uefi_halt_msg("a worker thread hit a fatal error, system halted");

    u32 req = atomic_u32_load_explicit(&g_smp.exit_req, ATOMIC_ACQUIRE);
    if (req != 0)
    {
        atomic_u32_store(&g_smp.exit_req, 0);
        exit((int)(req - 1));
    }
}

void __uefi_smp_shutdown(void)
{
    u32 s = atomic_u32_load_explicit(&g_smp.state, ATOMIC_ACQUIRE);
    if (s != SMP_READY) return;
    if (__uefi_smp_on_ap()) return;
    atomic_u32_store(&g_smp.state, SMP_STOPPING);

    u64 t0 = __uefi_monotonic_ns();
    u64 next_note = 5000000000ull;
    while (atomic_u32_load_explicit(&g_smp.outstanding, ATOMIC_ACQUIRE) != 0)
    {
        drain_console();
        if (atomic_u32_load_explicit(&g_smp.fatal, ATOMIC_ACQUIRE))
            __uefi_halt_msg("a worker thread hit a fatal error, system halted");
        u64 waited = __uefi_monotonic_ns() - t0;
        if (waited >= next_note)
        {
            static const char msg[] = "exit(): still waiting for worker threads to finish\n";
            __uefi_write_direct(msg, sizeof(msg) - 1, 1);
            next_note += 5000000000ull;
        }
        cpu_relax();
    }
    drain_console();

    bool clean = stop_workers();
    drain_console();
    if (clean)
    {
        release_memory();
        g_smp.workers = 0;
        atomic_u32_store_explicit(&g_smp.state, SMP_OFF, ATOMIC_RELEASE);
    }
    else
    {
        static const char msg[] = "warning: a worker core did not return to firmware\n";
        __uefi_write_direct(msg, sizeof(msg) - 1, 1);
        atomic_u32_store_explicit(&g_smp.state, SMP_DEAD, ATOMIC_RELEASE);
    }
}

static void hook_ap_exit(int status)
{
    atomic_u32_store(&g_smp.exit_req, (u32)status + 1u);
    __uefi_smp_leave();
}

static void hook_ap_fatal(int status)
{
    (void)status;
    ap_say("fatal: _exit() called on a worker thread\n");
    atomic_u32_store(&g_smp.fatal, 1);
    for (;;) cpu_relax();
}

static void hook_ap_alloc_denied(const char *what)
{
    static atomic_u32_t told;
    if (atomic_u32_exchange(&told, 1) == 0)
    {
        ap_say("xxc: ");
        ap_say(what);
        ap_say("() called from a worker thread: the heap is not thread-safe on UEFI yet\n");
    }
}

static const xxc_smp_hooks_t g_hooks = {
    __uefi_smp_on_ap,
    ap_write,
    drain_console,
    __uefi_smp_poll,
    __uefi_smp_shutdown,
    hook_ap_exit,
    hook_ap_fatal,
    hook_ap_alloc_denied,
};

void __uefi_smp_hooks_install(void)
{
    __uefi_smp = &g_hooks;
}