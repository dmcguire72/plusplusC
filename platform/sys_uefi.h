// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef UEFI_SYS_H
#define UEFI_SYS_H

#include <def.h>
#include "uefi/uefi.h"

extern EFI_SYSTEM_TABLE *__uefi_st;
extern EFI_HANDLE        __uefi_image;

void   __uefi_write(const char *s, size_t n, unsigned int stream);   /* stream: 0 = out, 1 = err */
int    __uefi_getchar(void);
int    __uefi_poll_key(void);
i64    __uefi_read_console(char *buf, size_t n);

#define UEFI_STDIN   ((void *)1)
#define UEFI_STDOUT  ((void *)2)
#define UEFI_STDERR  ((void *)3)
#define UEFI_IS_STD(h) ((uintptr_t)(h) <= 3)

void  *__uefi_fopen(const char *path, const char *mode);
i64    __uefi_fread(void *h, void *buf, size_t n);
i64    __uefi_fwrite(void *h, const void *buf, size_t n);
i64    __uefi_fseek(void *h, i64 off, int whence);
i64    __uefi_ftell(void *h);
void   __uefi_fclose(void *h);
bool   __uefi_remove(const char *path);
bool   __uefi_touch(const char *path);
bool   __uefi_chdir(const char *path);
size_t __uefi_getcwd(char *buf, size_t size);   /* bytes including NUL, 0 if too small */

void   __uefi_clock_init(void);
void   __uefi_stall_us(u64 us);
bool   __uefi_get_time(EFI_TIME *t);
u64    __uefi_unix_time(void);

bool   __uefi_fb_enable_wc(u64 base, u64 size);

void   __uefi_halt(int status) XXC_NORETURN;
void   __uefi_halt_msg(const char *msg) XXC_NORETURN;

typedef enum {
    XXC_EFI_RESET_COLD, // EfiResetCold
    XXC_EFI_RESET_WARM, // EfiResetWarm
    XXC_EFI_RESET_SHUTDOWN, // EfiResetShutdown
    // EfiResetPlatformSpecific, not implemented
} xxc_efi_poweroff_t;

XXC_STATIC_ASSERT((int)XXC_EFI_RESET_COLD == (int)EfiResetCold, "XXC_EFI_RESET_COLD is not EfiResetCold");
XXC_STATIC_ASSERT((int)XXC_EFI_RESET_WARM == (int)EfiResetWarm, "XXC_EFI_RESET_WARM is not EfiResetWarm");
XXC_STATIC_ASSERT((int)XXC_EFI_RESET_SHUTDOWN == (int)EfiResetShutdown, "XXC_EFI_RESET_SHUTDOWN is not EfiResetShutdown");

void   __uefi_poweroff(xxc_efi_poweroff_t type) XXC_NORETURN;

#endif