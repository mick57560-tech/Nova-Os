/* Hermès OS - HermèsFS : système de fichiers persistant
 *
 * Disposition (blocs de 4096 octets = 8 secteurs) :
 *   bloc 0                 super-bloc
 *   bmap_start..           bitmap des blocs (1 bit par bloc)
 *   itable_start..         table des inœuds (64 octets, 64 par bloc)
 *   data_start..           données
 * Inœud : 12 blocs directs + 1 bloc indirect (1024 entrées) -> 4,2 Mio max.
 * Dossier : suite d'entrées de 32 octets { u32 inœud ; char nom[28] },
 * les deux premières étant « . » et « .. ». Inœud 0 = invalide, 1 = racine.
 * Cache de blocs en écriture immédiate : rien n'est perdu si on coupe le courant
 * entre deux commandes.
 */
#include "hermes.h"

#define BS        4096
#define SPB       (BS / 512)
#define MAGIC     0x53464D48u            /* "HMFS" */
#define VERSION   1
#define NDIRECT   12
#define NINDIRECT (BS / 4)
#define IPB       (BS / 64)              /* inœuds par bloc */
#define DIRENT    32
#define ROOT      1
#define MAXSIZE   ((NDIRECT + NINDIRECT) * BS)

struct super {
    u32 magic, version, block_count, inode_count;
    u32 bmap_start, bmap_blocks, itable_start, itable_blocks;
    u32 data_start, root_ino, free_blocks, free_inodes;
    char label[32];
};
struct inode { u16 type, links; u32 size, mtime; u32 direct[NDIRECT]; u32 indirect; };

_Static_assert(sizeof(struct inode) == 64, "inœud de 64 octets");
_Static_assert(sizeof(struct fs_dirent) == DIRENT, "entrée de 32 octets");

static struct blkdev *dev;
static struct super sb;
static u32 cwd = ROOT;
static volatile int fs_busy;

/* tampons de travail (un par usage pour éviter les imbrications) */
static u8 sb_buf[BS], bm_buf[BS], in_buf[BS], ind_buf[BS], data_buf[BS];
static const u8 zero_block[BS];

/* ---------------- verrou (une tâche à la fois dans le système de fichiers) ---------------- */
static void lock(void)   { for (;;) { u32 f = irq_save(); if (!fs_busy) { fs_busy = 1; irq_restore(f); return; } irq_restore(f); task_yield(); } }
static void unlock(void) { fs_busy = 0; }

/* ---------------- cache de blocs ---------------- */
#define NCACHE 64
struct cblk { u32 blk; u32 stamp; int valid; u8 *data; };
static struct cblk cache[NCACHE];
static u32 cache_clock;
static u32 stat_reads, stat_hits;

static void cache_reset(void) { for (int i = 0; i < NCACHE; i++) cache[i].valid = 0; }

static struct cblk *cache_slot(u32 blk, int *hit) {
    struct cblk *victim = NULL;
    for (int i = 0; i < NCACHE; i++) {
        if (cache[i].valid && cache[i].blk == blk) { *hit = 1; cache[i].stamp = ++cache_clock; return &cache[i]; }
        if (!victim || !cache[i].valid || (victim->valid && cache[i].stamp < victim->stamp)) victim = &cache[i];
    }
    *hit = 0;
    if (!victim->data && !(victim->data = kmalloc(BS))) return NULL;
    victim->valid = 0; victim->blk = blk; victim->stamp = ++cache_clock;
    return victim;
}

static int bread(u32 blk, void *buf) {
    if (blk >= sb.block_count) return -8;
    int hit; struct cblk *c = cache_slot(blk, &hit);
    stat_reads++;
    if (c && hit) { stat_hits++; memcpy(buf, c->data, BS); return 0; }
    if (dev->read(dev, blk * SPB, SPB, buf)) return -8;
    if (c) { memcpy(c->data, buf, BS); c->valid = 1; }
    return 0;
}
static int bwrite(u32 blk, const void *buf) {
    if (blk >= sb.block_count) return -8;
    if (dev->write(dev, blk * SPB, SPB, buf)) return -8;
    int hit; struct cblk *c = cache_slot(blk, &hit);
    if (c) { memcpy(c->data, buf, BS); c->valid = 1; }
    return 0;
}

