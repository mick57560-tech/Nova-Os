/* Hermès OS - interpréteur de commandes */
#include "hermes.h"

#define LINE 256
#define HIST 16
#define MAXARGS 16

static char history[HIST][LINE];
static int  hist_count;

static void erase_chars(int n) { while (n-- > 0) console_putc('\b'); }
static int  utf8_chars(const char *s) { int n = 0; for (; *s; s++) if (((u8)*s & 0xC0) != 0x80) n++; return n; }

/* Lecture d'une ligne avec effacement (UTF-8) et historique (flèches haut/bas) */
static int read_line_max(char *buf, int max) {
    int len = 0, hpos = hist_count;
    buf[0] = 0;
    for (;;) {
        int c = input_getc();
        if (c < 0) { buf[0] = 0; return -1; }                       /* lecteur arrêté */
        if (c == '\n') { console_putc('\n'); buf[len] = 0; return len; }
        if (c == '\b') {
            if (!len) continue;
            do len--; while (len > 0 && ((u8)buf[len] & 0xC0) == 0x80);
            buf[len] = 0; console_putc('\b');
            continue;
        }
        if (c == 3) { kprintf("^C\n"); buf[0] = 0; return 0; }     /* Ctrl+C */
        if (c == 12) { console_clear(); buf[0] = 0; return 0; }     /* Ctrl+L */
        if (c == 27) {
            int c2 = input_getc(); if (c2 != '[') continue;
            int c3 = input_getc();
            int np = hpos;
            if (c3 == 'A' && hpos > 0) np = hpos - 1;
            else if (c3 == 'B' && hpos < hist_count) np = hpos + 1;
            if (np == hpos) continue;
            hpos = np;
            erase_chars(utf8_chars(buf));
            if (hpos == hist_count) buf[0] = 0; else { strncpy(buf, history[hpos % HIST], (size_t)max - 1); buf[max - 1] = 0; }
            len = (int)strlen(buf); console_write(buf);
            continue;
        }
        if ((c < 32 && c != '\t') || len >= max - 1) continue;
        buf[len++] = (char)c; buf[len] = 0;
        console_putc((char)c);
    }
}
static void read_line(char *buf) { read_line_max(buf, LINE); }

/* Lecture d'une ligne pour un programme : renvoie sa longueur avec « \n », -1 si interrompu */
int tty_read_line(char *buf, int max) {
    int n = read_line_max(buf, max - 1);
    if (n < 0) return -1;
    buf[n++] = '\n'; buf[n] = 0;
    return n;
}

static int split(char *s, char **argv) {
    int n = 0;
    while (*s && n < MAXARGS) {
        while (*s == ' ' || *s == '\t') *s++ = 0;
        if (!*s) break;
        if (*s == '"') { argv[n++] = ++s; while (*s && *s != '"') s++; if (*s) *s++ = 0; }
        else { argv[n++] = s; while (*s && *s != ' ' && *s != '\t') s++; }
    }
    return n;
}

/* ---------------- commandes ---------------- */
typedef void (*cmd_fn)(int, char **);
struct cmd { const char *name, *args, *help; cmd_fn fn; };
static const struct cmd cmds[];

static void c_aide(int a, char **v) {
    (void)a; (void)v;
    kprintf("Commandes disponibles :\n");
    for (const struct cmd *c = cmds; c->name; c++) {
        char tmp[40]; snprintf(tmp, sizeof tmp, "%s %s", c->name, c->args);
        kprintf("  %-26s %s\n", tmp, c->help);
    }
}
static void c_efface(int a, char **v) { (void)a; (void)v; console_clear(); }
static void c_echo(int a, char **v) { for (int i = 1; i < a; i++) kprintf(i > 1 ? " %s" : "%s", v[i]); kprintf("\n"); }

