/* Hermès OS - registre des périphériques de blocs + disque en mémoire */
#include "hermes.h"

#define MAXDEV 8
static struct blkdev *devs[MAXDEV];
static int ndev;

int blkdev_register(struct blkdev *d) { if (ndev >= MAXDEV) return -1; devs[ndev++] = d; return 0; }
struct blkdev *blkdev_at(int i) { return i >= 0 && i < ndev ? devs[i] : NULL; }
struct blkdev *blkdev_get(const char *name) {
    for (int i = 0; i < ndev; i++) if (!strcmp(devs[i]->name, name)) return devs[i];
    return NULL;
}

static int ram_read(struct blkdev *d, u32 lba, u32 c, void *b) {
    if (lba + c > d->sectors) return -1;
    memcpy(b, (u8 *)d->priv + lba * 512, c * 512); return 0;
}
static int ram_write(struct blkdev *d, u32 lba, u32 c, const void *b) {
    if (lba + c > d->sectors) return -1;
    memcpy((u8 *)d->priv + lba * 512, b, c * 512); return 0;
}
struct blkdev *ramdisk_from_memory(const char *name, void *mem, u32 bytes, const char *model) {
    struct blkdev *d = kmalloc(sizeof *d);
    if (!d) return NULL;
    memset(d, 0, sizeof *d);
    strncpy(d->name, name, sizeof d->name - 1);
    strncpy(d->model, model, sizeof d->model - 1);
    d->sectors = bytes / 512; d->read = ram_read; d->write = ram_write; d->priv = mem; d->volatile_ = 1;
    blkdev_register(d);
    return d;
}

struct blkdev *ramdisk_create(const char *name, u32 sectors) {
    struct blkdev *d = kmalloc(sizeof *d);
    void *mem = kmalloc(sectors * 512);
    if (!d || !mem) { kfree(d); kfree(mem); return NULL; }
    memset(d, 0, sizeof *d); memset(mem, 0, sectors * 512);
    strncpy(d->name, name, sizeof d->name - 1);
    strncpy(d->model, "disque en mémoire (volatil)", sizeof d->model - 1);
    d->sectors = sectors; d->read = ram_read; d->write = ram_write; d->priv = mem; d->volatile_ = 1;
    blkdev_register(d);
    return d;
}
