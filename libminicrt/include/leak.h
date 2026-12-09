// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef LEAK_H
#define LEAK_H

#include <def.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

#if defined(XXC_LEAK_TRACE) && defined(__UEFI__)
#error "XXC_LEAK_TRACE is not supported on UEFI"
#endif

#ifndef XXC_LEAK_EXIT_CODE
#define XXC_LEAK_EXIT_CODE 77
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct leak_mark
{
    u64 seq;
} leak_mark_t;

typedef struct leak_stats
{
    size_t live_blocks;
    size_t live_bytes;
    size_t peak_bytes;
    u64    total_allocs;
    u64    total_frees;
} leak_stats_t;

bool leak_enabled(void);
void leak_stats(leak_stats_t *out);
leak_mark_t leak_mark(void);

size_t leak_count_since(leak_mark_t m);
size_t leak_bytes_since(leak_mark_t m);

size_t leak_report_since(leak_mark_t m);
size_t leak_report(void);

bool leak_check(void);
void leak_tag(void *p, const char *label);
void leak_ignore(void *p);
void leak_baseline(void);

#ifdef __cplusplus
}
#endif

#ifdef XXC_LEAK_TRACE
    #define XXC_LEAK_TAG(p, label) leak_tag((p), (label))
    #define XXC_LEAK_IGNORE(p)     leak_ignore((p))
#else
    #define XXC_LEAK_TAG(p, label) ((void)0)
    #define XXC_LEAK_IGNORE(p)     ((void)0)
#endif

#endif /* LEAK_H */