static int sb_flush(void) { memset(sb_buf, 0, BS); memcpy(sb_buf, &sb, sizeof sb); return bwrite(0, sb_buf); }

/* ---------------- horodatage ---------------- */
static u32 now(void) { return time_unix(); }

/* ---------------- inœuds ---------------- */
static int iget(u32 ino, struct inode *in) {
    if (ino == 0 || ino >= sb.inode_count) return -8;
    int r = bread(sb.itable_start + ino / IPB, in_buf); if (r) return r;
    memcpy(in, in_buf + (ino % IPB) * 64, 64);
    return 0;
}
static int iput(u32 ino, const struct inode *in) {
    if (ino == 0 || ino >= sb.inode_count) return -8;
    u32 b = sb.itable_start + ino / IPB;
    int r = bread(b, in_buf); if (r) return r;
    memcpy(in_buf + (ino % IPB) * 64, in, 64);
    return bwrite(b, in_buf);
}
static int ialloc(u16 type, u32 *out) {
    if (!sb.free_inodes) return -6;
    for (u32 b = 0; b < sb.itable_blocks; b++) {
        int r = bread(sb.itable_start + b, in_buf); if (r) return r;
        for (u32 k = 0; k < IPB; k++) {
            u32 ino = b * IPB + k;
            struct inode *in = (struct inode *)(in_buf + k * 64);
            if (ino < 1 || ino >= sb.inode_count || in->type) continue;
            memset(in, 0, 64); in->type = type; in->mtime = now();
            if ((r = bwrite(sb.itable_start + b, in_buf))) return r;
            sb.free_inodes--; *out = ino;
            return sb_flush();
        }
    }
    return -6;
}

/* ---------------- blocs de données ---------------- */
static int balloc(u32 *out) {
    if (!sb.free_blocks) return -6;
    for (u32 b = 0; b < sb.bmap_blocks; b++) {
        int r = bread(sb.bmap_start + b, bm_buf); if (r) return r;
        for (u32 i = 0; i < BS; i++) {
            if (bm_buf[i] == 0xFF) continue;
            for (int bit = 0; bit < 8; bit++) {
                u32 blk = b * BS * 8 + i * 8 + (u32)bit;
                if (blk >= sb.block_count) return -6;
                if (bm_buf[i] & (1 << bit)) continue;
                bm_buf[i] |= (u8)(1 << bit);
                if ((r = bwrite(sb.bmap_start + b, bm_buf))) return r;
                if ((r = bwrite(blk, zero_block))) return r;      /* jamais de vieilles données */
                sb.free_blocks--; *out = blk;
                return sb_flush();
            }
        }
    }
    return -6;
}
static int bfree(u32 blk) {
    if (blk < sb.data_start || blk >= sb.block_count) return -8;
    u32 b = blk / (BS * 8), i = (blk / 8) % BS;
    int r = bread(sb.bmap_start + b, bm_buf); if (r) return r;
    if (!(bm_buf[i] & (1 << (blk % 8)))) return 0;
    bm_buf[i] &= (u8)~(1 << (blk % 8));
    if ((r = bwrite(sb.bmap_start + b, bm_buf))) return r;
    sb.free_blocks++;
    return 0;                                     /* super-bloc écrit par l'appelant */
}

/* Bloc physique du n-ième bloc du fichier (alloue si demandé ; 0 = trou) */
static int bmap(struct inode *in, u32 n, int alloc, u32 *out) {
    int r;
    if (n < NDIRECT) {
        if (!in->direct[n] && alloc && (r = balloc(&in->direct[n]))) return r;
        *out = in->direct[n]; return 0;
    }
    n -= NDIRECT;
    if (n >= NINDIRECT) return -10;
    if (!in->indirect) { if (!alloc) { *out = 0; return 0; } if ((r = balloc(&in->indirect))) return r; }
    if ((r = bread(in->indirect, ind_buf))) return r;
    u32 *tab = (u32 *)ind_buf;
    if (!tab[n] && alloc) {
        u32 nb; if ((r = balloc(&nb))) return r;
        if ((r = bread(in->indirect, ind_buf))) return r;          /* balloc a pu toucher au cache */
        tab[n] = nb;
        if ((r = bwrite(in->indirect, ind_buf))) return r;
    }
    *out = tab[n];
    return 0;
}

