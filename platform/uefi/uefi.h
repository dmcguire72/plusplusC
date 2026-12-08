// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef XXC_UEFI_H
#define XXC_UEFI_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char      UINT8;
typedef unsigned short     UINT16;
typedef unsigned int       UINT32;
typedef unsigned long long UINT64;

typedef signed char        INT8;
typedef signed short       INT16;
typedef signed int         INT32;
typedef signed long long   INT64;

typedef char               CHAR8;

#if defined(_WIN64) || \
    (defined(__SIZEOF_POINTER__) && (__SIZEOF_POINTER__ == 8))
typedef UINT64 UINTN;
typedef INT64  INTN;
#elif defined(_WIN32) || \
      (defined(__SIZEOF_POINTER__) && (__SIZEOF_POINTER__ == 4))
typedef UINT32 UINTN;
typedef INT32  INTN;
#else
#error "XXC_UEFI_H: unsupported or unknown pointer width"
#endif

typedef UINT8  BOOLEAN;
typedef UINT16 CHAR16;
typedef UINTN  EFI_STATUS;

typedef void *EFI_HANDLE;
typedef void *EFI_EVENT;

typedef UINT64 EFI_LBA;
typedef UINT64 EFI_PHYSICAL_ADDRESS;
typedef UINT64 EFI_VIRTUAL_ADDRESS;
typedef UINTN  EFI_TPL;

#if defined(_MSC_VER)
# if defined(_M_IX86)
#  define EFIAPI __cdecl
# else
#  define EFIAPI
# endif
#elif defined(__GNUC__) || defined(__clang__)
# if defined(__x86_64__)
#  define EFIAPI __attribute__((ms_abi))
# elif defined(__i386__)
#  define EFIAPI __attribute__((cdecl))
# else
#  define EFIAPI
# endif
#else
# define EFIAPI
#endif

#if defined(__cplusplus) || \
    (defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L))
# define XXC_INLINE static inline
#elif defined(_MSC_VER)
# define XXC_INLINE static __inline
#elif defined(__GNUC__)
# define XXC_INLINE static __inline__
#else
# define XXC_INLINE static
#endif

#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif
#ifndef OPTIONAL
#define OPTIONAL
#endif

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef NULL
# ifdef __cplusplus
#  define NULL 0
# else
#  define NULL ((void *)0)
# endif
#endif

#define MAX_UINT8   ((UINT8)0xFF)
#define MAX_UINT16  ((UINT16)0xFFFF)
#define MAX_UINT32  ((UINT32)0xFFFFFFFFU)
#define MAX_UINT64  ((UINT64)0xFFFFFFFFFFFFFFFFULL)
#define MAX_UINTN   ((UINTN)~(UINTN)0)
#define EFI_MAX_BIT (((UINTN)1) << ((sizeof(UINTN) * 8U) - 1U))

typedef struct {
    UINT32 Data1;
    UINT16 Data2;
    UINT16 Data3;
    UINT8  Data4[8];
} EFI_GUID;

XXC_INLINE BOOLEAN XXC_GuidEqual(const EFI_GUID *A, const EFI_GUID *B)
{
    UINTN i;
    if (A->Data1 != B->Data1 || A->Data2 != B->Data2 || A->Data3 != B->Data3)
        return FALSE;
    for (i = 0; i < 8; i++)
        if (A->Data4[i] != B->Data4[i])
            return FALSE;
    return TRUE;
}

typedef struct {
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderSize;
    UINT32 CRC32;
    UINT32 Reserved;
} EFI_TABLE_HEADER;

#define EFI_SYSTEM_TABLE_SIGNATURE       0x5453595320494249ULL
#define EFI_BOOT_SERVICES_SIGNATURE      0x56524553544F4F42ULL
#define EFI_RUNTIME_SERVICES_SIGNATURE   0x56524553544E5552ULL

#define EFI_2_110_SYSTEM_TABLE_REVISION  ((2U << 16) | 110U)
#define EFI_2_100_SYSTEM_TABLE_REVISION  ((2U << 16) | 100U)
#define EFI_2_90_SYSTEM_TABLE_REVISION   ((2U << 16) | 90U)
#define EFI_2_80_SYSTEM_TABLE_REVISION   ((2U << 16) | 80U)
#define EFI_2_70_SYSTEM_TABLE_REVISION   ((2U << 16) | 70U)
#define EFI_2_60_SYSTEM_TABLE_REVISION   ((2U << 16) | 60U)
#define EFI_2_50_SYSTEM_TABLE_REVISION   ((2U << 16) | 50U)
#define EFI_2_40_SYSTEM_TABLE_REVISION   ((2U << 16) | 40U)
#define EFI_2_31_SYSTEM_TABLE_REVISION   ((2U << 16) | 31U)
#define EFI_2_30_SYSTEM_TABLE_REVISION   ((2U << 16) | 30U)
#define EFI_2_20_SYSTEM_TABLE_REVISION   ((2U << 16) | 20U)
#define EFI_2_10_SYSTEM_TABLE_REVISION   ((2U << 16) | 10U)
#define EFI_2_00_SYSTEM_TABLE_REVISION   ((2U << 16) | 0U)
#define EFI_1_10_SYSTEM_TABLE_REVISION   ((1U << 16) | 10U)
#define EFI_1_02_SYSTEM_TABLE_REVISION   ((1U << 16) | 2U)

#define EFI_SYSTEM_TABLE_REVISION        EFI_2_110_SYSTEM_TABLE_REVISION
#define EFI_SPECIFICATION_VERSION        EFI_SYSTEM_TABLE_REVISION
#define EFI_BOOT_SERVICES_REVISION       EFI_SYSTEM_TABLE_REVISION
#define EFI_RUNTIME_SERVICES_REVISION    EFI_SYSTEM_TABLE_REVISION

#define EFIERR(a) \
    ((EFI_STATUS)(1ULL << ((sizeof(EFI_STATUS) * 8U) - 1U)) | (EFI_STATUS)(a))
#define EFI_ERR(a) EFIERR(a)
#define EFI_ERROR(Status) (((INTN)(Status)) < 0)

#define EFI_SUCCESS                ((EFI_STATUS)0)

#define EFI_WARN_UNKNOWN_GLYPH     ((EFI_STATUS)1)
#define EFI_WARN_DELETE_FAILURE    ((EFI_STATUS)2)
#define EFI_WARN_WRITE_FAILURE     ((EFI_STATUS)3)
#define EFI_WARN_BUFFER_TOO_SMALL  ((EFI_STATUS)4)
#define EFI_WARN_STALE_DATA        ((EFI_STATUS)5)
#define EFI_WARN_FILE_SYSTEM       ((EFI_STATUS)6)
#define EFI_WARN_RESET_REQUIRED    ((EFI_STATUS)7)

#define EFI_LOAD_ERROR             EFIERR(1)
#define EFI_INVALID_PARAMETER      EFIERR(2)
#define EFI_UNSUPPORTED            EFIERR(3)
#define EFI_BAD_BUFFER_SIZE        EFIERR(4)
#define EFI_BUFFER_TOO_SMALL       EFIERR(5)
#define EFI_NOT_READY              EFIERR(6)
#define EFI_DEVICE_ERROR           EFIERR(7)
#define EFI_WRITE_PROTECTED        EFIERR(8)
#define EFI_OUT_OF_RESOURCES       EFIERR(9)
#define EFI_VOLUME_CORRUPTED       EFIERR(10)
#define EFI_VOLUME_FULL            EFIERR(11)
#define EFI_NO_MEDIA               EFIERR(12)
#define EFI_MEDIA_CHANGED          EFIERR(13)
#define EFI_NOT_FOUND              EFIERR(14)
#define EFI_ACCESS_DENIED          EFIERR(15)
#define EFI_NO_RESPONSE            EFIERR(16)
#define EFI_NO_MAPPING             EFIERR(17)
#define EFI_TIMEOUT                EFIERR(18)
#define EFI_NOT_STARTED            EFIERR(19)
#define EFI_ALREADY_STARTED        EFIERR(20)
#define EFI_ABORTED                EFIERR(21)
#define EFI_ICMP_ERROR             EFIERR(22)
#define EFI_TFTP_ERROR             EFIERR(23)
#define EFI_PROTOCOL_ERROR         EFIERR(24)
#define EFI_INCOMPATIBLE_VERSION   EFIERR(25)
#define EFI_SECURITY_VIOLATION     EFIERR(26)
#define EFI_CRC_ERROR              EFIERR(27)
#define EFI_END_OF_MEDIA           EFIERR(28)
#define EFI_END_OF_FILE            EFIERR(31)
#define EFI_INVALID_LANGUAGE       EFIERR(32)
#define EFI_COMPROMISED_DATA       EFIERR(33)
#define EFI_IP_ADDRESS_CONFLICT    EFIERR(34)
#define EFI_HTTP_ERROR             EFIERR(35)
#define EFI_NETWORK_UNREACHABLE    EFIERR(100)
#define EFI_HOST_UNREACHABLE       EFIERR(101)
#define EFI_PROTOCOL_UNREACHABLE   EFIERR(102)
#define EFI_PORT_UNREACHABLE       EFIERR(103)
#define EFI_CONNECTION_FIN         EFIERR(104)
#define EFI_CONNECTION_RESET       EFIERR(105)
#define EFI_CONNECTION_REFUSED     EFIERR(106)

typedef enum {
    AllocateAnyPages,
    AllocateMaxAddress,
    AllocateAddress,
    MaxAllocateType
} EFI_ALLOCATE_TYPE;

typedef enum {
    EfiReservedMemoryType,
    EfiLoaderCode,
    EfiLoaderData,
    EfiBootServicesCode,
    EfiBootServicesData,
    EfiRuntimeServicesCode,
    EfiRuntimeServicesData,
    EfiConventionalMemory,
    EfiUnusableMemory,
    EfiACPIReclaimMemory,
    EfiACPIMemoryNVS,
    EfiMemoryMappedIO,
    EfiMemoryMappedIOPortSpace,
    EfiPalCode,
    EfiPersistentMemory,
    EfiUnacceptedMemoryType,
    EfiMaxMemoryType
} EFI_MEMORY_TYPE;

#define EFI_PAGE_SIZE                 4096U
#define EFI_PAGE_MASK                 0xFFFU
#define EFI_PAGE_SHIFT                12U
#define EFI_MEMORY_DESCRIPTOR_VERSION 1U

#define EFI_PAGES_TO_SIZE(Pages) (((UINT64)(Pages)) << EFI_PAGE_SHIFT)
#define EFI_SIZE_TO_PAGES(Size) \
    ((((UINT64)(Size)) >> EFI_PAGE_SHIFT) + \
     ((((UINT64)(Size)) & EFI_PAGE_MASK) ? 1U : 0U))

#define EFI_MEMORY_UC              0x0000000000000001ULL
#define EFI_MEMORY_WC              0x0000000000000002ULL
#define EFI_MEMORY_WT              0x0000000000000004ULL
#define EFI_MEMORY_WB              0x0000000000000008ULL
#define EFI_MEMORY_UCE             0x0000000000000010ULL
#define EFI_MEMORY_WP              0x0000000000001000ULL

#define EFI_MEMORY_RP              0x0000000000002000ULL
#define EFI_MEMORY_XP              0x0000000000004000ULL
#define EFI_MEMORY_NV              0x0000000000008000ULL
#define EFI_MEMORY_MORE_RELIABLE   0x0000000000010000ULL
#define EFI_MEMORY_RO              0x0000000000020000ULL
#define EFI_MEMORY_SP              0x0000000000040000ULL
#define EFI_MEMORY_CPU_CRYPTO      0x0000000000080000ULL

#define EFI_MEMORY_HOT_PLUGGABLE   0x0000000000100000ULL

#define EFI_MEMORY_RUNTIME         0x8000000000000000ULL
#define EFI_MEMORY_ISA_VALID       0x4000000000000000ULL
#define EFI_MEMORY_ISA_MASK        0x0FFFF00000000000ULL

#define EFI_CACHE_ATTRIBUTE_MASK \
    (EFI_MEMORY_UC | EFI_MEMORY_WC | EFI_MEMORY_WT | EFI_MEMORY_WB | \
     EFI_MEMORY_UCE | EFI_MEMORY_WP)
#define EFI_MEMORY_ACCESS_MASK \
    (EFI_MEMORY_RP | EFI_MEMORY_XP | EFI_MEMORY_RO)
#define EFI_MEMORY_ATTRIBUTE_MASK \
    (EFI_MEMORY_ACCESS_MASK | EFI_MEMORY_SP | EFI_MEMORY_CPU_CRYPTO)

typedef struct {
    UINT32 Type;
    EFI_PHYSICAL_ADDRESS PhysicalStart;
    EFI_VIRTUAL_ADDRESS  VirtualStart;
    UINT64 NumberOfPages;
    UINT64 Attribute;
} EFI_MEMORY_DESCRIPTOR;

#define NEXT_MEMORY_DESCRIPTOR(Ptr, Size) \
    ((EFI_MEMORY_DESCRIPTOR *)(((UINT8 *)(Ptr)) + (Size)))
#define PREVIOUS_MEMORY_DESCRIPTOR(Ptr, Size) \
    ((EFI_MEMORY_DESCRIPTOR *)(((UINT8 *)(Ptr)) - (Size)))

#define EVT_TIMER                         0x80000000U
#define EVT_RUNTIME                       0x40000000U
#define EVT_NOTIFY_WAIT                   0x00000100U
#define EVT_NOTIFY_SIGNAL                 0x00000200U
#define EVT_SIGNAL_EXIT_BOOT_SERVICES     0x00000201U
#define EVT_SIGNAL_VIRTUAL_ADDRESS_CHANGE 0x60000202U

#define TPL_APPLICATION  4U
#define TPL_CALLBACK     8U
#define TPL_NOTIFY       16U
#define TPL_HIGH_LEVEL   31U

typedef void (EFIAPI *EFI_EVENT_NOTIFY)(EFI_EVENT Event, void *Context);

typedef enum {
    TimerCancel,
    TimerPeriodic,
    TimerRelative
} EFI_TIMER_DELAY;

#define EFI_EVENT_GROUP_EXIT_BOOT_SERVICES \
    { 0x27abf055, 0xb1b8, 0x4c26, { 0x80, 0x48, 0x74, 0x8f, 0x37, 0xba, 0xa2, 0xdf } }
#define EFI_EVENT_GROUP_VIRTUAL_ADDRESS_CHANGE \
    { 0x13fa7698, 0xc831, 0x49c7, { 0x87, 0xea, 0x8f, 0x43, 0xfc, 0xc2, 0x51, 0x96 } }
#define EFI_EVENT_GROUP_MEMORY_MAP_CHANGE \
    { 0x78bee926, 0x692f, 0x48fd, { 0x9e, 0xdb, 0x01, 0x42, 0x2e, 0xf0, 0xd7, 0xab } }
#define EFI_EVENT_GROUP_READY_TO_BOOT \
    { 0x7ce88fb3, 0x4bd7, 0x4679, { 0x87, 0xa8, 0xa8, 0xd8, 0xde, 0xe5, 0x0d, 0x2b } }
#define EFI_EVENT_GROUP_RESET_SYSTEM \
    { 0x62da6a56, 0x13fb, 0x485a, { 0xa8, 0xda, 0xa3, 0xdd, 0x79, 0x12, 0xcb, 0x6b } }

typedef enum {
    EFI_NATIVE_INTERFACE
} EFI_INTERFACE_TYPE;

typedef enum {
    AllHandles,
    ByRegisterNotify,
    ByProtocol
} EFI_LOCATE_SEARCH_TYPE;

typedef struct {
    UINT8 Type;
    UINT8 SubType;
    UINT8 Length[2];
} EFI_DEVICE_PATH_PROTOCOL;

#define EFI_DEVICE_PATH_PROTOCOL_GUID \
    { 0x09576e91, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }

#define EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL  0x01U
#define EFI_OPEN_PROTOCOL_GET_PROTOCOL        0x02U
#define EFI_OPEN_PROTOCOL_TEST_PROTOCOL       0x04U
#define EFI_OPEN_PROTOCOL_BY_CHILD_CONTROLLER 0x08U
#define EFI_OPEN_PROTOCOL_BY_DRIVER           0x10U
#define EFI_OPEN_PROTOCOL_EXCLUSIVE           0x20U

typedef struct {
    EFI_HANDLE AgentHandle;
    EFI_HANDLE ControllerHandle;
    UINT32 Attributes;
    UINT32 OpenCount;
} EFI_OPEN_PROTOCOL_INFORMATION_ENTRY;

