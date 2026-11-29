// ++C C Runtime Library (libminicrt) | Platform -- winmain helpers (win32)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef WM_WIN32_H
#define WM_WIN32_H

#include <windows.h>

#include <def.h>

#ifdef XXC_WIN32_WINDOWED

static inline int GetWinMainShowCmd(void)
{
    STARTUPINFOA startup = {};

    startup.cb = sizeof(startup);

    GetStartupInfoA(&startup);

    if (startup.dwFlags & STARTF_USESHOWWINDOW)
        return (int)startup.wShowWindow;

    return SW_SHOWDEFAULT;
}

#endif
#endif