static int itrunc(struct inode *in) {
    int r;
    for (int i = 0; i < NDIRECT; i++) if (in->direct[i]) { if ((r = bfree(in->direct[i]))) return r; in->direct[i] = 0; }
    if (in->indirect) {
        if ((r = bread(in->indirect, ind_buf))) return r;
        static u32 tab[NINDIRECT];
        memcpy(tab, ind_buf, BS);
        for (u32 i = 0; i < NINDIRECT; i++) if (tab[i] && (r = bfree(tab[i]))) return r;
        if ((r = bfree(in->indirect))) return r;
        in->indirect = 0;
    }
    in->size = 0;
    return sb_flush();
}

/* ---------------- lecture / écriture dans un inœud ---------------- */
static int iread(struct inode *in, u32 off, void *buf, u32 n) {
    if (off >= in->size) return 0;
    if (n > in->size - off) n = in->size - off;
    u32 done = 0;
    while (done < n) {
        u32 pos = off + done, blk, k = pos % BS, chunk = BS - k;
        if (chunk > n - done) chunk = n - done;
        int r = bmap(in, pos / BS, 0, &blk); if (r) return r;
        if (blk) { if ((r = bread(blk, data_buf))) return r; memcpy((u8 *)buf + done, data_buf + k, chunk); }
        else memset((u8 *)buf + done, 0, chunk);
        done += chunk;
    }
    return (int)n;
}
static int iwrite(u32 ino, struct inode *in, u32 off, const void *buf, u32 n) {
    if (off + n > MAXSIZE || off + n < off) return -10;
    u32 done = 0; int r = 0;
    while (done < n) {
        u32 pos = off + done, blk, k = pos % BS, chunk = BS - k;
        if (chunk > n - done) chunk = n - done;
        if ((r = bmap(in, pos / BS, 1, &blk))) break;
        if (chunk < BS && (r = bread(blk, data_buf))) break;
        memcpy(data_buf + k, (const u8 *)buf + done, chunk);
        if ((r = bwrite(blk, data_buf))) break;
        done += chunk;
        if (pos + chunk > in->size) in->size = pos + chunk;
    }
    in->mtime = now();
    int r2 = iput(ino, in);                       /* enregistre même une écriture partielle */
    return r ? r : r2 ? r2 : (int)done;
}

/* ---------------- dossiers ---------------- */
static int dir_find(struct inode *dir, const char *name, u32 *ino, u32 *off) {
    struct fs_dirent e;
    for (u32 o = 0; o < dir->size; o += DIRENT) {
        int r = iread(dir, o, &e, DIRENT); if (r < 0) return r;
        if (e.ino && !strncmp(e.name, name, sizeof e.name)) { if (ino) *ino = e.ino; if (off) *off = o; return 0; }
    }
    return -1;
}
static int dir_add(u32 dino, const char *name, u32 ino) {
    struct inode dir; int r = iget(dino, &dir); if (r) return r;
    struct fs_dirent e; u32 o;
    for (o = 0; o < dir.size; o += DIRENT) {
        if ((r = iread(&dir, o, &e, DIRENT)) < 0) return r;
        if (!e.ino) break;
    }
    memset(&e, 0, sizeof e); e.ino = ino; strncpy(e.name, name, FS_NAME_MAX);
    r = iwrite(dino, &dir, o, &e, DIRENT);
    return r < 0 ? r : 0;
}
static int dir_remove(u32 dino, const char *name) {
    struct inode dir; u32 off; int r = iget(dino, &dir); if (r) return r;
    if ((r = dir_find(&dir, name, NULL, &off))) return r;
    struct fs_dirent e; memset(&e, 0, sizeof e);
    r = iwrite(dino, &dir, off, &e, DIRENT);
    return r < 0 ? r : 0;
}
static int dir_empty(struct inode *dir) {
    struct fs_dirent e;
    for (u32 o = 2 * DIRENT; o < dir->size; o += DIRENT) {
        if (iread(dir, o, &e, DIRENT) < 0) return 0;
        if (e.ino) return 0;
    }
    return 1;
}