static void c_info(int a, char **v) {
    (void)a; (void)v;
    char vendor[13], brand[49]; cpu_vendor(vendor); cpu_brand(brand);
    u32 s = timer_ticks() / timer_hz();
    kprintf("Hermès OS %s - noyau monolithique x86 32 bits, écrit de zéro\n", HERMES_VERSION);
    kprintf("  Processeur : %s (%s)\n", brand, vendor);
    kprintf("  Mémoire    : %u Mio utilisable, %u Kio libres\n", mem_total_kb() / 1024, mem_free_frames() * 4);
    kprintf("  Clavier    : %s\n", keyboard_layout_fr() ? "AZERTY (fr)" : "QWERTY (us)");
    struct bootinfo *bi = boot_uefi();
    if (bi) kprintf("  Démarrage  : UEFI (%s), écran %ux%u\n", bi->vendor, bi->width, bi->height);
    else kprintf("  Démarrage  : BIOS (secteur d'amorçage maison)\n");
    kprintf("  Allumé     : %uh %02um %02us\n", s / 3600, (s / 60) % 60, s % 60);
}
static void c_mem(int a, char **v) {
    (void)a; (void)v;
    u32 used, fr, blocks; heap_stats(&used, &fr, &blocks);
    mem_print_map();
    kprintf("Pages physiques : %u libres / %u (4 Kio chacune)\n", mem_free_frames(), mem_total_frames());
    kprintf("Tas noyau       : %u o utilisés, %u o libres, %u blocs\n", used, fr, blocks);
}
static void c_temps(int a, char **v) {
    (void)a; (void)v;
    u32 t = timer_ticks(), s = t / timer_hz();
    kprintf("Allumé depuis %u s (%u tics à %u Hz)\n", s, t, timer_hz());
}
static void c_heure(int a, char **v) {
    (void)a; (void)v;
    static const char *mois[] = { "?", "janvier", "février", "mars", "avril", "mai", "juin", "juillet",
                                  "août", "septembre", "octobre", "novembre", "décembre" };
    struct rtc_time t; rtc_read(&t);
    kprintf("%d %s %d, %02d:%02d:%02d (UTC, horloge CMOS)\n", t.day, mois[t.mon <= 12 ? t.mon : 0], t.year, t.hour, t.min, t.sec);
}
static void c_couleur(int a, char **v) {
    if (a < 2) { kprintf("usage : couleur <texte 0-15> [fond 0-15]\n"); return; }
    console_set_color((u8)atoi(v[1]), a > 2 ? (u8)atoi(v[2]) : 0);
}
static void c_clavier(int a, char **v) {
    if (a < 2) { kprintf("Disposition : %s\n", keyboard_layout_fr() ? "fr" : "us"); return; }
    if (!strcmp(v[1], "fr")) keyboard_set_layout(1);
    else if (!strcmp(v[1], "us")) keyboard_set_layout(0);
    else { kprintf("usage : clavier fr|us\n"); return; }
    kprintf("Disposition : %s\n", v[1]);
}
/* ---------------- fichiers (HermèsFS) ---------------- */
static int fs_err(const char *cmd, const char *arg, int r) {
    if (r < 0) kprintf("%s : %s : %s\n", cmd, arg, fs_strerror(r));
    return r < 0;
}
static void fmt_date(u32 t, char *b, size_t n) {
    struct rtc_time d; time_from_unix(t, &d);
    snprintf(b, n, "%02d/%02d/%04d %02d:%02d", d.day, d.mon, d.year, d.hour, d.min);
}
static void fmt_size(u32 n, char *b, size_t sz) {
    if (n < 10240) snprintf(b, sz, "%u o", n);
    else if (n < 10u << 20) snprintf(b, sz, "%u Kio", n >> 10);
    else snprintf(b, sz, "%u Mio", n >> 20);
}
static void c_ls(int a, char **v) {
    const char *path = a > 1 ? v[1] : ".";
    struct fs_stat st; char path2[160];
    if (fs_err("ls", path, fs_stat(path, &st))) return;
    if (st.type != FS_DIR) {
        char d[24], z[16]; fmt_date(st.mtime, d, sizeof d); fmt_size(st.size, z, sizeof z);
        kprintf("  %-28s %10s  %s\n", path, z, d); return;
    }
    struct fs_dirent e; int nf = 0, nd = 0; u32 total = 0;
    for (u32 i = 0; fs_readdir(st.ino, i, &e) == 1; i++) {
        char name[29]; memcpy(name, e.name, 28); name[28] = 0;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        snprintf(path2, sizeof path2, "%s/%s", path, name);
        struct fs_stat es; if (fs_stat(path2, &es)) continue;
        char d[24], z[16]; fmt_date(es.mtime, d, sizeof d);
        if (es.type == FS_DIR) {
            nd++; console_set_color(9, 0); kprintf("  %s/", name); console_set_color(7, 0);
            kprintf("%*s %10s  %s\n", 27 - utf8_chars(name), "", "<dossier>", d);
        } else {
            nf++; total += es.size; fmt_size(es.size, z, sizeof z);
            kprintf("  %s%*s %10s  %s\n", name, 28 - utf8_chars(name), "", z, d);
        }
    }
    kprintf("%d dossier(s), %d fichier(s), %u octets\n", nd, nf, total);
}
static void c_cat(int a, char **v) {
    if (a < 2) { kprintf("usage : cat <fichier>...\n"); return; }
    static char buf[1024];
    for (int i = 1; i < a; i++) {
        u32 ino; if (fs_err("cat", v[i], fs_lookup(v[i], &ino))) continue;
        u32 off = 0; int n; char last = '\n';
        while ((n = fs_read(ino, off, buf, sizeof buf - 1)) > 0) {
            buf[n] = 0; console_write(buf); off += (u32)n; last = buf[n - 1];
        }
        if (fs_err("cat", v[i], n)) continue;
        if (last != '\n') console_putc('\n');
    }
}
static void write_cmd(int a, char **v, int append) {
    if (a < 3) { kprintf("usage : %s <fichier> <texte...>\n", v[0]); return; }
    char buf[LINE]; int p = 0;
    for (int i = 2; i < a; i++) p += snprintf(buf + p, sizeof buf - p, i > 2 ? " %s" : "%s", v[i]);
    if (p > LINE - 2) p = LINE - 2;
    buf[p++] = '\n'; buf[p] = 0;
    fs_err(v[0], v[1], fs_write_file(v[1], buf, (u32)p, append));
}
static void c_ecrire(int a, char **v) { write_cmd(a, v, 0); }
static void c_ajouter(int a, char **v) { write_cmd(a, v, 1); }
static void c_rm(int a, char **v) {
    if (a < 2) { kprintf("usage : rm <fichier|dossier vide>...\n"); return; }
    for (int i = 1; i < a; i++) fs_err("rm", v[i], fs_unlink(v[i]));
}
static void c_mkdir(int a, char **v) {
    if (a < 2) { kprintf("usage : mkdir <dossier>...\n"); return; }
    for (int i = 1; i < a; i++) fs_err("mkdir", v[i], fs_create(v[i], FS_DIR));
}
static void c_cd(int a, char **v) { const char *p = a > 1 ? v[1] : "/"; fs_err("cd", p, fs_chdir(p)); }
static void c_pwd(int a, char **v) { (void)a; (void)v; char b[256]; fs_getcwd(b, sizeof b); kprintf("%s\n", b); }
static void c_mv(int a, char **v) {
    if (a != 3) { kprintf("usage : mv <source> <destination>\n"); return; }
    fs_err("mv", v[1], fs_rename(v[1], v[2]));
}
static void c_cp(int a, char **v) {
    if (a != 3) { kprintf("usage : cp <fichier> <copie>\n"); return; }
    struct fs_stat st; u32 dst;
    if (fs_err("cp", v[1], fs_stat(v[1], &st))) return;
    if (st.type == FS_DIR) { fs_err("cp", v[1], -4); return; }
    if (fs_err("cp", v[2], fs_write_file(v[2], "", 0, 0))) return;
    if (fs_err("cp", v[2], fs_lookup(v[2], &dst))) return;
    if (dst == st.ino) return;
    static char buf[4096]; u32 off = 0; int n;
    while ((n = fs_read(st.ino, off, buf, sizeof buf)) > 0) {
        int w = fs_write(dst, off, buf, (u32)n);
        if (fs_err("cp", v[2], w)) return;
        off += (u32)n;
    }
    fs_err("cp", v[1], n);
}
static int visible_entries(u32 ino) {
    struct fs_dirent e; int n = 0;
    for (u32 i = 0; fs_readdir(ino, i, &e) == 1; i++)
        if (strncmp(e.name, ".", 28) && strncmp(e.name, "..", 28)) n++;
    return n;
}
static void tree(const char *path, u32 ino, int depth, u32 last_mask, int *nd, int *nf) {
    struct fs_dirent e; char sub[256];
    int total = visible_entries(ino), k = 0;
    for (u32 i = 0; fs_readdir(ino, i, &e) == 1; i++) {
        char name[29]; memcpy(name, e.name, 28); name[28] = 0;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        int last = ++k == total;
        snprintf(sub, sizeof sub, "%s/%s", path, name);
        struct fs_stat st; if (fs_stat(sub, &st)) continue;
        for (int d = 0; d < depth; d++) kprintf(last_mask & (1u << d) ? "    " : "│   ");
        kprintf(last ? "└── " : "├── ");
        if (st.type == FS_DIR) {
            (*nd)++; console_set_color(9, 0); kprintf("%s/\n", name); console_set_color(7, 0);
            if (depth < 16) tree(sub, st.ino, depth + 1, last_mask | (last ? 1u << depth : 0), nd, nf);
        } else { (*nf)++; kprintf("%s\n", name); }
    }
}
static void c_arbre(int a, char **v) {
    const char *p = a > 1 ? v[1] : ".";
    struct fs_stat st; if (fs_err("arbre", p, fs_stat(p, &st))) return;
    if (st.type != FS_DIR) { fs_err("arbre", p, -3); return; }
    int nd = 0, nf = 0;
    console_set_color(9, 0); kprintf("%s\n", p); console_set_color(7, 0);
    tree(p, st.ino, 0, 0, &nd, &nf);
    kprintf("%d dossier(s), %d fichier(s)\n", nd, nf);
}
static void c_df(int a, char **v) {
    (void)a; (void)v;
    struct fs_usage u; fs_usage(&u);
    if (!fs_mounted()) { kprintf("Aucun disque monté.\n"); return; }
    u32 tot = u.total_blocks * (u.block_size / 1024), fr = u.free_blocks * (u.block_size / 1024);
    kprintf("Disque %s « %s » (HermèsFS%s)\n", u.device, u.label, u.volatile_ ? ", en mémoire : VOLATIL" : "");
    kprintf("  Espace : %u Kio utilisés / %u Kio (%u%% libre)\n", tot - fr, tot, tot ? fr * 100 / tot : 0);
    kprintf("  Inœuds : %u utilisés / %u\n", u.total_inodes - u.free_inodes, u.total_inodes);
    kprintf("  Cache  : %u lectures, %u%% servies depuis la mémoire\n", u.cache_reads, u.cache_reads ? u.cache_hits * 100 / u.cache_reads : 0);
}
static void c_disques(int a, char **v) {
    (void)a; (void)v;
    struct blkdev *d; int n = 0;
    for (int i = 0; (d = blkdev_at(i)); i++, n++) {
        char z[16]; u32 mib = d->sectors / 2048; snprintf(z, sizeof z, "%u Mio", mib);
        kprintf("  %-5s %10s  %-28s%s\n", d->name, z, d->model, !strcmp(d->name, fs_device()) ? "  [monté]" : "");
    }
    if (!n) kprintf("Aucun disque détecté.\n");
}
static int boot_disk(struct blkdev *d) {
    static u8 sec[512];
    return d->read(d, 0, 1, sec) == 0 && sec[510] == 0x55 && sec[511] == 0xAA;
}
static void c_formater(int a, char **v) {
    if (a < 2) { kprintf("usage : formater <disque> [nom]   (voir « disques »)\n"); return; }
    struct blkdev *d = blkdev_get(v[1]);
    if (!d) { kprintf("formater : disque « %s » introuvable\n", v[1]); return; }
    if (boot_disk(d)) { kprintf("formater : %s contient un secteur d'amorçage, refusé (disque système ?)\n", v[1]); return; }
    kprintf("Formatage de %s (%u Mio) en HermèsFS...\n", d->name, d->sectors / 2048);
    int r = fs_format(d, a > 2 ? v[2] : "hermes");
    if (fs_err("formater", v[1], r)) return;
    kprintf("Terminé : %s est monté, ses fichiers survivront à l'extinction.\n", d->name);
}
static void c_monter(int a, char **v) {
    if (a < 2) { kprintf("usage : monter <disque>\n"); return; }
    struct blkdev *d = blkdev_get(v[1]);
    if (!d) { kprintf("monter : disque « %s » introuvable\n", v[1]); return; }
    if (!fs_err("monter", v[1], fs_mount(d))) kprintf("%s monté.\n", d->name);
}
static void c_calc(int a, char **v) {
    if (a != 4) { kprintf("usage : calc <a> <+|-|*|/|%%> <b>\n"); return; }
    int x = atoi(v[1]), y = atoi(v[3]); char op = v[2][0];
    if ((op == '/' || op == '%') && y == 0) { kprintf("calc : division par zéro\n"); return; }
    int r = op == '+' ? x + y : op == '-' ? x - y : op == '*' ? x * y : op == '/' ? x / y : op == '%' ? x % y : 0;
    if (!strchr("+-*/%", op)) { kprintf("calc : opérateur inconnu '%c'\n", op); return; }
    kprintf("%d\n", r);
}
static void c_attendre(int a, char **v) { sleep_ms(a > 1 ? (u32)atoi(v[1]) : 1000); }

