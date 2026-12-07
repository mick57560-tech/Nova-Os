/* Hermès OS - bibliothèque des programmes : appels système (int 0x80) et utilitaires */
#include "hermes_u.h"

int syscall3(int n, u32 a, u32 b, u32 c) {
    int r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
void exit(int code) { syscall3(0, (u32)code, 0, 0); for (;;) ; }
int  write(int fd, const void *b, u32 n) { return syscall3(1, (u32)fd, (u32)b, n); }
int  read(int fd, void *b, u32 n)        { return syscall3(2, (u32)fd, (u32)b, n); }
int  open(const char *p, int f)          { return syscall3(3, (u32)p, (u32)f, 0); }
int  close(int fd)                       { return syscall3(4, (u32)fd, 0, 0); }
void sleep(u32 ms)                       { syscall3(5, ms, 0, 0); }
int  getpid(void)                        { return syscall3(6, 0, 0, 0); }
u32  uptime_ms(void)                     { return (u32)syscall3(7, 0, 0, 0); }
u32  time(void)                          { return (u32)syscall3(8, 0, 0, 0); }
void *sbrk(int incr)                     { return (void *)syscall3(9, (u32)incr, 0, 0); }
int  unlink(const char *p)               { return syscall3(10, (u32)p, 0, 0); }
int  mkdir(const char *p)                { return syscall3(11, (u32)p, 0, 0); }

int printf(const char *fmt, ...) {
    char buf[512]; va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    return write(1, buf, strlen(buf)) < 0 ? -1 : n;
}
int puts(const char *s) { write(1, s, strlen(s)); return write(1, "\n", 1); }

int readline(char *buf, u32 n) {
    int r = read(0, buf, n - 1);
    if (r < 0) return r;
    if (r > 0 && buf[r - 1] == '\n') r--;
    buf[r] = 0;
    return r;
}

/* Tas : allocation linéaire par agrandissement de la zone (sbrk) */
void *malloc(size_t n) {
    n = (n + 15) & ~15u;
    void *p = sbrk((int)n);
    return (int)p < 0 ? NULL : p;
}

const char *strerror(int e) {
    switch (e) {
    case -1: return "introuvable";          case -2: return "existe déjà";
    case -4: return "est un dossier";       case -6: return "disque plein";
    case -9: return "aucun disque monté";   case -14: return "adresse invalide";
    case -15: return "descripteur invalide"; case -17: return "mémoire insuffisante";
    }
    return "erreur";
}
