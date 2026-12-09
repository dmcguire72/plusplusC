// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef DEF_H
#define DEF_H

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

#if defined(__linux__) || defined(__FreeBSD__)
    #define XXC_RAWSYS 1
#endif

#define XXC_STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)

#if defined(__GNUC__) || defined(__clang__)
    #define XXC_LIKELY(x)    __builtin_expect(!!(x), 1)
    #define XXC_UNLIKELY(x)  __builtin_expect(!!(x), 0)
    #define XXC_NOINLINE     __attribute__((noinline))
    #define XXC_NORETURN     __attribute__((noreturn))
    #define XXC_UNUSED       __attribute__((unused))
    #define XXC_LABEL_UNUSED __attribute__((unused))
    #define XXC_USED         __attribute__((used))
    #define XXC_PRINTF_VALIDATE(fmt, args) __attribute__((format(printf, fmt, args)))
#elif defined(_MSC_VER)
    #define XXC_LIKELY(x)   (x)
    #define XXC_UNLIKELY(x) (x)
    #define XXC_NOINLINE     __declspec(noinline)
    #define XXC_NORETURN     __declspec(noreturn)
    #define XXC_UNUSED
    #define XXC_LABEL_UNUSED
    #define XXC_USED
    #define XXC_PRINTF_VALIDATE(fmt, args)
    #ifndef _ACRTIMP
        // fix <intrin.h>/<malloc.h> from msft headers re-declaring alloc funcs as dllimport
        #define _ACRTIMP
    #endif
#else
    #define XXC_LIKELY(x)   (x)
    #define XXC_UNLIKELY(x) (x)
    #define XXC_NOINLINE
    #define XXC_NORETURN
    #define XXC_UNUSED
    #define XXC_LABEL_UNUSED
    #define XXC_USED
    #define XXC_PRINTF_VALIDATE(fmt, args)
#endif

#if defined(_MSC_VER) && !defined(__clang__)
    #include <intrin.h>
    #define XXC_TRAP() __fastfail(7)
#else
    #define XXC_TRAP() __builtin_trap()
#endif

#if defined(THREAD_H)
#define XXC_PARK() for (;;) thread_sleep_ms(1000);
#else
#define XXC_PARK() while (1) (void)0
#endif

#ifdef __UEFI__
#define __NORETURN__ XXC_PARK();
#else
#define __NORETURN__ XXC_TRAP(); XXC_PARK();
#endif

#if defined(_MSC_VER) && !defined(__clang__)
    #pragma intrinsic(_ReturnAddress)
    #define XXC_RETURN_ADDRESS() _ReturnAddress()
#else
    #define XXC_RETURN_ADDRESS() __builtin_return_address(0)
#endif

#if defined(__has_attribute)
    #if __has_attribute(no_stack_protector)
        #define XXC_NO_SSP __attribute__((no_stack_protector))
    #endif
#endif
#if !defined(XXC_NO_SSP) && defined(__GNUC__) && !defined(__clang__)
    #define XXC_NO_SSP __attribute__((optimize("no-stack-protector")))
#endif
#ifndef XXC_NO_SSP
    #define XXC_NO_SSP
#endif

#if defined(__clang__) && defined(__has_attribute)
    #if __has_attribute(no_stack_protector)
        #define XXC_NO_SSP_BEGIN _Pragma("clang attribute push (__attribute__((no_stack_protector)), apply_to = function)")
        #define XXC_NO_SSP_END   _Pragma("clang attribute pop")
    #endif
#elif defined(__GNUC__) && !defined(__clang__)
    #define XXC_NO_SSP_BEGIN _Pragma("GCC push_options") _Pragma("GCC optimize (\"no-stack-protector\")")
    #define XXC_NO_SSP_END   _Pragma("GCC pop_options")
#endif
#ifndef XXC_NO_SSP_BEGIN
    #define XXC_NO_SSP_BEGIN
    #define XXC_NO_SSP_END
#endif

#if defined(_WIN32)
    #if defined(XXC_BUILDING_SHARED_LIB)
        #define XXC_DYN_EXPORT __declspec(dllexport)
        #define XXC_DYN_IMPORT
    #elif defined(XXC_USING_SHARED_LIB)
        #define XXC_DYN_EXPORT
        #define XXC_DYN_IMPORT __declspec(dllimport)
    #else
        #define XXC_DYN_EXPORT
        #define XXC_DYN_IMPORT
    #endif