/* ---------------- chemins ---------------- */
static int valid_name(const char *n) {
    size_t l = strlen(n);
    if (!l || l > FS_NAME_MAX || !strcmp(n, ".") || !strcmp(n, "..")) return 0;
    for (; *n; n++) if (*n == '/' || (u8)*n < 32) return 0;
    return 1;
}

/* Résout un chemin ; si parent_out, s'arrête avant le dernier élément et le copie dans last */
static int resolve(const char *path, u32 *out, u32 *parent_out, char *last) {
    char comp[FS_NAME_MAX + 2];
    u32 cur = (*path == '/') ? ROOT : cwd;
    const char *p = path;
    for (;;) {
        while (*p == '/') p++;
        if (!*p) break;
        size_t l = 0;
        while (p[l] && p[l] != '/') l++;
        if (l > FS_NAME_MAX) return -7;
        memcpy(comp, p, l); comp[l] = 0;
        p += l;
        while (*p == '/') p++;
        if (parent_out && !*p) {                  /* dernier élément */
            *parent_out = cur; strncpy(last, comp, FS_NAME_MAX + 1); last[FS_NAME_MAX] = 0;
            return 0;
        }
        struct inode in; int r = iget(cur, &in); if (r) return r;
        if (in.type != FS_DIR) return -3;
        if ((r = dir_find(&in, comp, &cur, NULL))) return r;
    }
    if (parent_out) return -7;                    /* chemin vide ou « / » */
    *out = cur;
    return 0;
}

/* ---------------- API publique ---------------- */
#define GUARD() do { if (!dev) return -9; lock(); } while (0)
#define RET(x)  do { int _r = (x); unlock(); return _r; } while (0)

const char *fs_strerror(int e) {
    switch (e) {
    case -1: return "introuvable";             case -2: return "existe déjà";
    case -3: return "n'est pas un dossier";    case -4: return "est un dossier";
    case -5: return "dossier non vide";        case -6: return "disque plein";
    case -7: return "nom invalide";            case -8: return "erreur d'entrée/sortie";
    case -9: return "aucun disque monté";      case -10: return "fichier trop gros (4 Mio max)";
    case -11: return "opération impossible";   case -12: return "pas un disque HermèsFS";
    }
    return "erreur inconnue";
}

int fs_mounted(void) { return dev != NULL; }
const char *fs_device(void) { return dev ? dev->name : "-"; }

int fs_lookup(const char *path, u32 *ino) { GUARD(); RET(resolve(path, ino, NULL, NULL)); }

int fs_stat(const char *path, struct fs_stat *st) {
    GUARD();
    u32 ino; struct inode in; int r = resolve(path, &ino, NULL, NULL);
    if (!r) r = iget(ino, &in);
    if (!r) { st->ino = ino; st->type = in.type; st->links = in.links; st->size = in.size; st->mtime = in.mtime;
              st->blocks = (in.size + BS - 1) / BS; }
    RET(r);
}