typedef struct {
    UINT16 Year;
    UINT8 Month;
    UINT8 Day;
    UINT8 Hour;
    UINT8 Minute;
    UINT8 Second;
    UINT8 Pad1;
    UINT32 Nanosecond;
    INT16 TimeZone;
    UINT8 Daylight;
    UINT8 Pad2;
} EFI_TIME;

#define EFI_UNSPECIFIED_TIMEZONE 0x07FF
#define EFI_TIME_ADJUST_DAYLIGHT 0x01U
#define EFI_TIME_IN_DAYLIGHT     0x02U

typedef struct {
    UINT32 Resolution;
    UINT32 Accuracy;
    BOOLEAN SetsToZero;
} EFI_TIME_CAPABILITIES;

typedef struct {
    UINT16 ScanCode;
    CHAR16 UnicodeChar;
} EFI_INPUT_KEY;

#define SCAN_NULL             0x0000U
#define SCAN_UP               0x0001U
#define SCAN_DOWN             0x0002U
#define SCAN_RIGHT            0x0003U
#define SCAN_LEFT             0x0004U
#define SCAN_HOME             0x0005U
#define SCAN_END              0x0006U
#define SCAN_INSERT           0x0007U
#define SCAN_DELETE           0x0008U
#define SCAN_PAGE_UP          0x0009U
#define SCAN_PAGE_DOWN        0x000AU
#define SCAN_F1               0x000BU
#define SCAN_F2               0x000CU
#define SCAN_F3               0x000DU
#define SCAN_F4               0x000EU
#define SCAN_F5               0x000FU
#define SCAN_F6               0x0010U
#define SCAN_F7               0x0011U
#define SCAN_F8               0x0012U
#define SCAN_F9               0x0013U
#define SCAN_F10              0x0014U
#define SCAN_F11              0x0015U
#define SCAN_F12              0x0016U
#define SCAN_ESC              0x0017U
#define SCAN_PAUSE            0x0048U
#define SCAN_F13              0x0068U
#define SCAN_F14              0x0069U
#define SCAN_F15              0x006AU
#define SCAN_F16              0x006BU
#define SCAN_F17              0x006CU
#define SCAN_F18              0x006DU
#define SCAN_F19              0x006EU
#define SCAN_F20              0x006FU
#define SCAN_F21              0x0070U
#define SCAN_F22              0x0071U
#define SCAN_F23              0x0072U
#define SCAN_F24              0x0073U
#define SCAN_MUTE             0x007FU
#define SCAN_VOLUME_UP        0x0080U
#define SCAN_VOLUME_DOWN      0x0081U
#define SCAN_BRIGHTNESS_UP    0x0100U
#define SCAN_BRIGHTNESS_DOWN  0x0101U
#define SCAN_SUSPEND          0x0102U
#define SCAN_HIBERNATE        0x0103U
#define SCAN_TOGGLE_DISPLAY   0x0104U
#define SCAN_RECOVERY         0x0105U
#define SCAN_EJECT            0x0106U

#define CHAR_NULL             0x0000U
#define CHAR_BACKSPACE        0x0008U
#define CHAR_TAB              0x0009U
#define CHAR_LINEFEED         0x000AU
#define CHAR_CARRIAGE_RETURN  0x000DU

#define EFI_SIMPLE_TEXT_INPUT_PROTOCOL_GUID \
    { 0x387477c1, 0x69c7, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }

typedef struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL EFI_SIMPLE_TEXT_INPUT_PROTOCOL;
typedef EFI_SIMPLE_TEXT_INPUT_PROTOCOL EFI_SIMPLE_TEXT_INPUT;

struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(
        EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *ReadKeyStroke)(
        EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This,
        EFI_INPUT_KEY *Key
    );
    EFI_EVENT WaitForKey;
};

#define EFI_BLACK         0x00U
#define EFI_BLUE          0x01U
#define EFI_GREEN         0x02U
#define EFI_CYAN          0x03U
#define EFI_RED           0x04U
#define EFI_MAGENTA       0x05U
#define EFI_BROWN         0x06U
#define EFI_LIGHTGRAY     0x07U
#define EFI_BRIGHT        0x08U
#define EFI_DARKGRAY      0x08U
#define EFI_LIGHTBLUE     0x09U
#define EFI_LIGHTGREEN    0x0AU
#define EFI_LIGHTCYAN     0x0BU
#define EFI_LIGHTRED      0x0CU
#define EFI_LIGHTMAGENTA  0x0DU
#define EFI_YELLOW        0x0EU
#define EFI_WHITE         0x0FU

#define EFI_BACKGROUND_BLACK      0x00U
#define EFI_BACKGROUND_BLUE       0x10U
#define EFI_BACKGROUND_GREEN      0x20U
#define EFI_BACKGROUND_CYAN       0x30U
#define EFI_BACKGROUND_RED        0x40U
#define EFI_BACKGROUND_MAGENTA    0x50U
#define EFI_BACKGROUND_BROWN      0x60U
#define EFI_BACKGROUND_LIGHTGRAY  0x70U

#define EFI_TEXT_ATTR(Fg, Bg) (((Fg) & 0x0FU) | (((Bg) & 0x0FU) << 4))

#define EFI_BOXDRAW_HORIZONTAL                   0x2500U
#define EFI_BOXDRAW_VERTICAL                     0x2502U
#define EFI_BOXDRAW_DOWN_RIGHT                   0x250CU
#define EFI_BOXDRAW_DOWN_LEFT                    0x2510U
#define EFI_BOXDRAW_UP_RIGHT                     0x2514U
#define EFI_BOXDRAW_UP_LEFT                      0x2518U
#define EFI_BOXDRAW_VERTICAL_RIGHT               0x251CU
#define EFI_BOXDRAW_VERTICAL_LEFT                0x2524U
#define EFI_BOXDRAW_DOWN_HORIZONTAL              0x252CU
#define EFI_BOXDRAW_UP_HORIZONTAL                0x2534U
#define EFI_BOXDRAW_VERTICAL_HORIZONTAL          0x253CU
#define EFI_BOXDRAW_DOUBLE_HORIZONTAL            0x2550U
#define EFI_BOXDRAW_DOUBLE_VERTICAL              0x2551U
#define EFI_BOXDRAW_DOWN_RIGHT_DOUBLE            0x2552U
#define EFI_BOXDRAW_DOWN_DOUBLE_RIGHT            0x2553U
#define EFI_BOXDRAW_DOUBLE_DOWN_RIGHT            0x2554U
#define EFI_BOXDRAW_DOWN_LEFT_DOUBLE             0x2555U
#define EFI_BOXDRAW_DOWN_DOUBLE_LEFT             0x2556U
#define EFI_BOXDRAW_DOUBLE_DOWN_LEFT             0x2557U
#define EFI_BOXDRAW_UP_RIGHT_DOUBLE              0x2558U
#define EFI_BOXDRAW_UP_DOUBLE_RIGHT              0x2559U
#define EFI_BOXDRAW_DOUBLE_UP_RIGHT              0x255AU
#define EFI_BOXDRAW_UP_LEFT_DOUBLE               0x255BU
#define EFI_BOXDRAW_UP_DOUBLE_LEFT               0x255CU
#define EFI_BOXDRAW_DOUBLE_UP_LEFT               0x255DU
#define EFI_BOXDRAW_VERTICAL_RIGHT_DOUBLE        0x255EU
#define EFI_BOXDRAW_VERTICAL_DOUBLE_RIGHT        0x255FU
#define EFI_BOXDRAW_DOUBLE_VERTICAL_RIGHT        0x2560U
#define EFI_BOXDRAW_VERTICAL_LEFT_DOUBLE         0x2561U
#define EFI_BOXDRAW_VERTICAL_DOUBLE_LEFT         0x2562U
#define EFI_BOXDRAW_DOUBLE_VERTICAL_LEFT         0x2563U
#define EFI_BOXDRAW_DOWN_HORIZONTAL_DOUBLE       0x2564U
#define EFI_BOXDRAW_DOWN_DOUBLE_HORIZONTAL       0x2565U
#define EFI_BOXDRAW_DOUBLE_DOWN_HORIZONTAL       0x2566U
#define EFI_BOXDRAW_UP_HORIZONTAL_DOUBLE         0x2567U
#define EFI_BOXDRAW_UP_DOUBLE_HORIZONTAL         0x2568U
#define EFI_BOXDRAW_DOUBLE_UP_HORIZONTAL         0x2569U
#define EFI_BOXDRAW_VERTICAL_HORIZONTAL_DOUBLE   0x256AU
#define EFI_BOXDRAW_VERTICAL_DOUBLE_HORIZONTAL   0x256BU
#define EFI_BOXDRAW_DOUBLE_VERTICAL_HORIZONTAL   0x256CU

#define EFI_BLOCKELEMENT_FULL_BLOCK              0x2588U
#define EFI_BLOCKELEMENT_LIGHT_SHADE             0x2591U
#define EFI_GEOMETRICSHAPE_UP_TRIANGLE           0x25B2U
#define EFI_GEOMETRICSHAPE_RIGHT_TRIANGLE        0x25BAU
#define EFI_GEOMETRICSHAPE_DOWN_TRIANGLE         0x25BCU
#define EFI_GEOMETRICSHAPE_LEFT_TRIANGLE         0x25C4U
#define EFI_ARROW_LEFT                           0x2190U
#define EFI_ARROW_UP                             0x2191U
#define EFI_ARROW_RIGHT                          0x2192U
#define EFI_ARROW_DOWN                           0x2193U

typedef struct {
    INT32 MaxMode;
    INT32 Mode;
    INT32 Attribute;
    INT32 CursorColumn;
    INT32 CursorRow;
    BOOLEAN CursorVisible;
} EFI_SIMPLE_TEXT_OUTPUT_MODE;

#define EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL_GUID \
    { 0x387477c2, 0x69c7, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT;

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *OutputString)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        CHAR16 *String
    );
    EFI_STATUS (EFIAPI *TestString)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        CHAR16 *String
    );
    EFI_STATUS (EFIAPI *QueryMode)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        UINTN ModeNumber,
        UINTN *Columns,
        UINTN *Rows
    );
    EFI_STATUS (EFIAPI *SetMode)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        UINTN ModeNumber
    );
    EFI_STATUS (EFIAPI *SetAttribute)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        UINTN Attribute
    );
    EFI_STATUS (EFIAPI *ClearScreen)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This
    );
    EFI_STATUS (EFIAPI *SetCursorPosition)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        UINTN Column,
        UINTN Row
    );
    EFI_STATUS (EFIAPI *EnableCursor)(
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
        BOOLEAN Visible
    );
    EFI_SIMPLE_TEXT_OUTPUT_MODE *Mode;
};

#define EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID \
    { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } }
#define EFI_GOP_GUID EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID

typedef enum {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly,
    PixelFormatMax
} EFI_GRAPHICS_PIXEL_FORMAT;

#define PixelRGBReserved8BitPerColor PixelRedGreenBlueReserved8BitPerColor
#define PixelBGRReserved8BitPerColor PixelBlueGreenRedReserved8BitPerColor

typedef struct {
    UINT32 RedMask;
    UINT32 GreenMask;
    UINT32 BlueMask;
    UINT32 ReservedMask;
} EFI_PIXEL_BITMASK;

typedef struct {
    UINT32 Version;
    UINT32 HorizontalResolution;
    UINT32 VerticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT PixelFormat;
    EFI_PIXEL_BITMASK PixelInformation;
    UINT32 PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef EFI_GRAPHICS_OUTPUT_MODE_INFORMATION EFI_GOP_MODE_INFO;

typedef struct {
    UINT32 MaxMode;
    UINT32 Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    UINTN SizeOfInfo;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE EFI_GOP_MODE;

typedef struct {
    UINT8 Blue;
    UINT8 Green;
    UINT8 Red;
    UINT8 Reserved;
} EFI_GRAPHICS_OUTPUT_BLT_PIXEL;

typedef EFI_GRAPHICS_OUTPUT_BLT_PIXEL EFI_GOP_BLT_PIXEL;

typedef enum {
    EfiBltVideoFill,
    EfiBltVideoToBltBuffer,
    EfiBltBufferToVideo,
    EfiBltVideoToVideo,
    EfiGraphicsOutputBltOperationMax
} EFI_GRAPHICS_OUTPUT_BLT_OPERATION;

typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GRAPHICS_OUTPUT_PROTOCOL;
typedef EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GOP;

struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *QueryMode)(
        EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
        UINT32 ModeNumber,
        UINTN *SizeOfInfo,
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **Info
    );
    EFI_STATUS (EFIAPI *SetMode)(
        EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
        UINT32 ModeNumber
    );
    EFI_STATUS (EFIAPI *Blt)(
        EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL *BltBuffer,
        EFI_GRAPHICS_OUTPUT_BLT_OPERATION BltOperation,
        UINTN SourceX,
        UINTN SourceY,
        UINTN DestinationX,
        UINTN DestinationY,
        UINTN Width,
        UINTN Height,
        UINTN Delta
    );
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
};

