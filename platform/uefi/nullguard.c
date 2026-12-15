// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include "../sys_uefi.h"
#include <def.h>

#if defined(__x86_64__)

#define NG_PAGE_SIZE       0x1000ULL
#define NG_PAGE_MASK       (NG_PAGE_SIZE - 1ULL)
#define NG_PT_ENTRIES      512ULL
#define NG_SIZE_2MB        (2ULL * 1024ULL * 1024ULL)
#define NG_SIZE_1GB        (1024ULL * 1024ULL * 1024ULL)
#define NG_PT_POOL_PAGES   4U

#define NG_PTE_PRESENT     (1ULL << 0)
#define NG_PTE_WRITABLE    (1ULL << 1)
#define NG_PTE_USER        (1ULL << 2)
#define NG_PTE_PWT         (1ULL << 3)
#define NG_PTE_PCD         (1ULL << 4)
#define NG_PTE_ACCESSED    (1ULL << 5)
#define NG_PTE_DIRTY       (1ULL << 6)
#define NG_PTE_PS          (1ULL << 7)
#define NG_PTE_GLOBAL      (1ULL << 8)
#define NG_PTE_LARGE_PAT   (1ULL << 12)
#define NG_PTE_4K_PAT      (1ULL << 7)
#define NG_PTE_NX          (1ULL << 63)

#define NG_CR0_PG          (1ULL << 31)
#define NG_CR4_PAE         (1ULL << 5)
#define NG_CR4_LA57        (1ULL << 12)
#define NG_EFER_LMA        (1ULL << 10)

static u64 gNgPageTablePool[NG_PT_POOL_PAGES][NG_PT_ENTRIES]
    __attribute__((aligned(4096)));

static size_t gNgPoolPagesUsed;
static u64 gNgPhysicalMask;
static volatile u64 *gNgInstalledPte;
static u64 gNgInstalledCr3;
static u64 gNgOriginalPte;
static u64 gNgDisabledPte;
static bool gNgInstalled;

static inline u64 NgReadCr0(void)
{
    u64 value;
    __asm__ volatile("mov %%cr0, %0" : "=r"(value));
    return value;
}

static inline u64 NgReadCr3(void)
{
    u64 value;
    __asm__ volatile("mov %%cr3, %0" : "=r"(value));
    return value;
}

static inline u64 NgReadCr4(void)
{
    u64 value;
    __asm__ volatile("mov %%cr4, %0" : "=r"(value));
    return value;
}

static inline u64 NgReadEfer(void)
{
    u32 low;
    u32 high;
    const u32 eferMsr = 0xC0000080U;

    __asm__ volatile("rdmsr"
                     : "=a"(low), "=d"(high)
                     : "c"(eferMsr));
    return ((u64)high << 32) | low;
}

static inline void NgInvalidatePageZero(void)
{
    uintptr_t address = 0;
    __asm__ volatile("invlpg (%0)" : : "r"(address) : "memory");
}

static inline void NgFence(void)
{
    __asm__ volatile("mfence" : : : "memory");
}

static void NgCpuid(u32 leaf,
                    u32 subleaf,
                    u32 *eax,
                    u32 *ebx,
                    u32 *ecx,
                    u32 *edx)
{
    u32 a;
    u32 b;
    u32 c;
    u32 d;

    __asm__ volatile("cpuid"
                     : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
                     : "a"(leaf), "c"(subleaf));

    if (eax != nullptr) *eax = a;
    if (ebx != nullptr) *ebx = b;
    if (ecx != nullptr) *ecx = c;
    if (edx != nullptr) *edx = d;
}

static bool NgGetMaxPhysicalAddressBits(u32 *bits)
{
    u32 maxExtendedLeaf;
    u32 eax;

    if (bits == nullptr)
        return false;

    NgCpuid(0x80000000U, 0, &maxExtendedLeaf, nullptr, nullptr, nullptr);
    if (maxExtendedLeaf < 0x80000008U)
        return false;

    NgCpuid(0x80000008U, 0, &eax, nullptr, nullptr, nullptr);
    *bits = eax & 0xFFU;
    return true;
}

