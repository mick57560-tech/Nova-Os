/* Hermès OS - bibliothèque des programmes : appels système (int 0x80) et utilitaires */
#include "hermes_u.h"
#include "../kernel/cp437.h"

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
    case -18: return "pas d'écran graphique";
    }
    return "erreur";
}

/* ---- fenêtres ---- */
int win_create(int w, int h, const char *title) { return syscall3(12, (u32)w, (u32)h, (u32)title); }
int win_event(int win, struct event *e)          { return syscall3(14, (u32)win, (u32)e, 0); }

/* Envoie le rectangle (x,y,w,h) de la toile : on le recopie d'abord dans un tampon compact */
int win_blit(int win, const struct canvas *c, int x, int y, int w, int h) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > c->w) w = c->w - x;
    if (y + h > c->h) h = c->h - y;
    if (w <= 0 || h <= 0) return 0;
    static u32 *tmp; static int cap;
    if (cap < w * h) { tmp = malloc((size_t)(w * h * 4)); cap = tmp ? w * h : 0; if (!tmp) return -17; }
    for (int j = 0; j < h; j++) memcpy(tmp + j * w, c->px + (y + j) * c->w + x, (size_t)w * 4);
    struct { int x, y, w, h; u32 *px; } b = { x, y, w, h, tmp };
    return syscall3(13, (u32)win, (u32)&b, 0);
}

void canvas_fill(struct canvas *c, int x, int y, int w, int h, u32 color) {
    for (int j = y < 0 ? 0 : y; j < y + h && j < c->h; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < c->w; i++) c->px[j * c->w + i] = color;
}
void canvas_line(struct canvas *c, int x0, int y0, int x1, int y1, u32 color, int thick) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
        canvas_fill(c, x0 - thick / 2, y0 - thick / 2, thick, thick, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ---- texte : police demandée au noyau une fois ---- */
static u8 font[4096]; static int font_ok;
u32 utf8_decode(const char **s) {
    const u8 *p = (const u8 *)*s; u32 cp = *p++;
    if (cp >= 0xC0) {
        int n = cp >= 0xF0 ? 3 : cp >= 0xE0 ? 2 : 1;
        cp &= n == 3 ? 0x07 : n == 2 ? 0x0F : 0x1F;
        while (n-- && (*p & 0xC0) == 0x80) cp = (cp << 6) | (*p++ & 0x3F);
    }
    *s = (const char *)p;
    return cp;
}
void canvas_char(struct canvas *c, int x, int y, u8 ch, u32 fg, u32 bg) {
    if (!font_ok) { font_ok = syscall3(15, (u32)font, 0, 0) == 0 ? 1 : -1; }
    for (int r = 0; r < 16; r++) {
        if (y + r < 0 || y + r >= c->h) continue;
        u8 bits = font_ok > 0 ? font[ch * 16 + r] : (r > 2 && r < 13 && ch != ' ' ? 0x7E : 0);
        for (int i = 0; i < 8; i++) {
            if (x + i < 0 || x + i >= c->w) continue;
            if (bits & (0x80 >> i)) c->px[(y + r) * c->w + x + i] = fg;
            else if (bg != TRANSPARENT) c->px[(y + r) * c->w + x + i] = bg;
        }
    }
}
int canvas_text(struct canvas *c, int x, int y, const char *s, u32 fg, u32 bg) {
    int x0 = x;
    while (*s) { canvas_char(c, x, y, cp437_from_unicode(utf8_decode(&s)), fg, bg); x += 8; }
    return x - x0;
}
u8 cp437_char(u32 cp) { return cp437_from_unicode(cp); }

/* ---- réseau ---- */
int resolve(const char *name, u32 *ip)          { return syscall3(16, (u32)name, (u32)ip, 0); }
int tcp_connect(u32 ip, int port)               { return syscall3(17, ip, (u32)port, 0); }
int tcp_send(int s, const void *b, u32 n)       { return syscall3(18, (u32)s, (u32)b, n); }
int tcp_recv(int s, void *b, u32 n)             { return syscall3(19, (u32)s, (u32)b, n); }
int tcp_close(int s)                            { return syscall3(20, (u32)s, 0, 0); }
const char *net_error(int e) {
    switch (e) {
    case -101: return "délai dépassé";             case -102: return "machine injoignable";
    case -103: return "réseau non configuré";      case -104: return "nom invalide";
    case -106: return "le serveur DNS ne répond pas"; case -107: return "nom inconnu";
    case -108: return "connexion refusée";         case -109: return "connexion coupée";
    case -110: return "plus de connexion libre";   case -15: return "connexion invalide";
    }
    return strerror(e);
}