#define EFI_LOADED_IMAGE_PROTOCOL_GUID \
    { 0x5b1b31a1, 0x9562, 0x11d2, { 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_LOADED_IMAGE_GUID EFI_LOADED_IMAGE_PROTOCOL_GUID

#define EFI_LOADED_IMAGE_DEVICE_PATH_PROTOCOL_GUID \
    { 0xbc62157e, 0x3e33, 0x4fec, { 0x99, 0x20, 0x2d, 0x3b, 0x36, 0xd7, 0x50, 0xdf } }

#define EFI_LOADED_IMAGE_PROTOCOL_REVISION 0x1000U

typedef struct EFI_SYSTEM_TABLE EFI_SYSTEM_TABLE;

typedef struct EFI_LOADED_IMAGE_PROTOCOL EFI_LOADED_IMAGE_PROTOCOL;

struct EFI_LOADED_IMAGE_PROTOCOL {
    UINT32 Revision;
    EFI_HANDLE ParentHandle;
    EFI_SYSTEM_TABLE *SystemTable;
    EFI_HANDLE DeviceHandle;
    EFI_DEVICE_PATH_PROTOCOL *FilePath;
    void *Reserved;
    UINT32 LoadOptionsSize;
    void *LoadOptions;
    void *ImageBase;
    UINT64 ImageSize;
    EFI_MEMORY_TYPE ImageCodeType;
    EFI_MEMORY_TYPE ImageDataType;
    EFI_STATUS (EFIAPI *Unload)(EFI_HANDLE ImageHandle);
};

#define EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID \
    { 0x964e5b22, 0x6459, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_SIMPLE_FILE_SYSTEM_GUID EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID

#define EFI_FILE_INFO_GUID \
    { 0x09576e92, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_FILE_SYSTEM_INFO_GUID \
    { 0x09576e93, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_FILE_SYSTEM_VOLUME_LABEL_ID_GUID \
    { 0xdb47d7d3, 0xfe81, 0x11d3, { 0x9a, 0x35, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }

#define EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_REVISION 0x00010000ULL
#define EFI_FILE_PROTOCOL_REVISION               0x00010000ULL
#define EFI_FILE_PROTOCOL_REVISION2              0x00020000ULL
#define EFI_FILE_PROTOCOL_LATEST_REVISION        EFI_FILE_PROTOCOL_REVISION2

#define EFI_FILE_MODE_READ    0x0000000000000001ULL
#define EFI_FILE_MODE_WRITE   0x0000000000000002ULL
#define EFI_FILE_MODE_CREATE  0x8000000000000000ULL

#define EFI_FILE_READ_ONLY    0x0000000000000001ULL
#define EFI_FILE_HIDDEN       0x0000000000000002ULL
#define EFI_FILE_SYSTEM       0x0000000000000004ULL
#define EFI_FILE_RESERVED     0x0000000000000008ULL
#define EFI_FILE_DIRECTORY    0x0000000000000010ULL
#define EFI_FILE_ARCHIVE      0x0000000000000020ULL
#define EFI_FILE_VALID_ATTR   0x0000000000000037ULL

typedef struct {
    UINT64 Size;
    UINT64 FileSize;
    UINT64 PhysicalSize;
    EFI_TIME CreateTime;
    EFI_TIME LastAccessTime;
    EFI_TIME ModificationTime;
    UINT64 Attribute;
    CHAR16 FileName[1];
} EFI_FILE_INFO;

typedef struct {
    UINT64 Size;
    BOOLEAN ReadOnly;
    UINT64 VolumeSize;
    UINT64 FreeSpace;
    UINT32 BlockSize;
    CHAR16 VolumeLabel[1];
} EFI_FILE_SYSTEM_INFO;

typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
typedef EFI_FILE_PROTOCOL *EFI_FILE_HANDLE;

typedef struct {
    EFI_EVENT Event;
    EFI_STATUS Status;
    UINTN BufferSize;
    void *Buffer;
} EFI_FILE_IO_TOKEN;

struct EFI_FILE_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *Open)(
        EFI_FILE_PROTOCOL *This,
        EFI_FILE_PROTOCOL **NewHandle,
        CHAR16 *FileName,
        UINT64 OpenMode,
        UINT64 Attributes
    );
    EFI_STATUS (EFIAPI *Close)(EFI_FILE_PROTOCOL *This);
    EFI_STATUS (EFIAPI *Delete)(EFI_FILE_PROTOCOL *This);
    EFI_STATUS (EFIAPI *Read)(
        EFI_FILE_PROTOCOL *This,
        UINTN *BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *Write)(
        EFI_FILE_PROTOCOL *This,
        UINTN *BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *GetPosition)(
        EFI_FILE_PROTOCOL *This,
        UINT64 *Position
    );
    EFI_STATUS (EFIAPI *SetPosition)(
        EFI_FILE_PROTOCOL *This,
        UINT64 Position
    );
    EFI_STATUS (EFIAPI *GetInfo)(
        EFI_FILE_PROTOCOL *This,
        EFI_GUID *InformationType,
        UINTN *BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *SetInfo)(
        EFI_FILE_PROTOCOL *This,
        EFI_GUID *InformationType,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *Flush)(EFI_FILE_PROTOCOL *This);

    EFI_STATUS (EFIAPI *OpenEx)(
        EFI_FILE_PROTOCOL *This,
        EFI_FILE_PROTOCOL **NewHandle,
        CHAR16 *FileName,
        UINT64 OpenMode,
        UINT64 Attributes,
        EFI_FILE_IO_TOKEN *Token
    );
    EFI_STATUS (EFIAPI *ReadEx)(
        EFI_FILE_PROTOCOL *This,
        EFI_FILE_IO_TOKEN *Token
    );
    EFI_STATUS (EFIAPI *WriteEx)(
        EFI_FILE_PROTOCOL *This,
        EFI_FILE_IO_TOKEN *Token
    );
    EFI_STATUS (EFIAPI *FlushEx)(
        EFI_FILE_PROTOCOL *This,
        EFI_FILE_IO_TOKEN *Token
    );
};

typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *OpenVolume)(
        EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *This,
        EFI_FILE_PROTOCOL **Root
    );
};

typedef enum {
    EfiResetCold,
    EfiResetWarm,
    EfiResetShutdown,
    EfiResetPlatformSpecific
} EFI_RESET_TYPE;

typedef void (EFIAPI *EFI_RESET_SYSTEM)(
    EFI_RESET_TYPE ResetType,
    EFI_STATUS ResetStatus,
    UINTN DataSize,
    void *ResetData
);

typedef struct {
    EFI_GUID CapsuleGuid;
    UINT32 HeaderSize;
    UINT32 Flags;
    UINT32 CapsuleImageSize;
} EFI_CAPSULE_HEADER;

#define CAPSULE_FLAGS_PERSIST_ACROSS_RESET  0x00010000U
#define CAPSULE_FLAGS_POPULATE_SYSTEM_TABLE 0x00020000U
#define CAPSULE_FLAGS_INITIATE_RESET        0x00040000U

typedef struct {
    UINT64 Length;
    union {
        EFI_PHYSICAL_ADDRESS DataBlock;
        EFI_PHYSICAL_ADDRESS ContinuationPointer;
    } Union;
} EFI_CAPSULE_BLOCK_DESCRIPTOR;

#define EFI_VARIABLE_NON_VOLATILE                          0x00000001U
#define EFI_VARIABLE_BOOTSERVICE_ACCESS                    0x00000002U
#define EFI_VARIABLE_RUNTIME_ACCESS                        0x00000004U
#define EFI_VARIABLE_HARDWARE_ERROR_RECORD                 0x00000008U
#define EFI_VARIABLE_AUTHENTICATED_WRITE_ACCESS            0x00000010U /* deprecated */
#define EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS 0x00000020U
#define EFI_VARIABLE_APPEND_WRITE                          0x00000040U
#define EFI_VARIABLE_ENHANCED_AUTHENTICATED_ACCESS         0x00000080U

#define EFI_GLOBAL_VARIABLE_GUID \
    { 0x8be4df61, 0x93ca, 0x11d2, { 0xaa, 0x0d, 0x00, 0xe0, 0x98, 0x03, 0x2b, 0x8c } }


typedef struct {
    EFI_TABLE_HEADER Hdr;

    EFI_TPL (EFIAPI *RaiseTPL)(EFI_TPL NewTpl);
    void (EFIAPI *RestoreTPL)(EFI_TPL OldTpl);

    EFI_STATUS (EFIAPI *AllocatePages)(
        EFI_ALLOCATE_TYPE AllocateType,
        EFI_MEMORY_TYPE MemoryType,
        UINTN Pages,
        EFI_PHYSICAL_ADDRESS *Memory
    );
    EFI_STATUS (EFIAPI *FreePages)(
        EFI_PHYSICAL_ADDRESS Memory,
        UINTN Pages
    );
    EFI_STATUS (EFIAPI *GetMemoryMap)(
        UINTN *MemoryMapSize,
        EFI_MEMORY_DESCRIPTOR *MemoryMap,
        UINTN *MapKey,
        UINTN *DescriptorSize,
        UINT32 *DescriptorVersion
    );
    EFI_STATUS (EFIAPI *AllocatePool)(
        EFI_MEMORY_TYPE PoolType,
        UINTN Size,
        void **Buffer
    );
    EFI_STATUS (EFIAPI *FreePool)(void *Buffer);

    EFI_STATUS (EFIAPI *CreateEvent)(
        UINT32 Type,
        EFI_TPL NotifyTpl,
        EFI_EVENT_NOTIFY NotifyFunction,
        void *NotifyContext,
        EFI_EVENT *Event
    );
    EFI_STATUS (EFIAPI *SetTimer)(
        EFI_EVENT Event,
        EFI_TIMER_DELAY Type,
        UINT64 TriggerTime
    );
    EFI_STATUS (EFIAPI *WaitForEvent)(
        UINTN NumberOfEvents,
        EFI_EVENT *Event,
        UINTN *Index
    );
    EFI_STATUS (EFIAPI *SignalEvent)(EFI_EVENT Event);
    EFI_STATUS (EFIAPI *CloseEvent)(EFI_EVENT Event);
    EFI_STATUS (EFIAPI *CheckEvent)(EFI_EVENT Event);

    EFI_STATUS (EFIAPI *InstallProtocolInterface)(
        EFI_HANDLE *Handle,
        EFI_GUID *Protocol,
        EFI_INTERFACE_TYPE InterfaceType,
        void *Interface
    );
    EFI_STATUS (EFIAPI *ReinstallProtocolInterface)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        void *OldInterface,
        void *NewInterface
    );
    EFI_STATUS (EFIAPI *UninstallProtocolInterface)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        void *Interface
    );
    EFI_STATUS (EFIAPI *HandleProtocol)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        void **Interface
    );
    void *Reserved;
    EFI_STATUS (EFIAPI *RegisterProtocolNotify)(
        EFI_GUID *Protocol,
        EFI_EVENT Event,
        void **Registration
    );
    EFI_STATUS (EFIAPI *LocateHandle)(
        EFI_LOCATE_SEARCH_TYPE SearchType,
        EFI_GUID *Protocol,
        void *SearchKey,
        UINTN *BufferSize,
        EFI_HANDLE *Buffer
    );
    EFI_STATUS (EFIAPI *LocateDevicePath)(
        EFI_GUID *Protocol,
        EFI_DEVICE_PATH_PROTOCOL **DevicePath,
        EFI_HANDLE *Device
    );
    EFI_STATUS (EFIAPI *InstallConfigurationTable)(
        EFI_GUID *Guid,
        void *Table
    );

    EFI_STATUS (EFIAPI *LoadImage)(
        BOOLEAN BootPolicy,
        EFI_HANDLE ParentImageHandle,
        EFI_DEVICE_PATH_PROTOCOL *DevicePath,
        void *SourceBuffer,
        UINTN SourceSize,
        EFI_HANDLE *ImageHandle
    );
    EFI_STATUS (EFIAPI *StartImage)(
        EFI_HANDLE ImageHandle,
        UINTN *ExitDataSize,
        CHAR16 **ExitData
    );
    EFI_STATUS (EFIAPI *Exit)(
        EFI_HANDLE ImageHandle,
        EFI_STATUS ExitStatus,
        UINTN ExitDataSize,
        CHAR16 *ExitData
    );
    EFI_STATUS (EFIAPI *UnloadImage)(EFI_HANDLE ImageHandle);
    EFI_STATUS (EFIAPI *ExitBootServices)(
        EFI_HANDLE ImageHandle,
        UINTN MapKey
    );

    EFI_STATUS (EFIAPI *GetNextMonotonicCount)(UINT64 *Count);
    EFI_STATUS (EFIAPI *Stall)(UINTN Microseconds);
    EFI_STATUS (EFIAPI *SetWatchdogTimer)(
        UINTN Timeout,
        UINT64 WatchdogCode,
        UINTN DataSize,
        CHAR16 *WatchdogData
    );

    EFI_STATUS (EFIAPI *ConnectController)(
        EFI_HANDLE ControllerHandle,
        EFI_HANDLE *DriverImageHandle,
        EFI_DEVICE_PATH_PROTOCOL *RemainingDevicePath,
        BOOLEAN Recursive
    );
    EFI_STATUS (EFIAPI *DisconnectController)(
        EFI_HANDLE ControllerHandle,
        EFI_HANDLE DriverImageHandle,
        EFI_HANDLE ChildHandle
    );

    EFI_STATUS (EFIAPI *OpenProtocol)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        void **Interface,
        EFI_HANDLE AgentHandle,
        EFI_HANDLE ControllerHandle,
        UINT32 Attributes
    );
    EFI_STATUS (EFIAPI *CloseProtocol)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        EFI_HANDLE AgentHandle,
        EFI_HANDLE ControllerHandle
    );
    EFI_STATUS (EFIAPI *OpenProtocolInformation)(
        EFI_HANDLE Handle,
        EFI_GUID *Protocol,
        EFI_OPEN_PROTOCOL_INFORMATION_ENTRY **EntryBuffer,
        UINTN *EntryCount
    );

    EFI_STATUS (EFIAPI *ProtocolsPerHandle)(
        EFI_HANDLE Handle,
        EFI_GUID ***ProtocolBuffer,
        UINTN *ProtocolBufferCount
    );
    EFI_STATUS (EFIAPI *LocateHandleBuffer)(
        EFI_LOCATE_SEARCH_TYPE SearchType,
        EFI_GUID *Protocol,
        void *SearchKey,
        UINTN *NoHandles,
        EFI_HANDLE **Buffer
    );
    EFI_STATUS (EFIAPI *LocateProtocol)(
        EFI_GUID *Protocol,
        void *Registration,
        void **Interface
    );
    EFI_STATUS (EFIAPI *InstallMultipleProtocolInterfaces)(
        EFI_HANDLE *Handle,
        ...
    );
    EFI_STATUS (EFIAPI *UninstallMultipleProtocolInterfaces)(
        EFI_HANDLE Handle,
        ...
    );

    EFI_STATUS (EFIAPI *CalculateCrc32)(
        void *Data,
        UINTN DataSize,
        UINT32 *Crc32
    );
    void (EFIAPI *CopyMem)(
        void *Destination,
        void *Source,
        UINTN Length
    );
    void (EFIAPI *SetMem)(
        void *Buffer,
        UINTN Size,
        UINT8 Value
    );
    EFI_STATUS (EFIAPI *CreateEventEx)(
        UINT32 Type,
        EFI_TPL NotifyTpl,
        EFI_EVENT_NOTIFY NotifyFunction,
        const void *NotifyContext,
        const EFI_GUID *EventGroup,
        EFI_EVENT *Event
    );
} EFI_BOOT_SERVICES;

typedef struct {
    EFI_TABLE_HEADER Hdr;

    EFI_STATUS (EFIAPI *GetTime)(
        EFI_TIME *Time,
        EFI_TIME_CAPABILITIES *Capabilities
    );
    EFI_STATUS (EFIAPI *SetTime)(EFI_TIME *Time);
    EFI_STATUS (EFIAPI *GetWakeupTime)(
        BOOLEAN *Enabled,
        BOOLEAN *Pending,
        EFI_TIME *Time
    );
    EFI_STATUS (EFIAPI *SetWakeupTime)(BOOLEAN Enable, EFI_TIME *Time);

    EFI_STATUS (EFIAPI *SetVirtualAddressMap)(
        UINTN MemoryMapSize,
        UINTN DescriptorSize,
        UINT32 DescriptorVersion,
        EFI_MEMORY_DESCRIPTOR *VirtualMap
    );
    EFI_STATUS (EFIAPI *ConvertPointer)(
        UINTN DebugDisposition,
        void **Address
    );

    EFI_STATUS (EFIAPI *GetVariable)(
        CHAR16 *VariableName,
        EFI_GUID *VendorGuid,
        UINT32 *Attributes,
        UINTN *DataSize,
        void *Data
    );
    EFI_STATUS (EFIAPI *GetNextVariableName)(
        UINTN *VariableNameSize,
        CHAR16 *VariableName,
        EFI_GUID *VendorGuid
    );
    EFI_STATUS (EFIAPI *SetVariable)(
        CHAR16 *VariableName,
        EFI_GUID *VendorGuid,
        UINT32 Attributes,
        UINTN DataSize,
        void *Data
    );

    EFI_STATUS (EFIAPI *GetNextHighMonotonicCount)(UINT32 *HighCount);
    void (EFIAPI *ResetSystem)(
        EFI_RESET_TYPE ResetType,
        EFI_STATUS ResetStatus,
        UINTN DataSize,
        void *ResetData
    );

    EFI_STATUS (EFIAPI *UpdateCapsule)(
        EFI_CAPSULE_HEADER **CapsuleHeaderArray,
        UINTN CapsuleCount,
        EFI_PHYSICAL_ADDRESS ScatterGatherList
    );
    EFI_STATUS (EFIAPI *QueryCapsuleCapabilities)(
        EFI_CAPSULE_HEADER **CapsuleHeaderArray,
        UINTN CapsuleCount,
        UINT64 *MaximumCapsuleSize,
        EFI_RESET_TYPE *ResetType
    );
    EFI_STATUS (EFIAPI *QueryVariableInfo)(
        UINT32 Attributes,
        UINT64 *MaximumVariableStorageSize,
        UINT64 *RemainingVariableStorageSize,
        UINT64 *MaximumVariableSize
    );
} EFI_RUNTIME_SERVICES;

typedef struct {
    EFI_GUID VendorGuid;
    void *VendorTable;
} EFI_CONFIGURATION_TABLE;

struct EFI_SYSTEM_TABLE {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor;
    UINT32 FirmwareRevision;

    EFI_HANDLE ConsoleInHandle;
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn;

    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;

    EFI_HANDLE StandardErrorHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;

    EFI_RUNTIME_SERVICES *RuntimeServices;
    EFI_BOOT_SERVICES *BootServices;

    UINTN NumberOfTableEntries;
    EFI_CONFIGURATION_TABLE *ConfigurationTable;
};

typedef EFI_STATUS (EFIAPI *EFI_IMAGE_ENTRY_POINT)(
    EFI_HANDLE ImageHandle,
    EFI_SYSTEM_TABLE *SystemTable
);

#define EFI_ACPI_20_TABLE_GUID \
    { 0x8868e871, 0xe4f1, 0x11d3, { 0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 } }
