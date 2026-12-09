// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef STR_H
#define STR_H

#include <def.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

size_t strlen(const char *s);
int strcmp(const char *s1, const char *s2);
char *strdup(const char *s);

#endif