static int test_fail;
#define CHECK(cond, what) do { if (cond) kprintf("  [OK]    %s\n", what); else { kprintf("  [ECHEC] %s\n", what); test_fail++; } } while (0)
static volatile u32 test_counters[2];
static void test_worker(void *p) { volatile u32 *c = p; for (;;) (*c)++; }   /* boucle sans pause */
static void c_test(int a, char **v) {
    (void)a; (void)v; test_fail = 0;
    struct task tl0[32]; int base_tasks = task_list(tl0, 32);
    kprintf("Autotests du noyau :\n");
    char b[64];
    snprintf(b, sizeof b, "%d|%5u|%-3s|%x|%08X|%lld", -42, 7u, "ab", 255u, 0xBEEFu, -1234567890123LL);
    CHECK(!strcmp(b, "-42|    7|ab |ff|0000BEEF|-1234567890123"), "formatage snprintf");
    u64 r; CHECK(udiv64(10000000000ULL, 7, &r) == 1428571428ULL && r == 4, "division 64 bits");
    void *p1 = kmalloc(100), *p2 = kmalloc(5000), *p3 = kmalloc(1);
    CHECK(p1 && p2 && p3 && p1 != p2 && p2 != p3, "kmalloc : trois allocations distinctes");
    memset(p2, 0xAB, 5000);
    CHECK(((u8 *)p2)[4999] == 0xAB && ((u32)p1 & 15) == 0, "tas : écriture et alignement 16 octets");
    u32 u0, f0, b0, u1, f1, b1; heap_stats(&u0, &f0, &b0);
    kfree(p2); kfree(p1); kfree(p3);
    heap_stats(&u1, &f1, &b1);
    CHECK(u0 - u1 == 112 + 5008 + 16 && b1 < b0, "kfree : libération et fusion des blocs");
    u32 fr0 = mem_free_frames(); void *fa = frame_alloc(), *fb = frame_alloc();
    CHECK(fa && fb && fa != fb && ((u32)fa & 0xFFF) == 0 && mem_free_frames() == fr0 - 2, "allocation de pages physiques");
    frame_free(fa); frame_free(fb);
    CHECK(mem_free_frames() == fr0, "libération de pages physiques");
    if (fs_mounted()) {
        struct fs_usage u0; fs_usage(&u0);
        static char big[20000]; char rb[16]; u32 ino; struct fs_stat st;
        for (u32 i = 0; i < sizeof big; i++) big[i] = (char)('a' + i % 26);
        int ok = fs_create("/.autotest", FS_DIR) == 0 && fs_create("/.autotest/sous", FS_DIR) == 0;
        ok = ok && fs_write_file("/.autotest/sous/f", "abc", 3, 0) == 0 && fs_write_file("/.autotest/sous/f", "def", 3, 1) == 0;
        ok = ok && fs_lookup("/.autotest/sous/../sous/./f", &ino) == 0 && fs_read(ino, 0, rb, 16) == 6 && !memcmp(rb, "abcdef", 6);
        CHECK(ok, "fichiers : dossiers, chemins, écriture + ajout");
        ok = fs_write_file("/.autotest/gros", big, sizeof big, 0) == 0 && fs_stat("/.autotest/gros", &st) == 0 && st.size == sizeof big;
        ok = ok && fs_read(st.ino, 16383, rb, 4) == 4 && rb[0] == (char)('a' + 16383 % 26) && rb[3] == (char)('a' + 16386 % 26);
        CHECK(ok, "fichiers : 20 Ko sur plusieurs blocs, lecture à cheval");
        ok = fs_rename("/.autotest/sous/f", "/.autotest/g") == 0 && fs_lookup("/.autotest/g", &ino) == 0 && fs_lookup("/.autotest/sous/f", &ino) == -1;
        CHECK(ok, "fichiers : déplacement (mv)");
        CHECK(fs_unlink("/.autotest") == -5 && fs_create("/.autotest/g", FS_FILE) == -2, "fichiers : erreurs dossier non vide / existe déjà");
        ok = !fs_unlink("/.autotest/g") && !fs_unlink("/.autotest/gros") && !fs_unlink("/.autotest/sous") && !fs_unlink("/.autotest");
        struct fs_usage u1; fs_usage(&u1);
        CHECK(ok && u1.free_blocks == u0.free_blocks && u1.free_inodes == u0.free_inodes, "fichiers : suppression, aucun bloc perdu");
    }
    u32 t0 = timer_ticks(); sleep_ms(100); u32 dt = timer_ticks() - t0;
    CHECK(dt >= 9 && dt <= 12, "minuterie PIT : sommeil de 100 ms");
    CHECK(paging_enabled(), "pagination activée (CR0.PG)");
    test_counters[0] = test_counters[1] = 0;
    int ta = task_create("test-a", test_worker, (void *)&test_counters[0]);
    int tb = task_create("test-b", test_worker, (void *)&test_counters[1]);
    sleep_ms(200);
    u32 ca = test_counters[0], cb = test_counters[1];
    CHECK(ta > 0 && tb > 0 && ca > 1000 && cb > 1000, "préemption : 2 tâches de calcul progressent en parallèle");
    task_kill(ta); task_kill(tb); sleep_ms(30);
    ca = test_counters[0]; sleep_ms(50);
    CHECK(test_counters[0] == ca, "tuer : une tâche arrêtée ne tourne plus");
    struct task tl[32]; int nt = task_list(tl, 32);
    CHECK(nt == base_tasks, "ps : retour au nombre de tâches initial");
    if (test_fail) kprintf("RESULTAT : %d test(s) en ECHEC\n", test_fail);
    else kprintf("RESULTAT : tous les tests sont passés\n");
}
static void c_panique(int a, char **v) {
    (void)a; (void)v;
    /* vraie instruction DIV : en C, 1/0 est un comportement indéfini que GCC supprime */
    __asm__ volatile("xor %%ecx, %%ecx; mov $1, %%eax; xor %%edx, %%edx; div %%ecx" ::: "eax", "ecx", "edx");
}
/* ---------------- processus ---------------- */
static const char *state_name(int s) { return s == T_READY ? "prête" : s == T_SLEEP ? "endormie" : "?"; }
static void c_ps(int a, char **v) {
    (void)a; (void)v;
    struct task t[32]; int n = task_list(t, 32);
    u32 total = timer_ticks(); if (!total) total = 1;
    kprintf("  PID  NOM              TYPE         ÉTAT       CPU\n");
    for (int i = 0; i < n; i++)
        kprintf("  %3d  %s%*s %-12s %-10s %3u%%\n", t[i].id, t[i].name, 16 - utf8_len(t[i].name), "",
                t[i].user ? "programme" : "noyau", state_name(t[i].state), t[i].cpu_ticks * 100 / total);
    kprintf("%d tâche(s), tâche courante : %d\n", n, task_current_id());
}

