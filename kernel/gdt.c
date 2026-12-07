/* Hermès OS - GDT du noyau (segments noyau + utilisateur) et TSS
 * 0x08 code noyau   0x10 données noyau   (anneau 0)
 * 0x1B code util.   0x23 données util.   (anneau 3)
 * 0x28 TSS : indique la pile noyau à prendre quand un programme appelle le noyau */
#include "hermes.h"

struct tss {
    u32 prev, esp0, ss0, esp1, ss1, esp2, ss2, cr3, eip, eflags;
    u32 eax, ecx, edx, ebx, esp, ebp, esi, edi;
    u32 es, cs, ss, ds, fs, gs, ldt;
    u16 trap, iomap;
} __attribute__((packed));

static u64 gdt[6];
static struct tss tss;

static u64 seg(u32 base, u32 limit, u8 access, u8 flags) {
    return  (u64)(limit & 0xFFFF) | ((u64)(base & 0xFFFFFF) << 16) | ((u64)access << 40)
          | ((u64)((limit >> 16) & 0xF) << 48) | ((u64)(flags & 0xF) << 52) | ((u64)(base >> 24) << 56);
}

void gdt_init(void) {
    gdt[0] = 0;
    gdt[1] = seg(0, 0xFFFFF, 0x9A, 0xC);           /* code anneau 0 */
    gdt[2] = seg(0, 0xFFFFF, 0x92, 0xC);           /* données anneau 0 */
    gdt[3] = seg(0, 0xFFFFF, 0xFA, 0xC);           /* code anneau 3 */
    gdt[4] = seg(0, 0xFFFFF, 0xF2, 0xC);           /* données anneau 3 */
    memset(&tss, 0, sizeof tss);
    tss.ss0 = 0x10;
    tss.iomap = sizeof tss;                        /* pas de bitmap d'E/S : ports interdits en anneau 3 */
    gdt[5] = seg((u32)&tss, sizeof tss - 1, 0x89, 0x0);
    struct { u16 limit; u32 base; } __attribute__((packed)) p = { sizeof gdt - 1, (u32)gdt };
    __asm__ volatile(
        "lgdt %0\n"
        "mov $0x10, %%ax\n mov %%ax, %%ds\n mov %%ax, %%es\n mov %%ax, %%fs\n mov %%ax, %%gs\n mov %%ax, %%ss\n"
        "ljmp $0x08, $1f\n1:\n"
        "mov $0x28, %%ax\n ltr %%ax\n" :: "m"(p) : "eax", "memory");
}

void tss_set_kernel_stack(u32 esp0) { tss.esp0 = esp0; }
