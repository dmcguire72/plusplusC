// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include <leak.h>
#include <def.h>

#ifndef XXC_LEAK_TRACE

bool         leak_enabled(void)                    { return false; }
void         leak_stats(leak_stats_t *out)         { if (out) { out->live_blocks = 0; out->live_bytes = 0; out->peak_bytes = 0; out->total_allocs = 0; out->total_frees = 0; } }
leak_mark_t  leak_mark(void)                       { leak_mark_t m = { 0 }; return m; }
size_t       leak_count_since(leak_mark_t m)       { (void)m; return 0; }
size_t       leak_bytes_since(leak_mark_t m)       { (void)m; return 0; }
size_t       leak_report_since(leak_mark_t m)      { (void)m; return 0; }
size_t       leak_report(void)                     { return 0; }
bool         leak_check(void)                      { return true; }
void         leak_tag(void *p, const char *label)  { (void)p; (void)label; }
void         leak_ignore(void *p)                  { (void)p; }
void         leak_baseline(void)                   { }

#else /* XXC_LEAK_TRACE */

#include <mem.h>
#include <crt_lock.h>
#include <sys_alloc.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <xxc_sys.h>
#endif

#define LK_RZ          16
#define LK_PRE_BYTE    0xFA
#define LK_POST_BYTE   0xFB
#define LK_ALLOC_BYTE  0xCD
#define LK_FREE_BYTE   0xDD
#define LK_MAX_REQUEST (((size_t)-1) >> 2)
#define LK_IGNORE_BIT  ((u64)1 << 63)

#ifndef XXC_LEAK_QUARANTINE
#define XXC_LEAK_QUARANTINE 256
#endif
#ifndef XXC_LEAK_QUARANTINE_BYTES
#define XXC_LEAK_QUARANTINE_BYTES ((size_t)16 << 20)
#endif

#ifndef XXC_LEAK_FILL_MAX
#define XXC_LEAK_FILL_MAX ((size_t)65536)
#endif

#ifndef XXC_LEAK_MAX_SITES
#define XXC_LEAK_MAX_SITES 50
#endif
#define LK_MAX_BAD_REPORTS 16

#define LK_ENV_QUIET 1u
#define LK_ENV_FATAL 2u

typedef struct
{
    void       *ptr;
    size_t      size;
    void       *ra;
    u64         seq;
    const char *tag;
} lk_entry;

typedef struct
{
    void       *ptr;
    size_t      size;
    void       *ra;
    void       *free_ra;
    u64         seq;
    const char *tag;
} lk_qent;

typedef struct { size_t first, last; bool bad; } lk_span;

typedef struct
{
    bool    bad;
    lk_qent q;
    size_t  off;
    const char *where;
} lk_fail;

static crt_lock_t g_lock = CRT_LOCK_INIT;

static lk_entry *g_tab;
static size_t    g_cap;
static size_t    g_count;
static u64       g_seq;
static u64       g_floor;
static u64       g_frees;
static size_t    g_bytes;
static size_t    g_peak;

static lk_qent   g_q[XXC_LEAK_QUARANTINE];
static size_t    g_qhead, g_qcount, g_qbytes;


static void os_err(const char *m, size_t n)
{
#if defined(_WIN32)
    DWORD w;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), m, (DWORD)n, &w, nullptr);

#if defined(_DEBUG) || defined(DEBUG)
    {
        char buf[512];
        while (n > 0)
        {
            size_t len = n < sizeof(buf) - 1 ? n : sizeof(buf) - 1;
            memcpy(buf, m, len);
            buf[len] = '\0';
            OutputDebugStringA(buf);
            m += len;
            n -= len;
        }
    }
#endif

#else
    while (n > 0)
    {
        long r = sys_write(2, m, n);
        if (r <= 0)
            break;
        m += r;
        n -= (size_t)r;
    }
#endif
}


typedef struct { char b[512]; size_t n; } lk_out;

static void o_flush(lk_out *o)
{
    if (o->n)
        os_err(o->b, o->n);
    o->n = 0;
}

static void o_ch(lk_out *o, char c)
{
    if (o->n == sizeof(o->b))
        o_flush(o);
    o->b[o->n++] = c;
}

