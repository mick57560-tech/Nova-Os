/* Hermès OS - processus utilisateur : chargeur ELF, appels système, fautes
 *
 * Un programme est un fichier ELF 32 bits lié à 0x40000000. Il tourne en
 * anneau 3 dans son propre espace d'adressage et ne parle au noyau que par
 * l'interruption 0x80 (eax = numéro, ebx/ecx/edx = arguments, eax = résultat).
 * Chaque pointeur reçu est vérifié : il doit désigner la mémoire du programme. */
#include "hermes.h"

#define STACK_PAGES 16
#define MAX_PROG    (1u << 20)                 /* 1 Mio */
#define HEAP_MAX    (USER_END - STACK_PAGES * 4096 - 0x100000)

struct elf_hdr {
    u8  ident[16]; u16 type, machine; u32 version, entry, phoff, shoff, flags;
    u16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
} __attribute__((packed));
struct elf_phdr { u32 type, offset, vaddr, paddr, filesz, memsz, flags, align; } __attribute__((packed));

#define E_FAULT  -14
#define E_BADF   -15
#define E_NOEXEC -16
#define E_NOMEM  -17
#define E_NOGFX  -18

const char *proc_strerror(int e) {
    switch (e) {
    case E_FAULT:  return "adresse invalide";
    case E_BADF:   return "descripteur invalide";
    case E_NOEXEC: return "n'est pas un programme Hermès (ELF i386)";
    case E_NOMEM:  return "mémoire insuffisante";
    case E_NOGFX:  return "pas d'écran graphique";
    }
    return fs_strerror(e);
}

/* ---------------- chargement ---------------- */
static int load_elf(u32 *dir, const u8 *img, u32 size, u32 *entry, u32 *brk) {
    const struct elf_hdr *h = (const void *)img;
    if (size < sizeof *h || memcmp(h->ident, "\x7f" "ELF", 4) || h->ident[4] != 1 || h->ident[5] != 1
        || h->type != 2 || h->machine != 3 || h->phentsize != sizeof(struct elf_phdr)
        || h->phoff > size || h->phnum > 16 || h->phoff + h->phnum * sizeof(struct elf_phdr) > size)
        return E_NOEXEC;
    u32 top = USER_BASE;
    const struct elf_phdr *ph = (const void *)(img + h->phoff);
    for (int i = 0; i < h->phnum; i++) {
        const struct elf_phdr *p = &ph[i];
        if (p->type != 1) continue;                                   /* PT_LOAD */
        u32 end = p->vaddr + p->memsz;
        if (p->vaddr < USER_BASE || end > HEAP_MAX || end < p->vaddr || p->filesz > p->memsz
            || p->offset > size || p->filesz > size - p->offset) return E_NOEXEC;
        for (u32 pg = p->vaddr & ~0xFFFu; pg < end; pg += 4096)
            if (!vm_map(dir, pg, p->flags & 2)) return E_NOMEM;       /* PF_W : sinon lecture seule */
        if (vm_copy_out(dir, p->vaddr, img + p->offset, p->filesz)) return E_NOMEM;
        if (end > top) top = end;
    }
    if (h->entry < USER_BASE || h->entry >= top) return E_NOEXEC;
    *entry = h->entry;
    *brk = (top + 4095) & ~0xFFFu;
    return 0;
}

/* Pile initiale : chaînes des arguments, tableau argv, puis [argc, argv] */
static int setup_stack(u32 *dir, int argc, char **argv, u32 *esp) {
    for (u32 i = 1; i <= STACK_PAGES; i++) if (!vm_map(dir, USER_END - i * 4096, 1)) return E_NOMEM;
    u32 sp = USER_END - 16, ptrs[16];
    if (argc > 15) argc = 15;
    for (int i = argc - 1; i >= 0; i--) {
        u32 l = (u32)strlen(argv[i]) + 1;
        if (l > 1024) return E_FAULT;
        sp -= l; vm_copy_out(dir, sp, argv[i], l); ptrs[i] = sp;
    }
    ptrs[argc] = 0;
    sp &= ~3u;
    sp -= (u32)(argc + 1) * 4; vm_copy_out(dir, sp, ptrs, (u32)(argc + 1) * 4);
    u32 argv_addr = sp, hdr[2] = { (u32)argc, argv_addr };
    sp -= 8; vm_copy_out(dir, sp, hdr, 8);
    *esp = sp;
    return 0;
}

