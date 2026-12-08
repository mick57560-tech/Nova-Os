/* Hermès OS - en-tête commun du noyau */
#ifndef HERMES_H
#define HERMES_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef signed int         i32;
typedef signed long long   i64;
typedef unsigned int       size_t;
typedef int                bool;
#define true  1
#define false 0
#define NULL  ((void *)0)

#define HERMES_VERSION "0.7.0"

/* Bloc laissé à 0x7E00 par le chargeur UEFI (boot/uefi/loader.c) ; absent au démarrage BIOS */
struct bootinfo {
    u32 magic, fb, width, height, pitch, format;     /* écran GOP (format 0 = BGRX, 1 = RGBX) */
    u32 disk, disk_size;                              /* disque des programmes lu sur la partition EFI */
    char vendor[32];                                  /* micrologiciel */
};
#define BOOTINFO_MAGIC 0x46455548u                   /* « HUEF » */
static inline struct bootinfo *boot_uefi(void) {
    struct bootinfo *b = (struct bootinfo *)0x7E00;
    return b->magic == BOOTINFO_MAGIC ? b : (struct bootinfo *)0;
}

/* ---- ports d'E/S ---- */
static inline void outb(u16 p, u8 v)  { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline void outw(u16 p, u16 v) { __asm__ volatile("outw %0,%1" :: "a"(v), "Nd"(p)); }
static inline u8   inb(u16 p)  { u8 v;  __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline u16  inw(u16 p)  { u16 v; __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline void outl(u16 p, u32 v) { __asm__ volatile("outl %0,%1" :: "a"(v), "Nd"(p)); }
static inline u32  inl(u16 p)  { u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline void io_wait(void) { outb(0x80, 0); }
static inline void cli(void) { __asm__ volatile("cli"); }
static inline void sti(void) { __asm__ volatile("sti"); }
static inline void hlt(void) { __asm__ volatile("hlt"); }
/* sections critiques : masque les interruptions et restaure l'état précédent */
static inline u32  irq_save(void) { u32 f; __asm__ volatile("pushf; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static inline void irq_restore(u32 f) { if (f & 0x200) __asm__ volatile("sti" ::: "memory"); }

/* ---- lib.c ---- */
void  *memset(void *d, int c, size_t n);
void  *memcpy(void *d, const void *s, size_t n);
void  *memmove(void *d, const void *s, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
size_t strnlen(const char *s, size_t max);
int    strcmp(const char *a, const char *b);
int    strncmp(const char *a, const char *b, size_t n);
char  *strncpy(char *d, const char *s, size_t n);
char  *strchr(const char *s, int c);
int    atoi(const char *s);
typedef __builtin_va_list va_list;
#define va_start(v, l) __builtin_va_start(v, l)
#define va_end(v)      __builtin_va_end(v)
#define va_arg(v, t)   __builtin_va_arg(v, t)
int  vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
int  snprintf(char *buf, size_t n, const char *fmt, ...);
void kprintf(const char *fmt, ...);
u64  udiv64(u64 n, u64 d, u64 *rem);

/* ---- console.c (VGA texte + port série) ---- */
void console_init(void);
void console_putc(char c);
void console_write(const char *s);
void console_clear(void);
void console_set_color(u8 fg, u8 bg);
void console_put_at(int x, int y, const char *s, u8 attr);
void console_reserve_top(int n, u8 attr);
void console_go_graphic(void);
void console_init_uefi(void);
const u16 *console_cells(void);
u32  console_take_dirty(void);
void console_cursor(int *r, int *c);
u8   console_cp437(u32 cp);
int  utf8_len(const char *s);
void serial_init(void);
int  serial_present(void);
void serial_putc(char c);
int  serial_received(void);
char serial_read(void);

/* ---- interruptions ---- */
struct regs {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags;
    u32 useresp, ss;            /* empilés par le processeur seulement depuis l'anneau 3 */
};
typedef void (*irq_handler_t)(struct regs *);
void idt_init(void);
void irq_install(int irq, irq_handler_t h);
void panic(const char *msg);

/* ---- temps ---- */
void timer_init(u32 hz);
u32  timer_ticks(void);
u32  timer_hz(void);
void sleep_ms(u32 ms);
struct rtc_time { int sec, min, hour, day, mon, year; };
void rtc_read(struct rtc_time *t);
u32  time_unix(void);                       /* secondes depuis 1970 (UTC) */
void time_from_unix(u32 t, struct rtc_time *out);

/* ---- entrée (clavier + série) ---- */
void keyboard_init(void);
void input_push(char c);
int  input_getc(void);           /* bloquant */
void keyboard_set_layout(int fr);
int  keyboard_layout_fr(void);

/* ---- mémoire ---- */
struct e820_entry { u64 base; u64 len; u32 type; u32 acpi; } __attribute__((packed));
void  mem_init(void);
void *frame_alloc(void);
void *frames_alloc_contig(u32 n);
void  frames_free_contig(void *p, u32 n);
void  frame_free(void *p);
u32   mem_total_kb(void);
u32   mem_free_frames(void);
u32   mem_total_frames(void);
void  mem_print_map(void);
void *kmalloc(size_t n);
void  kfree(void *p);
void  heap_stats(u32 *used, u32 *free_, u32 *blocks);

/* ---- périphériques de blocs (secteurs de 512 octets) ---- */
struct blkdev {
    char name[8]; char model[41]; u32 sectors; int volatile_;
    int (*read)(struct blkdev *, u32 lba, u32 count, void *buf);
    int (*write)(struct blkdev *, u32 lba, u32 count, const void *buf);
    void *priv;
};
void ata_init(void);
int  blkdev_register(struct blkdev *d);
struct blkdev *blkdev_get(const char *name);
struct blkdev *blkdev_at(int i);
struct blkdev *ramdisk_create(const char *name, u32 sectors);
struct blkdev *ramdisk_from_memory(const char *name, void *mem, u32 bytes, const char *model);

/* ---- HermèsFS (codes d'erreur négatifs : voir fs_strerror) ---- */
#define FS_FILE 1
#define FS_DIR  2
#define FS_NAME_MAX 27
struct fs_stat   { u32 ino; u16 type; u16 links; u32 size; u32 mtime; u32 blocks; };
struct fs_dirent { u32 ino; char name[28]; };
struct fs_usage  { u32 total_blocks, free_blocks, total_inodes, free_inodes, block_size;
                   u32 cache_reads, cache_hits; int volatile_; char label[32]; char device[8]; };
void fs_init(void);
int  fs_format(struct blkdev *d, const char *label);
int  fs_mount(struct blkdev *d);
int  fs_mounted(void);
const char *fs_device(void);
int  fs_lookup(const char *path, u32 *ino);
int  fs_stat(const char *path, struct fs_stat *st);
int  fs_create(const char *path, int type);
int  fs_read(u32 ino, u32 off, void *buf, u32 n);
int  fs_write(u32 ino, u32 off, const void *buf, u32 n);
int  fs_truncate(u32 ino);
int  fs_write_file(const char *path, const void *data, u32 n, int append);
int  fs_unlink(const char *path);
int  fs_rename(const char *from, const char *to);
int  fs_readdir(u32 dir_ino, u32 index, struct fs_dirent *e);  /* 1 = entrée, 0 = fin */
int  fs_chdir(const char *path);
void fs_getcwd(char *buf, size_t n);
void fs_usage(struct fs_usage *u);
const char *fs_strerror(int e);

/* ---- mémoire virtuelle ---- */
void paging_init(void);
int  paging_enabled(void);

/* ---- espaces d'adressage des processus ---- */
#define USER_BASE 0x40000000u
#define USER_END  0x80000000u
void gdt_init(void);
void tss_set_kernel_stack(u32 esp0);
u32 *paging_kernel_dir(void);
void paging_map_identity(u32 phys, u32 size);
u32 *vm_create(void);
void *vm_map(u32 *dir, u32 va, int writable);
void *vm_phys(u32 *dir, u32 va);
int  vm_copy_out(u32 *dir, u32 va, const void *src, u32 n);
int  vm_user_ok(u32 *dir, u32 va, u32 n, int write);
void vm_destroy(u32 *dir);

/* ---- multitâche ---- */
enum { T_FREE, T_READY, T_SLEEP, T_DEAD };
#define NFDS 8
struct fdesc { int used, flags; u32 ino, off; };
struct task {
    int id; char name[16]; int state; u32 esp; u8 *stack; u32 wake; u32 cpu_ticks;
    int user, parent, kill_pending, exit_code;     /* processus utilisateur */
    int waiting_input;                             /* endormie jusqu'à une touche */
    u32 *dir; u32 brk, heap_start;
    struct fdesc fds[NFDS];
};
int  task_create_user(const char *name, u32 *dir, u32 entry, u32 user_esp, u32 brk);
struct regs *task_exit_current(struct regs *r, int code);
int  task_should_die(void);
void task_block_input(void);
void task_wake_input(void);
struct task *task_current(void);
int  task_wait(int pid, int *code);
int  task_collect(int *pid, char name[16], int *code);
void task_set_foreground(int pid);
int  task_foreground(void);

/* ---- processus utilisateur ---- */
int  process_spawn(const char *path, int argc, char **argv);
const char *proc_strerror(int e);
struct regs *syscall_dispatch(struct regs *r);
struct regs *user_fault(struct regs *r, const char *what, u32 cr2);
int  tty_read_line(char *buf, int max);
void tasking_init(void);
int  task_create(const char *name, void (*fn)(void *), void *arg);
struct regs *schedule(struct regs *r);
void task_tick(void);
void task_yield(void);
void task_sleep_until(u32 tick);
void task_exit(void) __attribute__((noreturn));
int  task_kill(int id);
int  task_current_id(void);
int  task_list(struct task *out, int max);

/* ---- PCI ---- */
u32  pci_read(int bus, int dev, int fn, int off);
int  pci_find(u16 vendor, u16 device, int *b, int *d, int *f);
void pci_list(void);
void pci_write(int bus, int dev, int fn, int off, u32 val);

/* ---- réseau ---- */
struct netif {
    u8 mac[6]; u32 ip, mask, gw, dns, dhcp; u16 dns_port; int up, dhcp_failed;
    u32 rx, tx, rx_bytes, tx_bytes, pings_answered; char driver[16];
};
extern struct netif net;
int  e1000_init(u8 mac[6]);
int  e1000_send(const void *frame, u32 len);
int  e1000_recv(void *buf);
int  e1000_link_up(void);
const char *e1000_model(void);
int  net_init(void);
void net_frame(const u8 *f, u32 n);
u16  net_checksum(const void *data, u32 len, u32 sum);
int  ip_send(u32 dst, u8 proto, const void *payload, u32 len);
int  ip_parse(const char *s, u32 *ip);
void ip_fmt(u32 ip, char *buf16);
int  net_ping(u32 ip, u16 seq, u32 timeout_ms, u32 *rtt_ms);
int  net_resolve(const char *name, u32 *ip);
const char *net_strerror(int e);
void tcp_input(u32 src, u32 dst, const u8 *p, u32 len);
void tcp_tick(void);
int  tcp_connect(u32 ip, u16 port, int owner);
int  tcp_send(int s, const void *buf, u32 n, int owner);
int  tcp_recv(int s, void *buf, u32 n, u32 timeout_ms, int owner);
int  tcp_close(int s, int owner);
void tcp_abort_owned(int pid);
int  tcp_count(void);

/* ---- graphisme ---- */
#define GFX_TRANSPARENT 0xFF000000u
struct rect { int x, y, w, h; };
struct surface { u32 *px; int w, h; };
extern struct surface screen;
extern int gfx_on;
int  gfx_init(int w, int h);
void gfx_start(void);
int  gfx_init_fb(const struct bootinfo *bi);
u32  gfx_lfb(void);
int  rect_clip(struct rect *r, const struct rect *c);
void gfx_fill(struct surface *s, const struct rect *clip, int x, int y, int w, int h, u32 c);
void gfx_blit(struct surface *dst, const struct rect *clip, int dx, int dy, const struct surface *src, int sx, int sy, int w, int h);
void gfx_char(struct surface *s, const struct rect *clip, int x, int y, u8 ch, u32 fg, u32 bg, int scale);
int  gfx_text(struct surface *s, const struct rect *clip, int x, int y, const char *t, u32 fg, u32 bg, int scale);
int  gfx_text_width(const char *t);
void gfx_line(struct surface *s, const struct rect *clip, int x0, int y0, int x1, int y1, u32 c, int thick);
void gfx_present(const struct rect *r);

/* ---- souris ---- */
struct mouse_ev { int dx, dy, buttons; };
void mouse_init(void);
int  mouse_poll(struct mouse_ev *e);
void mouse_debug(void);

/* ---- fenêtres ---- */
enum { WK_TERM = 1, WK_KERNEL, WK_USER };
enum { EV_DOWN = 1, EV_UP, EV_MOVE, EV_KEY, EV_CLOSE };
struct gfx_event { int type, x, y, key; };
void wm_init(void);
int  wm_create(const char *title, int w, int h, int kind, int owner);
void wm_destroy(int id);
void wm_destroy_owned(int pid);
struct surface *wm_surface(int id);
int  wm_closed(int id);
int  wm_owner(int id);
void wm_invalidate(int id, int x, int y, int w, int h);
int  wm_event_poll(int id, struct gfx_event *e);
int  wm_key(const char *s);
void wm_emergency(void);
void wm_mouse_set(int x, int y, int buttons);
void wm_list(void);
int  apps_open(const char *name);

/* ---- shell ---- */
void shell_run(void);

/* ---- divers ---- */
void cpu_vendor(char out[13]);
void cpu_brand(char out[49]);
void sys_reboot(void);
void sys_poweroff(void);

#endif
