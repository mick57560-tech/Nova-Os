/* Hermès OS - bibliothèque minimale (aucune libc) */
#include "hermes.h"

void *memset(void *d, int c, size_t n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) {
    u8 *a = d; const u8 *b = s;
    if (a < b) while (n--) *a++ = *b++;
    else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
int memcmp(const void *x, const void *y, size_t n) {
    const u8 *a = x, *b = y;
    for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
    return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
size_t strnlen(const char *s, size_t max) { size_t n = 0; while (n < max && s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (u8)*a - (u8)*b; }
int strncmp(const char *a, const char *b, size_t n) {
    for (; n; n--, a++, b++) { if (*a != *b) return (u8)*a - (u8)*b; if (!*a) return 0; }
    return 0;
}
char *strncpy(char *d, const char *s, size_t n) {
    size_t i = 0;
    for (; i < n && s[i]; i++) d[i] = s[i];
    for (; i < n; i++) d[i] = 0;
    return d;
}
char *strchr(const char *s, int c) { for (; *s; s++) if (*s == (char)c) return (char *)s; return c ? NULL : (char *)s; }
int atoi(const char *s) {
    int sign = 1, v = 0;
    while (*s == ' ') s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return v * sign;
}

/* Division 64 bits sans libgcc (décalage-soustraction) */
u64 udiv64(u64 n, u64 d, u64 *rem) {
    u64 q = 0, r = 0;
    if (d == 0) { if (rem) *rem = 0; return 0; }
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1);
        if (r >= d) { r -= d; q |= (u64)1 << i; }
    }
    if (rem) *rem = r;
    return q;
}
u64 __udivdi3(u64 n, u64 d) { return udiv64(n, d, NULL); }
u64 __umoddi3(u64 n, u64 d) { u64 r; udiv64(n, d, &r); return r; }

/* ---- vsnprintf : %d %i %u %x %X %p %s %c %% ; drapeaux 0, -, largeur, l/ll ---- */
struct out { char *buf; size_t n, pos; };
static void put(struct out *o, char c) { if (o->pos + 1 < o->n) o->buf[o->pos] = c; o->pos++; }

static void put_num(struct out *o, u64 v, int base, int upper, int neg, int width, int zero, int left) {
    char tmp[24]; int i = 0;
    const char *dig = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (v == 0) tmp[i++] = '0';
    while (v) { u64 r; v = udiv64(v, (u64)base, &r); tmp[i++] = dig[r]; }
    if (neg) tmp[i++] = '-';
    int pad = width - i;
    if (!left) while (pad-- > 0) put(o, zero ? '0' : ' ');
    while (i) put(o, tmp[--i]);
    if (left) while (pad-- > 0) put(o, ' ');
}

int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap) {
    struct out o = { buf, n, 0 };
    for (; *fmt; fmt++) {
        if (*fmt != '%') { put(&o, *fmt); continue; }
        fmt++;
        int zero = 0, left = 0, width = 0, lng = 0;
        while (*fmt == '0' || *fmt == '-') { if (*fmt == '0') zero = 1; else left = 1; fmt++; }
        if (*fmt == '*') { width = va_arg(ap, int); if (width < 0) width = 0; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        while (*fmt == 'l') { lng++; fmt++; }
        switch (*fmt) {
        case 'd': case 'i': {
            i64 v = lng >= 2 ? va_arg(ap, i64) : va_arg(ap, int);
            put_num(&o, v < 0 ? (u64)-v : (u64)v, 10, 0, v < 0, width, zero, left); break; }
        case 'u': { u64 v = lng >= 2 ? va_arg(ap, u64) : va_arg(ap, unsigned); put_num(&o, v, 10, 0, 0, width, zero, left); break; }
        case 'x': case 'X': { u64 v = lng >= 2 ? va_arg(ap, u64) : va_arg(ap, unsigned); put_num(&o, v, 16, *fmt == 'X', 0, width, zero, left); break; }
        case 'p': put(&o, '0'); put(&o, 'x'); put_num(&o, (u32)va_arg(ap, void *), 16, 0, 0, 8, 1, 0); break;
        case 'c': put(&o, (char)va_arg(ap, int)); break;
        case 's': {
            const char *s = va_arg(ap, const char *); if (!s) s = "(nul)";
            int len = (int)strlen(s), pad = width - len;
            if (!left) while (pad-- > 0) put(&o, ' ');
            while (*s) put(&o, *s++);
            if (left) while (pad-- > 0) put(&o, ' ');
            break; }
        case '%': put(&o, '%'); break;
        case 0: fmt--; break;
        default: put(&o, '%'); put(&o, *fmt);
        }
    }
    if (n) o.buf[o.pos < n ? o.pos : n - 1] = 0;
    return (int)o.pos;
}
int snprintf(char *buf, size_t n, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); int r = vsnprintf(buf, n, fmt, ap); va_end(ap); return r;
}
#ifndef USERLAND
void kprintf(const char *fmt, ...) {
    char buf[512]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    console_write(buf);
}
#endif