static void prog_horloge(void *a) {
    (void)a;
    for (;;) {
        struct rtc_time t; rtc_read(&t); char b[16];
        snprintf(b, sizeof b, " %02d:%02d:%02d ", t.hour, t.min, t.sec);
        console_put_at(70, 0, b, 0x1F);              /* colonnes 70-79 */
        sleep_ms(1000);
    }
}
static void prog_compteur(void *a) {
    (void)a;
    static const char spin[] = "|/-\\";
    for (u32 n = 0;; n++) {
        char b[24]; snprintf(b, sizeof b, " %c compteur %6u ", spin[n % 4], n);
        console_put_at(48, 0, b, 0x2F);              /* colonnes 48-66 */
        sleep_ms(100);
    }
}
static void prog_premiers(void *a) {           /* calcul intensif, jamais de pause volontaire */
    (void)a; u32 count = 0;
    for (u32 n = 2;; n++) {
        int prime = 1;
        for (u32 d = 2; d * d <= n; d++) if (n % d == 0) { prime = 0; break; }
        if (prime && (++count % 500) == 0) {
            char b[32]; snprintf(b, sizeof b, " %6u premiers <%8u ", count, n);
            console_put_at(17, 0, b, 0x4F);          /* colonnes 17-46 */
        }
    }
}
static const struct { const char *name; void (*fn)(void *); const char *desc; } progs[] = {
    { "horloge",  prog_horloge,  "heure en haut à droite, chaque seconde" },
    { "compteur", prog_compteur, "compteur animé, 10 fois par seconde" },
    { "premiers", prog_premiers, "cherche des nombres premiers sans s'arrêter" },
};
static void c_lancer(int a, char **v) {
    if (a < 2) {
        kprintf("usage : lancer <programme>\nProgrammes :\n");
        for (unsigned i = 0; i < sizeof progs / sizeof progs[0]; i++) kprintf("  %-10s %s\n", progs[i].name, progs[i].desc);
        return;
    }
    for (unsigned i = 0; i < sizeof progs / sizeof progs[0]; i++)
        if (!strcmp(v[1], progs[i].name)) {
            int id = task_create(progs[i].name, progs[i].fn, NULL);
            if (id < 0) kprintf("lancer : plus de place pour une tâche\n");
            else kprintf("[%d] %s lancé\n", id, progs[i].name);
            return;
        }
    kprintf("lancer : programme inconnu « %s »\n", v[1]);
}
static void c_tuer(int a, char **v) {
    if (a < 2) { kprintf("usage : tuer <pid>\n"); return; }
    int r = task_kill(atoi(v[1]));
    if (r == -2) kprintf("tuer : la tâche %s est protégée\n", v[1]);
    else if (r) kprintf("tuer : pas de tâche %s\n", v[1]);
    else kprintf("tâche %s arrêtée\n", v[1]);
}
static void c_nul(int a, char **v) {
    (void)a; (void)v;
    kprintf("Lecture à l'adresse 0...\n");
    volatile u32 *p = (volatile u32 *)0; u32 x = *p; (void)x;
}

