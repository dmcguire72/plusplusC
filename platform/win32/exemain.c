// ++C C Runtime Library (libminicrt) | Platform -- exe initialization (win32)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#if defined(_MSC_VER) && !defined(__clang__)
#include <windows.h>
#else
#pragma push_macro("va_start")
#undef va_start
#define va_start vastart_guard
#include <windows.h>
#undef va_start
#pragma pop_macro("va_start")
#endif

#include <def.h>
#include "commandline.h"

extern void exit(int status);
typedef void (*atexit_func_t)(void);
extern int atexit(atexit_func_t func);
extern void __xxc_ssp_init(void);

int argc = 0;
char **argv = nullptr;

volatile int _fltused = 0;

#ifdef XXC_WIN32_WINDOWED
extern void pluspluscBoot(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);

static inline int GetWinMainShowCmd(void)
{
    STARTUPINFOA startup = {};

    startup.cb = sizeof(startup);

    GetStartupInfoA(&startup);

    if (startup.dwFlags & STARTF_USESHOWWINDOW)
        return (int)startup.wShowWindow;

    return SW_SHOWDEFAULT;
}

XXC_NORETURN void XXC_EXE_ENTRY(void)
{
    __xxc_ssp_init();

    HINSTANCE hInstance = GetModuleHandleA(NULL);

    pluspluscBoot(
        hInstance,
        NULL,
        GetWinMainCmdLineA(),
        GetWinMainShowCmd()
    );

    __NORETURN__ // GCOV_EXCL_LINE
}
#else
extern void pluspluscBoot(int argc, char **argv);

static void freeArgs(void)
{
    FreeArgvA(argc, argv);
}

XXC_NORETURN void XXC_EXE_ENTRY(void)
{
    __xxc_ssp_init();

    argv = GetArgvA(&argc);
    atexit(freeArgs);

    pluspluscBoot(argc, argv);

    __NORETURN__ // GCOV_EXCL_LINE
}
#endif