int process_spawn(const char *path, int argc, char **argv) {
    struct fs_stat st;
    int r = fs_stat(path, &st);
    if (r) return r;
    if (st.type != FS_FILE) return -4;
    if (st.size > MAX_PROG) return E_NOEXEC;
    u8 *img = kmalloc(st.size + 1);
    if (!img) return E_NOMEM;
    r = fs_read(st.ino, 0, img, st.size);
    if (r != (int)st.size) { kfree(img); return r < 0 ? r : -8; }
    u32 *dir = vm_create(), entry = 0, brk = 0, esp = 0;
    if (!dir) { kfree(img); return E_NOMEM; }
    r = load_elf(dir, img, st.size, &entry, &brk);
    kfree(img);
    if (!r) r = setup_stack(dir, argc, argv, &esp);
    if (r) { vm_destroy(dir); return r; }
    const char *base = path; for (const char *p = path; *p; p++) if (*p == '/') base = p + 1;
    int pid = task_create_user(base, dir, entry, esp, brk);
    if (pid < 0) { vm_destroy(dir); return E_NOMEM; }
    return pid;
}

/* ---------------- vérification des pointeurs ---------------- */
static int uok(u32 p, u32 n, int w) { return vm_user_ok(task_current()->dir, p, n, w); }

static int ustr(u32 p, char *out, u32 max) {
    for (u32 i = 0; i < max; i++) {
        if ((i == 0 || ((p + i) & 0xFFF) == 0) && !uok(p + i, 1, 0)) return E_FAULT;
        out[i] = *(const char *)(p + i);
        if (!out[i]) return 0;
    }
    return E_FAULT;
}

/* ---------------- appels système ---------------- */
enum { SYS_EXIT, SYS_WRITE, SYS_READ, SYS_OPEN, SYS_CLOSE, SYS_SLEEP, SYS_GETPID,
       SYS_UPTIME, SYS_TIME, SYS_SBRK, SYS_UNLINK, SYS_MKDIR,
       SYS_WIN_CREATE, SYS_WIN_BLIT, SYS_WIN_EVENT, SYS_FONT,
       SYS_RESOLVE, SYS_TCP_CONNECT, SYS_TCP_SEND, SYS_TCP_RECV, SYS_TCP_CLOSE, SYS_COUNT };

#define O_READ 1
#define O_WRITE 2
#define O_CREATE 4
#define O_TRUNC 8
#define O_APPEND 16

static struct fdesc *getfd(u32 fd) {
    struct task *t = task_current();
    if (fd < 3 || fd >= NFDS || !t->fds[fd].used) return NULL;
    return &t->fds[fd];
}

static int sys_write(u32 fd, u32 buf, u32 n) {
    if (!uok(buf, n, 0)) return E_FAULT;
    if (fd == 1 || fd == 2) {
        u32 f = irq_save();
        for (u32 i = 0; i < n; i++) console_putc(((const char *)buf)[i]);
        irq_restore(f);
        return (int)n;
    }
    struct fdesc *d = getfd(fd);
    if (!d || !(d->flags & O_WRITE)) return E_BADF;
    int r = fs_write(d->ino, d->off, (const void *)buf, n);
    if (r > 0) d->off += (u32)r;
    return r;
}

