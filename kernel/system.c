/* Hermès OS - informations processeur, redémarrage, extinction */
#include "hermes.h"

static void cpuid(u32 leaf, u32 *a, u32 *b, u32 *c, u32 *d) {
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(0));
}
void cpu_vendor(char out[13]) {
    u32 a, b, c, d; cpuid(0, &a, &b, &c, &d);
    memcpy(out, &b, 4); memcpy(out + 4, &d, 4); memcpy(out + 8, &c, 4); out[12] = 0;
}
void cpu_brand(char out[49]) {
    u32 a, b, c, d; cpuid(0x80000000, &a, &b, &c, &d);
    if (a < 0x80000004) { strncpy(out, "inconnu", 49); return; }
    u32 *p = (u32 *)out;
    for (u32 l = 0; l < 3; l++) { cpuid(0x80000002 + l, &a, &b, &c, &d); p[l*4] = a; p[l*4+1] = b; p[l*4+2] = c; p[l*4+3] = d; }
    out[48] = 0;
    char *s = out; while (*s == ' ') s++;
    memmove(out, s, strlen(s) + 1);
}
void sys_reboot(void) {
    cli();
    while (inb(0x64) & 2) ;
    outb(0x64, 0xFE);                          /* impulsion de reset via le 8042 */
    struct { u16 l; u32 b; } __attribute__((packed)) z = { 0, 0 };
    __asm__ volatile("lidt %0; int $3" :: "m"(z)); /* sinon : triple faute */
    for (;;) hlt();
}
void sys_poweroff(void) {
    outw(0x604, 0x2000);                       /* QEMU (q35/piix ACPI) */
    outw(0xB004, 0x2000);                      /* Bochs / anciens QEMU */
    outw(0x4004, 0x3400);                      /* VirtualBox */
    sti(); for (int i = 0; i < 50; i++) hlt();  /* l'extinction de l'émulateur est asynchrone */
    kprintf("Extinction ACPI non supportée : vous pouvez couper l'alimentation.\n");
    cli(); for (;;) hlt();
}
