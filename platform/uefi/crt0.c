// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <parr.h>
#include <atexit.h>
#include <pe_initfini.h>
#include "commandline.h"

extern int  program(parr_t csArgs);
extern void sio_init(unsigned int out, unsigned int err);
extern void xxc_io_init(void);
extern void __xxc_ssp_init(void);

EFI_SYSTEM_TABLE *__uefi_st;
EFI_HANDLE        __uefi_image;

XXC_USED volatile int _fltused = 0;

XXC_NORETURN static EFI_STATUS efi_main_impl();
XXC_NO_SSP XXC_NORETURN EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st)
{
    __uefi_st = st;
    __uefi_image = image;
    __xxc_ssp_init();
    efi_main_impl();
    __NORETURN__ // GCOV_EXCL_LINE
}

XXC_NORETURN static EFI_STATUS efi_main_impl()
{
#ifdef _DEBUG
    __uefi_null_guard_enable();
#endif
    __uefi_st->BootServices->SetWatchdogTimer(0, 0, 0, 0);

    sio_init(0, 0);
    __uefi_clock_init();
    xxc_io_init();

    __xxc_fini_hook = xxc_pe_run_dtors;
    xxc_pe_run_ctors();

    char app_path[256] = "";
    if (!get_uefi_args(app_path, sizeof(app_path))) 
    {   
        exit(-1);
        __NORETURN__ // GCOV_EXCL_LINE
    }

    const char *argv[] = { app_path };
    parr_t args = parr_new((const void **)argv, 1);
    int ret = program(args);
    parr_free(&args);

#ifdef _DEBUG
    __uefi_null_guard_disable();
#endif

    exit(ret);
    __NORETURN__ // GCOV_EXCL_LINE
}