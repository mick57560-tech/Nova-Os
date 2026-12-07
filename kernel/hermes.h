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

#define HERMES_VERSION "0.2.0"

/* ---- ports d'E/S ---- */
static inline void outb(u16 p, u8 v)  { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline void outw(u16 p, u16 v) { __asm__ volatile("outw %0,%1" :: "a"(v), "Nd"(p)); }
static inline u8   inb(u16 p)  { u8 v;  __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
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
void serial_init(void);
void serial_putc(char c);
int  serial_received(void);
char serial_read(void);

/* ---- interruptions ---- */
struct regs {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags;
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
void  frame_free(void *p);
u32   mem_total_kb(void);
u32   mem_free_frames(void);
u32   mem_total_frames(void);
void  mem_print_map(void);
void *kmalloc(size_t n);
void  kfree(void *p);
void  heap_stats(u32 *used, u32 *free_, u32 *blocks);

/* ---- système de fichiers en mémoire ---- */
void ramfs_init(void);
int  ramfs_write(const char *name, const char *data, size_t len, int append);
const char *ramfs_read(const char *name, size_t *len);
int  ramfs_remove(const char *name);
void ramfs_list(void);

/* ---- mémoire virtuelle ---- */
void paging_init(void);
int  paging_enabled(void);

/* ---- multitâche ---- */
enum { T_FREE, T_READY, T_SLEEP, T_DEAD };
struct task { int id; char name[16]; int state; u32 esp; u8 *stack; u32 wake; u32 cpu_ticks; };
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

/* ---- shell ---- */
void shell_run(void);

/* ---- divers ---- */
void cpu_vendor(char out[13]);
void cpu_brand(char out[49]);
void sys_reboot(void);
void sys_poweroff(void);

#endif
