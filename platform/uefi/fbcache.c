// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <mem.h>

#define DXE_SERVICES_SIGNATURE  0x565245535f455844ULL   /* "DXE_SERV" */

#define GCD_TYPE_RESERVED       1
#define GCD_TYPE_MMIO           3

#define CACHE_MASK  (EFI_MEMORY_UC | EFI_MEMORY_WC | EFI_MEMORY_WT | \
                     EFI_MEMORY_WB | EFI_MEMORY_UCE | EFI_MEMORY_WP)

typedef struct {
    EFI_PHYSICAL_ADDRESS BaseAddress;
    UINT64               Length;
    UINT64               Capabilities;
    UINT64               Attributes;
    UINT32               GcdMemoryType;
    EFI_HANDLE           ImageHandle;
    EFI_HANDLE           DeviceHandle;
} GCD_MEMORY_SPACE_DESCRIPTOR;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *AddMemorySpace;
    void *AllocateMemorySpace;
    void *FreeMemorySpace;
    void *RemoveMemorySpace;
    EFI_STATUS (EFIAPI *GetMemorySpaceDescriptor)(EFI_PHYSICAL_ADDRESS base, GCD_MEMORY_SPACE_DESCRIPTOR *desc);
    EFI_STATUS (EFIAPI *SetMemorySpaceAttributes)(EFI_PHYSICAL_ADDRESS base, UINT64 length, UINT64 attributes);
} DXE_SERVICES;

static bool guid_eq(const EFI_GUID *a, const EFI_GUID *b)
{
    return a->Data1 == b->Data1 && a->Data2 == b->Data2 && a->Data3 == b->Data3 &&
           memcmp(a->Data4, b->Data4, sizeof(a->Data4)) == 0;
}

static DXE_SERVICES *find_dxe_services(void)
{
    static const EFI_GUID dxe_guid =
        { 0x05ad34ba, 0x6f02, 0x4214, { 0x95, 0x2e, 0x4d, 0xa0, 0x39, 0x8e, 0x2b, 0xb9 } };

    for (UINTN i = 0; i < __uefi_st->NumberOfTableEntries; i++)
    {
        EFI_CONFIGURATION_TABLE *t = &__uefi_st->ConfigurationTable[i];
        if (!guid_eq(&t->VendorGuid, &dxe_guid) || t->VendorTable == nullptr) continue;

        DXE_SERVICES *dxe = t->VendorTable;
        if (dxe->Hdr.Signature != DXE_SERVICES_SIGNATURE) return nullptr;
        if (dxe->GetMemorySpaceDescriptor == nullptr || dxe->SetMemorySpaceAttributes == nullptr) return nullptr;
        return dxe;
    }
    return nullptr;
}

bool __uefi_fb_enable_wc(u64 base, u64 size)
{
    if (size == 0) return false;

    DXE_SERVICES *dxe = find_dxe_services();
    if (dxe == nullptr) return false;

    u64 start = base & ~0xFFFull;
    u64 end   = (base + size + 0xFFF) & ~0xFFFull;

    GCD_MEMORY_SPACE_DESCRIPTOR d;
    if (dxe->GetMemorySpaceDescriptor(start, &d) != EFI_SUCCESS) return false;

    if (end > d.BaseAddress + d.Length) return false;
    if (d.GcdMemoryType != GCD_TYPE_MMIO && d.GcdMemoryType != GCD_TYPE_RESERVED) return false;

    if (d.Attributes & (EFI_MEMORY_WC | EFI_MEMORY_WB)) return true;
    if (!(d.Capabilities & EFI_MEMORY_WC)) return false;

    u64 attrs = (d.Attributes & ~(u64)CACHE_MASK) | EFI_MEMORY_WC;
    if (dxe->SetMemorySpaceAttributes(start, end - start, attrs) != EFI_SUCCESS) return false;

    if (dxe->GetMemorySpaceDescriptor(start, &d) != EFI_SUCCESS) return false;
    return (d.Attributes & EFI_MEMORY_WC) != 0;
}
