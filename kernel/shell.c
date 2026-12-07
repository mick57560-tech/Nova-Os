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
static void read_line(char *buf) {
    int len = 0, hpos = hist_count;
    buf[0] = 0;
    for (;;) {
        int c = input_getc();
        if (c == '\n') { console_putc('\n'); buf[len] = 0; return; }
        if (c == '\b') {
            if (!len) continue;
            do len--; while (len > 0 && ((u8)buf[len] & 0xC0) == 0x80);
            buf[len] = 0; console_putc('\b');
            continue;
        }
        if (c == 3) { kprintf("^C\n"); buf[0] = 0; return; }       /* Ctrl+C */
        if (c == 12) { console_clear(); buf[0] = 0; return; }       /* Ctrl+L */
        if (c == 27) {
            int c2 = input_getc(); if (c2 != '[') continue;
            int c3 = input_getc();
            int np = hpos;
            if (c3 == 'A' && hpos > 0) np = hpos - 1;
            else if (c3 == 'B' && hpos < hist_count) np = hpos + 1;
            if (np == hpos) continue;
            hpos = np;
            erase_chars(utf8_chars(buf));
            if (hpos == hist_count) buf[0] = 0; else strncpy(buf, history[hpos % HIST], LINE - 1);
            len = (int)strlen(buf); console_write(buf);
            continue;
        }
        if ((c < 32 && c != '\t') || len >= LINE - 1) continue;
        buf[len++] = (char)c; buf[len] = 0;
        console_putc((char)c);
    }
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
static void c_ls(int a, char **v) { (void)a; (void)v; ramfs_list(); }
static void c_cat(int a, char **v) {
    if (a < 2) { kprintf("usage : cat <fichier>\n"); return; }
    const char *d = ramfs_read(v[1], NULL);
    if (!d) { kprintf("cat : %s : fichier introuvable\n", v[1]); return; }
    console_write(d);
    if (*d && d[strlen(d) - 1] != '\n') console_putc('\n');
}
static void write_cmd(int a, char **v, int append) {
    if (a < 3) { kprintf("usage : %s <fichier> <texte...>\n", v[0]); return; }
    char buf[LINE]; int p = 0;
    for (int i = 2; i < a; i++) p += snprintf(buf + p, sizeof buf - p, i > 2 ? " %s" : "%s", v[i]);
    if (p < LINE - 1) buf[p++] = '\n';
    buf[p] = 0;
    int r = ramfs_write(v[1], buf, (size_t)p, append);
    if (r) kprintf("%s : échec (%d)\n", v[0], r);
}
static void c_ecrire(int a, char **v) { write_cmd(a, v, 0); }
static void c_ajouter(int a, char **v) { write_cmd(a, v, 1); }
static void c_rm(int a, char **v) {
    if (a < 2) { kprintf("usage : rm <fichier>\n"); return; }
    if (ramfs_remove(v[1])) kprintf("rm : %s : fichier introuvable\n", v[1]);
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
    ramfs_write("t.tmp", "abc", 3, 0); ramfs_write("t.tmp", "def", 3, 1);
    size_t l; const char *d = ramfs_read("t.tmp", &l);
    CHECK(d && l == 6 && !strcmp(d, "abcdef"), "ramfs : écriture + ajout");
    CHECK(ramfs_remove("t.tmp") == 0 && !ramfs_read("t.tmp", NULL), "ramfs : suppression");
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
    kprintf("  PID  NOM              ÉTAT       CPU\n");
    for (int i = 0; i < n; i++)
        kprintf("  %3d  %-16s %-10s %3u%%\n", t[i].id, t[i].name, state_name(t[i].state), t[i].cpu_ticks * 100 / total);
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
    { "ls",         "",               "liste les fichiers",                 c_ls },
    { "cat",        "<fichier>",      "affiche un fichier",                 c_cat },
    { "ecrire",     "<f> <texte>",    "écrit un fichier",                   c_ecrire },
    { "ajouter",    "<f> <texte>",    "ajoute à la fin d'un fichier",       c_ajouter },
    { "rm",         "<fichier>",      "supprime un fichier",                c_rm },
    { "calc",       "<a> <op> <b>",   "calculatrice entière",               c_calc },
    { "attendre",   "[ms]",           "pause",                              c_attendre },
    { "test",       "",               "autotests du noyau",                 c_test },
    { "panique",    "",               "provoque une exception (démo)",      c_panique },
    { "ps",         "",               "liste les tâches en cours",          c_ps },
    { "lancer",     "<programme>",    "lance une tâche en parallèle",       c_lancer },
    { "tuer",       "<pid>",          "arrête une tâche",                   c_tuer },
    { "nul",        "",               "lit le pointeur NULL (démo)",        c_nul },
    { "redemarrer", "",               "redémarre la machine",               c_redemarrer },
    { "eteindre",   "",               "éteint la machine",                  c_eteindre },
    { 0, 0, 0, 0 }
};

void shell_run(void) {
    char line[LINE]; char *argv[MAXARGS];
    for (;;) {
        console_set_color(10, 0); kprintf("hermès");
        console_set_color(7, 0);  kprintf("> ");
        read_line(line);
        if (line[0] && (hist_count == 0 || strcmp(history[(hist_count - 1) % HIST], line)))
            strncpy(history[hist_count++ % HIST], line, LINE - 1);
        int argc = split(line, argv);
        if (!argc) continue;
        const struct cmd *c = cmds;
        while (c->name && strcmp(c->name, argv[0])) c++;
        if (c->name) c->fn(argc, argv);
        else kprintf("%s : commande inconnue (tapez « aide »)\n", argv[0]);
    }
}
