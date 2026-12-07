/* Hermès OS - système de fichiers en mémoire (plat, noms jusqu'à 31 octets) */
#include "hermes.h"

#define MAXF 64
struct file { char name[32]; char *data; size_t len; int used; };
static struct file files[MAXF];

static struct file *find(const char *n) {
    for (int i = 0; i < MAXF; i++) if (files[i].used && !strcmp(files[i].name, n)) return &files[i];
    return NULL;
}

int ramfs_write(const char *name, const char *data, size_t len, int append) {
    if (!name[0] || strlen(name) > 31) return -1;
    struct file *f = find(name);
    if (!f) {
        for (int i = 0; i < MAXF && !f; i++) if (!files[i].used) f = &files[i];
        if (!f) return -2;
        memset(f, 0, sizeof *f); strncpy(f->name, name, 31); f->used = 1;
        append = 0;
    }
    size_t base = append ? f->len : 0;
    char *nd = kmalloc(base + len + 1);
    if (!nd) return -3;
    if (base) memcpy(nd, f->data, base);
    memcpy(nd + base, data, len);
    nd[base + len] = 0;
    kfree(f->data);
    f->data = nd; f->len = base + len;
    return 0;
}
const char *ramfs_read(const char *name, size_t *len) {
    struct file *f = find(name);
    if (!f) return NULL;
    if (len) *len = f->len;
    return f->data ? f->data : "";
}
int ramfs_remove(const char *name) {
    struct file *f = find(name);
    if (!f) return -1;
    kfree(f->data); memset(f, 0, sizeof *f);
    return 0;
}
void ramfs_list(void) {
    int n = 0;
    for (int i = 0; i < MAXF; i++) if (files[i].used) { kprintf("  %-32s %u octets\n", files[i].name, (unsigned)files[i].len); n++; }
    kprintf("%d fichier(s)\n", n);
}
void ramfs_init(void) {
    static const char lisezmoi[] =
        "Bienvenue dans Hermès OS !\n"
        "Un système d'exploitation écrit de zéro : chargeur d'amorçage,\n"
        "noyau, pilotes et shell. Aucun Linux, Android ou Google OS.\n"
        "Tapez « aide » pour la liste des commandes.\n";
    static const char version[] = "Hermès OS " HERMES_VERSION " (x86, mode protégé 32 bits)\n";
    ramfs_write("lisezmoi.txt", lisezmoi, sizeof lisezmoi - 1, 0);
    ramfs_write("version", version, sizeof version - 1, 0);
}