#define EFI_ACPI_TABLE_GUID \
    { 0xeb9d2d30, 0x2d88, 0x11d3, { 0x9a, 0x16, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }
#define EFI_SMBIOS_TABLE_GUID \
    { 0xeb9d2d31, 0x2d88, 0x11d3, { 0x9a, 0x16, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }
#define EFI_SMBIOS3_TABLE_GUID \
    { 0xf2fd1544, 0x9794, 0x4a2c, { 0x99, 0x2e, 0xe5, 0xbb, 0xcf, 0x20, 0xe3, 0x94 } }
#define EFI_DTB_TABLE_GUID \
    { 0xb1b621d5, 0xf19c, 0x41a5, { 0x83, 0x0b, 0xd9, 0x15, 0x2c, 0x69, 0xaa, 0xe0 } }
#define EFI_SYSTEM_RESOURCE_TABLE_GUID \
    { 0xb122a263, 0x3661, 0x4f68, { 0x99, 0x29, 0x78, 0xf8, 0xb0, 0xd6, 0x21, 0x80 } }
#define EFI_RT_PROPERTIES_TABLE_GUID \
    { 0xeb66918a, 0x7eef, 0x402a, { 0x84, 0x2e, 0x93, 0x1d, 0x21, 0xc3, 0x8a, 0xe9 } }
#define EFI_MEMORY_ATTRIBUTES_TABLE_GUID \
    { 0xdcfa911d, 0x26eb, 0x469f, { 0xa2, 0x20, 0x38, 0xb7, 0xdc, 0x46, 0x12, 0x20 } }
#define EFI_CONFORMANCE_PROFILES_TABLE_GUID \
    { 0x36122546, 0xf7e7, 0x4c8f, { 0xbd, 0x9b, 0xeb, 0x85, 0x25, 0xb5, 0x0c, 0x0b } }

typedef struct {
    UINT16 Version;
    UINT16 Length;
    UINT32 RuntimeServicesSupported;
} EFI_RT_PROPERTIES_TABLE;

#define EFI_RT_PROPERTIES_TABLE_VERSION 0x1U

#define EFI_RT_SUPPORTED_GET_TIME                    0x0001U
#define EFI_RT_SUPPORTED_SET_TIME                    0x0002U
#define EFI_RT_SUPPORTED_GET_WAKEUP_TIME             0x0004U
#define EFI_RT_SUPPORTED_SET_WAKEUP_TIME             0x0008U
#define EFI_RT_SUPPORTED_GET_VARIABLE                0x0010U
#define EFI_RT_SUPPORTED_GET_NEXT_VARIABLE_NAME      0x0020U
#define EFI_RT_SUPPORTED_SET_VARIABLE                0x0040U
#define EFI_RT_SUPPORTED_SET_VIRTUAL_ADDRESS_MAP     0x0080U
#define EFI_RT_SUPPORTED_CONVERT_POINTER             0x0100U
#define EFI_RT_SUPPORTED_GET_NEXT_HIGH_MONOTONIC_COUNT 0x0200U
#define EFI_RT_SUPPORTED_RESET_SYSTEM                0x0400U
#define EFI_RT_SUPPORTED_UPDATE_CAPSULE              0x0800U
#define EFI_RT_SUPPORTED_QUERY_CAPSULE_CAPABILITIES  0x1000U
#define EFI_RT_SUPPORTED_QUERY_VARIABLE_INFO         0x2000U

typedef struct {
    UINT32 Version;
    UINT32 NumberOfEntries;
    UINT32 DescriptorSize;
    UINT32 Flags;
    /* EFI_MEMORY_DESCRIPTOR Entry[]; */
} EFI_MEMORY_ATTRIBUTES_TABLE;

#define EFI_MEMORY_ATTRIBUTES_TABLE_VERSION                       2U
#define EFI_MEMORY_ATTRIBUTES_FLAGS_RT_FORWARD_CONTROL_FLOW_GUARD 0x1U

typedef struct {
    UINT16 Version;
    UINT16 NumberOfProfiles;
    EFI_GUID ConformanceProfiles[1];
} EFI_CONFORMANCE_PROFILES_TABLE;

#define EFI_CONFORMANCE_PROFILES_TABLE_VERSION 1U

typedef struct {
    EFI_GUID FwClass;
    UINT32 FwType;
    UINT32 FwVersion;
    UINT32 LowestSupportedFwVersion;
    UINT32 CapsuleFlags;
    UINT32 LastAttemptVersion;
    UINT32 LastAttemptStatus;
} EFI_SYSTEM_RESOURCE_ENTRY;

typedef struct {
    UINT32 FwResourceCount;
    UINT32 FwResourceCountMax;
    UINT64 FwResourceVersion;
    /* EFI_SYSTEM_RESOURCE_ENTRY Entries[]; */
} EFI_SYSTEM_RESOURCE_TABLE;

#define ESRT_FIRMWARE_RESOURCE_VERSION 1U
#define ESRT_FW_TYPE_UNKNOWN           0U
#define ESRT_FW_TYPE_SYSTEMFIRMWARE    1U
#define ESRT_FW_TYPE_DEVICEFIRMWARE    2U
#define ESRT_FW_TYPE_UEFIDRIVER        3U

#define EFI_RNG_PROTOCOL_GUID \
    { 0x3152bca5, 0xeade, 0x433d, { 0x86, 0x2e, 0xc0, 0x1c, 0xdc, 0x29, 0x1f, 0x44 } }

#define EFI_RNG_ALGORITHM_SP800_90_HASH_256_GUID \
    { 0xa7af67cb, 0x603b, 0x4d42, { 0xba, 0x21, 0x70, 0xbf, 0xb6, 0x29, 0x3f, 0x96 } }
#define EFI_RNG_ALGORITHM_SP800_90_HMAC_256_GUID \
    { 0xc5149b43, 0xae85, 0x4f53, { 0x99, 0x82, 0xb9, 0x43, 0x35, 0xd3, 0xa9, 0xe7 } }
#define EFI_RNG_ALGORITHM_SP800_90_CTR_256_GUID \
    { 0x44f0de6e, 0x4d8c, 0x4045, { 0xa8, 0xc7, 0x4d, 0xd1, 0x68, 0x85, 0x6b, 0x9e } }
#define EFI_RNG_ALGORITHM_X9_31_3DES_GUID \
    { 0x63c4785a, 0xca34, 0x4012, { 0xa3, 0xc8, 0x0b, 0x6a, 0x32, 0x4f, 0x55, 0x46 } }
#define EFI_RNG_ALGORITHM_X9_31_AES_GUID \
    { 0xacd03321, 0x777e, 0x4d3d, { 0xb1, 0xc8, 0x20, 0xcf, 0xd8, 0x88, 0x20, 0xc9 } }
#define EFI_RNG_ALGORITHM_RAW \
    { 0xe43176d7, 0xb6e8, 0x4827, { 0xb7, 0x84, 0x7f, 0xfd, 0xc4, 0xb6, 0x85, 0x61 } }

typedef struct EFI_RNG_PROTOCOL EFI_RNG_PROTOCOL;
struct EFI_RNG_PROTOCOL {
    EFI_STATUS (EFIAPI *GetInfo)(
        EFI_RNG_PROTOCOL *This,
        UINTN *RNGAlgorithmListSize,
        EFI_GUID *RNGAlgorithmList
    );
    EFI_STATUS (EFIAPI *GetRNG)(
        EFI_RNG_PROTOCOL *This,
        EFI_GUID *RNGAlgorithm,
        UINTN RNGValueLength,
        UINT8 *RNGValue
    );
};

typedef struct { UINT8 Addr[32]; } EFI_MAC_ADDRESS;
typedef struct { UINT8 Addr[4];  } EFI_IPv4_ADDRESS;
typedef struct { UINT8 Addr[16]; } EFI_IPv6_ADDRESS;
typedef union {
    UINT32 Addr[4];
    EFI_IPv4_ADDRESS v4;
    EFI_IPv6_ADDRESS v6;
} EFI_IP_ADDRESS;

#define EFI_DP_TYPE_MASK        0x7FU
#define EFI_DP_TYPE_UNPACKED    0x80U

#define HARDWARE_DEVICE_PATH    0x01U
#define ACPI_DEVICE_PATH        0x02U
#define MESSAGING_DEVICE_PATH   0x03U
#define MEDIA_DEVICE_PATH       0x04U
#define BBS_DEVICE_PATH         0x05U
#define END_DEVICE_PATH_TYPE    0x7FU

#define END_INSTANCE_DEVICE_PATH_SUBTYPE 0x01U
#define END_ENTIRE_DEVICE_PATH_SUBTYPE   0xFFU

#define HW_PCI_DP               0x01U
#define HW_PCCARD_DP            0x02U
#define HW_MEMMAP_DP            0x03U
#define HW_VENDOR_DP            0x04U
#define HW_CONTROLLER_DP        0x05U
#define HW_BMC_DP               0x06U

#define ACPI_DP                 0x01U
#define ACPI_EXTENDED_DP        0x02U
#define ACPI_ADR_DP             0x03U
#define ACPI_NVDIMM_DP          0x04U

#define MSG_ATAPI_DP            0x01U
#define MSG_SCSI_DP             0x02U
#define MSG_FIBRECHANNEL_DP     0x03U
#define MSG_1394_DP             0x04U
#define MSG_USB_DP              0x05U
#define MSG_I2O_DP              0x06U
#define MSG_INFINIBAND_DP       0x09U
#define MSG_VENDOR_DP           0x0AU
#define MSG_MAC_ADDR_DP         0x0BU
#define MSG_IPv4_DP             0x0CU
#define MSG_IPv6_DP             0x0DU
#define MSG_UART_DP             0x0EU
#define MSG_USB_CLASS_DP        0x0FU
#define MSG_USB_WWID_DP         0x10U
#define MSG_DEVICE_LOGICAL_UNIT_DP 0x11U
#define MSG_SATA_DP             0x12U
#define MSG_ISCSI_DP            0x13U
#define MSG_VLAN_DP             0x14U
#define MSG_FIBRECHANNELEX_DP   0x15U
#define MSG_SASEX_DP            0x16U
#define MSG_NVME_NAMESPACE_DP   0x17U
#define MSG_URI_DP              0x18U
#define MSG_UFS_DP              0x19U
#define MSG_SD_DP               0x1AU
#define MSG_BLUETOOTH_DP        0x1BU
#define MSG_WIFI_DP             0x1CU
#define MSG_EMMC_DP             0x1DU
#define MSG_BLUETOOTH_LE_DP     0x1EU
#define MSG_DNS_DP              0x1FU
#define MSG_REST_SERVICE_DP     0x20U
#define MSG_NVME_OF_NS_DP       0x21U

#define MEDIA_HARDDRIVE_DP      0x01U
#define MEDIA_CDROM_DP          0x02U
#define MEDIA_VENDOR_DP         0x03U
#define MEDIA_FILEPATH_DP       0x04U
#define MEDIA_PROTOCOL_DP       0x05U
#define MEDIA_PIWG_FW_FILE_DP   0x06U
#define MEDIA_PIWG_FW_VOL_DP    0x07U
#define MEDIA_RELATIVE_OFFSET_RANGE_DP 0x08U
#define MEDIA_RAM_DISK_DP       0x09U

#define BBS_BBS_DP              0x01U

#define MBR_TYPE_PCAT           0x01U
#define MBR_TYPE_EFI_PARTITION_TABLE_HEADER 0x02U
#define NO_DISK_SIGNATURE       0x00U
#define SIGNATURE_TYPE_MBR      0x01U
#define SIGNATURE_TYPE_GUID     0x02U

#define EFI_DP_TYPE(Node)    (((EFI_DEVICE_PATH_PROTOCOL *)(Node))->Type & EFI_DP_TYPE_MASK)
#define EFI_DP_SUBTYPE(Node) (((EFI_DEVICE_PATH_PROTOCOL *)(Node))->SubType)
#define EFI_DP_NODE_LENGTH(Node) \
    ((UINTN)((EFI_DEVICE_PATH_PROTOCOL *)(Node))->Length[0] | \
     ((UINTN)((EFI_DEVICE_PATH_PROTOCOL *)(Node))->Length[1] << 8))
#define EFI_DP_NEXT_NODE(Node) \
    ((EFI_DEVICE_PATH_PROTOCOL *)(((UINT8 *)(Node)) + EFI_DP_NODE_LENGTH(Node)))
#define EFI_DP_IS_END(Node)        (EFI_DP_TYPE(Node) == END_DEVICE_PATH_TYPE)
#define EFI_DP_IS_END_ENTIRE(Node) \
    (EFI_DP_IS_END(Node) && EFI_DP_SUBTYPE(Node) == END_ENTIRE_DEVICE_PATH_SUBTYPE)
#define EFI_DP_IS_END_INSTANCE(Node) \
    (EFI_DP_IS_END(Node) && EFI_DP_SUBTYPE(Node) == END_INSTANCE_DEVICE_PATH_SUBTYPE)

#define PNP_EISA_ID_CONST 0x41D0U
#define EISA_PNP_ID(PnpId) ((((UINT32)(PnpId)) << 16) | PNP_EISA_ID_CONST)
#define EFI_PNP_ID(PnpId)  EISA_PNP_ID(PnpId)

#pragma pack(push, 1)

typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT8 Function; UINT8 Device; } PCI_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT8 FunctionNumber; } PCCARD_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 MemoryType;
    EFI_PHYSICAL_ADDRESS StartingAddress;
    EFI_PHYSICAL_ADDRESS EndingAddress;
} MEMMAP_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; EFI_GUID Guid; /* vendor data follows */ } VENDOR_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT32 ControllerNumber; } CONTROLLER_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT8 InterfaceType; UINT64 BaseAddress; } BMC_DEVICE_PATH;

typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT32 HID; UINT32 UID; } ACPI_HID_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 HID;
    UINT32 UID;
    UINT32 CID;
    /* HIDSTR, UIDSTR, CIDSTR (NUL-terminated ASCII) follow */
} ACPI_EXTENDED_HID_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT32 ADR; /* more ADRs may follow */ } ACPI_ADR_DEVICE_PATH;

typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT16 Pun; UINT16 Lun; } SCSI_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT8 ParentPortNumber; UINT8 InterfaceNumber; } USB_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT16 VendorId;
    UINT16 ProductId;
    UINT8  DeviceClass;
    UINT8  DeviceSubClass;
    UINT8  DeviceProtocol;
} USB_CLASS_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT16 HBAPortNumber;
    UINT16 PortMultiplierPortNumber;
    UINT16 Lun;
} SATA_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; UINT32 NamespaceId; UINT64 NamespaceUuid; } NVME_NAMESPACE_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; EFI_MAC_ADDRESS MacAddress; UINT8 IfType; } MAC_ADDR_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    EFI_IPv4_ADDRESS LocalIpAddress;
    EFI_IPv4_ADDRESS RemoteIpAddress;
    UINT16 LocalPort;
    UINT16 RemotePort;
    UINT16 Protocol;
    BOOLEAN StaticIpAddress;
    EFI_IPv4_ADDRESS GatewayIpAddress;
    EFI_IPv4_ADDRESS SubnetMask;
} IPv4_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    EFI_IPv6_ADDRESS LocalIpAddress;
    EFI_IPv6_ADDRESS RemoteIpAddress;
    UINT16 LocalPort;
    UINT16 RemotePort;
    UINT16 Protocol;
    UINT8  IpAddressOrigin;
    UINT8  PrefixLength;
    EFI_IPv6_ADDRESS GatewayIpAddress;
} IPv6_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 Reserved;
    UINT64 BaudRate;
    UINT8  DataBits;
    UINT8  Parity;
    UINT8  StopBits;
} UART_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; CHAR8 Uri[1]; } URI_DEVICE_PATH;

typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 PartitionNumber;
    UINT64 PartitionStart;
    UINT64 PartitionSize;
    UINT8  Signature[16];
    UINT8  MBRType;
    UINT8  SignatureType;
} HARDDRIVE_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 BootEntry;
    UINT64 PartitionStart;
    UINT64 PartitionSize;
} CDROM_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; CHAR16 PathName[1]; } FILEPATH_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; EFI_GUID Protocol; } MEDIA_PROTOCOL_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; EFI_GUID FvFileName; } MEDIA_FW_VOL_FILEPATH_DEVICE_PATH;
typedef struct { EFI_DEVICE_PATH_PROTOCOL Header; EFI_GUID FvName; } MEDIA_FW_VOL_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 Reserved;
    UINT64 StartingOffset;
    UINT64 EndingOffset;
} MEDIA_RELATIVE_OFFSET_RANGE_DEVICE_PATH;
typedef struct {
    EFI_DEVICE_PATH_PROTOCOL Header;
    UINT32 StartingAddr[2];
    UINT32 EndingAddr[2];
    EFI_GUID TypeGuid;
    UINT16 Instance;
} MEDIA_RAM_DISK_DEVICE_PATH;

#pragma pack(pop)

#define EFI_DEVICE_PATH_TO_TEXT_PROTOCOL_GUID \
    { 0x8b843e20, 0x8132, 0x4852, { 0x90, 0xcc, 0x55, 0x1a, 0x4e, 0x4a, 0x7f, 0x1c } }
#define EFI_DEVICE_PATH_FROM_TEXT_PROTOCOL_GUID \
    { 0x05c99a21, 0xc70f, 0x4ad2, { 0x8a, 0x5f, 0x35, 0xdf, 0x33, 0x43, 0xf5, 0x1e } }
#define EFI_DEVICE_PATH_UTILITIES_PROTOCOL_GUID \
    { 0x0379be4e, 0xd706, 0x437d, { 0xb0, 0x37, 0xed, 0xb8, 0x2f, 0xb7, 0x72, 0xa4 } }

