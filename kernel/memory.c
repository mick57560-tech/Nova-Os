/* Hermès OS - mémoire physique (bitmap de pages de 4 Kio) + tas noyau */
#include "hermes.h"

#define PAGE      4096
#define MMAP_ADDR 0x8000
#define BITMAP_AT 0x100000          /* 1 Mio */

static u8  *bitmap;
static u32  nframes, nfree, total_kb;

static void set_used(u32 f) { if (!(bitmap[f >> 3] & (1 << (f & 7)))) { bitmap[f >> 3] |= (u8)(1 << (f & 7)); nfree--; } }
static void set_free(u32 f) { if (bitmap[f >> 3] & (1 << (f & 7))) { bitmap[f >> 3] &= (u8)~(1 << (f & 7)); nfree++; } }

static void mark_range(u64 base, u64 len, int used) {
    u64 end = base + len;
    if (end > 0x100000000ULL) end = 0x100000000ULL;
    u64 first = used ? base / PAGE : (base + PAGE - 1) / PAGE;   /* libre : pages entières seulement */
    u64 last  = used ? (end + PAGE - 1) / PAGE : end / PAGE;
    for (u64 f = first; f < last && f < nframes; f++) used ? set_used((u32)f) : set_free((u32)f);
}

/* ---------------- tas : liste chaînée, premier ajustement, fusion ---------------- */
#define MAGIC 0x48524D53u   /* "HRMS" */
struct block { u32 magic; u32 size; u32 free; struct block *next; };
static struct block *heap;
static u32 heap_size;

static void heap_init(void *start, u32 size) {
    heap = start; heap_size = size;
    heap->magic = MAGIC; heap->size = size - sizeof(struct block); heap->free = 1; heap->next = NULL;
}

static void *kmalloc_locked(size_t n);
void *kmalloc(size_t n) { u32 f = irq_save(); void *p = kmalloc_locked(n); irq_restore(f); return p; }
static void *kmalloc_locked(size_t n) {
    if (!n) return NULL;
    n = (n + 15) & ~15u;
    for (struct block *b = heap; b; b = b->next) {
        if (b->magic != MAGIC) panic("tas corrompu (kmalloc)");
        if (!b->free || b->size < n) continue;
        if (b->size >= n + sizeof(struct block) + 16) {             /* découpe */
            struct block *nb = (struct block *)((u8 *)(b + 1) + n);
            nb->magic = MAGIC; nb->size = b->size - n - sizeof(struct block);
            nb->free = 1; nb->next = b->next;
            b->next = nb; b->size = n;
        }
        b->free = 0;
        return b + 1;
    }
    return NULL;
}

static void kfree_locked(void *p);
void kfree(void *p) { u32 f = irq_save(); kfree_locked(p); irq_restore(f); }
static void kfree_locked(void *p) {
    if (!p) return;
    struct block *b = (struct block *)p - 1;
    if (b->magic != MAGIC || b->free) panic("kfree : pointeur invalide ou double libération");
    b->free = 1;
    for (struct block *c = heap; c; c = c->next)                  /* fusion des voisins libres */
        while (c->free && c->next && c->next->free) {
            c->size += sizeof(struct block) + c->next->size;
            c->next = c->next->next;
        }
}

void heap_stats(u32 *used, u32 *free_, u32 *blocks) {
    u32 f = irq_save();
    *used = *free_ = *blocks = 0;
    for (struct block *b = heap; b; b = b->next) { (*blocks)++; if (b->free) *free_ += b->size; else *used += b->size; }
    irq_restore(f);
}

