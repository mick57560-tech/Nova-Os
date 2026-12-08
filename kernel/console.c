/* Hermès OS - console : écran VGA texte 80x25 + port série COM1 (miroir) */
#include "hermes.h"

static volatile u16 *VGA = (volatile u16 *)0xB8000;   /* mémoire texte, ou copie en mode graphique */
static u16 shadow[25 * 80];
static int graphic;                                     /* le terminal graphique dessine les lignes « sales » */
static volatile u32 dirty_rows, early_rows;
static void mark(u32 m) { dirty_rows |= m; early_rows |= m; }
static int cur_row_drawn;
u8 console_font[256 * 16];                              /* police 8x16 lue dans la carte VGA */
#define COLS     80
#define ROWS     25
#define COM1     0x3F8

static int row, col;
static int top;                 /* lignes réservées en haut (barre d'état) */
static u8  color = 0x07;

/* ---------------- port série ---------------- */
static int serial_ok;
void serial_init(void) {
    outb(COM1 + 1, 0x00);   /* pas d'interruptions pendant la config */
    outb(COM1 + 3, 0x80);   /* DLAB */
    outb(COM1 + 0, 0x01);   /* 115200 bauds */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);   /* 8N1 */
    outb(COM1 + 2, 0xC7);   /* FIFO */
    outb(COM1 + 4, 0x1E);   /* boucle locale : ce qu'on envoie doit revenir */
    outb(COM1, 0xAE);
    for (int i = 0; i < 1000 && !(inb(COM1 + 5) & 1); i++) ;
    serial_ok = inb(COM1 + 5) != 0xFF && inb(COM1) == 0xAE;   /* sinon : pas de port série (PC récent) */
    outb(COM1 + 4, 0x0B);   /* RTS/DSR + OUT2 (IRQ) */
    outb(COM1 + 1, 0x01);   /* interruption « donnée reçue » */
}
int serial_present(void) { return serial_ok; }
void serial_putc(char c) {
    if (!serial_ok) return;
    for (int i = 0; i < 100000 && !(inb(COM1 + 5) & 0x20); i++) ;
    outb(COM1, (u8)c);
}
int  serial_received(void) { return serial_ok && (inb(COM1 + 5) & 1); }
char serial_read(void) { return (char)inb(COM1); }

/* ---------------- VGA ---------------- */
static void cursor_update(void) {
    if (graphic) { mark((1u << row) | (1u << cur_row_drawn)); cur_row_drawn = row; return; }
    u16 pos = (u16)(row * COLS + col);
    outb(0x3D4, 0x0F); outb(0x3D5, pos & 0xFF);
    outb(0x3D4, 0x0E); outb(0x3D5, pos >> 8);
}
static void scroll(void) {
    if (row < ROWS) return;
    mark(~0u);
    for (int i = top * COLS; i < (ROWS - 1) * COLS; i++) VGA[i] = VGA[i + COLS];
    for (int i = (ROWS - 1) * COLS; i < ROWS * COLS; i++) VGA[i] = (u16)(color << 8 | ' ');
    row = ROWS - 1;
}
static void vga_put(u8 ch) {
    mark(1u << row);
    switch (ch) {
    case '\n': col = 0; row++; break;
    case '\r': col = 0; break;
    case '\b': if (col > 0) col--; else if (row > top) { row--; col = COLS - 1; }
               VGA[row * COLS + col] = (u16)(color << 8 | ' '); break;
    case '\t': col = (col + 8) & ~7; break;
    default:   VGA[row * COLS + col] = (u16)(color << 8 | ch); col++;
    }
    if (col >= COLS) { col = 0; row++; }
    scroll();
}

/* Conversion Unicode -> page de codes 437 (glyphes de la ROM VGA) */
#include "cp437.h"
u8 console_cp437(u32 cp);
#define to_cp437 console_cp437
u8 console_cp437(u32 cp) { return cp437_from_unicode(cp); }

