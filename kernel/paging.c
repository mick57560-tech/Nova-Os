/* Hermès OS - mémoire virtuelle : pagination x86 (identité, page 0 interdite) */
#include "hermes.h"

static u32 page_dir[1024]    __attribute__((aligned(4096)));
static u32 first_table[1024] __attribute__((aligned(4096)));

#define P_PRESENT 0x01
#define P_RW      0x02
#define P_4M      0x80

void paging_init(void) {
    /* 0-4 Mio en pages de 4 Kio, la page 0 absente : un pointeur NULL déclenche un défaut de page */
    first_table[0] = 0;
    for (u32 i = 1; i < 1024; i++) first_table[i] = (i << 12) | P_PRESENT | P_RW;
    page_dir[0] = (u32)first_table | P_PRESENT | P_RW;
    /* Reste de la RAM : grandes pages de 4 Mio en identité */
    u32 top_4m = USER_BASE >> 22;                    /* tout le premier Gio (RAM, disque UEFI en mémoire) */
    if (top_4m > USER_BASE >> 22) top_4m = USER_BASE >> 22;   /* au-delà : espace des programmes */
    for (u32 i = 1; i < 1024; i++) page_dir[i] = i < top_4m ? (i << 22) | P_PRESENT | P_RW | P_4M : 0;
    u32 cr4; __asm__ volatile("mov %%cr4,%0" : "=r"(cr4));
    __asm__ volatile("mov %0,%%cr4" :: "r"(cr4 | 0x10));            /* PSE */
    __asm__ volatile("mov %0,%%cr3" :: "r"(page_dir));
    u32 cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0));
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 | 0x80000000u));     /* PG */
    struct bootinfo *bi = boot_uefi();
    if (bi && bi->fb && (bi->fb < USER_BASE || bi->fb >= USER_END)) paging_map_identity(bi->fb, bi->pitch * bi->height);
}

u32 *paging_kernel_dir(void) { return page_dir; }

void paging_map_identity(u32 phys, u32 size) {
    for (u32 a = phys & ~0x3FFFFFu; a < phys + size && a >= (phys & ~0x3FFFFFu); a += 0x400000)
        page_dir[a >> 22] = a | P_PRESENT | P_RW | P_4M;
    __asm__ volatile("mov %%cr3, %%eax; mov %%eax, %%cr3" ::: "eax", "memory");
}

int paging_enabled(void) { u32 cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0)); return (cr0 >> 31) & 1; }
