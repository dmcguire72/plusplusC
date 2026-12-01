// ++C C Runtime Library (libminicrt) | Platform (Linux/FreeBSD)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef SYS_ALLOC_H
#define SYS_ALLOC_H

#include <def.h>
#if defined(__UEFI__)
#include "sys_uefi.h"
#elif !defined(_WIN32)
#include "xxc_sys.h"
#endif

#ifndef ALLOC_IMPL
void  *__xxc_malloc(size_t size);
void  *__xxc_calloc(size_t count, size_t size);
void  *__xxc_realloc(void* ptr, size_t size);
void   __xxc_free(void* ptr);
size_t __xxc_usable_size(void* ptr);
#endif

#ifdef XXC_LEAK_TRACE
void  *__xxc_leak_malloc(size_t size, void *ra);
void  *__xxc_leak_calloc(size_t count, size_t size, void *ra);
void  *__xxc_leak_realloc(void *ptr, size_t size, void *ra);
void   __xxc_leak_free(void *ptr, void *ra);
size_t __xxc_leak_usable_size(void *ptr, void *ra);
void   __xxc_leak_fork_prepare(void);
void   __xxc_leak_fork_release(void);
void   __xxc_leak_fork_child(void);
int    __xxc_leak_exit(int status);
#endif

void   __xxc_heap_thread_exit(void);
#if !defined(_WIN32) && !defined(__UEFI__)
void   __xxc_heap_fork_prepare(void);
void   __xxc_heap_fork_release(void);
#endif

#ifdef ALLOC_IMPL
#include "shared/alloc.c"
#endif

#endif /* SYS_ALLOC_H */