/* Décodeur UTF-8 à états pour l'écran ; le port série reçoit les octets bruts */
static u32 utf_cp; static int utf_left;
static void vga_utf8(u8 b) {
    if (utf_left) {
        if ((b & 0xC0) == 0x80) { utf_cp = (utf_cp << 6) | (b & 0x3F); if (--utf_left == 0) vga_put(to_cp437(utf_cp)); return; }
        utf_left = 0;
    }
    if (b < 0x80) vga_put(b);
    else if ((b & 0xE0) == 0xC0) { utf_cp = b & 0x1F; utf_left = 1; }
    else if ((b & 0xF0) == 0xE0) { utf_cp = b & 0x0F; utf_left = 2; }
    else if ((b & 0xF8) == 0xF0) { utf_cp = b & 0x07; utf_left = 3; }
}

void console_putc(char c) {
    u32 f = irq_save();
    if (c == '\n') serial_putc('\r');
    if (c == '\b') { serial_putc('\b'); serial_putc(' '); serial_putc('\b'); }
    else serial_putc(c);
    vga_utf8((u8)c);
    cursor_update();
    irq_restore(f);
}
/* ---- console précoce (UEFI) : avant le bureau, on dessine le texte directement dans
 * l'écran fourni par le micrologiciel ; sur un vrai PC, on voit ainsi où le démarrage s'arrête ---- */
static const u32 early_rgb[16] = { 0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
                                   0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF };
static void early_flush(void) {
    struct bootinfo *bi = boot_uefi();
    if (!graphic || gfx_on || !bi || !bi->fb || !early_rows) return;
    u32 rows = early_rows; early_rows = 0;
    u32 stride = bi->pitch / 4;
    for (int r = 0; r < ROWS; r++) {
        if (!(rows & (1u << r))) continue;
        for (int c = 0; c < COLS; c++) {
            u16 v = shadow[r * COLS + c];
            u32 fg = early_rgb[(v >> 8) & 15], bg = early_rgb[(v >> 12) & 15];
            if (bi->format == 1) { fg = (fg & 0xFF00) | (fg >> 16) | (fg & 0xFF) << 16; bg = (bg & 0xFF00) | (bg >> 16) | (bg & 0xFF) << 16; }
            const u8 *g = &console_font[(v & 0xFF) * 16];
            for (int y = 0; y < 16; y++) {
                volatile u32 *px = (volatile u32 *)bi->fb + (u32)(r * 16 + y) * stride + (u32)c * 8;
                for (int x = 0; x < 8; x++) px[x] = (g[y] & (0x80 >> x)) ? fg : bg;
            }
        }
    }
}

void console_write(const char *s) { u32 f = irq_save(); while (*s) console_putc(*s++); early_flush(); irq_restore(f); }
/* Écrit directement à l'écran sans bouger le curseur (barre d'état) */
void console_put_at(int x, int y, const char *s, u8 attr) {
    u32 f = irq_save();
    for (; *s && x < COLS; s++) {
        u8 b = (u8)*s; u32 cp = b;
        if (b >= 0xC0) { int n = b >= 0xE0 ? 2 : 1; cp = b & (n == 2 ? 0x0F : 0x1F); while (n-- && (s[1] & 0xC0) == 0x80) cp = (cp << 6) | (*++s & 0x3F); }
        VGA[y * COLS + x++] = (u16)(attr << 8 | to_cp437(cp));
        mark(1u << y);
    }
    irq_restore(f);
}
void console_clear(void) {
    for (int i = top * COLS; i < ROWS * COLS; i++) VGA[i] = (u16)(color << 8 | ' ');
    mark(~0u);
    row = top; col = 0; cursor_update();
    serial_putc('\033'); serial_putc('['); serial_putc('2'); serial_putc('J');
    serial_putc('\033'); serial_putc('['); serial_putc('H');
}
void console_set_color(u8 fg, u8 bg) { color = (u8)((bg & 0x0F) << 4 | (fg & 0x0F)); }
/* ---- police VGA : ajoute « È » (case 0x9E) et « œ » (case 0x9F) ----
 * La police 8x16 vit dans le plan 2 de la mémoire VGA ; on la rend
 * accessible en 0xA0000, on la modifie, puis on rétablit le mode texte. */
