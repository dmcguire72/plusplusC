// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef CLOCK_H
#define CLOCK_H

#include <def.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

u64 clock_monotonic_ns(void);
u64 clock_monotonic_ms(void);
u64 clock_realtime_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_H */