static int create_locked(const char *path, int type, u32 *out) {
    u32 parent, ino; char name[FS_NAME_MAX + 1]; struct inode pin;
    int r = resolve(path, NULL, &parent, name); if (r) return r;
    if (!valid_name(name)) return -7;
    if ((r = iget(parent, &pin))) return r;
    if (pin.type != FS_DIR) return -3;
    if (!dir_find(&pin, name, NULL, NULL)) return -2;
    if ((r = ialloc((u16)type, &ino))) return r;
    struct inode in; iget(ino, &in);
    in.links = type == FS_DIR ? 2 : 1;
    if ((r = iput(ino, &in))) return r;
    if (type == FS_DIR) {
        if ((r = dir_add(ino, ".", ino)) || (r = dir_add(ino, "..", parent))) return r;
        iget(parent, &pin); pin.links++; if ((r = iput(parent, &pin))) return r;
    }
    if ((r = dir_add(parent, name, ino))) return r;
    if (out) *out = ino;
    return 0;
}
int fs_create(const char *path, int type) { GUARD(); RET(create_locked(path, type, NULL)); }

int fs_read(u32 ino, u32 off, void *buf, u32 n) {
    GUARD(); struct inode in; int r = iget(ino, &in);
    if (!r && in.type == FS_DIR) r = -4;
    RET(r ? r : iread(&in, off, buf, n));
}
int fs_write(u32 ino, u32 off, const void *buf, u32 n) {
    GUARD(); struct inode in; int r = iget(ino, &in);
    if (!r && in.type == FS_DIR) r = -4;
    RET(r ? r : iwrite(ino, &in, off, buf, n));
}
int fs_truncate(u32 ino) {
    GUARD(); struct inode in; int r = iget(ino, &in);
    if (!r && in.type == FS_DIR) r = -4;
    if (!r && !(r = itrunc(&in))) { in.mtime = now(); r = iput(ino, &in); }
    RET(r);
}

int fs_write_file(const char *path, const void *data, u32 n, int append) {
    GUARD();
    u32 ino; struct inode in;
    int r = resolve(path, &ino, NULL, NULL);
    if (r == -1) r = create_locked(path, FS_FILE, &ino);
    if (!r) r = iget(ino, &in);
    if (!r && in.type == FS_DIR) r = -4;
    if (!r && !append) r = itrunc(&in);
    if (!r) { r = iwrite(ino, &in, append ? in.size : 0, data, n); if (r > 0) r = 0; }
    RET(r);
}

/* vrai si « anc » est « ino » ou l'un de ses ancêtres */
static int is_ancestor(u32 anc, u32 ino) {
    for (int depth = 0; depth < 256; depth++) {
        if (ino == anc) return 1;
        if (ino == ROOT) return 0;
        struct inode in; u32 up;
        if (iget(ino, &in) || dir_find(&in, "..", &up, NULL)) return 0;
        ino = up;
    }
    return 0;
}

int fs_unlink(const char *path) {
    GUARD();
    u32 parent, ino; char name[FS_NAME_MAX + 1]; struct inode in, pin;
    int r = resolve(path, NULL, &parent, name);
    if (!r && (!strcmp(name, ".") || !strcmp(name, ".."))) r = -11;
    if (!r) r = iget(parent, &pin);
    if (!r) r = dir_find(&pin, name, &ino, NULL);
    if (!r) r = iget(ino, &in);
    if (!r && in.type == FS_DIR) {
        if (!dir_empty(&in)) r = -5;
        else if (is_ancestor(ino, cwd)) r = -11;  /* on ne supprime pas le dossier courant */
    }
    int in_was_dir = !r && in.type == FS_DIR;
    if (!r) r = itrunc(&in);
    if (!r) { memset(&in, 0, sizeof in); r = iput(ino, &in); }
    if (!r) { sb.free_inodes++; r = sb_flush(); }
    if (!r) r = dir_remove(parent, name);
    if (!r && !(r = iget(parent, &pin))) {
        pin.mtime = now();
        if (in_was_dir) pin.links--;
        r = iput(parent, &pin);
    }
    RET(r);
}

