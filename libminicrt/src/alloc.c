// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include <alloc.h>
#include <def.h>
#include <mem.h>

#ifdef __UEFI__
#include <sys_uefi.h>
// for now, APs cannot manage memory
#define XXC_AP_GUARD(what, ret) \
    do { if (__uefi_smp != nullptr && __uefi_smp->on_ap()) { __uefi_smp->ap_alloc_denied(what); return ret; } } while (0)
#else
#define XXC_AP_GUARD(what, ret) do { } while (0)
#endif

#if defined(__UEFI__) || defined(_WIN32) || defined(XXC_RAWSYS)

#if !defined(_WIN32) && !defined(__UEFI__)
#include <xxc_sys.h>
#endif
#define ALLOC_IMPL
#ifdef XXC_LEAK_TRACE
#define ALLOC_CLASSIFIER
#else
#define ALLOC_CLASSIFIER static inline
#endif
#include <sys_alloc.h>

#ifdef XXC_LEAK_TRACE
XXC_NOINLINE void *malloc(size_t size)
{
    XXC_AP_GUARD("malloc", nullptr);
    return __xxc_leak_malloc(size, XXC_RETURN_ADDRESS());
}

XXC_NOINLINE void *calloc(size_t count, size_t size)
{
    XXC_AP_GUARD("calloc", nullptr);
    return __xxc_leak_calloc(count, size, XXC_RETURN_ADDRESS());
}

XXC_NOINLINE void *realloc(void *block, size_t size)
{
    XXC_AP_GUARD("realloc", nullptr);
    return __xxc_leak_realloc(block, size, XXC_RETURN_ADDRESS());
}

XXC_NOINLINE void free(void *block)
{
    XXC_AP_GUARD("free", );
    __xxc_leak_free(block, XXC_RETURN_ADDRESS());
}

XXC_NOINLINE size_t malloc_usable_size(void *block)
{
    XXC_AP_GUARD("malloc_usable_size", 0);
    return __xxc_leak_usable_size(block, XXC_RETURN_ADDRESS());
}
#else
void *malloc(size_t size) 
{
    XXC_AP_GUARD("malloc", nullptr);
    return __xxc_malloc(size);
}

void *calloc(size_t count, size_t size) 
{
    XXC_AP_GUARD("calloc", nullptr);
    return __xxc_calloc(count, size);
}

void *realloc(void *block, size_t size) 
{
    XXC_AP_GUARD("realloc", nullptr);
    return __xxc_realloc(block, size);
}

void free(void *block)
{
    XXC_AP_GUARD("free", );
    __xxc_free(block);
}

size_t malloc_usable_size(void *block)
{
    XXC_AP_GUARD("malloc_usable_size", 0);
    return __xxc_usable_size(block);
}
#endif

#endif /* __UEFI__ / _WIN32 / XXC_RAWSYS */