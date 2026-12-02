// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <mem.h>
#include <str.h>

static EFI_FILE_PROTOCOL *g_root;

static EFI_FILE_PROTOCOL *root(void)
{
    if (g_root != nullptr) return g_root;

    EFI_GUID lig = EFI_LOADED_IMAGE_GUID, sfg = EFI_SIMPLE_FILE_SYSTEM_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *li = nullptr;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *sfs = nullptr;
    EFI_BOOT_SERVICES *bs = __uefi_st->BootServices;

    if (bs->HandleProtocol(__uefi_image, &lig, (void **)&li) != EFI_SUCCESS || !li) return nullptr;
    if (bs->HandleProtocol(li->DeviceHandle, &sfg, (void **)&sfs) != EFI_SUCCESS || !sfs) return nullptr;
    if (sfs->OpenVolume(sfs, &g_root) != EFI_SUCCESS) g_root = nullptr;
    return g_root;
}

#define PATH_MAX_ 512

static char g_cwd[PATH_MAX_] = "/";

static bool resolve(const char *path, char *out)
{
    char tmp[PATH_MAX_ * 2];
    size_t n = 0;

    if (path[0] != '/' && path[0] != '\\')
    {
        n = strlen(g_cwd);
        memcpy(tmp, g_cwd, n);
        tmp[n++] = '/';
    }

    size_t plen = strlen(path);
    if (n + plen >= sizeof(tmp)) return false;
    memcpy(tmp + n, path, plen + 1);

    size_t o = 0;
    for (const char *p = tmp; *p;)
    {
        while (*p == '/' || *p == '\\') p++;
        const char *s = p;
        while (*p && *p != '/' && *p != '\\') p++;
        size_t len = (size_t)(p - s);

        if (len == 0 || (len == 1 && s[0] == '.')) continue;
        if (len == 2 && s[0] == '.' && s[1] == '.')
        {
            while (o > 0 && out[o - 1] != '/') o--;
            if (o > 0) o--;
            continue;
        }
        if (o + 1 + len >= PATH_MAX_) return false;
        out[o++] = '/';
        memcpy(out + o, s, len);
        o += len;
    }

    if (o == 0) out[o++] = '/';
    out[o] = '\0';
    return true;
}

static bool to_ucs2(const char *path, CHAR16 *out)
{
    size_t i = 0;
    for (; path[i]; i++)
    {
        if (i >= PATH_MAX_ - 1 || (unsigned char)path[i] >= 0x80) return false;
        out[i] = (path[i] == '/') ? L'\\' : (CHAR16)(unsigned char)path[i];
    }
    out[i] = 0;
    return i > 0;
}

static EFI_FILE_PROTOCOL *open_raw(const char *path, UINT64 mode)
{
    CHAR16 wpath[PATH_MAX_];
    char abs[PATH_MAX_];
    EFI_FILE_PROTOCOL *r = root(), *f = nullptr;
    if (r == nullptr || path[0] == '\0' || !resolve(path, abs) || !to_ucs2(abs, wpath)) return nullptr;
    if (r->Open(r, &f, wpath, mode, 0) != EFI_SUCCESS) return nullptr;
    return f;
}

void *__uefi_fopen(const char *path, const char *mode)
{
    bool plus = mode[1] == '+';
    EFI_FILE_PROTOCOL *f = nullptr;

    switch (mode[0])
    {
        case 'r':
            return open_raw(path, plus ? (EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE) : EFI_FILE_MODE_READ);

        case 'w':
            f = open_raw(path, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
            if (f) f->Delete(f);
            return open_raw(path, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE);

        case 'a':
            f = open_raw(path, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE);
            if (f) f->SetPosition(f, ~0ULL);
            return f;
    }
    return nullptr;
}

i64 __uefi_fread(void *h, void *buf, size_t n)
{
    if (UEFI_IS_STD(h)) return h == UEFI_STDIN ? __uefi_read_console(buf, n) : -1;
    EFI_FILE_PROTOCOL *f = h;
    UINTN len = n;
    if (f->Read(f, &len, buf) != EFI_SUCCESS) return -1;
    return (i64)len;
}

i64 __uefi_fwrite(void *h, const void *buf, size_t n)
{
    if (UEFI_IS_STD(h))
    {
        if (h == UEFI_STDIN) return -1;
        __uefi_write(buf, n, h == UEFI_STDERR);
        return (i64)n;
    }
    EFI_FILE_PROTOCOL *f = h;
    UINTN len = n;
    if (f->Write(f, &len, (void *)buf) != EFI_SUCCESS) return -1;
    return (i64)len;
}

i64 __uefi_ftell(void *h)
{
    if (UEFI_IS_STD(h)) return -1;
    EFI_FILE_PROTOCOL *f = h;
    UINT64 pos;
    return f->GetPosition(f, &pos) == EFI_SUCCESS ? (i64)pos : -1;
}

i64 __uefi_fseek(void *h, i64 off, int whence)
{
    if (UEFI_IS_STD(h)) return -1;
    EFI_FILE_PROTOCOL *f = h;
    UINT64 base = 0;

    if (whence == 1) { if (f->GetPosition(f, &base) != EFI_SUCCESS) return -1; }
    else if (whence == 2)
    {
        if (f->SetPosition(f, ~0ULL) != EFI_SUCCESS) return -1;
        if (f->GetPosition(f, &base) != EFI_SUCCESS) return -1;
    }
    else if (whence != 0) return -1;

    i64 target = (i64)base + off;
    if (target < 0) return -1;
    if (f->SetPosition(f, (UINT64)target) != EFI_SUCCESS) return -1;
    return target;
}

void __uefi_fclose(void *h)
{
    if (h == nullptr || UEFI_IS_STD(h)) return;
    ((EFI_FILE_PROTOCOL *)h)->Close(h);
}

bool __uefi_remove(const char *path)
{
    EFI_FILE_PROTOCOL *f = open_raw(path, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (f == nullptr) return false;
    return f->Delete(f) == EFI_SUCCESS;
}

bool __uefi_touch(const char *path)
{
    EFI_FILE_PROTOCOL *f = open_raw(path, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE);
    if (f == nullptr) return false;
    f->Close(f);
    return true;
}

static bool is_directory(EFI_FILE_PROTOCOL *f)
{
    EFI_GUID g = EFI_FILE_INFO_GUID;
    UINT64 buf[(sizeof(EFI_FILE_INFO) + PATH_MAX_ * sizeof(CHAR16)) / sizeof(UINT64) + 1];
    UINTN len = sizeof(buf);

    if (f->GetInfo(f, &g, &len, buf) != EFI_SUCCESS) return false;
    return (((EFI_FILE_INFO *)buf)->Attribute & EFI_FILE_DIRECTORY) != 0;
}

bool __uefi_chdir(const char *path)
{
    char abs[PATH_MAX_];
    if (path == nullptr || path[0] == '\0' || root() == nullptr || !resolve(path, abs)) return false;

    if (abs[1] != '\0')
    {
        EFI_FILE_PROTOCOL *f = open_raw(abs, EFI_FILE_MODE_READ);
        if (f == nullptr) return false;
        bool dir = is_directory(f);
        f->Close(f);
        if (!dir) return false;
    }

    memcpy(g_cwd, abs, strlen(abs) + 1);
    return true;
}

size_t __uefi_getcwd(char *buf, size_t size)
{
    size_t n = strlen(g_cwd) + 1;
    if (size < n) return 0;
    memcpy(buf, g_cwd, n);
    return n;
}