static void o_str(lk_out *o, const char *s)
{
    while (*s)
        o_ch(o, *s++);
}

static void o_dec(lk_out *o, u64 v)
{
    char t[24];
    int n = 0;
    do { t[n++] = (char)('0' + (int)(v % 10)); v /= 10; } while (v);
    while (n)
        o_ch(o, t[--n]);
}

static void o_hex(lk_out *o, u64 v)
{
    char t[16];
    int n = 0;
    do { t[n++] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v);
    o_str(o, "0x");
    while (n)
        o_ch(o, t[--n]);
}

#if defined(__linux__) || defined(__FreeBSD__)
extern const u8 __ehdr_start[] __attribute__((weak, visibility("hidden")));
extern char     _end[]         __attribute__((weak, visibility("hidden")));
#endif

static void o_site(lk_out *o, const void *ra)
{
    u64 a = (u64)(uintptr_t)ra;
    o_hex(o, a);
    if (ra == nullptr)
        return;
#if defined(__linux__) || defined(__FreeBSD__)
    {
        uintptr_t b = (uintptr_t)__ehdr_start, e = (uintptr_t)_end;
        if (b != 0 && (uintptr_t)ra >= b && (uintptr_t)ra < e)
        {
            u16 etype = *(const u16 *)(__ehdr_start + 16);
            o_str(o, " (exe+");
            o_hex(o, etype == 3 ? a - b : a);
            o_str(o, ")");
        }
    }
#elif defined(_WIN32)
    {
        HMODULE mod = nullptr;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)ra, &mod) && mod != nullptr)
        {
            char path[260];
            const char *name = "exe";
            DWORD n = GetModuleFileNameA(mod, path, (DWORD)sizeof(path));
            if (n > 0 && n < sizeof(path))
            {
                name = path;
                for (DWORD i = 0; i < n; i++)
                    if (path[i] == '\\' || path[i] == '/')
                        name = path + i + 1;
            }
            o_str(o, " (");
            o_str(o, name);
            o_str(o, "+");
            o_hex(o, a - (u64)(uintptr_t)mod);
            o_str(o, ")");
        }
    }
#endif
}

static void o_begin(lk_out *o)       { o_str(o, "xxc-leak: "); }
static void o_end(lk_out *o)         { o_ch(o, '\n'); }
static void o_tag(lk_out *o, const char *tag)
{
    if (tag != nullptr)
    {
        o_str(o, " [");
        o_str(o, tag);
        o_str(o, "]");
    }
}

static XXC_NORETURN void lk_die(void)
{
    __NORETURN__ // GCOV_EXCL_LINE
}

#if defined(_WIN32)

static const char *lk_fill_hint(u64 a)
{
    static const struct { u8 byte; const char *what; } k[] = {
        { LK_FREE_BYTE,  "freed memory (use after free)" },
        { LK_ALLOC_BYTE, "uninitialised heap memory (read before write)" },
        { LK_PRE_BYTE,   "a redzone (buffer underflow)" },
        { LK_POST_BYTE,  "a redzone (buffer overflow)" },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++)
    {
        u64 p64 = (u64)k[i].byte * 0x0101010101010101ull;
        u64 p32 = (u64)k[i].byte * 0x01010101ull;
        if ((a & ~(u64)0xFFF) == (p64 & ~(u64)0xFFF) || (a & ~(u64)0xFFF) == (p32 & ~(u64)0xFFF))
            return k[i].what;
    }
    return nullptr;
}