typedef struct {
    CHAR16 *(EFIAPI *ConvertDeviceNodeToText)(
        const EFI_DEVICE_PATH_PROTOCOL *DeviceNode,
        BOOLEAN DisplayOnly,
        BOOLEAN AllowShortcuts
    );
    CHAR16 *(EFIAPI *ConvertDevicePathToText)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath,
        BOOLEAN DisplayOnly,
        BOOLEAN AllowShortcuts
    );
} EFI_DEVICE_PATH_TO_TEXT_PROTOCOL;

typedef struct {
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *ConvertTextToDeviceNode)(
        const CHAR16 *TextDeviceNode
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *ConvertTextToDevicePath)(
        const CHAR16 *TextDevicePath
    );
} EFI_DEVICE_PATH_FROM_TEXT_PROTOCOL;

typedef struct {
    UINTN (EFIAPI *GetDevicePathSize)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *DuplicateDevicePath)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *AppendDevicePath)(
        const EFI_DEVICE_PATH_PROTOCOL *Src1,
        const EFI_DEVICE_PATH_PROTOCOL *Src2
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *AppendDeviceNode)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath,
        const EFI_DEVICE_PATH_PROTOCOL *DeviceNode
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *AppendDevicePathInstance)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath,
        const EFI_DEVICE_PATH_PROTOCOL *DevicePathInstance
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *GetNextDevicePathInstance)(
        EFI_DEVICE_PATH_PROTOCOL **DevicePathInstance,
        UINTN *DevicePathInstanceSize
    );
    BOOLEAN (EFIAPI *IsDevicePathMultiInstance)(
        const EFI_DEVICE_PATH_PROTOCOL *DevicePath
    );
    EFI_DEVICE_PATH_PROTOCOL *(EFIAPI *CreateDeviceNode)(
        UINT8 NodeType,
        UINT8 NodeSubType,
        UINT16 NodeLength
    );
} EFI_DEVICE_PATH_UTILITIES_PROTOCOL;

#if defined(_MSC_VER)
# define XXC_U16(s) L##s
#else
# define XXC_U16(s) u##s
#endif

#define EFI_BOOT_ORDER_VARIABLE_NAME   XXC_U16("BootOrder")
#define EFI_BOOT_NEXT_VARIABLE_NAME    XXC_U16("BootNext")
#define EFI_BOOT_CURRENT_VARIABLE_NAME XXC_U16("BootCurrent")
#define EFI_OS_INDICATIONS_NAME        XXC_U16("OsIndications")
#define EFI_OS_INDICATIONS_SUPPORTED_NAME XXC_U16("OsIndicationsSupported")
#define EFI_SECURE_BOOT_NAME           XXC_U16("SecureBoot")
#define EFI_SETUP_MODE_NAME            XXC_U16("SetupMode")

#pragma pack(push, 1)
typedef struct {
    UINT32 Attributes;
    UINT16 FilePathListLength;
    /* CHAR16 Description[];  (NUL-terminated)
     * EFI_DEVICE_PATH_PROTOCOL FilePathList[FilePathListLength bytes];
     * UINT8 OptionalData[]; */
} EFI_LOAD_OPTION;
#pragma pack(pop)

#define LOAD_OPTION_ACTIVE          0x00000001U
#define LOAD_OPTION_FORCE_RECONNECT 0x00000002U
#define LOAD_OPTION_HIDDEN          0x00000008U
#define LOAD_OPTION_CATEGORY        0x00001F00U
#define LOAD_OPTION_CATEGORY_BOOT   0x00000000U
#define LOAD_OPTION_CATEGORY_APP    0x00000100U

#define EFI_BOOT_OPTION_SUPPORT_KEY      0x00000001U
#define EFI_BOOT_OPTION_SUPPORT_APP      0x00000002U
#define EFI_BOOT_OPTION_SUPPORT_SYSPREP  0x00000010U
#define EFI_BOOT_OPTION_SUPPORT_COUNT    0x00000300U

#define EFI_OS_INDICATIONS_BOOT_TO_FW_UI                    0x0000000000000001ULL
#define EFI_OS_INDICATIONS_TIMESTAMP_REVOCATION             0x0000000000000002ULL
#define EFI_OS_INDICATIONS_FILE_CAPSULE_DELIVERY_SUPPORTED  0x0000000000000004ULL
#define EFI_OS_INDICATIONS_FMP_CAPSULE_SUPPORTED            0x0000000000000008ULL
#define EFI_OS_INDICATIONS_CAPSULE_RESULT_VAR_SUPPORTED     0x0000000000000010ULL
#define EFI_OS_INDICATIONS_START_OS_RECOVERY                0x0000000000000020ULL
#define EFI_OS_INDICATIONS_START_PLATFORM_RECOVERY          0x0000000000000040ULL
#define EFI_OS_INDICATIONS_JSON_CONFIG_DATA_REFRESH         0x0000000000000080ULL

#define EFI_IMAGE_SECURITY_DATABASE_GUID \
    { 0xd719b2cb, 0x3d3a, 0x4596, { 0xa3, 0xbc, 0xda, 0xd0, 0x0e, 0x67, 0x65, 0x6f } }

#define EFI_CERT_SHA1_GUID \
    { 0x826ca512, 0xcf10, 0x4ac9, { 0xb1, 0x87, 0xbe, 0x01, 0x49, 0x66, 0x31, 0xbd } }
#define EFI_CERT_SHA224_GUID \
    { 0x0b6e5233, 0xa65c, 0x44c9, { 0x94, 0x07, 0xd9, 0xab, 0x83, 0xbf, 0xc8, 0xbd } }
#define EFI_CERT_SHA256_GUID \
    { 0xc1c41626, 0x504c, 0x4092, { 0xac, 0xa9, 0x41, 0xf9, 0x36, 0x93, 0x43, 0x28 } }
#define EFI_CERT_SHA384_GUID \
    { 0xff3e5307, 0x9fd0, 0x48c9, { 0x85, 0xf1, 0x8a, 0xd5, 0x6c, 0x70, 0x1e, 0x01 } }
#define EFI_CERT_SHA512_GUID \
    { 0x093e0fae, 0xa6c4, 0x4f50, { 0x9f, 0x1b, 0xd4, 0x1e, 0x2b, 0x89, 0xc1, 0x9a } }
#define EFI_CERT_RSA2048_GUID \
    { 0x3c5766e8, 0x269c, 0x4e34, { 0xaa, 0x14, 0xed, 0x77, 0x6e, 0x85, 0xb3, 0xb6 } }
#define EFI_CERT_X509_GUID \
    { 0xa5c059a1, 0x94e4, 0x4aa7, { 0x87, 0xb5, 0xab, 0x15, 0x5c, 0x2b, 0xf0, 0x72 } }
#define EFI_CERT_X509_SHA256_GUID \
    { 0x3bd2a492, 0x96c0, 0x4079, { 0xb4, 0x20, 0xfc, 0xf9, 0x8e, 0xf1, 0x03, 0xed } }
#define EFI_CERT_TYPE_PKCS7_GUID \
    { 0x4aafd29d, 0x68df, 0x49ee, { 0x8a, 0xa9, 0x34, 0x7d, 0x37, 0x56, 0x65, 0xa7 } }

#define WIN_CERT_TYPE_PKCS_SIGNED_DATA 0x0002U
#define WIN_CERT_TYPE_EFI_PKCS115      0x0EF0U
#define WIN_CERT_TYPE_EFI_GUID         0x0EF1U

#pragma pack(push, 1)
typedef struct {
    UINT32 dwLength;
    UINT16 wRevision;
    UINT16 wCertificateType;
} WIN_CERTIFICATE;

typedef struct {
    WIN_CERTIFICATE Hdr;
    EFI_GUID CertType;
    UINT8 CertData[1];
} WIN_CERTIFICATE_UEFI_GUID;

typedef struct {
    EFI_TIME TimeStamp;
    WIN_CERTIFICATE_UEFI_GUID AuthInfo;
} EFI_VARIABLE_AUTHENTICATION_2;

typedef struct {
    EFI_GUID SignatureType;
    UINT32 SignatureListSize;
    UINT32 SignatureHeaderSize;
    UINT32 SignatureSize;
    /* UINT8 SignatureHeader[SignatureHeaderSize];
     * EFI_SIGNATURE_DATA Signatures[...]; */
} EFI_SIGNATURE_LIST;

typedef struct {
    EFI_GUID SignatureOwner;
    UINT8 SignatureData[1];
} EFI_SIGNATURE_DATA;
#pragma pack(pop)

#define EFI_IMAGE_DOS_SIGNATURE   0x5A4DU
#define EFI_IMAGE_NT_SIGNATURE    0x00004550U

#define EFI_IMAGE_MACHINE_IA32        0x014CU
#define EFI_IMAGE_MACHINE_IA64        0x0200U
#define EFI_IMAGE_MACHINE_EBC         0x0EBCU
#define EFI_IMAGE_MACHINE_X64         0x8664U
#define EFI_IMAGE_MACHINE_ARMTHUMB_MIXED 0x01C2U
#define EFI_IMAGE_MACHINE_AARCH64     0xAA64U
#define EFI_IMAGE_MACHINE_RISCV32     0x5032U
#define EFI_IMAGE_MACHINE_RISCV64     0x5064U
#define EFI_IMAGE_MACHINE_RISCV128    0x5128U
#define EFI_IMAGE_MACHINE_LOONGARCH32 0x6232U
#define EFI_IMAGE_MACHINE_LOONGARCH64 0x6264U

#define EFI_IMAGE_SUBSYSTEM_EFI_APPLICATION          10U
#define EFI_IMAGE_SUBSYSTEM_EFI_BOOT_SERVICE_DRIVER  11U
#define EFI_IMAGE_SUBSYSTEM_EFI_RUNTIME_DRIVER       12U
#define EFI_IMAGE_SUBSYSTEM_SAL_RUNTIME_DRIVER       13U

#define EFI_PTAB_HEADER_ID  0x5452415020494645ULL

#define MBR_SIGNATURE            0xAA55U
#define MIN_MBR_DEVICE_SIZE      0x80000U
#define MBR_ERRATA_PAD           0x2000000U
#define EFI_PARTITION            0xEFU
#define MBR_PROTECTIVE_GPT       0xEEU

#define EFI_SYSTEM_PARTITION_GUID \
    { 0xc12a7328, 0xf81f, 0x11d2, { 0xba, 0x4b, 0x00, 0xa0, 0xc9, 0x3e, 0xc9, 0x3b } }
#define EFI_PARTITION_TYPE_UNUSED_GUID \
    { 0x00000000, 0x0000, 0x0000, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } }
#define EFI_PARTITION_TYPE_BASIC_DATA_GUID \
    { 0xebd0a0a2, 0xb9e5, 0x4433, { 0x87, 0xc0, 0x68, 0xb6, 0xb7, 0x26, 0x99, 0xc7 } }
#define EFI_PARTITION_TYPE_LINUX_FS_GUID \
    { 0x0fc63daf, 0x8483, 0x4772, { 0x8e, 0x79, 0x3d, 0x69, 0xd8, 0x47, 0x7d, 0xe4 } }

#define EFI_PART_ATTR_REQUIRED_PARTITION     0x0000000000000001ULL
#define EFI_PART_ATTR_NO_BLOCK_IO_PROTOCOL   0x0000000000000002ULL
#define EFI_PART_ATTR_LEGACY_BIOS_BOOTABLE   0x0000000000000004ULL

#pragma pack(push, 1)
typedef struct {
    UINT8  BootIndicator;
    UINT8  StartHead;
    UINT8  StartSector;
    UINT8  StartTrack;
    UINT8  OSIndicator;
    UINT8  EndHead;
    UINT8  EndSector;
    UINT8  EndTrack;
    UINT32 StartingLBA;
    UINT32 SizeInLBA;
} MBR_PARTITION_RECORD;

typedef struct {
    UINT8  BootStrapCode[440];
    UINT32 UniqueMbrSignature;
    UINT16 Unknown;
    MBR_PARTITION_RECORD Partition[4];
    UINT16 Signature;
} MASTER_BOOT_RECORD;

typedef struct {
    EFI_TABLE_HEADER Header;
    EFI_LBA  MyLBA;
    EFI_LBA  AlternateLBA;
    EFI_LBA  FirstUsableLBA;
    EFI_LBA  LastUsableLBA;
    EFI_GUID DiskGUID;
    EFI_LBA  PartitionEntryLBA;
    UINT32   NumberOfPartitionEntries;
    UINT32   SizeOfPartitionEntry;
    UINT32   PartitionEntryArrayCRC32;
} EFI_PARTITION_TABLE_HEADER;

typedef struct {
    EFI_GUID PartitionTypeGUID;
    EFI_GUID UniquePartitionGUID;
    EFI_LBA  StartingLBA;
    EFI_LBA  EndingLBA;
    UINT64   Attributes;
    CHAR16   PartitionName[36];
} EFI_PARTITION_ENTRY;
#pragma pack(pop)

#define EFI_PARTITION_INFO_PROTOCOL_GUID \
    { 0x8cf2f62c, 0xbc9b, 0x4821, { 0x80, 0x8d, 0xec, 0x9e, 0xc4, 0x21, 0xa1, 0xa0 } }
#define EFI_PARTITION_INFO_PROTOCOL_REVISION 0x0001000U
#define PARTITION_TYPE_OTHER 0x00U
#define PARTITION_TYPE_MBR   0x01U
#define PARTITION_TYPE_GPT   0x02U

#pragma pack(push, 1)
typedef struct {
    UINT32 Revision;
    UINT32 Type;
    UINT8  System;            /* 1 = EFI System Partition */
    UINT8  Reserved[7];
    union {
        MBR_PARTITION_RECORD Mbr;
        EFI_PARTITION_ENTRY  Gpt;
    } Info;
} EFI_PARTITION_INFO_PROTOCOL;
#pragma pack(pop)

#define EFI_BLOCK_IO_PROTOCOL_GUID \
    { 0x964e5b21, 0x6459, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_BLOCK_IO2_PROTOCOL_GUID \
    { 0xa77b2472, 0xe282, 0x4e9f, { 0xa2, 0x45, 0xc2, 0xc0, 0xe2, 0x7b, 0xbc, 0xc1 } }
#define EFI_DISK_IO_PROTOCOL_GUID \
    { 0xce345171, 0xba0b, 0x11d2, { 0x8e, 0x4f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_DISK_IO2_PROTOCOL_GUID \
    { 0x151c8eae, 0x7f2c, 0x472c, { 0x9e, 0x54, 0x98, 0x28, 0x19, 0x4f, 0x6a, 0x88 } }

#define EFI_BLOCK_IO_PROTOCOL_REVISION   0x00010000ULL
#define EFI_BLOCK_IO_PROTOCOL_REVISION2  0x00020001ULL
#define EFI_BLOCK_IO_PROTOCOL_REVISION3  0x0002001FULL
#define EFI_DISK_IO_PROTOCOL_REVISION    0x00010000ULL
#define EFI_DISK_IO2_PROTOCOL_REVISION   0x00020000ULL

typedef struct {
    UINT32  MediaId;
    BOOLEAN RemovableMedia;
    BOOLEAN MediaPresent;
    BOOLEAN LogicalPartition;
    BOOLEAN ReadOnly;
    BOOLEAN WriteCaching;
    UINT32  BlockSize;
    UINT32  IoAlign;
    EFI_LBA LastBlock;

    EFI_LBA LowestAlignedLba;
    UINT32  LogicalBlocksPerPhysicalBlock;

    UINT32  OptimalTransferLengthGranularity;
} EFI_BLOCK_IO_MEDIA;

typedef struct EFI_BLOCK_IO_PROTOCOL EFI_BLOCK_IO_PROTOCOL;
struct EFI_BLOCK_IO_PROTOCOL {
    UINT64 Revision;
    EFI_BLOCK_IO_MEDIA *Media;
    EFI_STATUS (EFIAPI *Reset)(
        EFI_BLOCK_IO_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *ReadBlocks)(
        EFI_BLOCK_IO_PROTOCOL *This,
        UINT32 MediaId,
        EFI_LBA Lba,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *WriteBlocks)(
        EFI_BLOCK_IO_PROTOCOL *This,
        UINT32 MediaId,
        EFI_LBA Lba,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *FlushBlocks)(EFI_BLOCK_IO_PROTOCOL *This);
};

typedef struct {
    EFI_EVENT Event;
    EFI_STATUS TransactionStatus;
} EFI_BLOCK_IO2_TOKEN;

typedef struct EFI_BLOCK_IO2_PROTOCOL EFI_BLOCK_IO2_PROTOCOL;
struct EFI_BLOCK_IO2_PROTOCOL {
    EFI_BLOCK_IO_MEDIA *Media;
    EFI_STATUS (EFIAPI *Reset)(
        EFI_BLOCK_IO2_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *ReadBlocksEx)(
        EFI_BLOCK_IO2_PROTOCOL *This,
        UINT32 MediaId,
        EFI_LBA Lba,
        EFI_BLOCK_IO2_TOKEN *Token,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *WriteBlocksEx)(
        EFI_BLOCK_IO2_PROTOCOL *This,
        UINT32 MediaId,
        EFI_LBA Lba,
        EFI_BLOCK_IO2_TOKEN *Token,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *FlushBlocksEx)(
        EFI_BLOCK_IO2_PROTOCOL *This,
        EFI_BLOCK_IO2_TOKEN *Token
    );
};

typedef struct EFI_DISK_IO_PROTOCOL EFI_DISK_IO_PROTOCOL;
struct EFI_DISK_IO_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *ReadDisk)(
        EFI_DISK_IO_PROTOCOL *This,
        UINT32 MediaId,
        UINT64 Offset,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *WriteDisk)(
        EFI_DISK_IO_PROTOCOL *This,
        UINT32 MediaId,
        UINT64 Offset,
        UINTN BufferSize,
        void *Buffer
    );
};

typedef struct {
    EFI_EVENT Event;
    EFI_STATUS TransactionStatus;
} EFI_DISK_IO2_TOKEN;

typedef struct EFI_DISK_IO2_PROTOCOL EFI_DISK_IO2_PROTOCOL;
struct EFI_DISK_IO2_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *Cancel)(EFI_DISK_IO2_PROTOCOL *This);
    EFI_STATUS (EFIAPI *ReadDiskEx)(
        EFI_DISK_IO2_PROTOCOL *This,
        UINT32 MediaId,
        UINT64 Offset,
        EFI_DISK_IO2_TOKEN *Token,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *WriteDiskEx)(
        EFI_DISK_IO2_PROTOCOL *This,
        UINT32 MediaId,
        UINT64 Offset,
        EFI_DISK_IO2_TOKEN *Token,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *FlushDiskEx)(
        EFI_DISK_IO2_PROTOCOL *This,
        EFI_DISK_IO2_TOKEN *Token
    );
};