static volatile u64 *NgMapPhysicalPage(u64 physicalAddress)
{
    if ((physicalAddress & NG_PAGE_MASK) != 0 || physicalAddress == 0)
        return nullptr;

    return (volatile u64 *)(uintptr_t)physicalAddress;
}

static bool NgAllocatePageTable(u64 *physicalAddress,
                                volatile u64 **virtualAddress)
{
    u64 physical;
    volatile u64 *table;

    if (physicalAddress == nullptr || virtualAddress == nullptr)
        return false;

    if (gNgPoolPagesUsed >= NG_PT_POOL_PAGES)
        return false;

    table = (volatile u64 *)&gNgPageTablePool[gNgPoolPagesUsed][0];
    physical = (u64)(uintptr_t)table;

    if ((physical & NG_PAGE_MASK) != 0 || physical == 0)
        return false;

    if ((physical & ~gNgPhysicalMask) != 0)
        return false;

    ++gNgPoolPagesUsed;

    for (size_t i = 0; i < NG_PT_ENTRIES; ++i)
        table[i] = 0;

    *physicalAddress = physical;
    *virtualAddress = table;

    return true;
}

static u64 NgMakeParentEntry(u64 childTablePhysical,
                                  u64 originalLeafEntry)
{
    u64 flags;

    flags = NG_PTE_PRESENT |
            (originalLeafEntry & (NG_PTE_WRITABLE |
                                  NG_PTE_USER |
                                  NG_PTE_ACCESSED |
                                  NG_PTE_NX));

    return (childTablePhysical & gNgPhysicalMask) | flags;
}

static bool NgSplit1GbPage(volatile u64 *entry)
{
    u64 original;
    u64 addressMask;
    u64 physicalBase;
    u64 childTablePhysical;
    u64 leafFlags;
    u64 parentEntry;

    volatile u64 *directory;

    original = *entry;

    if ((original & (NG_PTE_PRESENT | NG_PTE_PS)) !=
        (NG_PTE_PRESENT | NG_PTE_PS))
        return false;

    addressMask = gNgPhysicalMask & ~(NG_SIZE_1GB - 1ULL);
    physicalBase = original & addressMask;
    leafFlags = original & ~addressMask;

    if (!NgAllocatePageTable(&childTablePhysical, &directory))
        return false;

    for (u64 i = 0; i < NG_PT_ENTRIES; ++i)
        directory[i] =
            (physicalBase + (i * NG_SIZE_2MB)) | leafFlags;

    parentEntry = NgMakeParentEntry(childTablePhysical, original);

    __asm__ volatile(
        "pushfq\n\t"
        "cli\n\t"
        "mov %%cr0, %%rax\n\t"
        "mov %%rax, %%rdx\n\t"
        "andq $-65537, %%rdx\n\t"
        "mov %%rdx, %%cr0\n\t"

        "movq %1, (%0)\n\t"
        "mfence\n\t"

        "mov %%rax, %%cr0\n\t"
        "popfq\n\t"

        :
        : "r"(entry), "r"(parentEntry)
        : "rax", "rdx", "memory", "cc"
    );

    NgFence();
    return true;
}

static bool NgSplit2MbPage(volatile u64 *entry)
{
    u64 original;
    u64 addressMask;
    u64 physicalBase;
    u64 childTablePhysical;
    u64 leafFlags;
    u64 parentEntry;

    volatile u64 *pageTable;

    original = *entry;

    if ((original & (NG_PTE_PRESENT | NG_PTE_PS)) !=
        (NG_PTE_PRESENT | NG_PTE_PS))
        return false;

    addressMask = gNgPhysicalMask & ~(NG_SIZE_2MB - 1ULL);
    physicalBase = original & addressMask;
    leafFlags = original & ~addressMask;

    leafFlags &= ~NG_PTE_PS;
    leafFlags &= ~NG_PTE_LARGE_PAT;

    if ((original & NG_PTE_LARGE_PAT) != 0)
        leafFlags |= NG_PTE_4K_PAT;

    if (!NgAllocatePageTable(&childTablePhysical, &pageTable))
        return false;

    for (u64 i = 0; i < NG_PT_ENTRIES; ++i)
        pageTable[i] =
            (physicalBase + (i * NG_PAGE_SIZE)) | leafFlags;

    parentEntry = NgMakeParentEntry(childTablePhysical, original);

    __asm__ volatile(
        "pushfq\n\t"
        "cli\n\t"
        "mov %%cr0, %%rax\n\t"
        "mov %%rax, %%rdx\n\t"
        "andq $-65537, %%rdx\n\t"
        "mov %%rdx, %%cr0\n\t"

        "movq %1, (%0)\n\t"
        "mfence\n\t"

        "mov %%rax, %%cr0\n\t"
        "popfq\n\t"

        :
        : "r"(entry), "r"(parentEntry)
        : "rax", "rdx", "memory", "cc"
    );

    NgFence();
    return true;
}

