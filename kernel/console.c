/* Hermès OS - console : écran VGA texte 80x25 + port série COM1 (miroir) */
#include "hermes.h"

#define VGA      ((volatile u16 *)0xB8000)
#define COLS     80
#define ROWS     25
#define COM1     0x3F8

static int row, col;
static u8  color = 0x07;

/* ---------------- port série ---------------- */
void serial_init(void) {
    outb(COM1 + 1, 0x00);   /* pas d'interruptions pendant la config */
    outb(COM1 + 3, 0x80);   /* DLAB */
    outb(COM1 + 0, 0x01);   /* 115200 bauds */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);   /* 8N1 */
    outb(COM1 + 2, 0xC7);   /* FIFO */
    outb(COM1 + 4, 0x0B);   /* RTS/DSR + OUT2 (IRQ) */
    outb(COM1 + 1, 0x01);   /* interruption « donnée reçue » */
}
void serial_putc(char c) {
    for (int i = 0; i < 100000 && !(inb(COM1 + 5) & 0x20); i++) ;
    outb(COM1, (u8)c);
}
int  serial_received(void) { return inb(COM1 + 5) & 1; }
char serial_read(void) { return (char)inb(COM1); }

/* ---------------- VGA ---------------- */
static void cursor_update(void) {
    u16 pos = (u16)(row * COLS + col);
    outb(0x3D4, 0x0F); outb(0x3D5, pos & 0xFF);
    outb(0x3D4, 0x0E); outb(0x3D5, pos >> 8);
}
static void scroll(void) {
    if (row < ROWS) return;
    for (int i = 0; i < (ROWS - 1) * COLS; i++) VGA[i] = VGA[i + COLS];
    for (int i = (ROWS - 1) * COLS; i < ROWS * COLS; i++) VGA[i] = (u16)(color << 8 | ' ');
    row = ROWS - 1;
}
static void vga_put(u8 ch) {
    switch (ch) {
    case '\n': col = 0; row++; break;
    case '\r': col = 0; break;
    case '\b': if (col > 0) col--; else if (row > 0) { row--; col = COLS - 1; }
               VGA[row * COLS + col] = (u16)(color << 8 | ' '); break;
    case '\t': col = (col + 8) & ~7; break;
    default:   VGA[row * COLS + col] = (u16)(color << 8 | ch); col++;
    }
    if (col >= COLS) { col = 0; row++; }
    scroll();
}

/* Conversion Unicode -> page de codes 437 (glyphes de la ROM VGA) */
static u8 to_cp437(u32 cp) {
    static const struct { u16 u; u8 c; } t[] = {
        {0xE9,0x82},{0xE8,0x8A},{0xEA,0x88},{0xEB,0x89},{0xE0,0x85},{0xE2,0x83},
        {0xE7,0x87},{0xF9,0x97},{0xFB,0x96},{0xF4,0x93},{0xEE,0x8C},{0xEF,0x8B},
        {0xC9,0x90},{0xFC,0x81},{0xF6,0x94},{0xE4,0x84},{0xC7,0x80},{0xB0,0xF8},
        {0xAB,0xAE},{0xBB,0xAF},{0xB2,0xFD},{0xB5,0xE6},{0xA7,0x15},{0xB7,0xFA},
        {0x2550,0xCD},{0x2551,0xBA},{0x2554,0xC9},{0x2557,0xBB},{0x255A,0xC8},{0x255D,0xBC},
        {0x2500,0xC4},{0x2502,0xB3},{0x250C,0xDA},{0x2510,0xBF},{0x2514,0xC0},{0x2518,0xD9},
        {0x2588,0xDB},{0x2591,0xB0},{0x2592,0xB1},{0x2593,0xB2},{0x25BA,0x10},{0x2022,0x07},
        {0x2192,0x1A},{0x2713,0xFB},{0x00C0,'A'},{0x00C8,'E'},{0x20AC,'E'},
    };
    if (cp < 0x80) return (u8)cp;
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) if (t[i].u == cp) return t[i].c;
    return '?';
}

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
    if (c == '\n') serial_putc('\r');
    if (c == '\b') { serial_putc('\b'); serial_putc(' '); serial_putc('\b'); }
    else serial_putc(c);
    vga_utf8((u8)c);
    cursor_update();
}
void console_write(const char *s) { while (*s) console_putc(*s++); }
void console_clear(void) {
    for (int i = 0; i < ROWS * COLS; i++) VGA[i] = (u16)(color << 8 | ' ');
    row = col = 0; cursor_update();
    serial_putc('\033'); serial_putc('['); serial_putc('2'); serial_putc('J');
    serial_putc('\033'); serial_putc('['); serial_putc('H');
}
void console_set_color(u8 fg, u8 bg) { color = (u8)((bg & 0x0F) << 4 | (fg & 0x0F)); }
void console_init(void) { console_clear(); }
