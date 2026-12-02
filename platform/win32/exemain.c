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
#include "winmain.h"

int argc = 0;
char **argv = nullptr;
#define FREE_ARGS_CALLBACK freeArgs
#include "commandline.h"

extern void exit(int status);
typedef void (*atexit_func_t)(void);
extern int atexit(atexit_func_t func);
extern void __xxc_ssp_init(void);

volatile int _fltused = 0;

#ifdef XXC_WIN32_WINDOWED
extern void pluspluscBootWin32Windowed(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);

XXC_NORETURN void WinMainCRTStartup(void)
{
    __xxc_ssp_init();

    HINSTANCE hInstance = GetModuleHandleA(nullptr);

    pluspluscBootWin32Windowed(
        hInstance,
        nullptr,
        GetWinMainCmdLineA(),
        GetWinMainShowCmd()
    );

    __NORETURN__ // GCOV_EXCL_LINE
}
#else
extern void pluspluscBoot(int argc, char **argv);

XXC_NORETURN void mainCRTStartup(void)
{
    __xxc_ssp_init();

    argv = GetArgvA(&argc);
    atexit(freeArgs);

    pluspluscBoot(argc, argv);

    __NORETURN__ // GCOV_EXCL_LINE
}
#endif