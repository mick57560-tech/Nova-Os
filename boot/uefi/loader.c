/* Hermès OS - chargeur UEFI (BOOTX64.EFI), écrit de zéro
 *
 * 1. choisit un mode d'écran (1024x768 si possible) par le protocole GOP
 * 2. lit kernel.bin (et, s'il existe, disque.img) sur la partition EFI
 * 3. récupère la carte mémoire, quitte les services de démarrage UEFI
 * 4. traduit la carte mémoire au format E820 (0x8000) et remplit le bloc
 *    d'informations de démarrage (0x7E00) lu par le noyau
 * 5. saute au trampoline (0x7000) qui passe en mode protégé 32 bits
 *
 * Aucun fichier de Windows n'est lu ni modifié. */
#include "efi.h"
#include "trampoline.h"                       /* généré : octets de trampoline.asm */

#define BOOTINFO_ADDR 0x7E00
#define E820_ADDR     0x8000
#define TRAMP_ADDR    0x7000
#define MAX_E820      120

struct bootinfo {                              /* doit correspondre à kernel/hermes.h */
    UINT32 magic, fb, width, height, pitch, format;
    UINT32 disk, disk_size;
    char vendor[32];
};
struct e820 { UINT64 base, len; UINT32 type, acpi; } __attribute__((packed));

static EFI_SYSTEM_TABLE *ST;
static EFI_BOOT_SERVICES *BS;

static const EFI_GUID GOP_GUID   = { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } };
static const EFI_GUID LIMG_GUID  = { 0x5B1B31A1, 0x9562, 0x11d2, { 0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B } };
static const EFI_GUID SFS_GUID   = { 0x964E5B22, 0x6459, 0x11d2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B } };
static const EFI_GUID FINFO_GUID = { 0x09576e92, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };

/* le compilateur peut appeler ces deux fonctions de lui-même */
void *memcpy(void *d, const void *s, UINTN n) { UINT8 *a = d; const UINT8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, UINTN n) { UINT8 *a = d; while (n--) *a++ = (UINT8)c; return d; }

static void print(const CHAR16 *s) { ST->ConOut->OutputString(ST->ConOut, s); }
static void print_num(UINT64 v) {
    CHAR16 b[24]; int i = 22; b[23] = 0;
    do { b[i--] = (CHAR16)('0' + v % 10); v /= 10; } while (v && i >= 0);
    print(&b[i + 1]);
}
static void fail(const CHAR16 *why) {
    print(L"\r\nHermes : ECHEC - "); print(why);
    print(L"\r\nRetour au micrologiciel dans 10 secondes.\r\n");
    BS->Stall(10 * 1000 * 1000);
}

/* ---------------- écran ---------------- */
static int setup_screen(struct bootinfo *bi) {
    EFI_GOP *gop;
    if (EFI_ERROR(BS->LocateProtocol(&GOP_GUID, 0, (void **)&gop))) return -1;
    UINT32 best = gop->Mode->Mode; UINT64 best_score = 0;
    for (UINT32 m = 0; m < gop->Mode->MaxMode; m++) {
        EFI_GOP_MODE_INFO *info; UINTN sz;
        if (EFI_ERROR(gop->QueryMode(gop, m, &sz, &info))) continue;
        if (info->PixelFormat > PixelBlueGreenRedReserved8BitPerColor) continue;   /* 32 bits uniquement */
        UINT32 w = info->HorizontalResolution, h = info->VerticalResolution;
        if (w < 800 || h < 600 || w > 1920 || h > 1200) continue;
        UINT64 score = (w == 1024 && h == 768) ? 1ULL << 40 : (UINT64)w * h;      /* 1024x768 de préférence */
        if (score > best_score) { best_score = score; best = m; }
    }
    if (best != gop->Mode->Mode) gop->SetMode(gop, best);
    EFI_GOP_MODE_INFO *i = gop->Mode->Info;
    if (i->PixelFormat > PixelBlueGreenRedReserved8BitPerColor) return -2;
    if (gop->Mode->FrameBufferBase >> 32) return -3;                    /* le noyau 32 bits ne l'atteindrait pas */
    bi->fb = (UINT32)gop->Mode->FrameBufferBase;
    bi->width = i->HorizontalResolution; bi->height = i->VerticalResolution;
    bi->pitch = i->PixelsPerScanLine * 4;
    bi->format = i->PixelFormat == PixelRedGreenBlueReserved8BitPerColor ? 1 : 0;
    return 0;
}

/* ---------------- fichiers de la partition EFI ---------------- */
static EFI_FILE *root;
static EFI_FILE *open_any(const CHAR16 *const *names) {
    for (int k = 0; names[k]; k++) {
        EFI_FILE *f;
        if (!EFI_ERROR(root->Open(root, &f, names[k], 1, 0))) return f;
    }
    return 0;
}
/* Lit tout le fichier dans des pages sous « limit » ; type = type de mémoire UEFI */
static int read_file(EFI_FILE *f, UINT64 limit, UINTN memtype, EFI_PHYSICAL_ADDRESS *addr, UINT64 *size) {
    static UINT8 infobuf[sizeof(EFI_FILE_INFO) + 64];
    UINTN isz = sizeof infobuf;
    if (EFI_ERROR(f->GetInfo(f, &FINFO_GUID, &isz, infobuf))) return -1;
    UINT64 fsz = ((EFI_FILE_INFO *)infobuf)->FileSize;
    EFI_PHYSICAL_ADDRESS a = limit;
    if (EFI_ERROR(BS->AllocatePages(AllocateMaxAddress, memtype, (fsz + 4095) / 4096 + 1, &a))) return -2;
    UINTN n = fsz;
    if (EFI_ERROR(f->Read(f, &n, (void *)a)) || n != fsz) return -3;
    *addr = a; *size = fsz;
    return 0;
}

