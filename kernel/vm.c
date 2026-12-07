/* Hermès OS - espaces d'adressage des processus
 *
 * Chaque processus a son propre répertoire de pages :
 *   0 - 1 Gio            noyau (partagé, réservé à l'anneau 0)
 *   0x40000000 - 0x80000000  programme : code, données, tas, pile (privé, anneau 3)
 * Les pages physiques sont en identité sous 1 Gio, donc le noyau les
 * atteint directement par leur adresse physique. */
#include "hermes.h"

#define P_PRESENT 0x01
#define P_RW      0x02
#define P_USER    0x04
#define PDE_USER_FIRST (USER_BASE >> 22)
#define PDE_USER_LAST  (USER_END >> 22)

u32 *vm_create(void) {
    u32 *dir = frame_alloc();
    if (!dir) return NULL;
    memset(dir, 0, 4096);
    u32 *k = paging_kernel_dir();
    for (u32 i = 0; i < 1024; i++)                                /* noyau (et mémoire vidéo) partagés, sans bit U */
        if (i < PDE_USER_FIRST || i >= PDE_USER_LAST) dir[i] = k[i];
    return dir;
}

static u32 *pte(u32 *dir, u32 va, int create) {
    u32 *pde = &dir[va >> 22];
    if (!(*pde & P_PRESENT)) {
        if (!create) return NULL;
        u32 *t = frame_alloc();
        if (!t) return NULL;
        memset(t, 0, 4096);
        *pde = (u32)t | P_PRESENT | P_RW | P_USER;
    }
    return &((u32 *)(*pde & ~0xFFFu))[(va >> 12) & 1023];
}

/* Associe une page neuve (mise à zéro) à l'adresse va ; renvoie son adresse physique */
void *vm_map(u32 *dir, u32 va, int writable) {
    if (va < USER_BASE || va >= USER_END) return NULL;
    u32 *e = pte(dir, va, 1);
    if (!e) return NULL;
    if (*e & P_PRESENT) return (void *)(*e & ~0xFFFu);
    void *f = frame_alloc();
    if (!f) return NULL;
    memset(f, 0, 4096);
    *e = (u32)f | P_PRESENT | P_USER | (writable ? P_RW : 0);
    return f;
}

void *vm_phys(u32 *dir, u32 va) {
    u32 *e = pte(dir, va, 0);
    return e && (*e & P_PRESENT) ? (void *)((*e & ~0xFFFu) | (va & 0xFFF)) : NULL;
}

/* Copie vers la mémoire d'un processus (qui n'est pas forcément l'espace actif) */
int vm_copy_out(u32 *dir, u32 va, const void *src, u32 n) {
    const u8 *s = src;
    while (n) {
        u8 *p = vm_phys(dir, va);
        if (!p) return -1;
        u32 chunk = 4096 - (va & 0xFFF); if (chunk > n) chunk = n;
        memcpy(p, s, chunk); s += chunk; va += chunk; n -= chunk;
    }
    return 0;
}

/* Vérifie qu'une zone appartient bien au programme (et est inscriptible si demandé) */
int vm_user_ok(u32 *dir, u32 va, u32 n, int write) {
    if (va < USER_BASE || va + n > USER_END || va + n < va) return 0;
    if (!n) return 1;
    for (u32 p = va & ~0xFFFu; p < va + n; p += 4096) {
        u32 *e = pte(dir, p, 0);
        if (!e || !(*e & P_PRESENT) || !(*e & P_USER) || (write && !(*e & P_RW))) return 0;
    }
    return 1;
}

/* Rend au système toutes les pages du programme, ses tables et son répertoire */
void vm_destroy(u32 *dir) {
    for (u32 i = PDE_USER_FIRST; i < PDE_USER_LAST; i++) {
        if (!(dir[i] & P_PRESENT)) continue;
        u32 *t = (u32 *)(dir[i] & ~0xFFFu);
        for (int k = 0; k < 1024; k++) if (t[k] & P_PRESENT) frame_free((void *)(t[k] & ~0xFFFu));
        frame_free(t);
    }
    frame_free(dir);
}
