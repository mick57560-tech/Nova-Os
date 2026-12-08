#ifndef NOVA_UEFI_H
#define NOVA_UEFI_H

#include <stdint.h>
#include <stddef.h>

typedef uint64_t EFI_STATUS;
typedef uint64_t EFI_UINTN;
typedef void *EFI_HANDLE;

#define EFI_SUCCESS ((EFI_STATUS)0)
#define EFI_INVALID_PARAMETER ((EFI_STATUS)0x8000000000000002ULL)
#define EFI_BUFFER_TOO_SMALL ((EFI_STATUS)0x8000000000000005ULL)
#define EFI_DEVICE_ERROR ((EFI_STATUS)0x8000000000000007ULL)
#define EFI_OUT_OF_RESOURCES ((EFI_STATUS)0x8000000000000009ULL)
#define EFI_NOT_FOUND ((EFI_STATUS)0x800000000000000eULL)
#define EFI_UNSUPPORTED ((EFI_STATUS)0x8000000000000003ULL)
#define EFI_ALLOCATE_ANY_PAGES 0u
#define EFI_LOADER_DATA 2u
#define EFI_FILE_MODE_READ UINT64_C(1)

typedef struct { uint32_t Data1; uint16_t Data2, Data3; uint8_t Data4[8]; } EFI_GUID;
typedef struct { uint64_t Signature; uint32_t Revision, HeaderSize, Crc32, Reserved; } EFI_TABLE_HEADER;

/* UEFI2.11 chapters7,9,13. x64 uses the Microsoft ABI for EFIAPI;
 * the production Windows target supplies it without per-call annotations. */
typedef struct {
    uint32_t Type,Padding;
    uint64_t PhysicalStart,VirtualStart,NumberOfPages,Attribute;
} EFI_MEMORY_DESCRIPTOR;
typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
struct EFI_FILE_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (*Open)(EFI_FILE_PROTOCOL *,EFI_FILE_PROTOCOL **,const uint16_t *,uint64_t,uint64_t);
    EFI_STATUS (*Close)(EFI_FILE_PROTOCOL *);
    void *Delete;
    EFI_STATUS (*Read)(EFI_FILE_PROTOCOL *,EFI_UINTN *,void *);
    void *Write,*GetPosition,*SetPosition,*GetInfo,*SetInfo,*Flush;
    void *OpenEx,*ReadEx,*WriteEx,*FlushEx;
};
typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (*OpenVolume)(struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *,EFI_FILE_PROTOCOL **);
} EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
typedef struct {
    uint32_t Revision;
    EFI_HANDLE ParentHandle;
    void *SystemTable;
    EFI_HANDLE DeviceHandle;
    void *FilePath,*Reserved;
    uint32_t LoadOptionsSize;
    void *LoadOptions,*ImageBase;
    uint64_t ImageSize;
    uint32_t ImageCodeType,ImageDataType;
    EFI_STATUS (*Unload)(EFI_HANDLE);
} EFI_LOADED_IMAGE_PROTOCOL;

typedef struct {
    uint32_t Version, HorizontalResolution, VerticalResolution, PixelFormat;
    struct { uint32_t RedMask, GreenMask, BlueMask, ReservedMask; } PixelInformation;
    uint32_t PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    uint32_t MaxMode, Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    EFI_UINTN SizeOfInfo;
    uint64_t FrameBufferBase;
    EFI_UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (*QueryMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t, EFI_UINTN *, EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **);
    EFI_STATUS (*SetMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t);
    void *Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

typedef struct EFI_BOOT_SERVICES {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL, *RestoreTPL;
    EFI_STATUS (*AllocatePages)(uint32_t,uint32_t,EFI_UINTN,uint64_t *);
    EFI_STATUS (*FreePages)(uint64_t,EFI_UINTN);
    EFI_STATUS (*GetMemoryMap)(EFI_UINTN *, void *, EFI_UINTN *, EFI_UINTN *, uint32_t *);
    void *AllocatePool;
    EFI_STATUS (*FreePool)(void *);
    void *CreateEvent, *SetTimer, *WaitForEvent, *SignalEvent, *CloseEvent, *CheckEvent;
    void *InstallProtocolInterface, *ReinstallProtocolInterface, *UninstallProtocolInterface;
    EFI_STATUS (*HandleProtocol)(EFI_HANDLE,const EFI_GUID *,void **);
    void *Reserved;
    void *RegisterProtocolNotify, *LocateHandle, *LocateDevicePath, *InstallConfigurationTable;
    void *LoadImage, *StartImage, *Exit, *UnloadImage;
    EFI_STATUS (*ExitBootServices)(EFI_HANDLE, EFI_UINTN);
    void *GetNextMonotonicCount;
    EFI_STATUS (*Stall)(EFI_UINTN Microseconds);
    void *SetWatchdogTimer, *ConnectController, *DisconnectController;
    void *OpenProtocol, *CloseProtocol, *OpenProtocolInformation, *ProtocolsPerHandle, *LocateHandleBuffer;
    EFI_STATUS (*LocateProtocol)(const EFI_GUID *, void *, void **);
    void *InstallMultipleProtocolInterfaces, *UninstallMultipleProtocolInterfaces, *CalculateCrc32, *CopyMem, *SetMem, *CreateEventEx;
} EFI_BOOT_SERVICES;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    uint16_t *FirmwareVendor;
    uint32_t FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    void *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    void *ConOut;
    EFI_HANDLE StandardErrorHandle;
    void *StdErr;
    void *RuntimeServices;
    EFI_BOOT_SERVICES *BootServices;
    EFI_UINTN NumberOfTableEntries;
    void *ConfigurationTable;
} EFI_SYSTEM_TABLE;