/* ---------------- graphisme ---------------- */
static void c_ouvrir(int a, char **v) {
    if (a < 2) { kprintf("usage : ouvrir horloge|moniteur\n"); return; }
    int r = apps_open(v[1]);
    if (r == -1) kprintf("ouvrir : pas d'écran graphique\n");
    else if (r == -2) kprintf("ouvrir : application inconnue « %s »\n", v[1]);
    else kprintf("[%d] %s ouvert\n", r, v[1]);
}
static void c_fenetres(int a, char **v) { (void)a; (void)v; if (gfx_on) wm_list(); else kprintf("Mode texte : pas de fenêtres.\n"); }
static void c_pci(int a, char **v) { (void)a; (void)v; pci_list(); }
static void c_souris(int a, char **v) {
    if (a == 1 && gfx_on) { mouse_debug(); return; }
    if (a < 3 || !gfx_on) { kprintf("usage : souris <x> <y> [boutons]   (déplace le curseur)\n"); return; }
    wm_mouse_set(atoi(v[1]), atoi(v[2]), a > 3 ? atoi(v[3]) : 0);
}

/* ---------------- réseau ---------------- */
static void c_ip(int a, char **v) {
    if (!net.driver[0]) { kprintf("Pas de carte réseau.\n"); return; }
    if (a >= 3 && !strcmp(v[1], "dns")) {                 /* ip dns <serveur[:port]> */
        u32 ip; if (ip_parse(v[2], &ip)) { kprintf("ip : adresse invalide\n"); return; }
        const char *c = strchr(v[2], ':'); net.dns = ip; net.dns_port = c ? (u16)atoi(c + 1) : 53;
        kprintf("Serveur DNS : %s\n", v[2]); return;
    }
    char ip[16], gw[16], dns[16], mask[16];
    ip_fmt(net.ip, ip); ip_fmt(net.gw, gw); ip_fmt(net.dns, dns); ip_fmt(net.mask, mask);
    kprintf("Carte %s, adresse physique %02x:%02x:%02x:%02x:%02x:%02x, lien %s\n", net.driver, net.mac[0], net.mac[1],
            net.mac[2], net.mac[3], net.mac[4], net.mac[5], e1000_link_up() ? "actif" : "absent");
    if (!net.up) { kprintf("Non configurée (pas de réponse DHCP).\n"); return; }
    kprintf("  Adresse IP : %s / %s (DHCP)\n  Passerelle : %s\n  DNS        : %s port %u\n", ip, mask, gw, dns, net.dns_port);
    kprintf("  Paquets    : %u reçus (%u octets), %u envoyés (%u octets), %u pings répondus\n",
            net.rx, net.rx_bytes, net.tx, net.tx_bytes, net.pings_answered);
}
static void c_ping(int a, char **v) {
    if (a < 2) { kprintf("usage : ping <machine> [nombre]\n"); return; }
    u32 ip; int r = net_resolve(v[1], &ip);
    if (r) { kprintf("ping : %s : %s\n", v[1], net_strerror(r)); return; }
    char s[16]; ip_fmt(ip, s);
    int n = a > 2 ? atoi(v[2]) : 4, ok_ = 0; u32 total = 0;
    kprintf("PING %s (%s)\n", v[1], s);
    for (int i = 1; i <= n; i++) {
        u32 rtt; r = net_ping(ip, (u16)i, 1000, &rtt);
        if (!r) { kprintf("  réponse de %s : séquence %d, temps %u ms\n", s, i, rtt); ok_++; total += rtt; }
        else kprintf("  séquence %d : %s\n", i, net_strerror(r));
        if (task_should_die()) break;
        if (i < n) sleep_ms(300);
    }
    kprintf("%d envoyé(s), %d reçu(s), %d%% perdus", n, ok_, n ? (n - ok_) * 100 / n : 0);
    if (ok_) kprintf(", moyenne %u ms", total / (u32)ok_);
    kprintf("\n");
}
static void c_dns(int a, char **v) {
    if (a < 2) { kprintf("usage : dns <nom>\n"); return; }
    u32 ip; int r = net_resolve(v[1], &ip);
    if (r) { kprintf("dns : %s : %s\n", v[1], net_strerror(r)); return; }
    char s[16]; ip_fmt(ip, s); kprintf("%s -> %s\n", v[1], s);
}