int fs_rename(const char *from, const char *to) {
    GUARD();
    u32 sp, dp, ino, existing; char sname[FS_NAME_MAX + 1], dname[FS_NAME_MAX + 1];
    struct inode spin, dpin, in;
    int r = resolve(from, NULL, &sp, sname);
    if (!r && (!strcmp(sname, ".") || !strcmp(sname, ".."))) r = -11;
    if (!r) r = iget(sp, &spin);
    if (!r) r = dir_find(&spin, sname, &ino, NULL);
    if (!r) r = iget(ino, &in);
    if (r) RET(r);
    /* destination : dossier existant -> on déplace dedans sous le même nom */
    if (resolve(to, &existing, NULL, NULL) == 0) {
        struct inode ein; if ((r = iget(existing, &ein))) RET(r);
        if (ein.type != FS_DIR) RET(-2);
        dp = existing; strncpy(dname, sname, sizeof dname);
    } else if ((r = resolve(to, NULL, &dp, dname))) RET(r);
    if (!valid_name(dname)) RET(-7);
    if ((r = iget(dp, &dpin))) RET(r);
    if (dpin.type != FS_DIR) RET(-3);
    if (!dir_find(&dpin, dname, NULL, NULL)) RET(-2);
    if (in.type == FS_DIR && is_ancestor(ino, dp)) RET(-11);   /* dans lui-même */
    if ((r = dir_add(dp, dname, ino)) || (r = dir_remove(sp, sname))) RET(r);
    if (in.type == FS_DIR && sp != dp) {          /* met à jour « .. » et les compteurs de liens */
        struct fs_dirent e; memset(&e, 0, sizeof e); e.ino = dp; strncpy(e.name, "..", sizeof e.name);
        if ((r = iwrite(ino, &in, DIRENT, &e, DIRENT)) < 0) RET(r);
        iget(sp, &spin); spin.links--; if ((r = iput(sp, &spin))) RET(r);
        iget(dp, &dpin); dpin.links++; if ((r = iput(dp, &dpin))) RET(r);
    }
    RET(0);
}

int fs_readdir(u32 dino, u32 index, struct fs_dirent *out) {
    GUARD();
    struct inode dir; int r = iget(dino, &dir);
    if (!r && dir.type != FS_DIR) r = -3;
    if (r) RET(r);
    u32 seen = 0;
    for (u32 o = 0; o < dir.size; o += DIRENT) {
        if ((r = iread(&dir, o, out, DIRENT)) < 0) RET(r);
        if (out->ino && seen++ == index) RET(1);
    }
    RET(0);
}

int fs_chdir(const char *path) {
    GUARD();
    u32 ino; struct inode in; int r = resolve(path, &ino, NULL, NULL);
    if (!r) r = iget(ino, &in);
    if (!r && in.type != FS_DIR) r = -3;
    if (!r) cwd = ino;
    RET(r);
}

void fs_getcwd(char *buf, size_t n) {
    if (!dev) { strncpy(buf, "?", n); return; }
    lock();
    char tmp[256]; size_t pos = sizeof tmp - 1; tmp[pos] = 0;
    u32 ino = cwd;
    for (int depth = 0; ino != ROOT && depth < 64; depth++) {
        struct inode in, pin; u32 parent; struct fs_dirent e; int found = 0;
        if (iget(ino, &in) || dir_find(&in, "..", &parent, NULL) || iget(parent, &pin)) break;
        for (u32 o = 0; o < pin.size; o += DIRENT) {
            if (iread(&pin, o, &e, DIRENT) < 0) break;
            if (e.ino == ino && strcmp(e.name, ".") && strcmp(e.name, "..")) { found = 1; break; }
        }
        if (!found) break;
        size_t l = strnlen(e.name, sizeof e.name);
        if (l + 1 > pos) break;
        pos -= l; memcpy(tmp + pos, e.name, l); tmp[--pos] = '/';
        ino = parent;
    }
    if (pos == sizeof tmp - 1) tmp[--pos] = '/';
    strncpy(buf, tmp + pos, n); if (n) buf[n - 1] = 0;
    unlock();
}

void fs_usage(struct fs_usage *u) {
    memset(u, 0, sizeof *u);
    if (!dev) return;
    u->total_blocks = sb.block_count; u->free_blocks = sb.free_blocks;
    u->total_inodes = sb.inode_count - 1; u->free_inodes = sb.free_inodes;
    u->block_size = BS; u->cache_reads = stat_reads; u->cache_hits = stat_hits;
    strncpy(u->label, sb.label, sizeof u->label - 1);
    strncpy(u->device, dev->name, sizeof u->device - 1);
    u->volatile_ = dev->volatile_;
}