static volatile u64 *NgFindNullPte(u64 cr3Physical)
{
    u32 levels;
    u64 cr4;
    volatile u64 *table;

    cr4 = NgReadCr4();
    levels = ((cr4 & NG_CR4_LA57) != 0) ? 5U : 4U;

    table = NgMapPhysicalPage(cr3Physical);
    if (table == nullptr)
        return nullptr;

    for (int level = (int)levels; level >= 2; --level) {
        u64 value = table[0];
        u64 nextTablePhysical;

        if ((value & NG_PTE_PRESENT) == 0)
            return nullptr;

        if ((value & NG_PTE_PS) != 0)
            return nullptr;

        nextTablePhysical = value & gNgPhysicalMask;
        if (nextTablePhysical == 0)
            return nullptr;

        table = NgMapPhysicalPage(nextTablePhysical);
        if (table == nullptr)
            return nullptr;
    }

    return &table[0];
}

NG_STATUS __uefi_null_guard_enable(void)
{
    u32 physicalBits;
    u64 cr0;
    u64 cr3Physical;
    u64 cr4;
    volatile u64 *table;

    if ((NULL_GUARD_PROPERTY_MASK & NULL_DETECTION_UEFI) == 0)
        return NG_STATUS_NOT_ENABLED_BY_MASK;

    if (gNgInstalled)
        return NG_STATUS_SUCCESS;

    cr0 = NgReadCr0();
    cr4 = NgReadCr4();
    if ((cr0 & NG_CR0_PG) == 0 ||
        (cr4 & NG_CR4_PAE) == 0 ||
        (NgReadEfer() & NG_EFER_LMA) == 0)
        return NG_STATUS_NOT_IN_LONG_MODE;

    if (!NgGetMaxPhysicalAddressBits(&physicalBits))
        return NG_STATUS_CPUID_UNAVAILABLE;

    if (physicalBits < 32 || physicalBits > 52)
        return NG_STATUS_INVALID_PHYSICAL_ADDRESS_WIDTH;

    gNgPhysicalMask = ((1ULL << physicalBits) - 1ULL) & ~NG_PAGE_MASK;
    cr3Physical = NgReadCr3() & gNgPhysicalMask;
    if (cr3Physical == 0)
        return NG_STATUS_INVALID_CR3;

    table = NgMapPhysicalPage(cr3Physical);
    if (table == nullptr)
        return NG_STATUS_CANNOT_ACCESS_PAGE_TABLE;

    for (int level = (int)(((cr4 & NG_CR4_LA57) != 0) ? 5U : 4U);
         level >= 2;
         --level) {
        volatile u64 *entry = &table[0];
        u64 value = *entry;
        u64 nextTablePhysical;

        if ((value & NG_PTE_PRESENT) == 0) {
            NgInvalidatePageZero();
            return NG_STATUS_ALREADY_NOT_PRESENT;
        }

        if (level == 3 && (value & NG_PTE_PS) != 0) {
            if (!NgSplit1GbPage(entry))
                return NG_STATUS_PAGE_TABLE_POOL_EXHAUSTED;
            value = *entry;
        } else if (level == 2 && (value & NG_PTE_PS) != 0) {
            if (!NgSplit2MbPage(entry))
                return NG_STATUS_PAGE_TABLE_POOL_EXHAUSTED;
            value = *entry;
        } else if ((level == 5 || level == 4) &&
                   (value & NG_PTE_PS) != 0) {
            return NG_STATUS_UNSUPPORTED_LARGE_PAGE;
        }

        nextTablePhysical = value & gNgPhysicalMask;
        if (nextTablePhysical == 0)
            return NG_STATUS_INVALID_CR3;

        table = NgMapPhysicalPage(nextTablePhysical);
        if (table == nullptr)
            return NG_STATUS_CANNOT_ACCESS_PAGE_TABLE;
    }

    {
        volatile u64 *nullPte = &table[0];
        u64 original = *nullPte;

        if ((original & NG_PTE_PRESENT) == 0) {
            NgInvalidatePageZero();
            return NG_STATUS_ALREADY_NOT_PRESENT;
        }

        gNgInstalledPte = nullPte;
        gNgOriginalPte = original;
        gNgDisabledPte = original & ~NG_PTE_PRESENT;
        gNgInstalledCr3 = cr3Physical;

        *nullPte = gNgDisabledPte;
        NgFence();
        NgInvalidatePageZero();
        NgFence();

        gNgInstalled = true;
    }

    return NG_STATUS_SUCCESS;
}

