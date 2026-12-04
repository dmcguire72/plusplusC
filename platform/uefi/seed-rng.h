#ifndef EFI_SEED_RNG_H
#define EFI_SEED_RNG_H

#include <def.h>
#include <sys_uefi.h>

static inline XXC_NO_SSP uint64_t __uefi_rng_seed(EFI_SYSTEM_TABLE *st)
{
    EFI_GUID rng_guid = EFI_RNG_PROTOCOL_GUID;
    EFI_RNG_PROTOCOL *rng = nullptr;
    uint64_t v = 0;

    if (!st || !st->BootServices || !st->BootServices->LocateProtocol)
        return 0;
    if (st->BootServices->LocateProtocol(&rng_guid, nullptr, (void **)&rng) != EFI_SUCCESS || !rng || !rng->GetRNG)
        return 0;
    if (rng->GetRNG(rng, nullptr, sizeof(v), (UINT8 *)&v) != EFI_SUCCESS)
        return 0;
    return v;
}

#endif