/* ---------------- formatage et montage ---------------- */
int fs_format(struct blkdev *d, const char *label) {
    u32 blocks = d->sectors / SPB;
    if (blocks < 32) return -11;
    lock();
    struct blkdev *old = dev; dev = d; cache_reset();
    memset(&sb, 0, sizeof sb);
    sb.magic = MAGIC; sb.version = VERSION; sb.block_count = blocks;
    sb.inode_count = (blocks / 4 + IPB - 1) / IPB * IPB;
    if (sb.inode_count < IPB) sb.inode_count = IPB;
    sb.bmap_start = 1; sb.bmap_blocks = (blocks + BS * 8 - 1) / (BS * 8);
    sb.itable_start = sb.bmap_start + sb.bmap_blocks; sb.itable_blocks = sb.inode_count / IPB;
    sb.data_start = sb.itable_start + sb.itable_blocks;
    sb.root_ino = ROOT;
    sb.free_blocks = blocks - sb.data_start;
    sb.free_inodes = sb.inode_count - 2;          /* 0 réservé, 1 = racine */
    strncpy(sb.label, label, sizeof sb.label - 1);
    int r = 0;
    for (u32 b = 0; b < sb.bmap_blocks && !r; b++) {          /* métadonnées marquées occupées */
        memset(bm_buf, 0, BS);
        for (u32 k = 0; k < BS * 8; k++) {
            u32 blk = b * BS * 8 + k;
            if (blk < sb.data_start || blk >= blocks) bm_buf[k / 8] |= (u8)(1 << (k % 8));
        }
        r = bwrite(sb.bmap_start + b, bm_buf);
    }
    for (u32 b = 0; b < sb.itable_blocks && !r; b++) r = bwrite(sb.itable_start + b, zero_block);
    if (!r) r = sb_flush();
    if (!r) {
        struct inode root; memset(&root, 0, sizeof root);
        root.type = FS_DIR; root.links = 2; root.mtime = now();
        r = iput(ROOT, &root);
    }
    if (!r) r = dir_add(ROOT, ".", ROOT);
    if (!r) r = dir_add(ROOT, "..", ROOT);
    if (r) { dev = old; cache_reset(); }
    else cwd = ROOT;
    unlock();
    return r;
}

int fs_mount(struct blkdev *d) {
    static u8 sec[512];
    if (d->read(d, 0, 1, sec)) return -8;
    struct super *s = (struct super *)sec;
    if (s->magic != MAGIC) return -12;
    if (s->version != VERSION || s->block_count > d->sectors / SPB) return -12;
    lock();
    dev = d; sb = *s; cwd = ROOT; cache_reset();
    unlock();
    return 0;
}

/* Au démarrage : premier disque HermèsFS trouvé, sinon disque en mémoire */
void fs_init(void) {
    for (int i = 0; blkdev_at(i); i++) if (fs_mount(blkdev_at(i)) == 0) return;
    struct bootinfo *bi = boot_uefi();                             /* disque lu sur la partition EFI */
    if (bi && bi->disk && bi->disk_size >= 64 * 1024) {
        struct blkdev *d = ramdisk_from_memory("efi0", (void *)bi->disk, bi->disk_size, "disque de la partition EFI (en mémoire)");
        if (d && fs_mount(d) == 0) return;
    }
    struct blkdev *rd = ramdisk_create("ram0", 2048);              /* 1 Mio */
    if (rd && fs_format(rd, "memoire") == 0) {
        static const char msg[] =
            "Aucun disque HermèsFS trouvé : ces fichiers sont en mémoire\n"
            "et seront perdus à l'extinction. Pour un disque persistant :\n"
            "  disques            (liste les disques)\n"
            "  formater hd1       (prépare un disque vide)\n";
        fs_write_file("/lisezmoi.txt", msg, sizeof msg - 1, 0);
    }
}
