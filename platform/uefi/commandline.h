#ifndef UEFI_COMMANDLINE_H
#define UEFI_COMMANDLINE_H

#include "../sys_uefi.h"

static inline const CHAR16 *uefi_get_image_filepath(const EFI_DEVICE_PATH_PROTOCOL *dp)
{
    while (dp)
    {
        UINT8 type    = dp->Type;
        UINT8 subtype = dp->SubType;
        UINT16 len    = (UINT16)(dp->Length[0] | (dp->Length[1] << 8));

        if (len < 4)
            break;

        if (type == 0x04 && subtype == 0x04)
            return (const CHAR16 *)(dp + 1);

        if (type == 0x7F)
            break;

        dp = (const EFI_DEVICE_PATH_PROTOCOL *)((const char *)dp + len);
    }
    return nullptr;
}

static inline void ucs2_to_ascii(const CHAR16 *src, char *dst, size_t size)
{
    size_t i = 0;
    if (src == nullptr || dst == nullptr || size == 0) return;

    while (src[i] && i + 1 < size)
    {
        dst[i] = (src[i] < 0x80) ? (char)src[i] : '?';
        i++;
    }
    dst[i] = '\0';
}

static inline bool get_uefi_args(char *dst, size_t size)
{
    EFI_GUID lig = EFI_LOADED_IMAGE_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *li = nullptr;

    if (__uefi_st->BootServices->HandleProtocol(__uefi_image, &lig, (void **)&li) == EFI_SUCCESS && li && li->FilePath)
    {
        const CHAR16 *wpath = uefi_get_image_filepath(li->FilePath);
        if (!wpath) return false;
        
        ucs2_to_ascii(wpath, dst, size);
    }
    return true;
}

#endif /* UEFI_COMMANDLINE_H */