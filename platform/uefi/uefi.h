// ++C C Runtime Library (libminicrt) | Platform (UEFI)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef XXC_UEFI_H
#define XXC_UEFI_H

typedef unsigned char      UINT8;
typedef unsigned short     UINT16;
typedef unsigned int       UINT32;
typedef unsigned long long UINT64;

typedef signed char        INT8;
typedef signed short       INT16;
typedef signed int         INT32;
typedef signed long long   INT64;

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

typedef struct {
    UINT32 Data1;
    UINT16 Data2;
    UINT16 Data3;
    UINT8  Data4[8];
} EFI_GUID;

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

#define EFI_SYSTEM_TABLE_REVISION        EFI_2_100_SYSTEM_TABLE_REVISION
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
#define EFI_MEMORY_DESCRIPTOR_VERSION 1U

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

#define SCAN_NULL       0x00U
#define SCAN_UP         0x01U
#define SCAN_DOWN       0x02U
#define SCAN_RIGHT      0x03U
#define SCAN_LEFT       0x04U
#define SCAN_HOME       0x05U
#define SCAN_END        0x06U
#define SCAN_INSERT     0x07U
#define SCAN_DELETE     0x08U
#define SCAN_PAGE_UP    0x09U
#define SCAN_PAGE_DOWN  0x0AU
#define SCAN_F1         0x0BU
#define SCAN_F2         0x0CU
#define SCAN_F3         0x0DU
#define SCAN_F4         0x0EU
#define SCAN_F5         0x0FU
#define SCAN_F6         0x10U
#define SCAN_F7         0x11U
#define SCAN_F8         0x12U
#define SCAN_F9         0x13U
#define SCAN_F10        0x14U
#define SCAN_F11        0x15U
#define SCAN_F12        0x16U
#define SCAN_ESC        0x17U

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
#define EFI_DARKGRAY      0x08U
#define EFI_LIGHTBLUE     0x09U
#define EFI_LIGHTGREEN    0x0AU
#define EFI_LIGHTCYAN     0x0BU
#define EFI_LIGHTRED      0x0CU
#define EFI_LIGHTMAGENTA  0x0DU
#define EFI_YELLOW        0x0EU
#define EFI_WHITE         0x0FU
#define EFI_TEXT_ATTR(Fg, Bg) (((Fg) & 0x0FU) | (((Bg) & 0x0FU) << 4))

typedef struct {
    INT32 MaxMode;
    INT32 Mode;
    INT32 Attribute;
    INT32 CursorColumn;
    INT32 CursorRow;
    BOOLEAN CursorVisible;
} EFI_SIMPLE_TEXT_OUTPUT_MODE;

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

typedef struct {
    EFI_GUID CapsuleGuid;
    UINT32 HeaderSize;
    UINT32 Flags;
    UINT32 CapsuleImageSize;
} EFI_CAPSULE_HEADER;

#define CAPSULE_FLAGS_PERSIST_ACROSS_RESET  0x00010000U
#define CAPSULE_FLAGS_POPULATE_SYSTEM_TABLE 0x00020000U
#define CAPSULE_FLAGS_INITIATE_RESET        0x00040000U

#define EFI_VARIABLE_NON_VOLATILE                      0x00000001U
#define EFI_VARIABLE_BOOTSERVICE_ACCESS                0x00000002U
#define EFI_VARIABLE_RUNTIME_ACCESS                    0x00000004U
#define EFI_VARIABLE_HARDWARE_ERROR_RECORD             0x00000008U
#define EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS 0x00000020U
#define EFI_VARIABLE_APPEND_WRITE                      0x00000040U
#define EFI_VARIABLE_ENHANCED_AUTHENTICATED_ACCESS     0x00000080U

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

#define EFI_RNG_PROTOCOL_GUID \
    { 0x3152bca5, 0xeade, 0x433d, { 0x86, 0x2e, 0xc0, 0x1c, 0xdc, 0x29, 0x1f, 0x44 } }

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

#endif /* XXC_UEFI_H */