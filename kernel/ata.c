/* Hermès OS - pilote de disques ATA/IDE en mode PIO (LBA 28 bits)
 * hd0 = primaire maître, hd1 = primaire esclave, hd2/hd3 = secondaire. */
#include "hermes.h"

struct ata { u16 io, ctrl; u8 slave; };
static struct ata ata_priv[4];
static struct blkdev ata_dev[4];

static inline u16 inw(u16 p) { u16 v; __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p)); return v; }

static void delay400(struct ata *a) { for (int i = 0; i < 4; i++) inb(a->ctrl); }

/* Attend BSY=0 ; si drq, attend aussi DRQ=1. Renvoie 0 ou -1 (erreur / délai) */
static int wait_ready(struct ata *a, int drq) {
    for (u32 i = 0; i < 2000000; i++) {
        u8 s = inb(a->io + 7);
        if (s & 0x80) continue;                 /* BSY */
        if (s & 0x21) return -1;                /* ERR / DF */
        if (!drq || (s & 0x08)) return 0;
    }
    return -1;
}

static void select_lba(struct ata *a, u32 lba, u8 count) {
    outb(a->io + 6, (u8)(0xE0 | (a->slave << 4) | ((lba >> 24) & 0x0F)));
    delay400(a);
    outb(a->io + 2, count);
    outb(a->io + 3, (u8)lba);
    outb(a->io + 4, (u8)(lba >> 8));
    outb(a->io + 5, (u8)(lba >> 16));
}

static int ata_rw(struct blkdev *d, u32 lba, u32 count, void *buf, int write) {
    struct ata *a = d->priv;
    if (lba + count > d->sectors || lba + count < lba) return -1;
    u16 *p = buf;
    while (count) {
        u8 n = count > 255 ? 255 : (u8)count;
        u32 f = irq_save();                     /* le transfert PIO ne doit pas être coupé */
        if (wait_ready(a, 0)) { irq_restore(f); return -1; }
        select_lba(a, lba, n);
        outb(a->io + 7, write ? 0x30 : 0x20);
        for (u32 s = 0; s < n; s++) {
            if (wait_ready(a, 1)) { irq_restore(f); return -1; }
            if (write) for (int i = 0; i < 256; i++) outw(a->io, *p++);
            else       for (int i = 0; i < 256; i++) *p++ = inw(a->io);
        }
        if (write) { outb(a->io + 7, 0xE7); if (wait_ready(a, 0)) { irq_restore(f); return -1; } }  /* vidage du cache */
        irq_restore(f);
        lba += n; count -= n;
    }
    return 0;
}
static int ata_read(struct blkdev *d, u32 lba, u32 c, void *b) { return ata_rw(d, lba, c, b, 0); }
static int ata_write(struct blkdev *d, u32 lba, u32 c, const void *b) { return ata_rw(d, lba, c, (void *)b, 1); }

static int identify(struct ata *a, u16 *id) {
    outb(a->ctrl, 0x02);                        /* pas d'interruption : on interroge */
    outb(a->io + 6, (u8)(0xA0 | (a->slave << 4)));
    delay400(a);
    outb(a->io + 2, 0); outb(a->io + 3, 0); outb(a->io + 4, 0); outb(a->io + 5, 0);
    outb(a->io + 7, 0xEC);
    u8 s = inb(a->io + 7);
    if (s == 0 || s == 0xFF) return -1;         /* rien de branché */
    for (u32 i = 0; i < 1000000 && (inb(a->io + 7) & 0x80); i++) ;
    if (inb(a->io + 4) || inb(a->io + 5)) return -1;   /* ATAPI / SATA : pas géré */
    if (wait_ready(a, 1)) return -1;
    for (int i = 0; i < 256; i++) id[i] = inw(a->io);
    return 0;
}

void ata_init(void) {
    static const u16 io[2] = { 0x1F0, 0x170 }, ctrl[2] = { 0x3F6, 0x376 };
    u16 id[256];
    for (int i = 0; i < 4; i++) {
        struct ata *a = &ata_priv[i];
        a->io = io[i / 2]; a->ctrl = ctrl[i / 2]; a->slave = (u8)(i & 1);
        if (inb(a->io + 7) == 0xFF) continue;   /* bus flottant */
        if (identify(a, id)) continue;
        struct blkdev *d = &ata_dev[i];
        snprintf(d->name, sizeof d->name, "hd%d", i);
        for (int w = 0; w < 20; w++) { d->model[w * 2] = (char)(id[27 + w] >> 8); d->model[w * 2 + 1] = (char)id[27 + w]; }
        for (int k = 39; k >= 0 && d->model[k] == ' '; k--) d->model[k] = 0;
        d->sectors = id[60] | ((u32)id[61] << 16);
        d->read = ata_read; d->write = ata_write; d->priv = a;
        if (d->sectors) blkdev_register(d);
    }
}
