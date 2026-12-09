// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef PATH_H
#define PATH_H

#include <def.h>
#include <dstr.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

char *getcwd(char *buf, size_t size);
int chdir(const char *path);
bool path_getcwd(dstr_t *out);

#endif /* PATH_H */