NG_STATUS __uefi_null_guard_disable(void)
{
    u32 physicalBits;
    u64 currentCr3;
    volatile u64 *currentNullPte;

    if (!gNgInstalled || gNgInstalledPte == nullptr)
        return NG_STATUS_NOT_INSTALLED;

    if (!NgGetMaxPhysicalAddressBits(&physicalBits))
        return NG_STATUS_CPUID_UNAVAILABLE;

    if (physicalBits < 32 || physicalBits > 52)
        return NG_STATUS_INVALID_PHYSICAL_ADDRESS_WIDTH;

    gNgPhysicalMask = ((1ULL << physicalBits) - 1ULL) & ~NG_PAGE_MASK;
    currentCr3 = NgReadCr3() & gNgPhysicalMask;

    if (currentCr3 != gNgInstalledCr3)
        return NG_STATUS_PAGE_TABLES_CHANGED;

    currentNullPte = NgFindNullPte(currentCr3);
    if (currentNullPte == nullptr || currentNullPte != gNgInstalledPte)
        return NG_STATUS_PAGE_TABLES_CHANGED;

    if (*currentNullPte != gNgDisabledPte)
        return NG_STATUS_PAGE_TABLES_CHANGED;

    *currentNullPte = gNgOriginalPte;
    NgFence();
    NgInvalidatePageZero();
    NgFence();

    gNgInstalled = false;
    gNgInstalledPte = nullptr;
    gNgInstalledCr3 = 0;
    gNgOriginalPte = 0;
    gNgDisabledPte = 0;

    return NG_STATUS_SUCCESS;
}

NG_STATUS __uefi_null_guard_on_end_of_dxe(void)
{
    if ((NULL_GUARD_PROPERTY_MASK &
         NULL_DETECTION_DISABLE_AFTER_END_OF_DXE) == 0)
        return NG_STATUS_NOT_ENABLED_BY_MASK;
    return __uefi_null_guard_disable();
}

bool __uefi_null_guard_is_null_page_fault(u64 cr2, u64 pageFaultErrorCode)
{
    const u64 pagePresentBit = 1ULL << 0;

    return (cr2 < NG_PAGE_SIZE) &&
           ((pageFaultErrorCode & pagePresentBit) == 0);
}

bool __uefi_null_guard_is_installed(void)
{
    return gNgInstalled;
}

#else /* !__x86_64__ */

NG_STATUS __uefi_null_guard_enable(void)           { return NG_STATUS_UNSUPPORTED_ARCH; }
NG_STATUS __uefi_null_guard_disable(void)          { return NG_STATUS_UNSUPPORTED_ARCH; }
NG_STATUS __uefi_null_guard_on_end_of_dxe(void)    { return NG_STATUS_UNSUPPORTED_ARCH; }

bool __uefi_null_guard_is_null_page_fault(u64 cr2, u64 pageFaultErrorCode)
{
    (void)cr2;
    (void)pageFaultErrorCode;
    return false;
}

bool __uefi_null_guard_is_installed(void)          { return false; }

#endif /* __x86_64__ */
