// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"

void __uefi_poweroff(xxc_efi_poweroff_t type) // matches EfiResetType enum in UEFI spec (see uefi.h)
{
    __uefi_st->RuntimeServices->ResetSystem((EFI_RESET_TYPE)type, EFI_SUCCESS, 0, nullptr);

    __uefi_halt(-1);
}

static void __uefi_halt(int status)
{
    if (status != 0)
    {
        char msg[] = "\nprogram exited with non-zero status\n";
        __uefi_write(msg, sizeof(msg) - 1, 1);
    }
    for (;;) __asm__ volatile("hlt");
}