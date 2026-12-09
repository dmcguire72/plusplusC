// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef UEFI_SYS_H
#define UEFI_SYS_H

#include <def.h>
#include "uefi/uefi.h"
#include "uefi/arch.h"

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


#define XXC_EINTR            4
#define XXC_EIO              5
#define XXC_EBADF            9
#define XXC_EAGAIN          11
#define XXC_ENOMEM          12
#define XXC_EACCES          13
#define XXC_ENODEV          19
#define XXC_EINVAL          22
#define XXC_EMFILE          24
#define XXC_EPIPE           32
#define XXC_ENOTSOCK        88
#define XXC_EDESTADDRREQ    89
#define XXC_EMSGSIZE        90
#define XXC_EPROTOTYPE      91
#define XXC_ENOPROTOOPT     92
#define XXC_EPROTONOSUPPORT 93
#define XXC_EOPNOTSUPP      95
#define XXC_EAFNOSUPPORT    97
#define XXC_EADDRINUSE      98
#define XXC_EADDRNOTAVAIL   99
#define XXC_ENETDOWN       100
#define XXC_ENETUNREACH    101
#define XXC_ECONNABORTED   103
#define XXC_ECONNRESET     104
#define XXC_ENOBUFS        105
#define XXC_EISCONN        106
#define XXC_ENOTCONN       107
#define XXC_ETIMEDOUT      110
#define XXC_ECONNREFUSED   111
#define XXC_EHOSTUNREACH   113
#define XXC_EALREADY       114
#define XXC_EINPROGRESS    115

bool   __uefi_net_rng_present(void);                              /* newer edk2 needs a stupid RNG before its network stack will start, if this returns false your screwed */
void   __uefi_net_diag(char *buf, size_t size);                   /* which network layers does this firmware offer? UEFI is stupidly fragmented in this area */
long   __uefi_net_init(void);                                     /* refcounted */
void   __uefi_net_cleanup(void);                                  /* last ref closes every open socket */
int    __uefi_net_iface_count(void);                              /* NICs that expose the TCP4 service binding */
long   __uefi_net_iface_select(int index);                        /* NIC used by sockets created afterwards */
bool   __uefi_net_iface_addr(int index, u8 addr[4], u8 mask[4]);  /* false if unknown/unconfigured */

long   __uefi_net_socket(int domain, int type, int protocol);
long   __uefi_net_bind(int s, const void *addr, unsigned int len);
long   __uefi_net_listen(int s, int backlog);
long   __uefi_net_accept(int s, void *addr, unsigned int *len, int flags);
long   __uefi_net_connect(int s, const void *addr, unsigned int len);
long   __uefi_net_sendto(int s, const void *buf, size_t n, int flags, const void *addr, unsigned int len);
long   __uefi_net_recvfrom(int s, void *buf, size_t n, int flags, void *addr, unsigned int *len);
long   __uefi_net_setsockopt(int s, int level, int name, const void *val, unsigned int len);
long   __uefi_net_getsockopt(int s, int level, int name, void *val, unsigned int *len);
long   __uefi_net_getsockname(int s, void *addr, unsigned int *len);
long   __uefi_net_getpeername(int s, void *addr, unsigned int *len);
long   __uefi_net_shutdown(int s, int how);
long   __uefi_net_close(int s);

void  XXC_NORETURN __uefi_exit(int status) ;
void  XXC_NORETURN __uefi_halt(int status);
void  XXC_NORETURN __uefi_halt_msg(const char *msg);

typedef enum {
    XXC_EFI_RESET_COLD, // EfiResetCold
    XXC_EFI_RESET_WARM, // EfiResetWarm
    XXC_EFI_RESET_SHUTDOWN, // EfiResetShutdown
    // EfiResetPlatformSpecific, not implemented
} xxc_efi_poweroff_t;

XXC_STATIC_ASSERT((int)XXC_EFI_RESET_COLD == (int)EfiResetCold, "XXC_EFI_RESET_COLD is not EfiResetCold");
XXC_STATIC_ASSERT((int)XXC_EFI_RESET_WARM == (int)EfiResetWarm, "XXC_EFI_RESET_WARM is not EfiResetWarm");
XXC_STATIC_ASSERT((int)XXC_EFI_RESET_SHUTDOWN == (int)EfiResetShutdown, "XXC_EFI_RESET_SHUTDOWN is not EfiResetShutdown");

void  XXC_NORETURN __uefi_poweroff(xxc_efi_poweroff_t type);

typedef struct {
    bool (*on_ap)(void);
    void (*ap_write)(const char *s, size_t n, unsigned int stream);
    void (*drain)(void);
    void (*poll)(void);
    void (*shutdown)(void);
    void (*ap_exit)(int status);
    void (*ap_fatal)(int status);
    void (*ap_alloc_denied)(const char *what);
} xxc_smp_hooks_t;

extern const xxc_smp_hooks_t *volatile __uefi_smp;
void   __uefi_smp_hooks_install(void);
void   __uefi_write_direct(const char *s, size_t n, unsigned int stream);
u64    __uefi_monotonic_ns(void);
u64    __uefi_tsc_hz(void);

static inline bool __uefi_on_ap(void) { return __uefi_smp != nullptr && __uefi_smp->on_ap(); }

#include "uefi/smp.h"

#define NULL_DETECTION_UEFI                    (1U << 0)
#define NULL_DETECTION_SMM                     (1U << 1)
#define NULL_DETECTION_DISABLE_AFTER_END_OF_DXE (1U << 7)

#ifndef NULL_GUARD_PROPERTY_MASK
#define NULL_GUARD_PROPERTY_MASK NULL_DETECTION_UEFI
#endif

typedef enum {
    NG_STATUS_SUCCESS = 0,
    NG_STATUS_ALREADY_NOT_PRESENT,
    NG_STATUS_NOT_ENABLED_BY_MASK,
    NG_STATUS_NOT_IN_LONG_MODE,
    NG_STATUS_CPUID_UNAVAILABLE,
    NG_STATUS_INVALID_PHYSICAL_ADDRESS_WIDTH,
    NG_STATUS_INVALID_CR3,
    NG_STATUS_CANNOT_ACCESS_PAGE_TABLE,
    NG_STATUS_PAGE_TABLE_POOL_EXHAUSTED,
    NG_STATUS_UNSUPPORTED_LARGE_PAGE,
    NG_STATUS_NOT_INSTALLED,
    NG_STATUS_PAGE_TABLES_CHANGED,
    NG_STATUS_UNSUPPORTED_ARCH
} NG_STATUS;

NG_STATUS __uefi_null_guard_enable(void);
NG_STATUS __uefi_null_guard_disable(void);
NG_STATUS __uefi_null_guard_on_end_of_dxe(void);

bool __uefi_null_guard_is_null_page_fault(u64 cr2, u64 pageFaultErrorCode);
bool __uefi_null_guard_is_installed(void);

#endif