#define EFI_LOAD_FILE_PROTOCOL_GUID \
    { 0x56ec3091, 0x954c, 0x11d2, { 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_LOAD_FILE2_PROTOCOL_GUID \
    { 0x4006c0c1, 0xfcb3, 0x403e, { 0x99, 0x6d, 0x4a, 0x6c, 0x87, 0x24, 0xe0, 0x6d } }

typedef struct EFI_LOAD_FILE_PROTOCOL EFI_LOAD_FILE_PROTOCOL;
struct EFI_LOAD_FILE_PROTOCOL {
    EFI_STATUS (EFIAPI *LoadFile)(
        EFI_LOAD_FILE_PROTOCOL *This,
        EFI_DEVICE_PATH_PROTOCOL *FilePath,
        BOOLEAN BootPolicy,
        UINTN *BufferSize,
        void *Buffer
    );
};
typedef EFI_LOAD_FILE_PROTOCOL EFI_LOAD_FILE2_PROTOCOL;

#define EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL_GUID \
    { 0xdd9e7534, 0x7762, 0x4698, { 0x8c, 0x14, 0xf5, 0x85, 0x17, 0xa6, 0x25, 0xaa } }

#define EFI_SHIFT_STATE_VALID      0x80000000U
#define EFI_RIGHT_SHIFT_PRESSED    0x00000001U
#define EFI_LEFT_SHIFT_PRESSED     0x00000002U
#define EFI_RIGHT_CONTROL_PRESSED  0x00000004U
#define EFI_LEFT_CONTROL_PRESSED   0x00000008U
#define EFI_RIGHT_ALT_PRESSED      0x00000010U
#define EFI_LEFT_ALT_PRESSED       0x00000020U
#define EFI_RIGHT_LOGO_PRESSED     0x00000040U
#define EFI_LEFT_LOGO_PRESSED      0x00000080U
#define EFI_MENU_KEY_PRESSED       0x00000100U
#define EFI_SYS_REQ_PRESSED        0x00000200U

#define EFI_TOGGLE_STATE_VALID     0x80U
#define EFI_KEY_STATE_EXPOSED      0x40U
#define EFI_SCROLL_LOCK_ACTIVE     0x01U
#define EFI_NUM_LOCK_ACTIVE        0x02U
#define EFI_CAPS_LOCK_ACTIVE       0x04U

typedef UINT8 EFI_KEY_TOGGLE_STATE;

typedef struct {
    UINT32 KeyShiftState;
    EFI_KEY_TOGGLE_STATE KeyToggleState;
} EFI_KEY_STATE;

typedef struct {
    EFI_INPUT_KEY Key;
    EFI_KEY_STATE KeyState;
} EFI_KEY_DATA;

typedef EFI_STATUS (EFIAPI *EFI_KEY_NOTIFY_FUNCTION)(EFI_KEY_DATA *KeyData);

typedef struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL;
struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(
        EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *ReadKeyStrokeEx)(
        EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *This,
        EFI_KEY_DATA *KeyData
    );
    EFI_EVENT WaitForKeyEx;
    EFI_STATUS (EFIAPI *SetState)(
        EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *This,
        EFI_KEY_TOGGLE_STATE *KeyToggleState
    );
    EFI_STATUS (EFIAPI *RegisterKeyNotify)(
        EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *This,
        EFI_KEY_DATA *KeyData,
        EFI_KEY_NOTIFY_FUNCTION KeyNotificationFunction,
        void **NotifyHandle
    );
    EFI_STATUS (EFIAPI *UnregisterKeyNotify)(
        EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *This,
        void *NotificationHandle
    );
};

#define EFI_SIMPLE_POINTER_PROTOCOL_GUID \
    { 0x31878c87, 0x0b75, 0x11d5, { 0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }

typedef struct {
    INT32 RelativeMovementX;
    INT32 RelativeMovementY;
    INT32 RelativeMovementZ;
    BOOLEAN LeftButton;
    BOOLEAN RightButton;
} EFI_SIMPLE_POINTER_STATE;

typedef struct {
    UINT64 ResolutionX;
    UINT64 ResolutionY;
    UINT64 ResolutionZ;
    BOOLEAN LeftButton;
    BOOLEAN RightButton;
} EFI_SIMPLE_POINTER_MODE;

typedef struct EFI_SIMPLE_POINTER_PROTOCOL EFI_SIMPLE_POINTER_PROTOCOL;
struct EFI_SIMPLE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(
        EFI_SIMPLE_POINTER_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *GetState)(
        EFI_SIMPLE_POINTER_PROTOCOL *This,
        EFI_SIMPLE_POINTER_STATE *State
    );
    EFI_EVENT WaitForInput;
    EFI_SIMPLE_POINTER_MODE *Mode;
};

#define EFI_ABSOLUTE_POINTER_PROTOCOL_GUID \
    { 0x8d59d32b, 0xc655, 0x4ae9, { 0x9b, 0x15, 0xf2, 0x59, 0x04, 0x99, 0x2a, 0x43 } }

#define EFI_ABSP_SupportsAltActive      0x00000001U
#define EFI_ABSP_SupportsPressureAsZ    0x00000002U
#define EFI_ABSP_TouchActive            0x00000001U
#define EFI_ABS_AltActive               0x00000002U

typedef struct {
    UINT64 AbsoluteMinX;
    UINT64 AbsoluteMinY;
    UINT64 AbsoluteMinZ;
    UINT64 AbsoluteMaxX;
    UINT64 AbsoluteMaxY;
    UINT64 AbsoluteMaxZ;
    UINT32 Attributes;
} EFI_ABSOLUTE_POINTER_MODE;

typedef struct {
    UINT64 CurrentX;
    UINT64 CurrentY;
    UINT64 CurrentZ;
    UINT32 ActiveButtons;
} EFI_ABSOLUTE_POINTER_STATE;

typedef struct EFI_ABSOLUTE_POINTER_PROTOCOL EFI_ABSOLUTE_POINTER_PROTOCOL;
struct EFI_ABSOLUTE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(
        EFI_ABSOLUTE_POINTER_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *GetState)(
        EFI_ABSOLUTE_POINTER_PROTOCOL *This,
        EFI_ABSOLUTE_POINTER_STATE *State
    );
    EFI_EVENT WaitForInput;
    EFI_ABSOLUTE_POINTER_MODE *Mode;
};

#define EFI_EDID_DISCOVERED_PROTOCOL_GUID \
    { 0x1c0c34f6, 0xd380, 0x41fa, { 0xa0, 0x49, 0x8a, 0xd0, 0x6c, 0x1a, 0x66, 0xaa } }
#define EFI_EDID_ACTIVE_PROTOCOL_GUID \
    { 0xbd8c1056, 0x9f36, 0x44ec, { 0x92, 0xa8, 0xa6, 0x33, 0x7f, 0x81, 0x79, 0x86 } }
#define EFI_EDID_OVERRIDE_PROTOCOL_GUID \
    { 0x48ecb431, 0xfb72, 0x45c0, { 0xa9, 0x22, 0xf4, 0x58, 0xfe, 0x04, 0x0b, 0xd5 } }

#define EFI_EDID_OVERRIDE_DONT_OVERRIDE   0x01U
#define EFI_EDID_OVERRIDE_ENABLE_HOT_PLUG 0x02U

typedef struct {
    UINT32 SizeOfEdid;
    UINT8 *Edid;
} EFI_EDID_DISCOVERED_PROTOCOL;
typedef EFI_EDID_DISCOVERED_PROTOCOL EFI_EDID_ACTIVE_PROTOCOL;

typedef struct EFI_EDID_OVERRIDE_PROTOCOL EFI_EDID_OVERRIDE_PROTOCOL;
struct EFI_EDID_OVERRIDE_PROTOCOL {
    EFI_STATUS (EFIAPI *GetEdid)(
        EFI_EDID_OVERRIDE_PROTOCOL *This,
        EFI_HANDLE *ChildHandle,
        UINT32 *Attributes,
        UINTN *EdidSize,
        UINT8 **Edid
    );
};

#define EFI_SERIAL_IO_PROTOCOL_GUID \
    { 0xbb25cf6f, 0xf1d4, 0x11d2, { 0x9a, 0x0c, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0xfd } }

#define EFI_SERIAL_IO_PROTOCOL_REVISION    0x00010000U
#define EFI_SERIAL_IO_PROTOCOL_REVISION1p1 0x00010001U
#define EFI_SERIAL_IO_PROTOCOL_REVISION1p2 0x00010004U

#define EFI_SERIAL_DATA_TERMINAL_READY       0x00000001U
#define EFI_SERIAL_REQUEST_TO_SEND           0x00000002U
#define EFI_SERIAL_CLEAR_TO_SEND             0x00000010U
#define EFI_SERIAL_DATA_SET_READY            0x00000020U
#define EFI_SERIAL_RING_INDICATE             0x00000040U
#define EFI_SERIAL_CARRIER_DETECT            0x00000080U
#define EFI_SERIAL_INPUT_BUFFER_EMPTY        0x00000100U
#define EFI_SERIAL_OUTPUT_BUFFER_EMPTY       0x00000200U
#define EFI_SERIAL_HARDWARE_LOOPBACK_ENABLE  0x00001000U
#define EFI_SERIAL_SOFTWARE_LOOPBACK_ENABLE  0x00002000U
#define EFI_SERIAL_HARDWARE_FLOW_CONTROL_ENABLE 0x00004000U

typedef enum {
    DefaultParity,
    NoParity,
    EvenParity,
    OddParity,
    MarkParity,
    SpaceParity
} EFI_PARITY_TYPE;

typedef enum {
    DefaultStopBits,
    OneStopBit,
    OneFiveStopBits,
    TwoStopBits
} EFI_STOP_BITS_TYPE;

typedef struct {
    UINT32 ControlMask;
    UINT32 Timeout;
    UINT64 BaudRate;
    UINT32 ReceiveFifoDepth;
    UINT32 DataBits;
    UINT32 Parity;
    UINT32 StopBits;
} EFI_SERIAL_IO_MODE;

typedef struct EFI_SERIAL_IO_PROTOCOL EFI_SERIAL_IO_PROTOCOL;
struct EFI_SERIAL_IO_PROTOCOL {
    UINT32 Revision;
    EFI_STATUS (EFIAPI *Reset)(EFI_SERIAL_IO_PROTOCOL *This);
    EFI_STATUS (EFIAPI *SetAttributes)(
        EFI_SERIAL_IO_PROTOCOL *This,
        UINT64 BaudRate,
        UINT32 ReceiveFifoDepth,
        UINT32 Timeout,
        EFI_PARITY_TYPE Parity,
        UINT8 DataBits,
        EFI_STOP_BITS_TYPE StopBits
    );
    EFI_STATUS (EFIAPI *SetControl)(
        EFI_SERIAL_IO_PROTOCOL *This,
        UINT32 Control
    );
    EFI_STATUS (EFIAPI *GetControl)(
        EFI_SERIAL_IO_PROTOCOL *This,
        UINT32 *Control
    );
    EFI_STATUS (EFIAPI *Write)(
        EFI_SERIAL_IO_PROTOCOL *This,
        UINTN *BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *Read)(
        EFI_SERIAL_IO_PROTOCOL *This,
        UINTN *BufferSize,
        void *Buffer
    );
    EFI_SERIAL_IO_MODE *Mode;
    const EFI_GUID *DeviceTypeGuid;
};

#define EFI_SIMPLE_NETWORK_PROTOCOL_GUID \
    { 0xa19832b9, 0xac25, 0x11d3, { 0x9a, 0x2d, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }

#define EFI_SIMPLE_NETWORK_PROTOCOL_REVISION 0x00010000ULL
#define MAX_MCAST_FILTER_CNT 16U

typedef enum {
    EfiSimpleNetworkStopped,
    EfiSimpleNetworkStarted,
    EfiSimpleNetworkInitialized,
    EfiSimpleNetworkMaxState
} EFI_SIMPLE_NETWORK_STATE;

#define EFI_SIMPLE_NETWORK_RECEIVE_UNICAST               0x01U
#define EFI_SIMPLE_NETWORK_RECEIVE_MULTICAST             0x02U
#define EFI_SIMPLE_NETWORK_RECEIVE_BROADCAST             0x04U
#define EFI_SIMPLE_NETWORK_RECEIVE_PROMISCUOUS           0x08U
#define EFI_SIMPLE_NETWORK_RECEIVE_PROMISCUOUS_MULTICAST 0x10U

#define EFI_SIMPLE_NETWORK_RECEIVE_INTERRUPT   0x01U
#define EFI_SIMPLE_NETWORK_TRANSMIT_INTERRUPT  0x02U
#define EFI_SIMPLE_NETWORK_COMMAND_INTERRUPT   0x04U
#define EFI_SIMPLE_NETWORK_SOFTWARE_INTERRUPT  0x08U

typedef struct {
    UINT64 RxTotalFrames;
    UINT64 RxGoodFrames;
    UINT64 RxUndersizeFrames;
    UINT64 RxOversizeFrames;
    UINT64 RxDroppedFrames;
    UINT64 RxUnicastFrames;
    UINT64 RxBroadcastFrames;
    UINT64 RxMulticastFrames;
    UINT64 RxCrcErrorFrames;
    UINT64 RxTotalBytes;
    UINT64 TxTotalFrames;
    UINT64 TxGoodFrames;
    UINT64 TxUndersizeFrames;
    UINT64 TxOversizeFrames;
    UINT64 TxDroppedFrames;
    UINT64 TxUnicastFrames;
    UINT64 TxBroadcastFrames;
    UINT64 TxMulticastFrames;
    UINT64 TxCrcErrorFrames;
    UINT64 TxTotalBytes;
    UINT64 Collisions;
    UINT64 UnsupportedProtocol;
    UINT64 RxDuplicatedFrames;
    UINT64 RxDecryptErrorFrames;
    UINT64 TxErrorFrames;
    UINT64 TxRetryFrames;
} EFI_NETWORK_STATISTICS;

typedef struct {
    UINT32 State;
    UINT32 HwAddressSize;
    UINT32 MediaHeaderSize;
    UINT32 MaxPacketSize;
    UINT32 NvRamSize;
    UINT32 NvRamAccessSize;
    UINT32 ReceiveFilterMask;
    UINT32 ReceiveFilterSetting;
    UINT32 MaxMCastFilterCount;
    UINT32 MCastFilterCount;
    EFI_MAC_ADDRESS MCastFilter[MAX_MCAST_FILTER_CNT];
    EFI_MAC_ADDRESS CurrentAddress;
    EFI_MAC_ADDRESS BroadcastAddress;
    EFI_MAC_ADDRESS PermanentAddress;
    UINT8 IfType;
    BOOLEAN MacAddressChangeable;
    BOOLEAN MultipleTxSupported;
    BOOLEAN MediaPresentSupported;
    BOOLEAN MediaPresent;
} EFI_SIMPLE_NETWORK_MODE;

typedef struct EFI_SIMPLE_NETWORK_PROTOCOL EFI_SIMPLE_NETWORK_PROTOCOL;
typedef EFI_SIMPLE_NETWORK_PROTOCOL EFI_SIMPLE_NETWORK;

struct EFI_SIMPLE_NETWORK_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *Start)(EFI_SIMPLE_NETWORK_PROTOCOL *This);
    EFI_STATUS (EFIAPI *Stop)(EFI_SIMPLE_NETWORK_PROTOCOL *This);
    EFI_STATUS (EFIAPI *Initialize)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        UINTN ExtraRxBufferSize,
        UINTN ExtraTxBufferSize
    );
    EFI_STATUS (EFIAPI *Reset)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        BOOLEAN ExtendedVerification
    );
    EFI_STATUS (EFIAPI *Shutdown)(EFI_SIMPLE_NETWORK_PROTOCOL *This);
    EFI_STATUS (EFIAPI *ReceiveFilters)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        UINT32 Enable,
        UINT32 Disable,
        BOOLEAN ResetMCastFilter,
        UINTN MCastFilterCnt,
        EFI_MAC_ADDRESS *MCastFilter
    );
    EFI_STATUS (EFIAPI *StationAddress)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        BOOLEAN Reset,
        EFI_MAC_ADDRESS *New
    );
    EFI_STATUS (EFIAPI *Statistics)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        BOOLEAN Reset,
        UINTN *StatisticsSize,
        EFI_NETWORK_STATISTICS *StatisticsTable
    );
    EFI_STATUS (EFIAPI *MCastIpToMac)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        BOOLEAN IPv6,
        EFI_IP_ADDRESS *IP,
        EFI_MAC_ADDRESS *MAC
    );
    EFI_STATUS (EFIAPI *NvData)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        BOOLEAN ReadWrite,
        UINTN Offset,
        UINTN BufferSize,
        void *Buffer
    );
    EFI_STATUS (EFIAPI *GetStatus)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        UINT32 *InterruptStatus,
        void **TxBuf
    );
    EFI_STATUS (EFIAPI *Transmit)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        UINTN HeaderSize,
        UINTN BufferSize,
        void *Buffer,
        EFI_MAC_ADDRESS *SrcAddr,
        EFI_MAC_ADDRESS *DestAddr,
        UINT16 *Protocol
    );
    EFI_STATUS (EFIAPI *Receive)(
        EFI_SIMPLE_NETWORK_PROTOCOL *This,
        UINTN *HeaderSize,
        UINTN *BufferSize,
        void *Buffer,
        EFI_MAC_ADDRESS *SrcAddr,
        EFI_MAC_ADDRESS *DestAddr,
        UINT16 *Protocol
    );
    EFI_EVENT WaitForPacket;
    EFI_SIMPLE_NETWORK_MODE *Mode;
};