#else
    #define XXC_DYN_EXPORT
    #define XXC_DYN_IMPORT
#endif

#define XXC_CACHELINE 64

// msvc has no c23 bool/true/false/nullptr keyword for some wierd reason
#if !defined(__cplusplus) && (!defined(__STDC_VERSION__) || __STDC_VERSION__ <= 201710L || (defined(_MSC_VER) && !defined(__clang__)))
    #if defined(_MSC_VER) && !defined(__clang__)
        #ifndef bool
            typedef _Bool bool;
        #endif
    #else
        #ifndef bool
            typedef int bool;
        #endif
    #endif
    #ifndef nullptr
        #define nullptr ((void *)0)
    #endif
    #ifndef true
        #define true 1
    #endif
    #ifndef false
        #define false 0
    #endif
#endif

#if defined(__clang__) || defined(__GNUC__)
    typedef __builtin_va_list va_list;
    #define va_start(ap, param) __builtin_va_start(ap, param)
    #define va_end(ap)          __builtin_va_end(ap)
    #define va_arg(ap, type)    __builtin_va_arg(ap, type)
    #define va_copy(dest, src)  __builtin_va_copy(dest, src)

    typedef __SIZE_TYPE__ size_t;
    // https://gcc.gnu.org/pipermail/gcc-patches/2010-May/284453.html, 
    // https://awesomekling.github.io/How-SerenityOS-declares-ssize_t/
    #define unsigned signed
    typedef __SIZE_TYPE__ ssize_t;
    #undef unsigned

    typedef __PTRDIFF_TYPE__ ptrdiff_t;

    typedef __INT8_TYPE__   int8_t;
    typedef __UINT8_TYPE__  uint8_t;
    typedef __INT16_TYPE__  int16_t;
    typedef __UINT16_TYPE__ uint16_t;
    typedef __INT32_TYPE__  int32_t;
    typedef __UINT32_TYPE__ uint32_t;
    typedef __INT64_TYPE__  int64_t;
    typedef __UINT64_TYPE__ uint64_t;

    typedef __INT8_TYPE__   i8;
    typedef __UINT8_TYPE__  u8;
    typedef __INT16_TYPE__  i16;
    typedef __UINT16_TYPE__ u16;
    typedef __INT32_TYPE__  i32;
    typedef __UINT32_TYPE__ u32;
    typedef __INT64_TYPE__  i64;
    typedef __UINT64_TYPE__ u64;
    
    typedef __INTPTR_TYPE__  intptr_t;
    typedef __UINTPTR_TYPE__ uintptr_t;

    typedef __INTMAX_TYPE__  intmax_t;
    typedef __UINTMAX_TYPE__ uintmax_t;
#elif defined(_MSC_VER)
    #include <stdarg.h>

    typedef signed char        int8_t;
    typedef unsigned char      uint8_t;
    typedef short              int16_t;
    typedef unsigned short     uint16_t;
    typedef int                int32_t;
    typedef unsigned int       uint32_t;
    typedef long long          int64_t;
    typedef unsigned long long uint64_t;

    typedef signed char        i8;
    typedef unsigned char      u8;
    typedef short              i16;
    typedef unsigned short     u16;
    typedef int                i32;
    typedef unsigned int       u32;
    typedef long long          i64;
    typedef unsigned long long u64;

    #if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
        typedef long long          intptr_t;
        typedef unsigned long long uintptr_t;
        typedef unsigned long long size_t;
        typedef long long          ssize_t;
        typedef long long          ptrdiff_t;
    #else
        typedef int                intptr_t;
        typedef unsigned int       uintptr_t;
        typedef unsigned int       size_t;
        typedef int                ptrdiff_t;
    #endif

    typedef long long          intmax_t;
    typedef unsigned long long uintmax_t;
#endif

#if defined(_MSC_VER) && !defined(__clang__)
    #ifndef __thread
        #define __thread __declspec(thread)
    #endif
#endif

#define XXC_PASTE_(a, b) a##b
#define XXC_PASTE(a, b)  XXC_PASTE_(a, b)

#if defined(__GNUC__) || defined(__clang__)
    #define XXC_INF __builtin_inf()
    #define XXC_NAN __builtin_nan("")
#else
    static __inline double xxc_double_from_bits(u64 bits)
    {
        union { u64 u; double d; } x;
        x.u = bits;
        return x.d;
    }
    #define XXC_INF xxc_double_from_bits(0x7FF0000000000000ULL)
    #define XXC_NAN xxc_double_from_bits(0x7FF8000000000000ULL)