static void font_access(int on) {
    if (on) {
        outw(0x3C4, 0x0402); outw(0x3C4, 0x0704);     /* écriture plan 2, adressage séquentiel */
        outw(0x3CE, 0x0204); outw(0x3CE, 0x0005); outw(0x3CE, 0x0406);  /* lecture plan 2, A0000 */
    } else {
        outw(0x3C4, 0x0302); outw(0x3C4, 0x0304);
        outw(0x3CE, 0x0004); outw(0x3CE, 0x1005); outw(0x3CE, 0x0E06);  /* retour au mode texte */
    }
}
static u8 mirror(u8 b) { u8 r = 0; for (int i = 0; i < 8; i++) if (b & (1 << i)) r |= (u8)(0x80 >> i); return r; }
static void font_patch(void) {
    volatile u8 *font = (volatile u8 *)0xA0000;      /* 32 octets par caractère */
    u8 E[16], Eacute[16], o[16], g[16];
    font_access(1);
    for (int r = 0; r < 16; r++) { E[r] = font['E' * 32 + r]; Eacute[r] = font[0x90 * 32 + r]; o[r] = font['o' * 32 + r]; }
    /* È = É dont seul l'accent (lignes au-dessus de la première ligne vide) est
     * retourné horizontalement : l'accent aigu devient grave, le corps abaissé est gardé */
    int acc = -1;
    for (int r = 1; r < 8; r++) if (!Eacute[r] && Eacute[r - 1]) { acc = r; break; }
    for (int r = 0; r < 16; r++) g[r] = acc < 0 ? E[r] : r < acc ? mirror(Eacute[r]) : Eacute[r];
    for (int r = 0; r < 16; r++) font[0x9E * 32 + r] = g[r];
    /* œ : dessin sur 7 lignes, aligné sur la hauteur du « o » de la police */
    static const u8 oe[7] = { 0x6C, 0x92, 0x92, 0x9E, 0x90, 0x92, 0x6C };
    int top = 0; while (top < 16 && !o[top]) top++;
    if (top > 9) top = 7;
    for (int r = 0; r < 16; r++) font[0x9F * 32 + r] = (r >= top && r < top + 7) ? oe[r - top] : 0;
    for (int c = 0; c < 256; c++) for (int r = 0; r < 16; r++) console_font[c * 16 + r] = font[c * 32 + r];
    font_access(0);
}
void console_init(void) { font_patch(); console_clear(); }

/* UEFI : pas de mode texte VGA ni de police à lire ; on écrit dans la copie,
 * que le terminal graphique dessinera avec la police intégrée */
extern const u8 builtin_font[256 * 16];
void console_init_uefi(void) {
    for (int i = 0; i < 256 * 16; i++) console_font[i] = builtin_font[i];
    VGA = shadow; graphic = 1;
    console_clear();
    dirty_rows = ~0u;
}
void console_reserve_top(int n, u8 attr) {
    u32 f = irq_save();
    for (int i = top * COLS; i < n * COLS; i++) VGA[i] = (u16)(attr << 8 | ' ');
    mark(~0u);
    top = n; if (row < top) { row = top; col = 0; }
    cursor_update();
    irq_restore(f);
}

/* ---- terminal graphique : la console écrit dans une copie que l'on redessine ---- */
void console_go_graphic(void) {
    if (graphic) return;                                 /* déjà (démarrage UEFI) */
    u32 f = irq_save();
    for (int i = 0; i < ROWS * COLS; i++) shadow[i] = VGA[i];
    VGA = shadow; graphic = 1; dirty_rows = ~0u;
    irq_restore(f);
}
const u16 *console_cells(void) { return shadow; }
u32  console_take_dirty(void) { u32 f = irq_save(); u32 d = dirty_rows; dirty_rows = 0; irq_restore(f); return d; }
void console_cursor(int *r, int *c) { *r = row; *c = col; }
int utf8_len(const char *s) { int n = 0; for (; *s; s++) if (((u8)*s & 0xC0) != 0x80) n++; return n; }