/* ---------------- carte mémoire UEFI -> E820 ---------------- */
static UINT32 e820_type(UINT32 t) {
    switch (t) {
    case 1: case 2: case 3: case 4: case 7: return 1;   /* chargeur, services de démarrage, libre : utilisable */
    case 9:  return 3;                                   /* ACPI récupérable */
    case 10: return 4;                                   /* ACPI NVS */
    case 8:  return 5;                                   /* défectueuse */
    }
    return 2;                                            /* réservée (dont notre disque en mémoire) */
}
static UINT32 convert_map(EFI_MEMORY_DESCRIPTOR *map, UINTN size, UINTN dsz) {
    struct e820 *e = (struct e820 *)(E820_ADDR + 4);
    UINT32 n = 0;
    for (UINT8 *p = (UINT8 *)map; p < (UINT8 *)map + size; p += dsz) {
        EFI_MEMORY_DESCRIPTOR *d = (EFI_MEMORY_DESCRIPTOR *)p;
        UINT32 t = e820_type(d->Type);
        UINT64 base = d->PhysicalStart, len = d->NumberOfPages * 4096;
        if (n && e[n - 1].type == t && e[n - 1].base + e[n - 1].len == base) { e[n - 1].len += len; continue; }  /* fusion */
        if (n == MAX_E820) break;
        e[n].base = base; e[n].len = len; e[n].type = t; e[n].acpi = 1; n++;
    }
    *(UINT32 *)E820_ADDR = n;
    return n;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
    ST = st; BS = st->BootServices;
    BS->SetWatchdogTimer(0, 0, 0, 0);
    ST->ConOut->ClearScreen(ST->ConOut);
    print(L"Hermes OS - chargeur UEFI ecrit de zero\r\n");

    static struct bootinfo bi;
    memset(&bi, 0, sizeof bi);
    bi.magic = 0x46455548;                                   /* « HUEF » */
    for (int k = 0; k < 31 && ST->FirmwareVendor && ST->FirmwareVendor[k]; k++)
        bi.vendor[k] = ST->FirmwareVendor[k] < 128 ? (char)ST->FirmwareVendor[k] : '?';

    if (setup_screen(&bi) == 0) {
        print(L"  ecran : "); print_num(bi.width); print(L"x"); print_num(bi.height); print(L"\r\n");
    } else print(L"  pas d'ecran graphique compatible (GOP 32 bits) : texte sur le port serie\r\n");

    EFI_LOADED_IMAGE *li; EFI_SIMPLE_FS *fs;
    if (EFI_ERROR(BS->HandleProtocol(image, &LIMG_GUID, (void **)&li)) ||
        EFI_ERROR(BS->HandleProtocol(li->DeviceHandle, &SFS_GUID, (void **)&fs)) ||
        EFI_ERROR(fs->OpenVolume(fs, &root))) { fail(L"partition EFI illisible"); return 1; }

    static const CHAR16 *const knames[] = { L"\\EFI\\hermes\\kernel.bin", L"\\hermes\\kernel.bin", L"\\EFI\\BOOT\\kernel.bin", 0 };
    static const CHAR16 *const dnames[] = { L"\\EFI\\hermes\\disque.img", L"\\hermes\\disque.img", L"\\EFI\\BOOT\\disque.img", 0 };
    EFI_FILE *kf = open_any(knames);
    if (!kf) { fail(L"fichier kernel.bin introuvable"); return 1; }
    EFI_PHYSICAL_ADDRESS kaddr; UINT64 ksize;
    if (read_file(kf, 0x3FFFFFFF, EfiLoaderData, &kaddr, &ksize) || ksize > 0x70000) { fail(L"lecture de kernel.bin"); return 1; }
    print(L"  noyau : "); print_num(ksize); print(L" octets\r\n");

    EFI_FILE *df = open_any(dnames);
    if (df) {
        EFI_PHYSICAL_ADDRESS daddr; UINT64 dsize;
        if (read_file(df, 0x3FFFFFFF, HERMES_RESERVED_TYPE, &daddr, &dsize) == 0 && dsize < 0x40000000) {
            bi.disk = (UINT32)daddr; bi.disk_size = (UINT32)dsize;
            print(L"  disque des programmes : "); print_num(dsize / 1024); print(L" Kio en memoire\r\n");
        }
    }
    print(L"Demarrage du noyau...\r\n");

    /* carte mémoire finale puis sortie des services de démarrage */
    static UINT8 mapbuf[64 * 1024];
    UINTN msize, key, dsz; UINT32 dver;
    for (int attempt = 0; attempt < 4; attempt++) {
        msize = sizeof mapbuf;
        if (EFI_ERROR(BS->GetMemoryMap(&msize, (EFI_MEMORY_DESCRIPTOR *)mapbuf, &key, &dsz, &dver))) { fail(L"carte memoire"); return 1; }
        if (!EFI_ERROR(BS->ExitBootServices(image, key))) goto out;
    }
    fail(L"ExitBootServices refuse");
    return 1;
out:
    /* plus aucun service UEFI à partir d'ici */
    convert_map((EFI_MEMORY_DESCRIPTOR *)mapbuf, msize, dsz);
    memcpy((void *)BOOTINFO_ADDR, &bi, sizeof bi);
    memcpy((void *)TRAMP_ADDR, trampoline_bin, sizeof trampoline_bin);
    *(UINT32 *)(TRAMP_ADDR + 8) = (UINT32)kaddr;
    *(UINT32 *)(TRAMP_ADDR + 12) = (UINT32)ksize;
    ((void (*)(void))TRAMP_ADDR)();
    for (;;) __asm__ volatile("hlt");
}