static void c_redemarrer(int a, char **v) { (void)a; (void)v; kprintf("Redémarrage...\n"); sys_reboot(); }
static void c_eteindre(int a, char **v) { (void)a; (void)v; kprintf("Au revoir !\n"); sys_poweroff(); }

static const struct cmd cmds[] = {
    { "aide",       "",               "affiche cette aide",                 c_aide },
    { "info",       "",               "informations système",               c_info },
    { "mem",        "",               "carte et état de la mémoire",        c_mem },
    { "temps",      "",               "durée depuis le démarrage",          c_temps },
    { "heure",      "",               "date et heure (horloge CMOS)",       c_heure },
    { "efface",     "",               "efface l'écran",                     c_efface },
    { "echo",       "<texte>",        "affiche un texte",                   c_echo },
    { "couleur",    "<t> [f]",        "change les couleurs (0-15)",         c_couleur },
    { "clavier",    "fr|us",          "disposition du clavier",             c_clavier },
    { "ls",         "[chemin]",       "liste un dossier",                   c_ls },
    { "cat",        "<fichier>",      "affiche un fichier",                 c_cat },
    { "ecrire",     "<f> <texte>",    "écrit un fichier",                   c_ecrire },
    { "ajouter",    "<f> <texte>",    "ajoute à la fin d'un fichier",       c_ajouter },
    { "rm",         "<chemin>",       "supprime un fichier/dossier vide",   c_rm },
    { "mkdir",      "<dossier>",      "crée un dossier",                    c_mkdir },
    { "cd",         "[dossier]",      "change de dossier",                  c_cd },
    { "pwd",        "",               "affiche le dossier courant",         c_pwd },
    { "mv",         "<src> <dst>",    "déplace ou renomme",                 c_mv },
    { "cp",         "<src> <dst>",    "copie un fichier",                   c_cp },
    { "arbre",      "[dossier]",      "arborescence",                       c_arbre },
    { "df",         "",               "espace disque",                      c_df },
    { "disques",    "",               "liste les disques",                  c_disques },
    { "formater",   "<disque> [nom]", "prépare un disque en HermèsFS",      c_formater },
    { "monter",     "<disque>",       "monte un disque HermèsFS",           c_monter },
    { "calc",       "<a> <op> <b>",   "calculatrice entière",               c_calc },
    { "attendre",   "[ms]",           "pause",                              c_attendre },
    { "test",       "",               "autotests du noyau",                 c_test },
    { "panique",    "",               "provoque une exception (démo)",      c_panique },
    { "ps",         "",               "liste les tâches en cours",          c_ps },
    { "lancer",     "<programme>",    "lance une tâche en parallèle",       c_lancer },
    { "tuer",       "<pid>",          "arrête une tâche",                   c_tuer },
    { "nul",        "",               "lit le pointeur NULL (démo)",        c_nul },
    { "ouvrir",     "<application>",  "ouvre horloge ou moniteur",          c_ouvrir },
    { "fenetres",   "",               "liste les fenêtres",                 c_fenetres },
    { "souris",     "<x> <y> [b]",    "déplace la souris (tests)",          c_souris },
    { "pci",        "",               "liste les périphériques PCI",        c_pci },
    { "ip",         "[dns <srv>]",    "configuration réseau",               c_ip },
    { "ping",       "<machine> [n]",  "teste une machine du réseau",        c_ping },
    { "dns",        "<nom>",          "trouve l'adresse IP d'un nom",       c_dns },
    { "redemarrer", "",               "redémarre la machine",               c_redemarrer },
    { "eteindre",   "",               "éteint la machine",                  c_eteindre },
    { 0, 0, 0, 0 }
};

