// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include <atexit.h>
#include <crt_lock.h>
#ifndef __UEFI__
#include <thread.h>
#endif
#ifdef XXC_LEAK_TRACE
#include <leak.h>
#include <sys_alloc.h>
#endif

#ifdef __UEFI__
#include <sys_uefi.h>

void _exit(int status)
{
    __uefi_exit(status);
}

#elif defined(_WIN32)
#include <windows.h>

void _exit(int status)
{
    TerminateProcess(GetCurrentProcess(), (UINT)status);
    __NORETURN__ // GCOV_EXCL_LINE
}

#elif defined(XXC_RAWSYS)
#include <xxc_sys.h>

void _exit(int status)
{
    sys_exit(status);
    __NORETURN__ // GCOV_EXCL_LINE
}
#else

void _exit(int status)
{
    (void)status;
    __NORETURN__ // GCOV_EXCL_LINE
}
#endif

XXC_DYN_EXPORT void (*__xxc_fini_hook)(void) = nullptr;

static atexit_func_t exit_handlers[MAX_ATEXIT_FUNCS];
static int handler_count = 0;
static crt_lock_t g_atexit_lock = CRT_LOCK_INIT;
static bool g_exiting = false;

int atexit(atexit_func_t func)
{
    if (func == nullptr)
        return -1;
    __crt_lock_acquire(&g_atexit_lock);
    if (handler_count >= MAX_ATEXIT_FUNCS)
    {
        __crt_lock_release(&g_atexit_lock);
        return -1;
    }
    exit_handlers[handler_count++] = func;
    __crt_lock_release(&g_atexit_lock);
    return 0;
}

XXC_NORETURN void exit(int status)
{
#ifdef __UEFI__
    if (__uefi_smp != nullptr && __uefi_smp->on_ap())
        __uefi_smp->ap_exit(status);
#endif
    __crt_lock_acquire(&g_atexit_lock);
    /* GCOV_EXCL_START */
    if (g_exiting)
    {
        __crt_lock_release(&g_atexit_lock);
        __NORETURN__ // GCOV_EXCL_LINE
    }
    g_exiting = true;
    __crt_lock_release(&g_atexit_lock);

    for (;;)
    {
        atexit_func_t func;
        __crt_lock_acquire(&g_atexit_lock);
        if (handler_count <= 0)
        {
            __crt_lock_release(&g_atexit_lock);
            break;
        }
        func = exit_handlers[--handler_count];
        __crt_lock_release(&g_atexit_lock);
        if (func != nullptr)
            func();
    }

    if (__xxc_fini_hook != nullptr)
    {
        void (*hook)(void) = __xxc_fini_hook;
        __xxc_fini_hook = nullptr;
        hook();
    }

#ifdef XXC_LEAK_TRACE
    status = __xxc_leak_exit(status);
#endif

#if defined(_WIN32)
    ExitProcess((UINT)status);
#endif
    _exit(status);
    __NORETURN__ // GCOV_EXCL_LINE
    /* GCOV_EXCL_STOP */
}