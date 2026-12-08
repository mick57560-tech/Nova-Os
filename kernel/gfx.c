/* Hermès OS - mode graphique 1024x768x32 (contrôleur Bochs/QEMU « VBE DISPI »)
 * Image composée dans un tampon en mémoire puis copiée vers l'écran
 * (mémoire vidéo linéaire), seulement pour les zones modifiées. */
#include "hermes.h"

#define DISPI_INDEX 0x1CE
#define DISPI_DATA  0x1CF

static u32 *lfb;
struct surface screen;                 /* tampon arrière (tout l'écran) */
int gfx_on;
static u32 lfb_phys, lfb_stride, lfb_rgb, from_uefi;

static void dispi(u16 idx, u16 val) { outw(DISPI_INDEX, idx); outw(DISPI_DATA, val); }
static u16  dispi_get(u16 idx) { outw(DISPI_INDEX, idx); return inw(DISPI_DATA); }

int gfx_init(int w, int h) {
    u16 id = dispi_get(0);
    if (id < 0xB0C0 || id > 0xB0C5) return -1;          /* pas de contrôleur compatible */
    int b, d, f;
    lfb_phys = 0xE0000000;
    if (pci_find(0x1234, 0x1111, &b, &d, &f)) lfb_phys = pci_read(b, d, f, 0x10) & ~0xFu;
    if (lfb_phys >= USER_BASE && lfb_phys < USER_END) return -2;
    u32 pages = (u32)(w * h * 4 + 4095) / 4096;
    screen.px = frames_alloc_contig(pages);
    if (!screen.px) return -3;
    screen.w = w; screen.h = h;
    paging_map_identity(lfb_phys, 16u << 20);           /* 16 Mio de mémoire vidéo */
    lfb_stride = (u32)w;
    return 0;
}

/* Écran déjà réglé par le micrologiciel UEFI : n'importe quelle carte graphique */
int gfx_init_fb(const struct bootinfo *bi) {
    if (!bi->fb || bi->width < 640 || bi->height < 480) return -1;
    if (bi->fb >= USER_BASE && bi->fb < USER_END) return -2;
    screen.px = frames_alloc_contig((bi->width * bi->height * 4 + 4095) / 4096);
    if (!screen.px) return -3;
    screen.w = (int)bi->width; screen.h = (int)bi->height;
    lfb_phys = bi->fb; lfb_stride = bi->pitch / 4; lfb_rgb = bi->format == 1; from_uefi = 1;
    paging_map_identity(lfb_phys, bi->pitch * bi->height);
    return 0;
}

/* Bascule réellement l'écran (après avoir recopié le texte affiché) */
void gfx_start(void) {
    if (from_uefi) { lfb = (u32 *)lfb_phys; gfx_on = 1; return; }
    dispi(4, 0);                                         /* désactive */
    dispi(1, (u16)screen.w); dispi(2, (u16)screen.h); dispi(3, 32);
    dispi(4, 0x01 | 0x40);                               /* active + mémoire linéaire */
    lfb = (u32 *)lfb_phys;
    gfx_on = 1;
}
u32 gfx_lfb(void) { return lfb_phys; }

/* ---------------- rectangles ---------------- */
int rect_clip(struct rect *r, const struct rect *c) {
    int x1 = r->x > c->x ? r->x : c->x, y1 = r->y > c->y ? r->y : c->y;
    int x2 = r->x + r->w < c->x + c->w ? r->x + r->w : c->x + c->w;
    int y2 = r->y + r->h < c->y + c->h ? r->y + r->h : c->y + c->h;
    r->x = x1; r->y = y1; r->w = x2 - x1; r->h = y2 - y1;
    return r->w > 0 && r->h > 0;
}
static int clip_to(const struct surface *s, const struct rect *clip, struct rect *r) {
    struct rect all = { 0, 0, s->w, s->h };
    if (!rect_clip(r, &all)) return 0;
    return clip ? rect_clip(r, clip) : 1;
}

