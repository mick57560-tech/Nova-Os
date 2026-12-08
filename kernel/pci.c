/* Hermès OS - bus PCI : lecture de la configuration (ports 0xCF8/0xCFC) */
#include "hermes.h"

u32 pci_read(int bus, int dev, int fn, int off) {
    outl(0xCF8, 0x80000000u | (u32)bus << 16 | (u32)dev << 11 | (u32)fn << 8 | (u32)(off & 0xFC));
    return inl(0xCFC);
}

static const char *class_name(u32 cls, u32 sub) {
    switch (cls) {
    case 0x01: return sub == 0x01 ? "contrôleur IDE" : "stockage";
    case 0x02: return "réseau";
    case 0x03: return "carte graphique";
    case 0x04: return "multimédia";
    case 0x06: return sub == 0x00 ? "pont hôte" : sub == 0x01 ? "pont ISA" : "pont";
    case 0x0C: return sub == 0x03 ? "contrôleur USB" : "bus série";
    }
    return "périphérique";
}

/* Cherche un périphérique ; renvoie 1 et sa position si trouvé */
int pci_find(u16 vendor, u16 device, int *b, int *d, int *f) {
    for (int bus = 0; bus < 8; bus++)
        for (int dev = 0; dev < 32; dev++)
            for (int fn = 0; fn < 8; fn++) {
                u32 id = pci_read(bus, dev, fn, 0);
                if ((id & 0xFFFF) == 0xFFFF) { if (fn == 0) break; continue; }
                if ((id & 0xFFFF) == vendor && (id >> 16) == device) { *b = bus; *d = dev; *f = fn; return 1; }
            }
    return 0;
}

void pci_list(void) {
    int n = 0;
    for (int bus = 0; bus < 8; bus++)
        for (int dev = 0; dev < 32; dev++)
            for (int fn = 0; fn < 8; fn++) {
                u32 id = pci_read(bus, dev, fn, 0);
                if ((id & 0xFFFF) == 0xFFFF) { if (fn == 0) break; continue; }
                u32 cls = pci_read(bus, dev, fn, 8);
                kprintf("  %02x:%02x.%d  %04x:%04x  %s\n", bus, dev, fn, id & 0xFFFF, id >> 16,
                        class_name(cls >> 24, (cls >> 16) & 0xFF));
                n++;
                if (fn == 0 && !(pci_read(bus, dev, 0, 0x0C) & 0x800000)) break;   /* mono-fonction */
            }
    kprintf("%d périphérique(s) PCI\n", n);
}

void pci_write(int bus, int dev, int fn, int off, u32 val) {
    outl(0xCF8, 0x80000000u | (u32)bus << 16 | (u32)dev << 11 | (u32)fn << 8 | (u32)(off & 0xFC));
    outl(0xCFC, val);
}
