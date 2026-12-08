/* MJ TECHNOLOGY - NOVA PC - INTRO LOGO UEFI (test visuel autonome).
 * Ne charge PAS le noyau de NOVA. Aucun disque physique / aucune ecriture.
 * 6 images: ouverture rayon vertical, 12 images: GIF officiel MJ.
 * Ce fichier est un prototype de chargeur graphique a porter APRES
 * verification des sources exactes du noyau R8.18.
 */
#include <stdint.h>
#include <stddef.h>

typedef uint64_t UINTN;
typedef uint64_t EFI_STATUS;
typedef void *EFI_HANDLE;
typedef uint16_t CHAR16;
typedef struct {uint32_t Data1;uint16_t Data2,Data3;uint8_t Data4[8];} EFI_GUID;
typedef struct {uint64_t Signature;uint32_t Revision,HeaderSize,CRC32,Reserved;} EFI_TABLE_HEADER;
#define EFI_SUCCESS 0ULL
#define EFI_ERROR(x) (((x)>>63)!=0)
#define EFI_FILE_MODE_READ 1ULL
#define EfiLoaderData 2U
#define EfiBltVideoFill 0U
#define EfiBltBufferToVideo 2U

typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
typedef EFI_STATUS (*EFI_FILE_OPEN)(EFI_FILE_PROTOCOL*, EFI_FILE_PROTOCOL**, CHAR16*, uint64_t, uint64_t);
typedef EFI_STATUS (*EFI_FILE_CLOSE)(EFI_FILE_PROTOCOL*);
typedef EFI_STATUS (*EFI_FILE_READ)(EFI_FILE_PROTOCOL*,UINTN*,void*);
struct EFI_FILE_PROTOCOL {
    uint64_t Revision;
    EFI_FILE_OPEN Open;
    EFI_FILE_CLOSE Close;
    void *Delete;
    EFI_FILE_READ Read;
    void *Write,*GetPosition,*SetPosition,*GetInfo,*SetInfo,*Flush;
};
typedef struct { uint64_t Revision; EFI_STATUS (*OpenVolume)(void*,EFI_FILE_PROTOCOL**); } EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
typedef struct {
    uint32_t Revision; uint32_t __pad;
    EFI_HANDLE ParentHandle;
    void* SystemTable;
    EFI_HANDLE DeviceHandle;
    void* FilePath;
    void* Reserved;
    uint32_t LoadOptionsSize; uint32_t __pad2;
    void* LoadOptions; void* ImageBase;
    uint64_t ImageSize;
    uint32_t ImageCodeType,ImageDataType;
    void* Unload;
} EFI_LOADED_IMAGE_PROTOCOL;

typedef struct {uint8_t Blue,Green,Red,Reserved;} EFI_GRAPHICS_OUTPUT_BLT_PIXEL;
typedef struct {uint32_t Version,HorizontalResolution,VerticalResolution,PixelFormat;
                 uint32_t PixelInformation[4],PixelsPerScanLine;} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;
typedef struct {uint32_t MaxMode,Mode;EFI_GRAPHICS_OUTPUT_MODE_INFORMATION*Info;
                UINTN SizeOfInfo; uint64_t FrameBufferBase;UINTN FrameBufferSize;} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;
typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GRAPHICS_OUTPUT_PROTOCOL;
struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (*QueryMode)(EFI_GRAPHICS_OUTPUT_PROTOCOL*,uint32_t,UINTN*,EFI_GRAPHICS_OUTPUT_MODE_INFORMATION**);
    EFI_STATUS (*SetMode)(EFI_GRAPHICS_OUTPUT_PROTOCOL*,uint32_t);
    EFI_STATUS (*Blt)(EFI_GRAPHICS_OUTPUT_PROTOCOL*,EFI_GRAPHICS_OUTPUT_BLT_PIXEL*,uint32_t,
                      UINTN,UINTN,UINTN,UINTN,UINTN,UINTN,UINTN);
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
};

typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL,*RestoreTPL,*AllocatePages,*FreePages,*GetMemoryMap;
    EFI_STATUS (*AllocatePool)(uint32_t,UINTN,void**);
    EFI_STATUS (*FreePool)(void*);
    void *CreateEvent,*SetTimer,*WaitForEvent,*SignalEvent,*CloseEvent,*CheckEvent;
    void *InstallProtocolInterface,*ReinstallProtocolInterface,*UninstallProtocolInterface;
    EFI_STATUS (*HandleProtocol)(EFI_HANDLE,EFI_GUID*,void**);
    void *Reserved,*RegisterProtocolNotify,*LocateHandle,*LocateDevicePath,*InstallConfigurationTable;
    void *LoadImage,*StartImage,*Exit,*UnloadImage,*ExitBootServices,*GetNextMonotonicCount;
    EFI_STATUS (*Stall)(UINTN);
    void *SetWatchdogTimer,*ConnectController,*DisconnectController,*OpenProtocol,*CloseProtocol;
    void *OpenProtocolInformation,*ProtocolsPerHandle,*LocateHandleBuffer;
    EFI_STATUS (*LocateProtocol)(EFI_GUID*,void*,void**);
} EFI_BOOT_SERVICES;

typedef struct {void *Reset,*OutputString,*TestString,*QueryMode,*SetMode,*SetAttribute,*ClearScreen,*SetCursorPosition,*EnableCursor,*Mode;} SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16* FirmwareVendor;
    uint32_t FirmwareRevision,__padding;
    EFI_HANDLE ConsoleInHandle;
    void* ConIn;
    EFI_HANDLE ConsoleOutHandle;
    SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
    EFI_HANDLE StandardErrorHandle;
    SIMPLE_TEXT_OUTPUT_PROTOCOL* StdErr;
    void* RuntimeServices;
    EFI_BOOT_SERVICES* BootServices;
} EFI_SYSTEM_TABLE;

static EFI_GUID gLoadedImage={0x5B1B31A1,0x9562,0x11d2,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID gSimpleFS={0x964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID gGOP={0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}};
static const CHAR16 *const gFrames[]={
    L"\\EFI\\NOVA\\FRAMES\\INTR00.BMP",L"\\EFI\\NOVA\\FRAMES\\INTR01.BMP",
    L"\\EFI\\NOVA\\FRAMES\\INTR02.BMP",L"\\EFI\\NOVA\\FRAMES\\INTR03.BMP",
    L"\\EFI\\NOVA\\FRAMES\\INTR04.BMP",L"\\EFI\\NOVA\\FRAMES\\INTR05.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME00.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME01.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME02.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME03.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME04.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME05.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME06.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME07.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME08.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME09.BMP",
    L"\\EFI\\NOVA\\FRAMES\\FRAME10.BMP",L"\\EFI\\NOVA\\FRAMES\\FRAME11.BMP"
};

static uint16_t read16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t read32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}

static int bmp_to_pixels(const uint8_t*bytes,UINTN size,EFI_GRAPHICS_OUTPUT_BLT_PIXEL*dst){
    if(size<54||bytes[0]!='B'||bytes[1]!='M')return 0;
    uint32_t offset=read32(bytes+10),hdr=read32(bytes+14),w=read32(bytes+18),h=read32(bytes+22);
    uint16_t planes=read16(bytes+26),depth=read16(bytes+28);
    uint32_t compression=read32(bytes+30);
    if(hdr<40||w!=800||h!=600||planes!=1||depth!=24||compression!=0)return 0;
    uint64_t stride=((uint64_t)w*3+3)&~3ULL;
    if((uint64_t)offset+stride*h>size)return 0;
    for(uint32_t y=0;y<h;y++){
        const uint8_t*src=bytes+offset+(uint64_t)(h-1-y)*stride;
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL*row=dst+(uint64_t)y*w;
        for(uint32_t x=0;x<w;x++){
            row[x].Blue=src[x*3]; row[x].Green=src[x*3+1]; row[x].Red=src[x*3+2]; row[x].Reserved=0;
        }
    }
    return 1;
}