static int sys_read(u32 fd, u32 buf, u32 n) {
    if (!uok(buf, n, 1)) return E_FAULT;
    if (fd == 0) {
        char line[256];
        int l = tty_read_line(line, sizeof line);
        if (l < 0) return -1;                              /* interrompu (Ctrl+C) */
        if ((u32)l > n) l = (int)n;
        memcpy((void *)buf, line, (u32)l);
        return l;
    }
    struct fdesc *d = getfd(fd);
    if (!d || !(d->flags & O_READ)) return E_BADF;
    int r = fs_read(d->ino, d->off, (void *)buf, n);
    if (r > 0) d->off += (u32)r;
    return r;
}

static int sys_open(u32 upath, u32 flags) {
    char path[128]; int r = ustr(upath, path, sizeof path);
    if (r) return r;
    struct task *t = task_current();
    int fd = -1;
    for (int i = 3; i < NFDS; i++) if (!t->fds[i].used) { fd = i; break; }
    if (fd < 0) return E_BADF;
    struct fs_stat st;
    r = fs_stat(path, &st);
    if (r == -1 && (flags & O_CREATE)) { r = fs_write_file(path, "", 0, 0); if (!r) r = fs_stat(path, &st); }
    if (r) return r;
    if (st.type != FS_FILE) return -4;
    if ((flags & O_TRUNC) && (flags & O_WRITE) && (r = fs_truncate(st.ino))) return r;
    t->fds[fd].used = 1; t->fds[fd].ino = st.ino; t->fds[fd].flags = (int)flags;
    t->fds[fd].off = (flags & O_APPEND) && !(flags & O_TRUNC) ? st.size : 0;
    return fd;
}

static int sys_sbrk(i32 incr) {
    struct task *t = task_current();
    u32 old = t->brk;
    if (incr < 0 || old + (u32)incr > HEAP_MAX) return E_NOMEM;
    for (u32 pg = (old + 4095) & ~0xFFFu; pg < old + (u32)incr; pg += 4096)
        if (!vm_map(t->dir, pg, 1)) return E_NOMEM;
    t->brk = old + (u32)incr;
    return (int)old;
}

static int sys_path(u32 upath, int mk) {
    char path[128]; int r = ustr(upath, path, sizeof path);
    if (r) return r;
    return mk ? fs_create(path, FS_DIR) : fs_unlink(path);
}

/* ---------------- fenêtres des programmes ---------------- */
static int sys_win_create(u32 w, u32 h, u32 utitle) {
    char title[40]; int r = ustr(utitle, title, sizeof title);
    if (r) return r;
    if (!gfx_on) return E_NOGFX;
    int id = wm_create(title, (int)w, (int)h, WK_USER, task_current_id());
    return id < 0 ? E_NOMEM : id;
}
struct ublit { i32 x, y, w, h; u32 px; };
static int sys_win_blit(u32 id, u32 ub) {
    if (!uok(ub, sizeof(struct ublit), 0)) return E_FAULT;
    struct ublit b = *(struct ublit *)ub;
    if (wm_owner((int)id) != task_current_id()) return E_BADF;
    if (b.w <= 0 || b.h <= 0 || b.w > 1024 || b.h > 1024 || !uok(b.px, (u32)(b.w * b.h * 4), 0)) return E_FAULT;
    struct surface src = { (u32 *)b.px, b.w, b.h };
    gfx_blit(wm_surface((int)id), NULL, b.x, b.y, &src, 0, 0, b.w, b.h);
    wm_invalidate((int)id, b.x, b.y, b.w, b.h);
    return 0;
}
static int sys_win_event(u32 id, u32 uev) {
    if (!uok(uev, sizeof(struct gfx_event), 1)) return E_FAULT;
    if (wm_owner((int)id) != task_current_id()) return E_BADF;
    struct gfx_event e;
    int r = wm_event_poll((int)id, &e);
    if (r == 1) *(struct gfx_event *)uev = e;
    return r;
}

