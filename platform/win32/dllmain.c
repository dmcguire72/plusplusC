// ++C C Runtime Library (libminicrt) | Platform -- dll initialization (win32)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include <winapi.h>
#include <pe_initfini.h>

extern void __xxc_ssp_init(void);
extern void __xxc_emutls_thread_exit(void);
extern void __xxc_heap_thread_exit(void);

XXC_USED volatile int _fltused = 0;

#ifndef XXC_WIN32_HAVEDLLMAIN
static BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    (void)hinst;
    (void)reason;
    (void)reserved;
    return TRUE;
}
#else
extern BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved);
#endif

#if defined(__MINGW32__)
    #define XXC_DLL_ENTRY DllMainCRTStartup
#else
    #define XXC_DLL_ENTRY _DllMainCRTStartup
#endif

XXC_NO_SSP BOOL WINAPI XXC_DLL_ENTRY(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        __xxc_ssp_init();
        xxc_pe_run_ctors();
    }

    if (reason == DLL_THREAD_DETACH)
    {
        __xxc_emutls_thread_exit();
        __xxc_heap_thread_exit();
    }

    BOOL ok = DllMain(hinst, reason, reserved);

    if ((reason == DLL_PROCESS_ATTACH && !ok) || reason == DLL_PROCESS_DETACH)
        xxc_pe_run_dtors();
    return ok;
}