static int show_frame(EFI_FILE_PROTOCOL*root,EFI_GRAPHICS_OUTPUT_PROTOCOL*gop,
                      CHAR16*name,uint8_t*buffer,EFI_GRAPHICS_OUTPUT_BLT_PIXEL*pixels){
    EFI_FILE_PROTOCOL*f=0;
    EFI_STATUS s=root->Open(root,&f,name,EFI_FILE_MODE_READ,0);
    if(EFI_ERROR(s)||!f)return 0;
    UINTN size=2000000;
    s=f->Read(f,&size,buffer);
    f->Close(f);
    if(EFI_ERROR(s)||!bmp_to_pixels(buffer,size,pixels))return 0;
    if(!gop->Mode||!gop->Mode->Info)return 0;
    UINTN screenW=gop->Mode->Info->HorizontalResolution;
    UINTN screenH=gop->Mode->Info->VerticalResolution;
    UINTN sw=screenW<800?screenW:800,sh=screenH<600?screenH:600;
    UINTN xs=screenW<800?(800-screenW)/2:0;
    UINTN ys=screenH<600?(600-screenH)/2:0;
    UINTN xd=screenW>800?(screenW-800)/2:0;
    UINTN yd=screenH>600?(screenH-600)/2:0;
    s=gop->Blt(gop,pixels,EfiBltBufferToVideo,xs,ys,xd,yd,sw,sh,800*sizeof(*pixels));
    return !EFI_ERROR(s);
}

EFI_STATUS nova_intro_show(EFI_HANDLE imageHandle,EFI_SYSTEM_TABLE*st){
    if(!st||!st->BootServices)return 0x8000000000000002ULL;
    EFI_BOOT_SERVICES*bs=st->BootServices;
    EFI_GRAPHICS_OUTPUT_PROTOCOL*gop=0;
    EFI_LOADED_IMAGE_PROTOCOL*loaded=0;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL*fs=0;
    EFI_FILE_PROTOCOL*root=0;
    uint8_t*buffer=0;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL*pixels=0;
    EFI_STATUS s=bs->LocateProtocol(&gGOP,0,(void**)&gop);
    if(EFI_ERROR(s)||!gop)return s;
    s=bs->HandleProtocol(imageHandle,&gLoadedImage,(void**)&loaded);
    if(EFI_ERROR(s)||!loaded||!loaded->DeviceHandle)return s;
    s=bs->HandleProtocol(loaded->DeviceHandle,&gSimpleFS,(void**)&fs);
    if(EFI_ERROR(s)||!fs)return s;
    s=fs->OpenVolume(fs,&root);
    if(EFI_ERROR(s)||!root)return s;

    if(gop->Mode&&gop->Mode->Info &&
       (gop->Mode->Info->HorizontalResolution!=800||gop->Mode->Info->VerticalResolution!=600)) {
        for(uint32_t m=0;m<gop->Mode->MaxMode;m++) {
            EFI_GRAPHICS_OUTPUT_MODE_INFORMATION*info=0; UINTN size=0;
            EFI_STATUS q=gop->QueryMode(gop,m,&size,&info);
            if(!EFI_ERROR(q)&&info) {
                uint32_t w=info->HorizontalResolution,h=info->VerticalResolution;
                bs->FreePool(info);
                if(w==800&&h==600){gop->SetMode(gop,m);break;}
            }
        }
    }
    s=bs->AllocatePool(EfiLoaderData,2000000,(void**)&buffer);
    if(EFI_ERROR(s)||!buffer){root->Close(root);return s;}
    s=bs->AllocatePool(EfiLoaderData,800*600*sizeof(*pixels),(void**)&pixels);
    if(EFI_ERROR(s)||!pixels){bs->FreePool(buffer);root->Close(root);return s;}

    if(gop->Mode&&gop->Mode->Info) {
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL fill={12,4,0,0};
        gop->Blt(gop,&fill,EfiBltVideoFill,0,0,0,0,
                 gop->Mode->Info->HorizontalResolution,gop->Mode->Info->VerticalResolution,0);
    }
    uint32_t images_visible = 0;
    for(uint32_t i=0;i<18;i++){
        if(!show_frame(root,gop,(CHAR16*)gFrames[i],buffer,pixels))break;
        images_visible++;
        bs->Stall(i<6?130000:260000);
    }
    root->Close(root);
    bs->FreePool(pixels);bs->FreePool(buffer);
    /* L03 integration: return control to the R8.18 loader after 18 frames.
     * The original EFI and kernel object in the archive stay untouched. */
    return images_visible==18 ? EFI_SUCCESS : 0x800000000000000EULL;
}