/* Lance /bin/<nom> (ou un chemin) ; « & » à la fin : en arrière-plan */
static int run_program(int argc, char **argv) {
    char path[160];
    int bg = argc > 1 && !strcmp(argv[argc - 1], "&");
    if (bg) argc--;
    if (strchr(argv[0], '/')) strncpy(path, argv[0], sizeof path - 1), path[sizeof path - 1] = 0;
    else snprintf(path, sizeof path, "/bin/%s", argv[0]);
    struct fs_stat st;
    if (fs_stat(path, &st) || st.type != FS_FILE) return 0;
    int pid = process_spawn(path, argc, argv);
    if (pid < 0) { kprintf("%s : %s\n", argv[0], proc_strerror(pid)); return 1; }
    if (bg) { kprintf("[%d] %s lancé en arrière-plan\n", pid, argv[0]); return 1; }
    int code = 0;
    task_set_foreground(pid);
    task_wait(pid, &code);
    task_set_foreground(-1);
    if (code == -2) kprintf("^C [%d] %s interrompu\n", pid, argv[0]);
    else if (code > 0) kprintf("[%d] %s terminé avec le code %d\n", pid, argv[0], code);
    return 1;
}

static void report_finished(void) {
    int pid, code; char name[16];
    while (task_collect(&pid, name, &code)) {
        if (code == -1) continue;                        /* faute : déjà signalée */
        kprintf("[%d] %s terminé%s", pid, name, code == -2 ? " (arrêté)" : "");
        if (code > 0) kprintf(" avec le code %d", code);
        kprintf("\n");
    }
}

void shell_run(void) {
    char line[LINE]; char *argv[MAXARGS];
    for (;;) {
        report_finished();
        char cwdb[128]; fs_getcwd(cwdb, sizeof cwdb);
        console_set_color(10, 0); kprintf("hermès");
        console_set_color(7, 0);  kprintf(":");
        console_set_color(9, 0);  kprintf("%s", cwdb);
        console_set_color(7, 0);  kprintf("> ");
        read_line(line);
        if (line[0] && (hist_count == 0 || strcmp(history[(hist_count - 1) % HIST], line)))
            strncpy(history[hist_count++ % HIST], line, LINE - 1);
        int argc = split(line, argv);
        if (!argc) continue;
        const struct cmd *c = cmds;
        while (c->name && strcmp(c->name, argv[0])) c++;
        if (c->name) c->fn(argc, argv);
        else if (!run_program(argc, argv)) kprintf("%s : commande inconnue (tapez « aide », ou « ls /bin »)\n", argv[0]);
    }
}
