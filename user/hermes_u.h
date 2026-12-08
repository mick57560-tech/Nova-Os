/* Hermès OS - bibliothèque des programmes (espace utilisateur) */
#ifndef HERMES_U_H
#define HERMES_U_H

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int i32;
typedef unsigned long long u64; typedef unsigned int size_t;
#define NULL ((void *)0)
typedef __builtin_va_list va_list;
#define va_start(v, l) __builtin_va_start(v, l)
#define va_end(v)      __builtin_va_end(v)

/* drapeaux de open() */
#define O_READ   1
#define O_WRITE  2
#define O_CREATE 4
#define O_TRUNC  8
#define O_APPEND 16

/* appels système */
void exit(int code) __attribute__((noreturn));
int  write(int fd, const void *buf, u32 n);
int  read(int fd, void *buf, u32 n);
int  open(const char *path, int flags);
int  close(int fd);
void sleep(u32 ms);
int  getpid(void);
u32  uptime_ms(void);
u32  time(void);
void *sbrk(int incr);
int  unlink(const char *path);
int  mkdir(const char *path);
int  syscall3(int n, u32 a, u32 b, u32 c);

/* fenêtres graphiques */
enum { EV_DOWN = 1, EV_UP, EV_MOVE, EV_KEY, EV_CLOSE };
struct event { int type, x, y, key; };
struct canvas { u32 *px; int w, h; };
int  win_create(int w, int h, const char *title);         /* identifiant, ou < 0 */
int  win_blit(int win, const struct canvas *c, int x, int y, int w, int h);  /* envoie une zone */
int  win_event(int win, struct event *e);                   /* 1 = événement, 0 = rien */
void canvas_fill(struct canvas *c, int x, int y, int w, int h, u32 color);
void canvas_line(struct canvas *c, int x0, int y0, int x1, int y1, u32 color, int thick);
#define TRANSPARENT 0xFF000000u
void canvas_char(struct canvas *c, int x, int y, u8 cp437, u32 fg, u32 bg);   /* police système 8x16 */
int  canvas_text(struct canvas *c, int x, int y, const char *utf8, u32 fg, u32 bg);
u32  utf8_decode(const char **s);
u8   cp437_char(u32 unicode);                           /* caractère de la police */                        /* lit un caractère, avance le pointeur */

/* réseau (TCP) ; erreurs : voir net_error() */
int  resolve(const char *name, u32 *ip);                   /* nom ou « a.b.c.d » -> adresse */
int  tcp_connect(u32 ip, int port);                         /* identifiant de connexion, ou < 0 */
int  tcp_send(int s, const void *buf, u32 n);
int  tcp_recv(int s, void *buf, u32 n);                     /* 0 = fin de connexion */
int  tcp_close(int s);
const char *net_error(int e);

/* bibliothèque */
void  *memset(void *d, int c, size_t n);
void  *memcpy(void *d, const void *s, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
int    atoi(const char *s);
int    vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
int    snprintf(char *buf, size_t n, const char *fmt, ...);
int    printf(const char *fmt, ...);
int    puts(const char *s);
int    readline(char *buf, u32 n);         /* lit une ligne au clavier, sans « \n » */
void  *malloc(size_t n);
const char *strerror(int e);

#endif