/* ---------------- réseau ---------------- */
/* erreurs réseau renvoyées aux programmes décalées de -100 (-101 = délai...) ; -15 = mauvais descripteur */
static int neterr(int r) { return r < 0 && r != -15 ? r - 100 : r; }
static int sys_resolve(u32 uname, u32 uout) {
    char name[128]; int r = ustr(uname, name, sizeof name);
    if (r) return r;
    if (!uok(uout, 4, 1)) return E_FAULT;
    u32 ip; r = net_resolve(name, &ip);
    if (!r) *(u32 *)uout = ip;
    return r ? r - 100 : 0;                         /* erreurs réseau : -101.. pour les distinguer */
}

struct regs *syscall_dispatch(struct regs *r) {
    u32 a = r->ebx, b = r->ecx, c = r->edx;
    int ret;
    switch (r->eax) {
    case SYS_EXIT:   return task_exit_current(r, (int)a);
    case SYS_WRITE:  ret = sys_write(a, b, c); break;
    case SYS_READ:   ret = sys_read(a, b, c); break;
    case SYS_OPEN:   ret = sys_open(a, b); break;
    case SYS_CLOSE:  { struct fdesc *d = getfd(a); if (d) d->used = 0; ret = d ? 0 : E_BADF; break; }
    case SYS_SLEEP:  sleep_ms(a); ret = 0; break;
    case SYS_GETPID: ret = task_current_id(); break;
    case SYS_UPTIME: ret = (int)(timer_ticks() * (1000 / timer_hz())); break;
    case SYS_TIME:   ret = (int)time_unix(); break;
    case SYS_SBRK:   ret = sys_sbrk((i32)a); break;
    case SYS_UNLINK: ret = sys_path(a, 0); break;
    case SYS_MKDIR:  ret = sys_path(a, 1); break;
    case SYS_WIN_CREATE: ret = sys_win_create(a, b, c); break;
    case SYS_WIN_BLIT:   ret = sys_win_blit(a, b); break;
    case SYS_WIN_EVENT:  ret = sys_win_event(a, b); break;
    case SYS_RESOLVE:     ret = sys_resolve(a, b); break;
    case SYS_TCP_CONNECT: { int s = tcp_connect(a, (u16)b, task_current_id()); ret = s < 0 ? s - 100 : s; break; }
    case SYS_TCP_SEND:    ret = uok(b, c, 0) ? neterr(tcp_send((int)a, (const void *)b, c, task_current_id())) : E_FAULT; break;
    case SYS_TCP_RECV:    ret = uok(b, c, 1) ? neterr(tcp_recv((int)a, (void *)b, c, 15000, task_current_id())) : E_FAULT; break;
    case SYS_TCP_CLOSE:   ret = tcp_close((int)a, task_current_id()); break;
    case SYS_FONT: {                                   /* copie la police 8x16 (4096 octets) */
        extern u8 console_font[256 * 16];
        if (!uok(a, sizeof console_font, 1)) { ret = E_FAULT; break; }
        memcpy((void *)a, console_font, sizeof console_font); ret = 0; break; }
    default:         ret = -11;
    }
    r->eax = (u32)ret;
    return r;
}

/* ---------------- fautes d'un programme : on l'arrête, pas le système ---------------- */
struct regs *user_fault(struct regs *r, const char *what, u32 cr2) {
    struct task *t = task_current();
    console_set_color(12, 0);
    kprintf("\n[%d] %s : %s à EIP=%p", t->id, t->name, what, (void *)r->eip);
    if (r->int_no == 14) {
        const char *zone = cr2 < USER_BASE ? (cr2 < 4096 ? "pointeur NULL" : "mémoire du noyau")
                         : cr2 >= USER_END ? "hors de l'espace du programme" : "mémoire du programme";
        kprintf("\n      %s à %p (%s, %s)", r->err_code & 2 ? "écriture" : "lecture", (void *)cr2, zone,
                r->err_code & 1 ? "accès interdit" : "page absente");
    }
    kprintf("\n      -> processus arrêté, Hermès continue.\n");
    console_set_color(7, 0);
    return task_exit_current(r, -1);
}
