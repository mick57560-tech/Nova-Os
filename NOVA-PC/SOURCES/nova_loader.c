#include "nova_uefi.h"
#include "nova_clock.h"
#include "nova_boot.h"

#ifndef NOVA_BOOT_LAB_BUILD
#define NOVA_BOOT_LAB_BUILD 0
#endif

static const EFI_GUID g_gop_guid = {0x9042a9deu,0x23dcu,0x4a38u,{0x96u,0xfbu,0x7au,0xdeu,0xd0u,0x80u,0x51u,0x6au}};
static const EFI_GUID g_loaded_image_guid={0x5b1b31a1u,0x9562u,0x11d2u,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static const EFI_GUID g_simple_fs_guid={0x964e5b22u,0x6459u,0x11d2u,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
_Alignas(8) static uint8_t g_memory_map[NOVA_MEMORY_MAP_MAX_BYTES];
static NOVA_BOOT_INFO g_boot_info;

/* UEFI2.11 chapters9/13: use this image's device, never a global filesystem
 * search. Reads are opaque, read-only, bounded, and all file handles close
 * before the final map. NOVARD1 integrity belongs to the kernel RAMFS parser.
 * https://uefi.org/specs/UEFI/2.11/09_Protocols_EFI_Loaded_Image.html
 * https://uefi.org/specs/UEFI/2.11/13_Protocols_Media_Access.html */
static EFI_STATUS preload_initrd(EFI_HANDLE image,EFI_BOOT_SERVICES *bs,NOVA_BOOT_INFO *boot){
    static const uint16_t path[]={'\\','N','O','V','A','\\','I','N','I','T','R','D','.','N','A','R',0};
    EFI_LOADED_IMAGE_PROTOCOL *loaded=0;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *filesystem=0;
    EFI_FILE_PROTOCOL *root=0,*file=0;
    uint64_t address=0,total=0;
    EFI_STATUS result=EFI_SUCCESS;
    boot->initrd_status=NOVA_INITRD_IO;boot->initrd=0;boot->initrd_bytes=0;
    if(!bs->HandleProtocol)return EFI_SUCCESS;
    EFI_STATUS st=bs->HandleProtocol(image,&g_loaded_image_guid,(void **)&loaded);
    if(st!=EFI_SUCCESS||!loaded||!loaded->DeviceHandle)return EFI_SUCCESS;
    st=bs->HandleProtocol(loaded->DeviceHandle,&g_simple_fs_guid,(void **)&filesystem);
    if(st!=EFI_SUCCESS){if(st==EFI_NOT_FOUND||st==EFI_UNSUPPORTED)boot->initrd_status=NOVA_INITRD_MISSING;return EFI_SUCCESS;}
    if(!filesystem||!filesystem->OpenVolume)return EFI_SUCCESS;
    st=filesystem->OpenVolume(filesystem,&root);
    if(st!=EFI_SUCCESS||!root)return EFI_SUCCESS;
    if(!root->Close)return EFI_INVALID_PARAMETER;
    if(!root->Open)goto done;
    st=root->Open(root,&file,path,EFI_FILE_MODE_READ,0);
    if(st!=EFI_SUCCESS){if(st==EFI_NOT_FOUND)boot->initrd_status=NOVA_INITRD_MISSING;file=0;goto done;}
    if(!file)goto done;
    if(!file->Close){result=EFI_INVALID_PARAMETER;goto done;}
    if(!file->Read)goto done;
    st=bs->AllocatePages(EFI_ALLOCATE_ANY_PAGES,EFI_LOADER_DATA,NOVA_INITRD_MAX_BYTES/4096u,&address);
    if(st!=EFI_SUCCESS){boot->initrd_status=NOVA_INITRD_ALLOCATION_FAILED;address=0;goto done;}
    if(!address||address%4096u||address>UINTPTR_MAX-NOVA_INITRD_MAX_BYTES){result=EFI_INVALID_PARAMETER;address=0;goto done;}
    while(total<NOVA_INITRD_MAX_BYTES){
        EFI_UINTN requested=NOVA_INITRD_MAX_BYTES-total,got=requested;
        st=file->Read(file,&got,(void *)(uintptr_t)(address+total));
        if(st!=EFI_SUCCESS||got>requested)goto done;
        total+=got;
        if(!got){boot->initrd_status=NOVA_INITRD_OK;goto done;}
    }
    /* A one-byte probe distinguishes an exactly full archive from overflow. */
    {
        uint8_t extra=0;EFI_UINTN got=1;
        st=file->Read(file,&got,&extra);
        if(st!=EFI_SUCCESS||got>1u)goto done;
        boot->initrd_status=got?NOVA_INITRD_TOO_LARGE:NOVA_INITRD_OK;
    }
done:
    if(file&&file->Close&&file->Close(file)!=EFI_SUCCESS)boot->initrd_status=NOVA_INITRD_IO;
    if(root->Close(root)!=EFI_SUCCESS)boot->initrd_status=NOVA_INITRD_IO;
    if(address){
        if(boot->initrd_status==NOVA_INITRD_OK&&result==EFI_SUCCESS){boot->initrd=(const void *)(uintptr_t)address;boot->initrd_bytes=total;}
        else (void)bs->FreePages(address,NOVA_INITRD_MAX_BYTES/4096u);
    }
    return result;
}

static void release_pre_exit(EFI_BOOT_SERVICES *bs,NOVA_BOOT_INFO *boot){
    if(boot->initrd)(void)bs->FreePages((uint64_t)(uintptr_t)boot->initrd,NOVA_INITRD_MAX_BYTES/4096u);
    if(boot->arena_base)(void)bs->FreePages((uint64_t)(uintptr_t)boot->arena_base,NOVA_PRIVATE_ARENA_BYTES/4096u);
    boot->initrd=0;boot->initrd_bytes=0;boot->arena_base=0;boot->arena_bytes=0;
}

/* L04: ancien ecran a deux barres supprime.
 * Conserver le dernier cadre du logo L02 jusqu au bureau R8.18. */
static uint64_t mode_score(uint32_t w,uint32_t h){
    /* V0.8.1 target: a compact, fully visible QEMU canvas. 800x600 is preferred. */
    uint64_t dw=(w>800u)?(uint64_t)(w-800u):(uint64_t)(800u-w);
    uint64_t dh=(h>600u)?(uint64_t)(h-600u):(uint64_t)(600u-h);
    uint64_t score=dw*8u+dh*8u;
    if(w>1024u || h>768u)score+=1000000u;
    if(w<640u || h<480u)score+=2000000u;
    return score;
}

/* L03: introductory animation from user-approved L02.
 * No change to the R8.18 kernel, drivers, UI or original EFI.
 * Fails open to the historical NOVA boot if frame loading fails. */
extern EFI_STATUS nova_intro_show(EFI_HANDLE image, EFI_SYSTEM_TABLE *sys);
void nova_kernel_set_runtime(void *rt);
EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *sys){
    if(sys && sys->BootServices){
        (void)nova_intro_show(image,sys);
    }
    if(!sys || !sys->BootServices)return EFI_INVALID_PARAMETER;
    EFI_BOOT_SERVICES *bs=sys->BootServices;
    if(!bs->LocateProtocol||!bs->GetMemoryMap||!bs->ExitBootServices||!bs->AllocatePages||!bs->FreePages)return EFI_INVALID_PARAMETER;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop=0;
    EFI_STATUS st=bs->LocateProtocol(&g_gop_guid,0,(void **)&gop);
    if(st!=EFI_SUCCESS || !gop || !gop->Mode || !gop->Mode->Info)return st!=EFI_SUCCESS?st:EFI_INVALID_PARAMETER;

    uint32_t best=gop->Mode->Mode;
    uint64_t best_score=~(uint64_t)0;
    for(uint32_t m=0;m<gop->Mode->MaxMode;m++){
        EFI_UINTN sz=0; EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info=0;
        if(gop->QueryMode && bs->FreePool && gop->QueryMode(gop,m,&sz,&info)==EFI_SUCCESS && info){
            if(sz>=sizeof(*info) && info->PixelFormat<=1u && info->HorizontalResolution>=800u && info->VerticalResolution>=600u && info->HorizontalResolution<=NOVA_MAX_WIDTH && info->VerticalResolution<=NOVA_MAX_HEIGHT){
                uint64_t score=mode_score(info->HorizontalResolution,info->VerticalResolution);
                if(score<best_score){best_score=score;best=m;}
            }
            (void)bs->FreePool(info);
        }
    }
    if(gop->SetMode && best!=gop->Mode->Mode)(void)gop->SetMode(gop,best);
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info=gop->Mode->Info;
    NOVA_FRAMEBUFFER fb;
    fb.type=info->PixelFormat; fb.width=info->HorizontalResolution; fb.height=info->VerticalResolution;
    fb.stride=info->PixelsPerScanLine; fb.address=gop->Mode->FrameBufferBase; fb.size=gop->Mode->FrameBufferSize;
    if(!nova_framebuffer_valid(&fb))return EFI_INVALID_PARAMETER;

    /* L04: pas de splash intermediaire : transition du GIF directement au bureau. */

    /* UEFI 2.10 section 7.5.2: Stall(UINTN Microseconds) -> EFI_STATUS.
     * Keep the shortest of three samples to reduce interruption overhead.
     * Missing/failed calibration deliberately selects static hover feedback. */
    uint64_t clock_rate=0;
    if(bs->Stall){
        for(int sample=0;sample<3;sample++){
            uint64_t begin=nova_read_tsc();
            if(bs->Stall(20000u)!=EFI_SUCCESS){clock_rate=0;break;}
            uint64_t rate=nova_clock_rate_from_sample(begin,nova_read_tsc(),20u);
            if(!rate){clock_rate=0;break;}
            if(!clock_rate||rate<clock_rate)clock_rate=rate;
        }
    }
    nova_kernel_set_clock_rate(clock_rate);

    /* Read firmware time once before the final memory map. Never SetTime,
     * never touch CMOS ports, never call runtime services after ownership
     * transfers. TSC advances the validated sample in the native desktop. */
    NOVA_EFI_TIME wall_sample;uint64_t wall_ticks=0;
    nova_kernel_set_runtime(sys?sys->RuntimeServices:0); /* L34 : arret / redemarrage */
    if(nova_wall_sample(sys,&wall_sample,&wall_ticks))nova_kernel_set_wall_clock(&wall_sample,wall_ticks);
    else nova_kernel_set_wall_clock(0,0);

    g_boot_info=(NOVA_BOOT_INFO){0};
    g_boot_info.magic=NOVA_BOOT_MAGIC;g_boot_info.version=NOVA_BOOT_VERSION;g_boot_info.size=sizeof(g_boot_info);
    g_boot_info.mode=NOVA_BOOT_LAB_BUILD?NOVA_BOOT_MODE_LAB:NOVA_BOOT_MODE_AUTONOMOUS;
    g_boot_info.framebuffer=fb;
    uint64_t arena_address=0;
    st=bs->AllocatePages(EFI_ALLOCATE_ANY_PAGES,EFI_LOADER_DATA,NOVA_PRIVATE_ARENA_BYTES/4096u,&arena_address);
    if(st!=EFI_SUCCESS)return st;
    if(!arena_address||arena_address%4096u||arena_address>UINTPTR_MAX-NOVA_PRIVATE_ARENA_BYTES)return EFI_INVALID_PARAMETER;
    g_boot_info.arena_base=(void *)(uintptr_t)arena_address;g_boot_info.arena_bytes=NOVA_PRIVATE_ARENA_BYTES;
    st=preload_initrd(image,bs,&g_boot_info);
    if(st!=EFI_SUCCESS){release_pre_exit(bs,&g_boot_info);return st;}

    EFI_UINTN map_size=sizeof(g_memory_map),key=0,desc_size=0; uint32_t desc_version=0;
    /* UEFI2.11 section7.4.6: a failed exit may partially shut firmware down.
     * After the first attempt, only refresh the map and retry ExitBootServices.
     * No protocol, clock, allocation, free, console or reference restart here.
     * https://uefi.org/specs/UEFI/2.11/07_Services_Boot_Services.html */
    for(int attempt=0;attempt<6;attempt++){
        map_size=sizeof(g_memory_map);
        st=bs->GetMemoryMap(&map_size,g_memory_map,&key,&desc_size,&desc_version);
        if(st!=EFI_SUCCESS){if(!attempt)release_pre_exit(bs,&g_boot_info);return st;}
        g_boot_info.memory_map=g_memory_map;g_boot_info.memory_map_bytes=map_size;
        g_boot_info.descriptor_size=desc_size;g_boot_info.descriptor_version=desc_version;
        if(!nova_boot_info_valid(&g_boot_info)){if(!attempt)release_pre_exit(bs,&g_boot_info);return EFI_INVALID_PARAMETER;}
        st=bs->ExitBootServices(image,key);
        if(st==EFI_SUCCESS){
#if NOVA_BOOT_LAB_BUILD
            nova_kernel_start(&g_boot_info.framebuffer,g_memory_map,map_size,desc_size);
#else
            nova_kernel_boot(&g_boot_info);
#endif
            for(;;)__asm__ __volatile__("pause");
        }
        if(st!=EFI_INVALID_PARAMETER)return st;
    }
    return st;
}
