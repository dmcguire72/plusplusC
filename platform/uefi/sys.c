// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <parr.h>

const xxc_smp_hooks_t *volatile __uefi_smp = nullptr;

typedef struct SizedString {
    const char *data;
    size_t size;
} SizedString;

static SizedString EfiResetTypeTitle[3] = {
    {"poweroff with EfiResetCold failed!\n", 35},
    {"poweroff with EfiResetWarm failed!\n", 35},
    {"poweroff with EfiResetShutdown failed!\n", 39}
};

void __uefi_poweroff(xxc_efi_poweroff_t type) // matches EfiResetType enum in UEFI spec (see uefi.h)
{
    __uefi_st->RuntimeServices->ResetSystem((EFI_RESET_TYPE)type, EFI_SUCCESS, 0, nullptr);
    __uefi_write(EfiResetTypeTitle[type].data, EfiResetTypeTitle[type].size, 1);
    __uefi_halt(-1);
}

void __uefi_exit(int status)
{
    if (__uefi_smp != nullptr)
    {
        if (__uefi_smp->on_ap()) __uefi_smp->ap_fatal(status);
        __uefi_smp->shutdown();
    }

    EFI_STATUS st = (status == 0)
        ? EFI_SUCCESS
        : EFIERR((UINTN)(status > 0 ? (unsigned int)status : 1u));

    if (__uefi_st && __uefi_st->BootServices && __uefi_st->BootServices->Exit)
        __uefi_st->BootServices->Exit(__uefi_image, st, 0, nullptr);

    __uefi_halt(status);
}

void __uefi_halt(int status)
{
    if (status != 0)
    {
        char msg[37] = "\nprogram exited with non-zero status\n";
        __uefi_write(msg, sizeof(msg), 1);
    }
    for (;;) __asm__ volatile("hlt");
}

void __uefi_halt_msg(const char *str)
{
    const char *p = str;
    while (*p) {
        p++;
    }
    __uefi_write(str, (size_t)(p - str), 1);
    for (;;) __asm__ volatile("hlt");
}