typedef struct EFI_SERVICE_BINDING_PROTOCOL EFI_SERVICE_BINDING_PROTOCOL;
struct EFI_SERVICE_BINDING_PROTOCOL {
    EFI_STATUS (EFIAPI *CreateChild)(
        EFI_SERVICE_BINDING_PROTOCOL *This,
        EFI_HANDLE *ChildHandle
    );
    EFI_STATUS (EFIAPI *DestroyChild)(
        EFI_SERVICE_BINDING_PROTOCOL *This,
        EFI_HANDLE ChildHandle
    );
};

#define EFI_DRIVER_BINDING_PROTOCOL_GUID \
    { 0x18a031ab, 0xb443, 0x4d1a, { 0xa5, 0xc0, 0x0c, 0x09, 0x26, 0x1e, 0x9f, 0x71 } }
#define EFI_COMPONENT_NAME2_PROTOCOL_GUID \
    { 0x6a7a5cff, 0xe8d9, 0x4f70, { 0xba, 0xda, 0x75, 0xab, 0x30, 0x25, 0xce, 0x14 } }

typedef struct EFI_DRIVER_BINDING_PROTOCOL EFI_DRIVER_BINDING_PROTOCOL;
struct EFI_DRIVER_BINDING_PROTOCOL {
    EFI_STATUS (EFIAPI *Supported)(
        EFI_DRIVER_BINDING_PROTOCOL *This,
        EFI_HANDLE ControllerHandle,
        EFI_DEVICE_PATH_PROTOCOL *RemainingDevicePath
    );
    EFI_STATUS (EFIAPI *Start)(
        EFI_DRIVER_BINDING_PROTOCOL *This,
        EFI_HANDLE ControllerHandle,
        EFI_DEVICE_PATH_PROTOCOL *RemainingDevicePath
    );
    EFI_STATUS (EFIAPI *Stop)(
        EFI_DRIVER_BINDING_PROTOCOL *This,
        EFI_HANDLE ControllerHandle,
        UINTN NumberOfChildren,
        EFI_HANDLE *ChildHandleBuffer
    );
    UINT32 Version;
    EFI_HANDLE ImageHandle;
    EFI_HANDLE DriverBindingHandle;
};

typedef struct EFI_COMPONENT_NAME2_PROTOCOL EFI_COMPONENT_NAME2_PROTOCOL;
struct EFI_COMPONENT_NAME2_PROTOCOL {
    EFI_STATUS (EFIAPI *GetDriverName)(
        EFI_COMPONENT_NAME2_PROTOCOL *This,
        CHAR8 *Language,
        CHAR16 **DriverName
    );
    EFI_STATUS (EFIAPI *GetControllerName)(
        EFI_COMPONENT_NAME2_PROTOCOL *This,
        EFI_HANDLE ControllerHandle,
        EFI_HANDLE ChildHandle,
        CHAR8 *Language,
        CHAR16 **ControllerName
    );
    CHAR8 *SupportedLanguages;
};

#define EFI_PCI_IO_PROTOCOL_GUID \
    { 0x4cf5b200, 0x68b8, 0x4ca5, { 0x9e, 0xec, 0xb2, 0x3e, 0x3f, 0x50, 0x02, 0x9a } }

typedef enum {
    EfiPciIoWidthUint8 = 0,
    EfiPciIoWidthUint16,
    EfiPciIoWidthUint32,
    EfiPciIoWidthUint64,
    EfiPciIoWidthFifoUint8,
    EfiPciIoWidthFifoUint16,
    EfiPciIoWidthFifoUint32,
    EfiPciIoWidthFifoUint64,
    EfiPciIoWidthFillUint8,
    EfiPciIoWidthFillUint16,
    EfiPciIoWidthFillUint32,
    EfiPciIoWidthFillUint64,
    EfiPciIoWidthMaximum
} EFI_PCI_IO_PROTOCOL_WIDTH;

typedef enum {
    EfiPciIoOperationBusMasterRead,
    EfiPciIoOperationBusMasterWrite,
    EfiPciIoOperationBusMasterCommonBuffer,
    EfiPciIoOperationMaximum
} EFI_PCI_IO_PROTOCOL_OPERATION;

typedef enum {
    EfiPciIoAttributeOperationGet,
    EfiPciIoAttributeOperationSet,
    EfiPciIoAttributeOperationEnable,
    EfiPciIoAttributeOperationDisable,
    EfiPciIoAttributeOperationSupported,
    EfiPciIoAttributeOperationMaximum
} EFI_PCI_IO_PROTOCOL_ATTRIBUTE_OPERATION;

#define EFI_PCI_IO_ATTRIBUTE_ISA_MOTHERBOARD_IO  0x0001U
#define EFI_PCI_IO_ATTRIBUTE_ISA_IO              0x0002U
#define EFI_PCI_IO_ATTRIBUTE_VGA_PALETTE_IO      0x0004U
#define EFI_PCI_IO_ATTRIBUTE_VGA_MEMORY          0x0008U
#define EFI_PCI_IO_ATTRIBUTE_VGA_IO              0x0010U
#define EFI_PCI_IO_ATTRIBUTE_IDE_PRIMARY_IO      0x0020U
#define EFI_PCI_IO_ATTRIBUTE_IDE_SECONDARY_IO    0x0040U
#define EFI_PCI_IO_ATTRIBUTE_MEMORY_WRITE_COMBINE 0x0080U
#define EFI_PCI_IO_ATTRIBUTE_IO                  0x0100U
#define EFI_PCI_IO_ATTRIBUTE_MEMORY              0x0200U
#define EFI_PCI_IO_ATTRIBUTE_BUS_MASTER          0x0400U
#define EFI_PCI_IO_ATTRIBUTE_MEMORY_CACHED       0x0800U
#define EFI_PCI_IO_ATTRIBUTE_MEMORY_DISABLE      0x1000U
#define EFI_PCI_IO_ATTRIBUTE_EMBEDDED_DEVICE     0x2000U
#define EFI_PCI_IO_ATTRIBUTE_EMBEDDED_ROM        0x4000U
#define EFI_PCI_IO_ATTRIBUTE_DUAL_ADDRESS_CYCLE  0x8000U
#define EFI_PCI_IO_ATTRIBUTE_ISA_IO_16           0x10000U
#define EFI_PCI_IO_ATTRIBUTE_VGA_PALETTE_IO_16   0x20000U
#define EFI_PCI_IO_ATTRIBUTE_VGA_IO_16           0x40000U

#define EFI_PCI_IO_PASS_THROUGH_BAR 0xFFU
#define EFI_PCI_IO_ATTRIBUTE_VALID_FOR_ALLOCATE_BUFFER \
    (EFI_PCI_IO_ATTRIBUTE_MEMORY_WRITE_COMBINE | EFI_PCI_IO_ATTRIBUTE_MEMORY_CACHED)

typedef struct EFI_PCI_IO_PROTOCOL EFI_PCI_IO_PROTOCOL;

typedef EFI_STATUS (EFIAPI *EFI_PCI_IO_PROTOCOL_IO_MEM)(
    EFI_PCI_IO_PROTOCOL *This,
    EFI_PCI_IO_PROTOCOL_WIDTH Width,
    UINT8 BarIndex,
    UINT64 Offset,
    UINTN Count,
    void *Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_PCI_IO_PROTOCOL_CONFIG)(
    EFI_PCI_IO_PROTOCOL *This,
    EFI_PCI_IO_PROTOCOL_WIDTH Width,
    UINT32 Offset,
    UINTN Count,
    void *Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_PCI_IO_PROTOCOL_POLL_IO_MEM)(
    EFI_PCI_IO_PROTOCOL *This,
    EFI_PCI_IO_PROTOCOL_WIDTH Width,
    UINT8 BarIndex,
    UINT64 Offset,
    UINT64 Mask,
    UINT64 Value,
    UINT64 Delay,
    UINT64 *Result
);

typedef struct {
    EFI_PCI_IO_PROTOCOL_IO_MEM Read;
    EFI_PCI_IO_PROTOCOL_IO_MEM Write;
} EFI_PCI_IO_PROTOCOL_ACCESS;

typedef struct {
    EFI_PCI_IO_PROTOCOL_CONFIG Read;
    EFI_PCI_IO_PROTOCOL_CONFIG Write;
} EFI_PCI_IO_PROTOCOL_CONFIG_ACCESS;

struct EFI_PCI_IO_PROTOCOL {
    EFI_PCI_IO_PROTOCOL_POLL_IO_MEM PollMem;
    EFI_PCI_IO_PROTOCOL_POLL_IO_MEM PollIo;
    EFI_PCI_IO_PROTOCOL_ACCESS Mem;
    EFI_PCI_IO_PROTOCOL_ACCESS Io;
    EFI_PCI_IO_PROTOCOL_CONFIG_ACCESS Pci;
    EFI_STATUS (EFIAPI *CopyMem)(
        EFI_PCI_IO_PROTOCOL *This,
        EFI_PCI_IO_PROTOCOL_WIDTH Width,
        UINT8 DestBarIndex,
        UINT64 DestOffset,
        UINT8 SrcBarIndex,
        UINT64 SrcOffset,
        UINTN Count
    );
    EFI_STATUS (EFIAPI *Map)(
        EFI_PCI_IO_PROTOCOL *This,
        EFI_PCI_IO_PROTOCOL_OPERATION Operation,
        void *HostAddress,
        UINTN *NumberOfBytes,
        EFI_PHYSICAL_ADDRESS *DeviceAddress,
        void **Mapping
    );
    EFI_STATUS (EFIAPI *Unmap)(
        EFI_PCI_IO_PROTOCOL *This,
        void *Mapping
    );
    EFI_STATUS (EFIAPI *AllocateBuffer)(
        EFI_PCI_IO_PROTOCOL *This,
        EFI_ALLOCATE_TYPE Type,
        EFI_MEMORY_TYPE MemoryType,
        UINTN Pages,
        void **HostAddress,
        UINT64 Attributes
    );
    EFI_STATUS (EFIAPI *FreeBuffer)(
        EFI_PCI_IO_PROTOCOL *This,
        UINTN Pages,
        void *HostAddress
    );
    EFI_STATUS (EFIAPI *Flush)(EFI_PCI_IO_PROTOCOL *This);
    EFI_STATUS (EFIAPI *GetLocation)(
        EFI_PCI_IO_PROTOCOL *This,
        UINTN *SegmentNumber,
        UINTN *BusNumber,
        UINTN *DeviceNumber,
        UINTN *FunctionNumber
    );
    EFI_STATUS (EFIAPI *Attributes)(
        EFI_PCI_IO_PROTOCOL *This,
        EFI_PCI_IO_PROTOCOL_ATTRIBUTE_OPERATION Operation,
        UINT64 Attributes,
        UINT64 *Result
    );
    EFI_STATUS (EFIAPI *GetBarAttributes)(
        EFI_PCI_IO_PROTOCOL *This,
        UINT8 BarIndex,
        UINT64 *Supports,
        void **Resources
    );
    EFI_STATUS (EFIAPI *SetBarAttributes)(
        EFI_PCI_IO_PROTOCOL *This,
        UINT64 Attributes,
        UINT8 BarIndex,
        UINT64 *Offset,
        UINT64 *Length
    );
    UINT64 RomSize;
    void *RomImage;
};

#define EFI_ACPI_TABLE_PROTOCOL_GUID \
    { 0xffe06bdd, 0x6107, 0x46a6, { 0x7b, 0xb2, 0x5a, 0x9c, 0x7e, 0xc5, 0x27, 0x5c } }

typedef struct EFI_ACPI_TABLE_PROTOCOL EFI_ACPI_TABLE_PROTOCOL;
struct EFI_ACPI_TABLE_PROTOCOL {
    EFI_STATUS (EFIAPI *InstallAcpiTable)(
        EFI_ACPI_TABLE_PROTOCOL *This,
        void *AcpiTableBuffer,
        UINTN AcpiTableBufferSize,
        UINTN *TableKey
    );
    EFI_STATUS (EFIAPI *UninstallAcpiTable)(
        EFI_ACPI_TABLE_PROTOCOL *This,
        UINTN TableKey
    );
};

#define EFI_MP_SERVICES_PROTOCOL_GUID \
    { 0x3fdda605, 0xa76e, 0x4f46, { 0xad, 0x29, 0x12, 0xf4, 0x53, 0x1b, 0x3d, 0x08 } }

#define PROCESSOR_AS_BSP_BIT         0x00000001U
#define PROCESSOR_ENABLED_BIT        0x00000002U
#define PROCESSOR_HEALTH_STATUS_BIT  0x00000004U

typedef struct { UINT32 Package; UINT32 Core; UINT32 Thread; } EFI_CPU_PHYSICAL_LOCATION;
typedef struct { UINT32 Package; UINT32 Module; UINT32 Tile; UINT32 Die; UINT32 Core; UINT32 Thread; } EFI_CPU_PHYSICAL_LOCATION2;

typedef struct {
    UINT64                     ProcessorId;
    UINT32                     StatusFlag;
    EFI_CPU_PHYSICAL_LOCATION  Location;
    EFI_CPU_PHYSICAL_LOCATION2 ExtendedLocation;
} EFI_PROCESSOR_INFORMATION;

typedef void (EFIAPI *EFI_AP_PROCEDURE)(void *Buffer);

