#ifndef WIN32_WINAPI_H
#define WIN32_WINAPI_H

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

/* WIN32_LEAN_AND_MEAN leaves these headers we need out */
#include <mmsystem.h>

#endif /* WIN32_WINAPI_H */