/* ---------------- initialisation ---------------- */
void mem_init(void) {
    u32 count = *(u32 *)MMAP_ADDR;
    struct e820_entry *e = (struct e820_entry *)(MMAP_ADDR + 4);
    u64 top = 0;
    for (u32 i = 0; i < count; i++) if (e[i].type == 1) {
        u64 end = e[i].base + e[i].len;
        if (end > top) top = end;
        total_kb += (u32)(e[i].len >> 10);
    }
    if (count == 0) panic("carte mémoire BIOS absente");
    if (top > USER_BASE) top = USER_BASE;            /* le noyau voit 1 Gio en identité */
    nframes = (u32)(top / PAGE);
    u32 bm_bytes = (nframes + 7) / 8;
    /* Bitmap + tas de 4 Mio : dans la première zone libre au-dessus de 1 Mio assez grande
     * (sur un vrai PC UEFI, le début de la mémoire n'est pas forcément libre) */
    u32 need = ((bm_bytes + PAGE - 1) & ~(PAGE - 1)) + (4u << 20), where = 0;
    for (u32 i = 0; i < count && !where; i++) {
        if (e[i].type != 1) continue;
        u64 b = e[i].base < BITMAP_AT ? BITMAP_AT : e[i].base, end = e[i].base + e[i].len;
        b = (b + PAGE - 1) & ~(u64)(PAGE - 1);
        if (end > top) end = top;
        if (b + need <= end) where = (u32)b;
    }
    if (!where) panic("pas assez de mémoire libre pour le noyau");
    bitmap = (u8 *)where;
    memset(bitmap, 0xFF, bm_bytes);
    nfree = 0;
    for (u32 i = 0; i < count; i++) if (e[i].type == 1) mark_range(e[i].base, e[i].len, 0);
    u32 heap_start = (where + bm_bytes + PAGE - 1) & ~(PAGE - 1), hsize = 4u << 20;
    mark_range(0, BITMAP_AT, 1);                    /* 0..1 Mio : noyau, BIOS/UEFI */
    mark_range(where, heap_start + hsize - where, 1);
    heap_init((void *)heap_start, hsize);
}

void *frame_alloc(void) {
    u32 fl = irq_save();
    for (u32 i = 0; i < (nframes + 7) / 8; i++) {
        if (bitmap[i] == 0xFF) continue;
        for (int b = 0; b < 8; b++) {
            u32 f = i * 8 + b;
            if (f < nframes && !(bitmap[i] & (1 << b))) { set_used(f); irq_restore(fl); return (void *)(f * PAGE); }
        }
    }
    irq_restore(fl);
    return NULL;
}
void frame_free(void *p) { u32 f = irq_save(); set_free((u32)p / PAGE); irq_restore(f); }
u32  mem_total_kb(void) { return total_kb; }
u32  mem_free_frames(void) { return nfree; }
u32  mem_total_frames(void) { return nframes; }

void mem_print_map(void) {
    static const char *types[] = { "?", "utilisable", "réservée", "ACPI récup.", "ACPI NVS", "défectueuse" };
    u32 count = *(u32 *)MMAP_ADDR;
    struct e820_entry *e = (struct e820_entry *)(MMAP_ADDR + 4);
    kprintf("Carte mémoire (BIOS E820) :\n");
    for (u32 i = 0; i < count; i++)
        kprintf("  %016llx - %016llx  %s\n", e[i].base, e[i].base + e[i].len - 1, types[e[i].type <= 5 ? e[i].type : 0]);
}

/* n pages physiques consécutives (tampons d'image) ; NULL si impossible */
void *frames_alloc_contig(u32 n) {
    u32 fl = irq_save(), run = 0;
    for (u32 f = 256; f < nframes; f++) {                  /* au-dessus de 1 Mio */
        if (bitmap[f >> 3] & (1 << (f & 7))) { run = 0; continue; }
        if (++run == n) {
            u32 first = f + 1 - n;
            for (u32 k = first; k <= f; k++) set_used(k);
            irq_restore(fl);
            return (void *)(first * PAGE);
        }
    }
    irq_restore(fl);
    return NULL;
}
void frames_free_contig(void *p, u32 n) { for (u32 k = 0; k < n; k++) frame_free((u8 *)p + k * PAGE); }