typedef struct EFI_MP_SERVICES_PROTOCOL EFI_MP_SERVICES_PROTOCOL;
struct EFI_MP_SERVICES_PROTOCOL {
    EFI_STATUS (EFIAPI *GetNumberOfProcessors)(
        EFI_MP_SERVICES_PROTOCOL *This,
        UINTN *NumberOfProcessors,
        UINTN *NumberOfEnabledProcessors
    );
    EFI_STATUS (EFIAPI *GetProcessorInfo)(
        EFI_MP_SERVICES_PROTOCOL *This,
        UINTN ProcessorNumber,
        EFI_PROCESSOR_INFORMATION *ProcessorInfoBuffer
    );
    EFI_STATUS (EFIAPI *StartupAllAPs)(
        EFI_MP_SERVICES_PROTOCOL *This,
        EFI_AP_PROCEDURE Procedure,
        BOOLEAN SingleThread,
        EFI_EVENT WaitEvent,
        UINTN TimeoutInMicroseconds,
        void *ProcedureArgument,
        UINTN **FailedCpuList
    );
    EFI_STATUS (EFIAPI *StartupThisAP)(
        EFI_MP_SERVICES_PROTOCOL *This,
        EFI_AP_PROCEDURE Procedure,
        UINTN ProcessorNumber,
        EFI_EVENT WaitEvent,
        UINTN TimeoutInMicroseconds,
        void *ProcedureArgument,
        BOOLEAN *Finished
    );
    EFI_STATUS (EFIAPI *SwitchBSP)(
        EFI_MP_SERVICES_PROTOCOL *This,
        UINTN ProcessorNumber,
        BOOLEAN EnableOldBSP
    );
    EFI_STATUS (EFIAPI *EnableDisableAP)(
        EFI_MP_SERVICES_PROTOCOL *This,
        UINTN ProcessorNumber,
        BOOLEAN EnableAP,
        UINT32 *HealthFlag
    );
    EFI_STATUS (EFIAPI *WhoAmI)(
        EFI_MP_SERVICES_PROTOCOL *This,
        UINTN *ProcessorNumber
    );
};

#define EFI_TIMESTAMP_PROTOCOL_GUID \
    { 0xafbfde41, 0x2e6e, 0x4262, { 0xba, 0x65, 0x62, 0xb9, 0x23, 0x6e, 0x54, 0x95 } }

typedef struct {
    UINT64 Frequency;
    UINT64 EndValue;
} EFI_TIMESTAMP_PROPERTIES;

typedef struct EFI_TIMESTAMP_PROTOCOL EFI_TIMESTAMP_PROTOCOL;
struct EFI_TIMESTAMP_PROTOCOL {
    UINT64 (EFIAPI *GetTimestamp)(void);
    EFI_STATUS (EFIAPI *GetProperties)(EFI_TIMESTAMP_PROPERTIES *Properties);
};

#define EFI_RESET_NOTIFICATION_PROTOCOL_GUID \
    { 0x9da34ae0, 0xeaf9, 0x4bbf, { 0x8e, 0xc3, 0xfd, 0x60, 0x22, 0x6c, 0x44, 0xbe } }

typedef struct EFI_RESET_NOTIFICATION_PROTOCOL EFI_RESET_NOTIFICATION_PROTOCOL;
struct EFI_RESET_NOTIFICATION_PROTOCOL {
    EFI_STATUS (EFIAPI *RegisterResetNotify)(
        EFI_RESET_NOTIFICATION_PROTOCOL *This,
        EFI_RESET_SYSTEM ResetFunction
    );
    EFI_STATUS (EFIAPI *UnregisterResetNotify)(
        EFI_RESET_NOTIFICATION_PROTOCOL *This,
        EFI_RESET_SYSTEM ResetFunction
    );
};

#define EFI_TCP4_SERVICE_BINDING_PROTOCOL_GUID \
    { 0x00720665, 0x67EB, 0x4a99, { 0xBA, 0xF7, 0xD3, 0xC3, 0x3A, 0x1C, 0x7C, 0xC9 } }
#define EFI_TCP4_PROTOCOL_GUID \
    { 0x65530BC7, 0xA359, 0x410f, { 0xB0, 0x10, 0x5A, 0xAD, 0xC7, 0xEC, 0x2B, 0x62 } }
#define EFI_UDP4_SERVICE_BINDING_PROTOCOL_GUID \
    { 0x83f01464, 0x99bd, 0x45e5, { 0xb3, 0x83, 0xaf, 0x63, 0x05, 0xd8, 0xe9, 0xe6 } }
#define EFI_UDP4_PROTOCOL_GUID \
    { 0x3ad9df29, 0x4501, 0x478d, { 0xb1, 0xf8, 0x7f, 0x7f, 0xe7, 0x0e, 0x50, 0xf3 } }
#define EFI_IP4_CONFIG2_PROTOCOL_GUID \
    { 0x5b446ed1, 0xe30b, 0x4faa, { 0x87, 0x1a, 0x36, 0x54, 0xec, 0xa3, 0x60, 0x80 } }

typedef struct EFI_IP4_MODE_DATA_OPAQUE           EFI_IP4_MODE_DATA;
typedef struct EFI_MANAGED_NETWORK_CONFIG_DATA_OPAQUE EFI_MANAGED_NETWORK_CONFIG_DATA;

typedef struct EFI_TCP4_PROTOCOL EFI_TCP4_PROTOCOL;

typedef struct {
    BOOLEAN          UseDefaultAddress;
    EFI_IPv4_ADDRESS StationAddress;
    EFI_IPv4_ADDRESS SubnetMask;
    UINT16           StationPort;
    EFI_IPv4_ADDRESS RemoteAddress;
    UINT16           RemotePort;
    BOOLEAN          ActiveFlag;
} EFI_TCP4_ACCESS_POINT;

typedef struct {
    UINT32  ReceiveBufferSize;
    UINT32  SendBufferSize;
    UINT32  MaxSynBackLog;
    UINT32  ConnectionTimeout;
    UINT32  DataRetries;
    UINT32  FinTimeout;
    UINT32  TimeWaitTimeout;
    UINT32  KeepAliveProbes;
    UINT32  KeepAliveTime;
    UINT32  KeepAliveInterval;
    BOOLEAN EnableNagle;
    BOOLEAN EnableTimeStamp;
    BOOLEAN EnableWindowScaling;
    BOOLEAN EnableSelectiveAck;
    BOOLEAN EnablePathMtuDiscovery;
} EFI_TCP4_OPTION;

typedef struct {
    UINT8                  TypeOfService;
    UINT8                  TimeToLive;
    EFI_TCP4_ACCESS_POINT  AccessPoint;
    EFI_TCP4_OPTION       *ControlOption;
} EFI_TCP4_CONFIG_DATA;

typedef enum {
    Tcp4StateClosed      = 0,
    Tcp4StateListen      = 1,
    Tcp4StateSynSent     = 2,
    Tcp4StateSynReceived = 3,
    Tcp4StateEstablished = 4,
    Tcp4StateFinWait1    = 5,
    Tcp4StateFinWait2    = 6,
    Tcp4StateClosing     = 7,
    Tcp4StateTimeWait    = 8,
    Tcp4StateCloseWait   = 9,
    Tcp4StateLastAck     = 10
} EFI_TCP4_CONNECTION_STATE;

typedef struct {
    EFI_EVENT  Event;
    EFI_STATUS Status;
} EFI_TCP4_COMPLETION_TOKEN;

typedef struct {
    EFI_TCP4_COMPLETION_TOKEN CompletionToken;
} EFI_TCP4_CONNECTION_TOKEN;

typedef struct {
    EFI_TCP4_COMPLETION_TOKEN CompletionToken;
    EFI_HANDLE                NewChildHandle;
} EFI_TCP4_LISTEN_TOKEN;

typedef struct {
    UINT32 FragmentLength;
    void  *FragmentBuffer;
} EFI_TCP4_FRAGMENT_DATA;

typedef struct {
    BOOLEAN                UrgentFlag;
    UINT32                 DataLength;
    UINT32                 FragmentCount;
    EFI_TCP4_FRAGMENT_DATA FragmentTable[1];
} EFI_TCP4_RECEIVE_DATA;

typedef struct {
    BOOLEAN                Push;
    BOOLEAN                Urgent;
    UINT32                 DataLength;
    UINT32                 FragmentCount;
    EFI_TCP4_FRAGMENT_DATA FragmentTable[1];
} EFI_TCP4_TRANSMIT_DATA;

typedef struct {
    EFI_TCP4_COMPLETION_TOKEN CompletionToken;
    union {
        EFI_TCP4_RECEIVE_DATA  *RxData;
        EFI_TCP4_TRANSMIT_DATA *TxData;
    } Packet;
} EFI_TCP4_IO_TOKEN;

typedef struct {
    EFI_TCP4_COMPLETION_TOKEN CompletionToken;
    BOOLEAN                   AbortOnClose;
} EFI_TCP4_CLOSE_TOKEN;

struct EFI_TCP4_PROTOCOL {
    EFI_STATUS (EFIAPI *GetModeData)(
        EFI_TCP4_PROTOCOL *This,
        EFI_TCP4_CONNECTION_STATE *Tcp4State,
        EFI_TCP4_CONFIG_DATA *Tcp4ConfigData,
        EFI_IP4_MODE_DATA *Ip4ModeData,
        EFI_MANAGED_NETWORK_CONFIG_DATA *MnpConfigData,
        EFI_SIMPLE_NETWORK_MODE *SnpModeData);
    EFI_STATUS (EFIAPI *Configure)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_CONFIG_DATA *TcpConfigData);
    EFI_STATUS (EFIAPI *Routes)(
        EFI_TCP4_PROTOCOL *This,
        BOOLEAN DeleteRoute,
        EFI_IPv4_ADDRESS *SubnetAddress,
        EFI_IPv4_ADDRESS *SubnetMask,
        EFI_IPv4_ADDRESS *GatewayAddress);
    EFI_STATUS (EFIAPI *Connect)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_CONNECTION_TOKEN *ConnectionToken);
    EFI_STATUS (EFIAPI *Accept)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_LISTEN_TOKEN *ListenToken);
    EFI_STATUS (EFIAPI *Transmit)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_IO_TOKEN *Token);
    EFI_STATUS (EFIAPI *Receive)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_IO_TOKEN *Token);
    EFI_STATUS (EFIAPI *Close)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_CLOSE_TOKEN *CloseToken);
    EFI_STATUS (EFIAPI *Cancel)(EFI_TCP4_PROTOCOL *This, EFI_TCP4_COMPLETION_TOKEN *Token);
    EFI_STATUS (EFIAPI *Poll)(EFI_TCP4_PROTOCOL *This);
};

typedef struct EFI_UDP4_PROTOCOL EFI_UDP4_PROTOCOL;

typedef struct {
    UINT32 FragmentLength;
    void  *FragmentBuffer;
} EFI_UDP4_FRAGMENT_DATA;

typedef struct {
    EFI_IPv4_ADDRESS SourceAddress;
    UINT16           SourcePort;
    EFI_IPv4_ADDRESS DestinationAddress;
    UINT16           DestinationPort;
} EFI_UDP4_SESSION_DATA;

typedef struct {
    BOOLEAN          AcceptBroadcast;
    BOOLEAN          AcceptPromiscuous;
    BOOLEAN          AcceptAnyPort;
    BOOLEAN          AllowDuplicatePort;
    UINT8            TypeOfService;
    UINT8            TimeToLive;
    BOOLEAN          DoNotFragment;
    UINT32           ReceiveTimeout;
    UINT32           TransmitTimeout;
    BOOLEAN          UseDefaultAddress;
    EFI_IPv4_ADDRESS StationAddress;
    EFI_IPv4_ADDRESS SubnetMask;
    UINT16           StationPort;
    EFI_IPv4_ADDRESS RemoteAddress;
    UINT16           RemotePort;
} EFI_UDP4_CONFIG_DATA;

typedef struct {
    EFI_UDP4_SESSION_DATA  *UdpSessionData;   /* optional */
    EFI_IPv4_ADDRESS       *GatewayAddress;   /* optional */
    UINT32                  DataLength;
    UINT32                  FragmentCount;
    EFI_UDP4_FRAGMENT_DATA  FragmentTable[1];
} EFI_UDP4_TRANSMIT_DATA;

typedef struct {
    EFI_TIME               TimeStamp;
    EFI_EVENT              RecycleSignal;
    EFI_UDP4_SESSION_DATA  UdpSession;
    UINT32                 DataLength;
    UINT32                 FragmentCount;
    EFI_UDP4_FRAGMENT_DATA FragmentTable[1];
} EFI_UDP4_RECEIVE_DATA;

typedef struct {
    EFI_EVENT  Event;
    EFI_STATUS Status;
    union {
        EFI_UDP4_RECEIVE_DATA  *RxData;
        EFI_UDP4_TRANSMIT_DATA *TxData;
    } Packet;
} EFI_UDP4_COMPLETION_TOKEN;

struct EFI_UDP4_PROTOCOL {
    EFI_STATUS (EFIAPI *GetModeData)(
        EFI_UDP4_PROTOCOL *This,
        EFI_UDP4_CONFIG_DATA *Udp4ConfigData,
        EFI_IP4_MODE_DATA *Ip4ModeData,
        EFI_MANAGED_NETWORK_CONFIG_DATA *MnpConfigData,
        EFI_SIMPLE_NETWORK_MODE *SnpModeData);
    EFI_STATUS (EFIAPI *Configure)(EFI_UDP4_PROTOCOL *This, EFI_UDP4_CONFIG_DATA *UdpConfigData);
    EFI_STATUS (EFIAPI *Groups)(EFI_UDP4_PROTOCOL *This, BOOLEAN JoinFlag, EFI_IPv4_ADDRESS *MulticastAddress);
    EFI_STATUS (EFIAPI *Routes)(
        EFI_UDP4_PROTOCOL *This,
        BOOLEAN DeleteRoute,
        EFI_IPv4_ADDRESS *SubnetAddress,
        EFI_IPv4_ADDRESS *SubnetMask,
        EFI_IPv4_ADDRESS *GatewayAddress);
    EFI_STATUS (EFIAPI *Transmit)(EFI_UDP4_PROTOCOL *This, EFI_UDP4_COMPLETION_TOKEN *Token);
    EFI_STATUS (EFIAPI *Receive)(EFI_UDP4_PROTOCOL *This, EFI_UDP4_COMPLETION_TOKEN *Token);
    EFI_STATUS (EFIAPI *Cancel)(EFI_UDP4_PROTOCOL *This, EFI_UDP4_COMPLETION_TOKEN *Token);
    EFI_STATUS (EFIAPI *Poll)(EFI_UDP4_PROTOCOL *This);
};

typedef struct EFI_IP4_CONFIG2_PROTOCOL EFI_IP4_CONFIG2_PROTOCOL;

typedef enum {
    Ip4Config2DataTypeInterfaceInfo,
    Ip4Config2DataTypePolicy,
    Ip4Config2DataTypeManualAddress,
    Ip4Config2DataTypeGateway,
    Ip4Config2DataTypeDnsServer,
    Ip4Config2DataTypeMaximum
} EFI_IP4_CONFIG2_DATA_TYPE;

typedef enum {
    Ip4Config2PolicyStatic,
    Ip4Config2PolicyDhcp,
    Ip4Config2PolicyMax
} EFI_IP4_CONFIG2_POLICY;

typedef struct {
    EFI_IPv4_ADDRESS SubnetAddress;
    EFI_IPv4_ADDRESS SubnetMask;
    EFI_IPv4_ADDRESS GatewayAddress;
} EFI_IP4_ROUTE_TABLE;

#define EFI_IP4_CONFIG2_INTERFACE_INFO_NAME_SIZE 32

typedef struct {
    CHAR16              Name[EFI_IP4_CONFIG2_INTERFACE_INFO_NAME_SIZE];
    UINT8               IfType;
    UINT32              HwAddressSize;
    EFI_MAC_ADDRESS     HwAddress;
    EFI_IPv4_ADDRESS    StationAddress;
    EFI_IPv4_ADDRESS    SubnetMask;
    UINT32              RouteTableSize;
    EFI_IP4_ROUTE_TABLE *RouteTable;
} EFI_IP4_CONFIG2_INTERFACE_INFO;

struct EFI_IP4_CONFIG2_PROTOCOL {
    EFI_STATUS (EFIAPI *SetData)(
        EFI_IP4_CONFIG2_PROTOCOL *This,
        EFI_IP4_CONFIG2_DATA_TYPE DataType,
        UINTN DataSize,
        void *Data);
    EFI_STATUS (EFIAPI *GetData)(
        EFI_IP4_CONFIG2_PROTOCOL *This,
        EFI_IP4_CONFIG2_DATA_TYPE DataType,
        UINTN *DataSize,
        void *Data);
    EFI_STATUS (EFIAPI *RegisterDataNotify)(
        EFI_IP4_CONFIG2_PROTOCOL *This,
        EFI_IP4_CONFIG2_DATA_TYPE DataType,
        EFI_EVENT Event);
    EFI_STATUS (EFIAPI *UnregisterDataNotify)(
        EFI_IP4_CONFIG2_PROTOCOL *This,
        EFI_IP4_CONFIG2_DATA_TYPE DataType,
        EFI_EVENT Event);
};

#ifdef __cplusplus
}
#endif

#endif /* XXC_UEFI_H */