static LONG CALLBACK lk_veh(PEXCEPTION_POINTERS ep)
{
    const EXCEPTION_RECORD *r = ep->ExceptionRecord;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
    {
        lk_out o = { {0}, 0 };
        u64 addr = (u64)r->ExceptionInformation[1];
        ULONG_PTR kind = r->ExceptionInformation[0];
        const char *hint = lk_fill_hint(addr);

        o_begin(&o); o_str(&o, "access violation ");
        o_str(&o, kind == 1 ? "writing" : kind == 8 ? "executing" : "reading");
        o_str(&o, " address "); o_hex(&o, addr);
        o_str(&o, " on thread "); o_dec(&o, GetCurrentThreadId()); o_end(&o);
        o_begin(&o); o_str(&o, "  faulting instruction at "); o_site(&o, r->ExceptionAddress); o_end(&o);
        if (hint != nullptr)
        {
            o_begin(&o); o_str(&o, "  the address looks like a pointer read out of ");
            o_str(&o, hint); o_end(&o);
        }
        o_flush(&o);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static volatile LONG g_veh_installed;

static void lk_install_veh(void)
{
    if (InterlockedCompareExchange(&g_veh_installed, 1, 0) == 0)
        AddVectoredExceptionHandler(1, lk_veh);
}

#endif /* _WIN32 */

static void err_block_info(lk_out *o, size_t size, const char *tag, const void *ra, u64 seq)
{
    o_begin(o); o_str(o, "  block is ");
    o_dec(o, size); o_str(o, " byte(s)");
    o_tag(o, tag);
    o_str(o, ", allocation #"); o_dec(o, seq & ~LK_IGNORE_BIT);
    o_str(o, ", allocated from "); o_site(o, ra); o_end(o);
}

static XXC_NORETURN void err_bad_pointer(const char *fn, void *p, const lk_qent *q, const void *call_ra)
{
    lk_out o = { {0}, 0 };
    bool is_free = fn[0] == 'f';

    o_begin(&o);
    if (q != nullptr && is_free)
        o_str(&o, "ERROR: double free of ");
    else if (q != nullptr)
        o_str(&o, "ERROR: use of freed block in ");
    else
        o_str(&o, "ERROR: invalid pointer passed to ");
    if (q != nullptr && is_free) { o_hex(&o, (u64)(uintptr_t)p); }
    else if (q != nullptr)       { o_str(&o, fn); o_str(&o, "(): "); o_hex(&o, (u64)(uintptr_t)p); }
    else                         { o_str(&o, fn); o_str(&o, "(): "); o_hex(&o, (u64)(uintptr_t)p);
                                   o_str(&o, " (not a live block returned by malloc)"); }
    o_end(&o);

    o_begin(&o); o_str(&o, "  "); o_str(&o, fn); o_str(&o, "() called from "); o_site(&o, call_ra); o_end(&o);
    if (q != nullptr)
    {
        o_begin(&o); o_str(&o, "  block was first freed from "); o_site(&o, q->free_ra); o_end(&o);
        err_block_info(&o, q->size, q->tag, q->ra, q->seq);
    }
    o_flush(&o);
    lk_die();
}

static void zone_text(lk_out *o, const lk_span *pre, const lk_span *post, size_t size)
{
    (void)size;
    if (post->bad)
    {
        o_begin(o); o_str(o, "  heap buffer overflow: byte(s) +");
        o_dec(o, post->first); o_str(o, "..+"); o_dec(o, post->last);
        o_str(o, " past the end of the block were modified"); o_end(o);
    }
    if (pre->bad)
    {
        o_begin(o); o_str(o, "  heap buffer underflow: byte(s) -");
        o_dec(o, (u64)LK_RZ - pre->first); o_str(o, "..-"); o_dec(o, (u64)LK_RZ - pre->last);
        o_str(o, " before the start of the block were modified"); o_end(o);
    }
}

static void err_zone(const lk_entry *e, const lk_span *pre, const lk_span *post, const char *when, const void *call_ra)
{
    lk_out o = { {0}, 0 };
    o_begin(&o); o_str(&o, "ERROR: redzone of block ");
    o_hex(&o, (u64)(uintptr_t)e->ptr); o_str(&o, " corrupted (detected by ");
    o_str(&o, when); o_str(&o, ")"); o_end(&o);
    if (call_ra != nullptr)
    {
        o_begin(&o); o_str(&o, "  detected from "); o_site(&o, call_ra); o_end(&o);
    }
    zone_text(&o, pre, post, e->size);
    err_block_info(&o, e->size, e->tag, e->ra, e->seq);
    o_flush(&o);
}

static void err_fail(const lk_fail *f, const char *when)
{
    lk_out o = { {0}, 0 };
    o_begin(&o); o_str(&o, "ERROR: write to freed block ");
    o_hex(&o, (u64)(uintptr_t)f->q.ptr); o_str(&o, " (detected by ");
    o_str(&o, when); o_str(&o, ")"); o_end(&o);
    o_begin(&o); o_str(&o, "  first modified byte: ");
    o_str(&o, f->where); o_str(&o, " +"); o_dec(&o, f->off); o_end(&o);
    o_begin(&o); o_str(&o, "  block was freed from "); o_site(&o, f->q.free_ra); o_end(&o);
    err_block_info(&o, f->q.size, f->q.tag, f->q.ra, f->q.seq);
    o_flush(&o);
}

static void zone_check(const u8 *p, u8 pat, lk_span *s)
{
    s->bad = false; s->first = s->last = 0;
    for (size_t i = 0; i < LK_RZ; i++)
    {
        if (p[i] != pat)
        {
            if (!s->bad) s->first = i;
            s->last = i;
            s->bad = true;
        }
    }
}

static bool redzones_ok(const void *user, size_t size, lk_span *pre, lk_span *post)
{
    const u8 *u = (const u8 *)user;
    zone_check(u - LK_RZ, LK_PRE_BYTE, pre);
    zone_check(u + size, LK_POST_BYTE, post);
    return !pre->bad && !post->bad;
}

static void q_verify(const lk_qent *q, lk_fail *f)
{
    const u8 *u = (const u8 *)q->ptr;
    size_t n = q->size < XXC_LEAK_FILL_MAX ? q->size : XXC_LEAK_FILL_MAX;
    lk_span pre, post;

    f->bad = false;
    redzones_ok(u, q->size, &pre, &post);
    if (pre.bad)  { f->bad = true; f->where = "before the block, offset"; f->off = LK_RZ - pre.first; }
    else if (post.bad) { f->bad = true; f->where = "past the end of the block, offset"; f->off = post.first; }
    else
    {
        for (size_t i = 0; i < n; i++)
        {
            if (u[i] != LK_FREE_BYTE)
            {
                f->bad = true; f->where = "inside the block, offset"; f->off = i;
                break;
            }
        }
    }
    if (f->bad)
        f->q = *q;
}

static inline size_t hash_ptr(const void *p)
{
    u64 h = ((u64)(uintptr_t)p >> 4) * 0x9E3779B97F4A7C15ull;
    return (size_t)(h >> 32);
}

static lk_entry *tab_find(const void *p)
{
    if (g_cap == 0)
        return nullptr;
    size_t mask = g_cap - 1;
    for (size_t i = hash_ptr(p) & mask; g_tab[i].ptr != nullptr; i = (i + 1) & mask)
    {
        if (g_tab[i].ptr == p)
            return &g_tab[i];
    }
    return nullptr;
}

static void tab_put(lk_entry *tab, size_t cap, const lk_entry *e)
{
    size_t mask = cap - 1;
    size_t i = hash_ptr(e->ptr) & mask;
    while (tab[i].ptr != nullptr)
        i = (i + 1) & mask;
    tab[i] = *e;
}

static bool tab_reserve_locked(void)
{
    if ((g_count + 1) * 2 <= g_cap)
        return true;

    size_t ncap = g_cap ? g_cap * 2 : 1024;
    lk_entry *nt = (lk_entry *)__xxc_calloc(ncap, sizeof(lk_entry));
    if (nt == nullptr)
        return false;
    for (size_t i = 0; i < g_cap; i++)
    {
        if (g_tab[i].ptr != nullptr)
            tab_put(nt, ncap, &g_tab[i]);
    }
    if (g_tab != nullptr)
        __xxc_free(g_tab);
    g_tab = nt;
    g_cap = ncap;
    return true;
}

static void tab_remove_locked(lk_entry *e)
{
    size_t mask = g_cap - 1;
    size_t i = (size_t)(e - g_tab), j = i;

    g_tab[i].ptr = nullptr;
    for (;;)
    {
        j = (j + 1) & mask;
        if (g_tab[j].ptr == nullptr)
            break;
        size_t k = hash_ptr(g_tab[j].ptr) & mask;
        bool stays = (i <= j) ? (i < k && k <= j) : (i < k || k <= j);
        if (stays)
            continue;
        g_tab[i] = g_tab[j];
        g_tab[j].ptr = nullptr;
        i = j;
    }
    g_count--;
}

static bool q_find_locked(const void *p, lk_qent *out)
{
    for (size_t n = g_qcount; n > 0; n--)
    {
        const lk_qent *q = &g_q[(g_qhead + n - 1) % XXC_LEAK_QUARANTINE];
        if (q->ptr == p)
        {
            *out = *q;
            return true;
        }
    }
    return false;
}

static void q_evict_locked(lk_fail *f)
{
    lk_qent *q = &g_q[g_qhead];
    lk_fail cur = { false, {0}, 0, nullptr };

    q_verify(q, &cur);
    if (cur.bad && !f->bad)
        *f = cur;
    __xxc_free((u8 *)q->ptr - LK_RZ);
    g_qbytes -= q->size;
    g_qhead = (g_qhead + 1) % XXC_LEAK_QUARANTINE;
    g_qcount--;
}

static void q_push_locked(const lk_qent *q, lk_fail *f)
{
    if (q->size > XXC_LEAK_QUARANTINE_BYTES)
    {
        __xxc_free((u8 *)q->ptr - LK_RZ);
        return;
    }
    while (g_qcount > 0 && (g_qcount == XXC_LEAK_QUARANTINE || g_qbytes + q->size > XXC_LEAK_QUARANTINE_BYTES))
        q_evict_locked(f);

    g_q[(g_qhead + g_qcount) % XXC_LEAK_QUARANTINE] = *q;
    g_qcount++;
    g_qbytes += q->size;
}

static void *lk_alloc(size_t size, void *ra, bool zero, const char *tag, u64 flags)
{
    if (size > LK_MAX_REQUEST)
        return nullptr;
#if defined(_WIN32)
    if (XXC_UNLIKELY(!g_veh_installed))
        lk_install_veh();
#endif

    u8 *raw = (u8 *)__xxc_malloc(size + 2 * LK_RZ);
    if (raw == nullptr)
        return nullptr;

    u8 *user = raw + LK_RZ;
    memset(raw, LK_PRE_BYTE, LK_RZ);
    memset(user + size, LK_POST_BYTE, LK_RZ);
    if (zero)
        memset(user, 0, size);
    else
        memset(user, LK_ALLOC_BYTE, size < XXC_LEAK_FILL_MAX ? size : XXC_LEAK_FILL_MAX);

    __crt_lock_acquire(&g_lock);
    if (!tab_reserve_locked())
    {
        __crt_lock_release(&g_lock);
        __xxc_free(raw);
        return nullptr;
    }
    lk_entry e = { user, size, ra, (++g_seq) | flags, tag };
    tab_put(g_tab, g_cap, &e);
    g_count++;
    g_bytes += size;
    if (g_bytes > g_peak)
        g_peak = g_bytes;
    __crt_lock_release(&g_lock);
    return user;
}

static void lk_free(void *p, void *ra, const char *fn)
{
    lk_fail f = { false, {0}, 0, nullptr };
    lk_span pre, post;
    lk_qent q;
    lk_entry e;

    __crt_lock_acquire(&g_lock);
    lk_entry *ent = tab_find(p);
    if (ent == nullptr)
    {
        bool freed = q_find_locked(p, &q);
        __crt_lock_release(&g_lock);
        err_bad_pointer(fn, p, freed ? &q : nullptr, ra);
    }

    e = *ent;
    bool ok = redzones_ok(p, e.size, &pre, &post);
    tab_remove_locked(ent);
    g_bytes -= e.size;
    g_frees++;
    if (ok)
    {
        memset(p, LK_FREE_BYTE, e.size < XXC_LEAK_FILL_MAX ? e.size : XXC_LEAK_FILL_MAX);
        lk_qent nq = { e.ptr, e.size, e.ra, ra, e.seq, e.tag };
        q_push_locked(&nq, &f);
    }
    __crt_lock_release(&g_lock);

    if (!ok)
    {
        err_zone(&e, &pre, &post, fn, ra);
        lk_die();
    }
    if (f.bad)
    {
        err_fail(&f, "quarantine eviction");
        lk_die();
    }
}

void *__xxc_leak_malloc(size_t size, void *ra)
{
    return lk_alloc(size, ra, false, nullptr, 0);
}

void *__xxc_leak_calloc(size_t count, size_t size, void *ra)
{
    size_t total = count * size;
    if (count != 0 && total / count != size)
        return nullptr;
    return lk_alloc(total, ra, true, nullptr, 0);
}

void __xxc_leak_free(void *p, void *ra)
{
    if (p == nullptr)
        return;
    lk_free(p, ra, "free");
}

size_t __xxc_leak_usable_size(void *p, void *ra)
{
    lk_qent q;
    size_t size = 0;

    if (p == nullptr)
        return 0;
    __crt_lock_acquire(&g_lock);
    lk_entry *ent = tab_find(p);
    if (ent != nullptr)
        size = ent->size;
    bool freed = ent == nullptr && q_find_locked(p, &q);
    __crt_lock_release(&g_lock);
    if (ent == nullptr)
        err_bad_pointer("malloc_usable_size", p, freed ? &q : nullptr, ra);
    return size;
}

void *__xxc_leak_realloc(void *p, size_t size, void *ra)
{
    lk_qent q;

    if (p == nullptr)
        return lk_alloc(size, ra, false, nullptr, 0);
    if (size == 0)
    {
        lk_free(p, ra, "realloc");
        return nullptr;
    }

    __crt_lock_acquire(&g_lock);
    lk_entry *ent = tab_find(p);
    size_t old = 0;
    const char *tag = nullptr;
    u64 flags = 0;
    if (ent != nullptr)
    {
        old = ent->size;
        tag = ent->tag;
        flags = ent->seq & LK_IGNORE_BIT;
    }
    bool freed = ent == nullptr && q_find_locked(p, &q);
    __crt_lock_release(&g_lock);
    if (ent == nullptr)
        err_bad_pointer("realloc", p, freed ? &q : nullptr, ra);

    void *n = lk_alloc(size, ra, false, tag, flags);
    if (n == nullptr)
        return nullptr;
    memcpy(n, p, old < size ? old : size);
    lk_free(p, ra, "realloc");
    return n;
}

void __xxc_leak_fork_prepare(void) { __crt_lock_acquire(&g_lock); }
void __xxc_leak_fork_release(void) { __crt_lock_release(&g_lock); }

void __xxc_leak_fork_child(void)     { g_floor = g_seq; }

bool leak_enabled(void)
{
    return true;
}

void leak_stats(leak_stats_t *out)
{
    if (out == nullptr)
        return;
    __crt_lock_acquire(&g_lock);
    out->live_blocks  = g_count;
    out->live_bytes   = g_bytes;
    out->peak_bytes   = g_peak;
    out->total_allocs = g_seq;
    out->total_frees  = g_frees;
    __crt_lock_release(&g_lock);
}

leak_mark_t leak_mark(void)
{
    leak_mark_t m;
    __crt_lock_acquire(&g_lock);
    m.seq = g_seq;
    __crt_lock_release(&g_lock);
    return m;
}

void leak_tag(void *p, const char *label)
{
    if (p == nullptr)
        return;
    __crt_lock_acquire(&g_lock);
    lk_entry *e = tab_find(p);
    if (e != nullptr)
        e->tag = label;
    __crt_lock_release(&g_lock);
}

void leak_ignore(void *p)
{
    if (p == nullptr)
        return;
    __crt_lock_acquire(&g_lock);
    lk_entry *e = tab_find(p);
    if (e != nullptr)
        e->seq |= LK_IGNORE_BIT;
    __crt_lock_release(&g_lock);
}

void leak_baseline(void)
{
    __crt_lock_acquire(&g_lock);
    g_floor = g_seq;
    __crt_lock_release(&g_lock);
}

static inline bool lk_counted(const lk_entry *e, u64 floor)
{
    return !(e->seq & LK_IGNORE_BIT) && e->seq > floor;
}

static u64 lk_floor(leak_mark_t m)
{
    return m.seq > g_floor ? m.seq : g_floor;
}

size_t leak_count_since(leak_mark_t m)
{
    size_t n = 0;
    __crt_lock_acquire(&g_lock);
    u64 fl = lk_floor(m);
    for (size_t i = 0; i < g_cap; i++)
        if (g_tab[i].ptr != nullptr && lk_counted(&g_tab[i], fl))
            n++;
    __crt_lock_release(&g_lock);
    return n;
}

size_t leak_bytes_since(leak_mark_t m)
{
    size_t n = 0;
    __crt_lock_acquire(&g_lock);
    u64 fl = lk_floor(m);
    for (size_t i = 0; i < g_cap; i++)
        if (g_tab[i].ptr != nullptr && lk_counted(&g_tab[i], fl))
            n += g_tab[i].size;
    __crt_lock_release(&g_lock);
    return n;
}

typedef struct
{
    void       *ra;
    const char *tag;
    size_t      count;
    size_t      bytes;
    void       *first_ptr;
    size_t      first_size;
    u64         first_seq;
} lk_group;

typedef int (*lk_cmp_fn)(const void *, const void *);

static void lk_sort(void *base, size_t n, size_t sz, lk_cmp_fn cmp)
{
    u8 tmp[64];
    u8 *b = (u8 *)base;
    size_t gap = 1;

    if (sz > sizeof(tmp))
        return;
    while (gap < n / 3)
        gap = gap * 3 + 1;
    for (; gap > 0; gap /= 3)
    {
        for (size_t i = gap; i < n; i++)
        {
            memcpy(tmp, b + i * sz, sz);
            size_t j = i;
            while (j >= gap && cmp(b + (j - gap) * sz, tmp) > 0)
            {
                memcpy(b + j * sz, b + (j - gap) * sz, sz);
                j -= gap;
            }
            memcpy(b + j * sz, tmp, sz);
        }
    }
}

static int lk_cmp_site(const void *pa, const void *pb)
{
    const lk_entry *a = (const lk_entry *)pa, *b = (const lk_entry *)pb;
    if (a->ra != b->ra)     return (uintptr_t)a->ra < (uintptr_t)b->ra ? -1 : 1;
    if (a->tag != b->tag)   return (uintptr_t)a->tag < (uintptr_t)b->tag ? -1 : 1;
    if (a->seq != b->seq)   return a->seq < b->seq ? -1 : 1;
    return 0;
}

static int lk_cmp_group(const void *pa, const void *pb)
{
    const lk_group *a = (const lk_group *)pa, *b = (const lk_group *)pb;
    if (a->bytes != b->bytes) return a->bytes > b->bytes ? -1 : 1;
    if (a->count != b->count) return a->count > b->count ? -1 : 1;
    return 0;
}

size_t leak_report_since(leak_mark_t m)
{
    size_t n = leak_count_since(m);
    lk_out o = { {0}, 0 };

    if (n == 0)
        return 0;

    lk_entry *arr = (lk_entry *)__xxc_malloc(n * sizeof(lk_entry));
    lk_group *grp = (lk_group *)__xxc_malloc(n * sizeof(lk_group));
    if (arr == nullptr || grp == nullptr)
    {
        if (arr) __xxc_free(arr);
        if (grp) __xxc_free(grp);
        o_begin(&o); o_dec(&o, n); o_str(&o, " leaked block(s) (out of memory building the report)"); o_end(&o);
        o_flush(&o);
        return n;
    }

    size_t cnt = 0;
    __crt_lock_acquire(&g_lock);
    u64 fl = lk_floor(m);
    for (size_t i = 0; i < g_cap && cnt < n; i++)
        if (g_tab[i].ptr != nullptr && lk_counted(&g_tab[i], fl))
            arr[cnt++] = g_tab[i];
    __crt_lock_release(&g_lock);

    lk_sort(arr, cnt, sizeof(lk_entry), lk_cmp_site);

    size_t ng = 0, total_bytes = 0;
    for (size_t i = 0; i < cnt; i++)
    {
        total_bytes += arr[i].size;
        if (ng == 0 || grp[ng - 1].ra != arr[i].ra || grp[ng - 1].tag != arr[i].tag)
        {
            lk_group g = { arr[i].ra, arr[i].tag, 0, 0, arr[i].ptr, arr[i].size, arr[i].seq };
            grp[ng++] = g;
        }
        grp[ng - 1].count++;
        grp[ng - 1].bytes += arr[i].size;
    }
    lk_sort(grp, ng, sizeof(lk_group), lk_cmp_group);

    o_begin(&o); o_str(&o, "memory leaks detected:"); o_end(&o);
    for (size_t i = 0; i < ng && i < XXC_LEAK_MAX_SITES; i++)
    {
        o_begin(&o); o_str(&o, "  ");
        o_dec(&o, grp[i].bytes); o_str(&o, " byte(s) in ");
        o_dec(&o, grp[i].count); o_str(&o, " block(s)");
        o_tag(&o, grp[i].tag);
        o_str(&o, " allocated from "); o_site(&o, grp[i].ra); o_end(&o);

        o_begin(&o); o_str(&o, "    first: block ");
        o_hex(&o, (u64)(uintptr_t)grp[i].first_ptr); o_str(&o, ", ");
        o_dec(&o, grp[i].first_size); o_str(&o, " byte(s), allocation #");
        o_dec(&o, grp[i].first_seq); o_end(&o);
    }
    if (ng > XXC_LEAK_MAX_SITES)
    {
        o_begin(&o); o_str(&o, "  ... and "); o_dec(&o, ng - XXC_LEAK_MAX_SITES);
        o_str(&o, " more site(s)"); o_end(&o);
    }
    o_begin(&o); o_str(&o, "LEAK SUMMARY: ");
    o_dec(&o, cnt); o_str(&o, " block(s), ");
    o_dec(&o, total_bytes); o_str(&o, " byte(s) in ");
    o_dec(&o, ng); o_str(&o, " site(s)"); o_end(&o);
    o_flush(&o);

    __xxc_free(grp);
    __xxc_free(arr);
    return cnt;
}

size_t leak_report(void)
{
    leak_mark_t m = { 0 };
    return leak_report_since(m);
}

bool leak_check(void)
{
    bool ok = true;
    unsigned reports = 0;

    __crt_lock_acquire(&g_lock);
    for (size_t i = 0; i < g_cap; i++)
    {
        lk_span pre, post;
        if (g_tab[i].ptr == nullptr)
            continue;
        if (!redzones_ok(g_tab[i].ptr, g_tab[i].size, &pre, &post))
        {
            ok = false;
            if (reports++ < LK_MAX_BAD_REPORTS)
                err_zone(&g_tab[i], &pre, &post, "leak_check", nullptr);
        }
    }
    for (size_t n = 0; n < g_qcount; n++)
    {
        lk_fail f = { false, {0}, 0, nullptr };
        q_verify(&g_q[(g_qhead + n) % XXC_LEAK_QUARANTINE], &f);
        if (f.bad)
        {
            ok = false;
            if (reports++ < LK_MAX_BAD_REPORTS)
                err_fail(&f, "leak_check");
        }
    }
    __crt_lock_release(&g_lock);
    return ok;
}

static u32 lk_env_flags(void)
{
    const char *v = nullptr;
    u32 flags = 0;

#if defined(_WIN32)
    char buf[64];
    DWORD len = GetEnvironmentVariableA("XXC_LEAK", buf, sizeof(buf));
    if (len > 0 && len < sizeof(buf))
        v = buf;
#else
    for (char **e = __xxc_environ; e != nullptr && *e != nullptr; e++)
    {
        const char *s = *e, *k = "XXC_LEAK=";
        size_t i = 0;
        while (k[i] && s[i] == k[i])
            i++;
        if (k[i] == '\0')
        {
            v = s + i;
            break;
        }
    }
#endif
    if (v == nullptr)
        return 0;

    while (*v)
    {
        const char *t = v;
        size_t len = 0;
        while (t[len] && t[len] != ',')
            len++;
        if (len == 5 && memcmp(t, "quiet", 5) == 0) flags |= LK_ENV_QUIET;
        if (len == 5 && memcmp(t, "fatal", 5) == 0) flags |= LK_ENV_FATAL;
        v = t + len + (t[len] == ',' ? 1 : 0);
    }
    return flags;
}

int __xxc_leak_exit(int status)
{
    u32 flags = lk_env_flags();
    bool intact = leak_check();
    size_t leaks;

    if (flags & LK_ENV_QUIET)
        leaks = leak_count_since((leak_mark_t){ 0 });
    else
        leaks = leak_report();

    if ((leaks != 0 || !intact) && (flags & LK_ENV_FATAL) && status == 0)
        status = XXC_LEAK_EXIT_CODE;
    return status;
}

#endif /* XXC_LEAK_TRACE */