#endif

#define XXC_PRIO_DEFAULT 65535

#if defined(__GNUC__) || defined(__clang__)
    #define XXC_CONSTRUCTOR(fn, prio)  __attribute__((constructor(prio))) static void fn(void)
    #define XXC_DESTRUCTOR(fn, prio)   __attribute__((destructor(prio)))  static void fn(void)
    #define XXC_CONSTRUCTOR_DEFAULT(fn) __attribute__((constructor)) static void fn(void)
    #define XXC_DESTRUCTOR_DEFAULT(fn)  __attribute__((destructor))  static void fn(void)
#elif defined(_MSC_VER)
    typedef struct xxc_initrec { u32 prio; void (*fn)(void); } xxc_initrec_t;

    #pragma section(".rdata$xxc_im", read)
    #pragma section(".rdata$xxc_tm", read)

    #define XXC_INITREC_(sec, fn, prio)                                          \
        static void fn(void);                                                    \
        static const xxc_initrec_t XXC_PASTE(fn, _rec) = { (u32)(prio), fn };    \
        __declspec(allocate(sec)) static const xxc_initrec_t *const              \
            XXC_PASTE(fn, _recp) = &XXC_PASTE(fn, _rec);                         \
        static void fn(void)

    #define XXC_CONSTRUCTOR(fn, prio)   XXC_INITREC_(".rdata$xxc_im", fn, prio)
    #define XXC_DESTRUCTOR(fn, prio)    XXC_INITREC_(".rdata$xxc_tm", fn, prio)
    #define XXC_CONSTRUCTOR_DEFAULT(fn) XXC_CONSTRUCTOR(fn, XXC_PRIO_DEFAULT)
    #define XXC_DESTRUCTOR_DEFAULT(fn)  XXC_DESTRUCTOR(fn, XXC_PRIO_DEFAULT)
#endif

typedef i8  s8;
typedef i16 s16;
typedef i32 s32;
typedef i64 s64;

#define INT8_MIN    (-128)
#define INT8_MAX    127
#define UINT8_MAX   255U

#define INT16_MIN   (-32767 - 1)
#define INT16_MAX   32767
#define UINT16_MAX  65535U

#define INT32_MIN   (-2147483647 - 1)
#define INT32_MAX   2147483647
#define UINT32_MAX  4294967295U

#define INT64_MIN   (-9223372036854775807LL - 1)
#define INT64_MAX   9223372036854775807LL
#define UINT64_MAX  18446744073709551615ULL

#define INTMAX_MIN  INT64_MIN
#define INTMAX_MAX  INT64_MAX
#define UINTMAX_MAX UINT64_MAX

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
    #define INTPTR_MIN  INT64_MIN
    #define INTPTR_MAX  INT64_MAX
    #define UINTPTR_MAX UINT64_MAX

    #define PTRDIFF_MIN INT64_MIN
    #define PTRDIFF_MAX INT64_MAX

    #define SIZE_MAX UINT64_MAX
#else
    #define INTPTR_MIN  INT32_MIN
    #define INTPTR_MAX  INT32_MAX
    #define UINTPTR_MAX UINT32_MAX

    #define PTRDIFF_MIN INT32_MIN
    #define PTRDIFF_MAX INT32_MAX

    #define SIZE_MAX UINT32_MAX
#endif

#ifndef __func__
    #if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
        // supported
    #elif defined(__GNUC__) || defined(__clang__)
        #define __func__ __FUNCTION__
    #elif defined(_MSC_VER)
        #if _MSC_VER >= 1900
            // supported
        #else
            #define __func__ __FUNCTION__
        #endif
    #else
        #define __func__ "<unknown>"
    #endif
#endif

#define _PAIR_T(t1, t2) struct { t1 first; t2 second; }
#define DEF_PAIR_T(t1, t2, name) typedef struct _##name { t1 first; t2 second; } name
#define PAIR_EXPAND_ARGS(var) var.first, var.second

#define _TUPLE_T(t1, t2, t3) struct { t1 first; t2 second; t3 third; }
#define DEF_TUPLE_T(t1, t2, t3, name) typedef struct _##name { t1 first; t2 second; t3 third; } name
#define TUPLE_EXPAND_ARGS(var) var.first, var.second, var.third

#endif