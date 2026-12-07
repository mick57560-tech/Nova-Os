/* Hermès OS - bibliothèque des programmes (espace utilisateur) */
#ifndef HERMES_U_H
#define HERMES_U_H

typedef unsigned char u8; typedef unsigned int u32; typedef int i32;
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