/* ---------------- primitives ---------------- */
void gfx_fill(struct surface *s, const struct rect *clip, int x, int y, int w, int h, u32 c) {
    struct rect r = { x, y, w, h };
    if (!clip_to(s, clip, &r)) return;
    for (int j = 0; j < r.h; j++) {
        u32 *p = s->px + (r.y + j) * s->w + r.x;
        for (int i = 0; i < r.w; i++) p[i] = c;
    }
}

/* Copie une zone de src (coin sx,sy) vers dst en (dx,dy) */
void gfx_blit(struct surface *dst, const struct rect *clip, int dx, int dy,
              const struct surface *src, int sx, int sy, int w, int h) {
    struct rect r = { dx, dy, w, h };
    if (!clip_to(dst, clip, &r)) return;
    sx += r.x - dx; sy += r.y - dy;
    struct rect sr = { sx, sy, r.w, r.h }, sall = { 0, 0, src->w, src->h };
    if (!rect_clip(&sr, &sall)) return;
    r.x += sr.x - sx; r.y += sr.y - sy;
    for (int j = 0; j < sr.h; j++)
        memcpy(dst->px + (r.y + j) * dst->w + r.x, src->px + (sr.y + j) * src->w + sr.x, (u32)sr.w * 4);
}

extern u8 console_font[256 * 16];

/* Caractère 8x16 (page de codes 437) ; bg = GFX_TRANSPARENT pour ne pas peindre le fond */
void gfx_char(struct surface *s, const struct rect *clip, int x, int y, u8 ch, u32 fg, u32 bg, int scale) {
    const u8 *g = &console_font[ch * 16];
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 8; c++) {
            int on = g[r] & (0x80 >> c);
            if (!on && bg == GFX_TRANSPARENT) continue;
            if (scale == 1) {
                int px = x + c, py = y + r;
                if (px < 0 || py < 0 || px >= s->w || py >= s->h) continue;
                if (clip && (px < clip->x || py < clip->y || px >= clip->x + clip->w || py >= clip->y + clip->h)) continue;
                s->px[py * s->w + px] = on ? fg : bg;
            } else gfx_fill(s, clip, x + c * scale, y + r * scale, scale, scale, on ? fg : bg);
        }
}

/* Texte UTF-8 ; renvoie la largeur dessinée */
int gfx_text(struct surface *s, const struct rect *clip, int x, int y, const char *t, u32 fg, u32 bg, int scale) {
    int x0 = x;
    while (*t) {
        u8 b = (u8)*t++; u32 cp = b;
        if (b >= 0xC0) { int n = b >= 0xE0 ? 2 : 1; cp = b & (n == 2 ? 0x0F : 0x1F); while (n-- && (*t & 0xC0) == 0x80) cp = (cp << 6) | (*t++ & 0x3F); }
        gfx_char(s, clip, x, y, console_cp437(cp), fg, bg, scale);
        x += 8 * scale;
    }
    return x - x0;
}
int gfx_text_width(const char *t) { return utf8_len(t) * 8; }

void gfx_line(struct surface *s, const struct rect *clip, int x0, int y0, int x1, int y1, u32 c, int thick) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
        gfx_fill(s, clip, x0 - thick / 2, y0 - thick / 2, thick, thick, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* Envoie une zone du tampon arrière à l'écran */
void gfx_present(const struct rect *r0) {
    struct rect r = *r0, all = { 0, 0, screen.w, screen.h };
    if (!rect_clip(&r, &all)) return;
    for (int j = 0; j < r.h; j++) {
        u32 *dst = lfb + (u32)(r.y + j) * lfb_stride + (u32)r.x, *src = screen.px + (r.y + j) * screen.w + r.x;
        if (!lfb_rgb) memcpy(dst, src, (u32)r.w * 4);
        else for (int i = 0; i < r.w; i++) { u32 c = src[i]; dst[i] = (c & 0xFF00) | (c >> 16 & 0xFF) | (c & 0xFF) << 16; }
    }
}