typedef struct {
    uint32_t type, width, height, stride;
    uint64_t address, size;
} NOVA_FRAMEBUFFER;

/* A bounded 8 MiB private scene supports all accepted GOP modes. */
#define NOVA_MAX_WIDTH 1920u
#define NOVA_MAX_HEIGHT 1080u
static inline int nova_framebuffer_valid(const NOVA_FRAMEBUFFER *f){
    if(!f||f->type>1u||f->width<800u||f->height<600u||f->width>NOVA_MAX_WIDTH||f->height>NOVA_MAX_HEIGHT||f->stride<f->width||!f->address)return 0;
    uint64_t bytes=(uint64_t)f->stride*f->height*4u;
    return bytes<=f->size&&f->address<=UINT64_MAX-bytes;
}

_Static_assert(offsetof(EFI_BOOT_SERVICES, GetMemoryMap) == 56, "Bad GetMemoryMap offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, AllocatePages) == 40, "Bad AllocatePages offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, FreePages) == 48, "Bad FreePages offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, FreePool) == 72, "Bad FreePool offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, HandleProtocol) == 152, "Bad HandleProtocol offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, ExitBootServices) == 232, "Bad ExitBootServices offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, Stall) == 248, "Bad Stall offset");
_Static_assert(offsetof(EFI_BOOT_SERVICES, LocateProtocol) == 320, "Bad LocateProtocol offset");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, BootServices) == 96, "Bad BootServices offset");
_Static_assert(sizeof(EFI_MEMORY_DESCRIPTOR)==40,"UEFI descriptor prefix");
_Static_assert(offsetof(EFI_MEMORY_DESCRIPTOR,NumberOfPages)==24,"UEFI descriptor pages");
_Static_assert(offsetof(EFI_LOADED_IMAGE_PROTOCOL,DeviceHandle)==24,"UEFI LoadedImage device");
_Static_assert(sizeof(EFI_LOADED_IMAGE_PROTOCOL)==96,"UEFI LoadedImage layout");
_Static_assert(offsetof(EFI_FILE_PROTOCOL,Read)==32,"UEFI File.Read offset");
_Static_assert(sizeof(EFI_FILE_PROTOCOL)==120,"UEFI File protocol layout");
_Static_assert(offsetof(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL,OpenVolume)==8,"UEFI OpenVolume offset");

void nova_kernel_start(const NOVA_FRAMEBUFFER *framebuffer, const void *memory_map, EFI_UINTN map_size, EFI_UINTN desc_size);

/* The loader samples TSC against firmware Stall before ExitBootServices.
 * The kernel never calls firmware services after ownership has transferred. */
static inline uint64_t nova_read_tsc(void){
    uint32_t lo,hi;__asm__ __volatile__("lfence; rdtsc":"=a"(lo),"=d"(hi)::"memory");
    return ((uint64_t)hi<<32)|lo;
}
static inline uint64_t nova_clock_rate_from_sample(uint64_t begin,uint64_t end,uint64_t milliseconds){
    if(!milliseconds)return 0;
    uint64_t rate=(end-begin)/milliseconds;
    return rate>=1000u&&rate<=100000000u?rate:0;
}
void nova_kernel_set_clock_rate(uint64_t ticks_per_ms);

#endif
