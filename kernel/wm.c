/* Hermès OS - gestionnaire de fenêtres et bureau
 *
 * Une tâche noyau « bureau » lit la souris, déplace les fenêtres, redessine
 * le terminal et compose l'image : fond, fenêtres (de la plus basse à la plus
 * haute), barre du haut, curseur. Seule la zone modifiée est recomposée puis
 * copiée à l'écran. Chaque fenêtre possède sa propre image (surface) que son
 * propriétaire (tâche noyau ou programme isolé) dessine. */
#include "hermes.h"

#define MAXWIN    16
#define TITLE_H   24
#define TOPBAR_H  28
#define QLEN      64

struct window {
    int used, id, kind, owner;
    int x, y, w, h;                     /* x,y : coin du cadre ; w,h : contenu */
    char title[40];
    struct surface s; u32 pages;
    volatile int closed;
    struct gfx_event q[QLEN]; volatile u32 qh, qt;
};

static struct window wins[MAXWIN];
static int order[MAXWIN], norder;      /* indices, du fond vers le dessus */
static int focus = -1, term = -1;
static int mx, my, mbtn, drag = -1, drag_dx, drag_dy, press_in = -1;
#define NDIRTY 8
static struct rect dirty[NDIRTY]; static volatile int ndirty;
static int next_id = 1;
static char clock_str[16];

static const u32 vga_rgb[16] = {
    0x101418, 0x1E3FAA, 0x18A848, 0x20A8A8, 0xC03030, 0xA040B0, 0xB87020, 0xC8CCD2,
    0x606870, 0x5A82FF, 0x5AE878, 0x5AE8E8, 0xFF6060, 0xFF70FF, 0xFFE060, 0xFFFFFF };

/* ---------------- zones à redessiner ---------------- */
/* Liste de zones séparées : on ne fusionne que les zones qui se touchent,
 * pour éviter de redessiner un énorme rectangle (ex. horloge + une fenêtre) */
static void merge_into(struct rect *d, const struct rect *r) {
    int x2 = d->x + d->w > r->x + r->w ? d->x + d->w : r->x + r->w;
    int y2 = d->y + d->h > r->y + r->h ? d->y + d->h : r->y + r->h;
    if (r->x < d->x) d->x = r->x;
    if (r->y < d->y) d->y = r->y;
    d->w = x2 - d->x; d->h = y2 - d->y;
}
static int touch(const struct rect *a, const struct rect *b) {
    return a->x <= b->x + b->w && b->x <= a->x + a->w && a->y <= b->y + b->h && b->y <= a->y + a->h;
}
static void dirty_add(int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) return;
    struct rect r = { x, y, w, h };
    u32 f = irq_save();
    for (int i = 0; i < ndirty; i++) if (touch(&dirty[i], &r)) { merge_into(&dirty[i], &r); irq_restore(f); return; }
    if (ndirty < NDIRTY) dirty[ndirty++] = r;
    else merge_into(&dirty[NDIRTY - 1], &r);              /* liste pleine : on agrandit la dernière */
    irq_restore(f);
}
static void outer(const struct window *w, struct rect *r) { r->x = w->x; r->y = w->y; r->w = w->w + 2; r->h = w->h + TITLE_H + 1; }
static void dirty_win(int i) { struct rect r; outer(&wins[i], &r); dirty_add(r.x, r.y, r.w, r.h); }

static int find(int id) { for (int i = 0; i < MAXWIN; i++) if (wins[i].used && wins[i].id == id) return i; return -1; }

static void raise_win(int i) {
    u32 f = irq_save();
    int k = 0;
    for (int j = 0; j < norder; j++) if (order[j] != i) order[k++] = order[j];
    order[k++] = i; norder = k;
    int old = focus; focus = i;
    irq_restore(f);
    if (old >= 0 && old != i && wins[old].used) dirty_win(old);
    dirty_win(i);
}

/* ---------------- création / destruction ---------------- */
int wm_create(const char *title, int w, int h, int kind, int owner) {
    if (!gfx_on || w < 32 || h < 16 || w > 900 || h > 680) return -1;
    u32 pages = (u32)(w * h * 4 + 4095) / 4096;
    u32 *px = frames_alloc_contig(pages);
    if (!px) return -1;
    u32 f = irq_save();
    int i = -1;
    for (int k = 0; k < MAXWIN; k++) if (!wins[k].used) { i = k; break; }
    if (i < 0) { irq_restore(f); frames_free_contig(px, pages); return -1; }
    struct window *win = &wins[i];
    memset(win, 0, sizeof *win);
    win->id = next_id++; win->kind = kind; win->owner = owner;
    win->w = w; win->h = h;
    static int cascade;
    win->x = 120 + (cascade % 8) * 36; win->y = TOPBAR_H + 40 + (cascade % 8) * 30; cascade++;
    if (win->x + w + 2 > screen.w) win->x = screen.w - w - 2;
    if (win->y + h + TITLE_H > screen.h) win->y = TOPBAR_H;
    strncpy(win->title, title, sizeof win->title - 1);
    win->s.px = px; win->s.w = w; win->s.h = h; win->pages = pages;
    win->used = 1;
    irq_restore(f);
    gfx_fill(&win->s, NULL, 0, 0, w, h, 0xFFFFFF);
    raise_win(i);
    return win->id;
}

void wm_destroy(int id) {
    int i = find(id);
    if (i < 0) return;
    u32 f = irq_save();
    dirty_win(i);
    struct window *w = &wins[i];
    w->used = 0;
    int k = 0;
    for (int j = 0; j < norder; j++) if (order[j] != i) order[k++] = order[j];
    norder = k;
    if (focus == i) focus = norder ? order[norder - 1] : -1;
    if (drag == i) drag = -1;
    if (press_in == i) press_in = -1;
    irq_restore(f);
    frames_free_contig(w->s.px, w->pages);
    if (focus >= 0) dirty_win(focus);
}

void wm_destroy_owned(int pid) {
    for (int i = 0; i < MAXWIN; i++) if (wins[i].used && wins[i].kind == WK_USER && wins[i].owner == pid) wm_destroy(wins[i].id);
}

struct surface *wm_surface(int id) { int i = find(id); return i < 0 ? NULL : &wins[i].s; }
int wm_closed(int id) { int i = find(id); return i < 0 || wins[i].closed; }
int wm_owner(int id) { int i = find(id); return i < 0 ? -1 : wins[i].owner; }

void wm_invalidate(int id, int x, int y, int w, int h) {
    int i = find(id);
    if (i < 0) return;
    struct rect r = { x, y, w, h }, all = { 0, 0, wins[i].w, wins[i].h };
    if (!rect_clip(&r, &all)) return;
    dirty_add(wins[i].x + 1 + r.x, wins[i].y + TITLE_H + r.y, r.w, r.h);
}

static void push_event(int i, int type, int x, int y, int key) {
    struct window *w = &wins[i];
    u32 n = (w->qh + 1) % QLEN;
    if (n == w->qt) return;                              /* file pleine : on perd l'événement */
    w->q[w->qh].type = type; w->q[w->qh].x = x; w->q[w->qh].y = y; w->q[w->qh].key = key;
    w->qh = n;
}
int wm_event_poll(int id, struct gfx_event *e) {
    int i = find(id);
    if (i < 0) return -1;
    u32 f = irq_save();
    struct window *w = &wins[i];
    if (w->qh == w->qt) { irq_restore(f); return 0; }
    *e = w->q[w->qt]; w->qt = (w->qt + 1) % QLEN;
    irq_restore(f);
    return 1;
}

/* Clavier : va à la fenêtre au premier plan si c'est un programme graphique */
int wm_key(const char *s) {
    if (!gfx_on || focus < 0 || wins[focus].kind != WK_USER) return 0;
    while (*s) push_event(focus, EV_KEY, 0, 0, (u8)*s++);
    return 1;
}

/* ---------------- barre du haut ---------------- */
static const char *bar_items[] = { "Terminal", "Horloge", "Moniteur", "Dessin", "Fractale" };
#define NBAR (int)(sizeof bar_items / sizeof bar_items[0])
static int bar_x(int k) { int x = 132; for (int j = 0; j < k; j++) x += gfx_text_width(bar_items[j]) + 22; return x; }

static void launch(int k) {
    if (k == 0) { if (term >= 0) raise_win(term); return; }
    if (k == 1) { apps_open("horloge"); return; }
    if (k == 2) { apps_open("moniteur"); return; }
    char *argv[1]; char name[16];
    strncpy(name, k == 3 ? "dessin" : "fractale", sizeof name);
    argv[0] = name;
    char path[32]; snprintf(path, sizeof path, "/bin/%s", name);
    int r = process_spawn(path, 1, argv);
    if (r < 0) kprintf("bureau : %s : %s\n", path, proc_strerror(r));
}

static void draw_topbar(const struct rect *clip) {
    gfx_fill(&screen, clip, 0, 0, screen.w, TOPBAR_H, 0x161A22);
    gfx_fill(&screen, clip, 0, TOPBAR_H - 1, screen.w, 1, 0x2E3442);
    gfx_text(&screen, clip, 12, 6, "Hermès OS", 0xFFD166, GFX_TRANSPARENT, 1);
    for (int k = 0; k < NBAR; k++) {
        int x = bar_x(k), w = gfx_text_width(bar_items[k]) + 14;
        gfx_fill(&screen, clip, x, 4, w, TOPBAR_H - 9, 0x262C38);
        gfx_text(&screen, clip, x + 7, 6, bar_items[k], 0xE6E9EF, GFX_TRANSPARENT, 1);
    }
    gfx_text(&screen, clip, screen.w - 8 * 9 - 12, 6, clock_str, 0xE6E9EF, GFX_TRANSPARENT, 1);
}

/* ---------------- composition ---------------- */
static const char *arrow[19] = {
    "X", "XX", "X.X", "X..X", "X...X", "X....X", "X.....X", "X......X", "X.......X", "X........X",
    "X.........X", "X......XXXX", "X...X..X", "X..XX..X", "X.X  X..X", "XX   X..X", "X     X..X", "      X..X", "       XX" };

static void draw_window(int i, const struct rect *clip) {
    struct window *w = &wins[i];
    int active = i == focus;
    u32 title_bg = active ? 0x2F6FDE : 0x4A5160, border = active ? 0x1D4FB0 : 0x353B47;
    gfx_fill(&screen, clip, w->x, w->y, w->w + 2, TITLE_H, title_bg);
    gfx_fill(&screen, clip, w->x, w->y + TITLE_H, 1, w->h + 1, border);
    gfx_fill(&screen, clip, w->x + w->w + 1, w->y + TITLE_H, 1, w->h + 1, border);
    gfx_fill(&screen, clip, w->x, w->y + TITLE_H + w->h, w->w + 2, 1, border);
    gfx_text(&screen, clip, w->x + 10, w->y + 4, w->title, 0xFFFFFF, GFX_TRANSPARENT, 1);
    if (w->kind != WK_TERM) {                            /* bouton de fermeture */
        int cx = w->x + w->w + 2 - 22, cy = w->y + 4;
        gfx_fill(&screen, clip, cx, cy, 16, 16, active ? 0xE5484D : 0x7A3A3D);
        gfx_line(&screen, clip, cx + 4, cy + 4, cx + 11, cy + 11, 0xFFFFFF, 2);
        gfx_line(&screen, clip, cx + 11, cy + 4, cx + 4, cy + 11, 0xFFFFFF, 2);
    }
    gfx_blit(&screen, clip, w->x + 1, w->y + TITLE_H, &w->s, 0, 0, w->w, w->h);
}

static void render(struct rect r) {
    struct rect all = { 0, 0, screen.w, screen.h };
    if (!rect_clip(&r, &all)) return;
    for (int y = r.y; y < r.y + r.h; y++) {              /* fond : dégradé vertical */
        u32 t = (u32)y * 256 / (u32)screen.h;
        u32 c = ((0x0F + (0x2C - 0x0F) * t / 256) << 16) | ((0x20 + (0x53 - 0x20) * t / 256) << 8) | (0x27 + (0x64 - 0x27) * t / 256);
        gfx_fill(&screen, &r, r.x, y, r.w, 1, c);
    }
    int lw = gfx_text_width("Hermès OS") * 6;
    gfx_text(&screen, &r, (screen.w - lw) / 2, screen.h - 190, "Hermès OS", 0x3F7896, GFX_TRANSPARENT, 6);
    gfx_text(&screen, &r, (screen.w - gfx_text_width("un système écrit de zéro") * 2) / 2, screen.h - 80,
             "un système écrit de zéro", 0x3F7896, GFX_TRANSPARENT, 2);
    int ord[MAXWIN], n;
    u32 f = irq_save(); n = norder; memcpy(ord, order, sizeof ord); irq_restore(f);
    for (int k = 0; k < n; k++) {
        struct rect o; outer(&wins[ord[k]], &o);
        if (wins[ord[k]].used && rect_clip(&o, &r)) draw_window(ord[k], &r);
    }
    if (r.y < TOPBAR_H) draw_topbar(&r);
    for (int j = 0; j < 19; j++)                         /* curseur */
        for (int i = 0; arrow[j][i]; i++)
            if (arrow[j][i] != ' ') gfx_fill(&screen, &r, mx + i, my + j, 1, 1, arrow[j][i] == 'X' ? 0x000000 : 0xFFFFFF);
    gfx_present(&r);
}

static void flush(void) {
    struct rect list[NDIRTY]; int n;
    u32 f = irq_save();
    n = ndirty; memcpy(list, dirty, sizeof list); ndirty = 0;
    irq_restore(f);
    for (int i = 0; i < n; i++) render(list[i]);
}

/* ---------------- terminal ---------------- */
static void render_terminal(u32 rows) {
    if (term < 0) return;
    struct surface *s = &wins[term].s;
    const u16 *cells = console_cells();
    int cr, cc; console_cursor(&cr, &cc);
    for (int r = 0; r < 25; r++) {
        if (!(rows & (1u << r))) continue;
        for (int c = 0; c < 80; c++) {
            u16 v = cells[r * 80 + c];
            gfx_char(s, NULL, c * 8, r * 16, (u8)v, vga_rgb[(v >> 8) & 15], vga_rgb[(v >> 12) & 15], 1);
        }
        if (r == cr && cc < 80) gfx_fill(s, NULL, cc * 8, r * 16 + 13, 8, 2, 0xFFFFFF);
        wm_invalidate(wins[term].id, 0, r * 16, 640, 16);
    }
}

/* Panique : on dessine le terminal tout de suite, sans la tâche bureau */
void wm_emergency(void) {
    if (!gfx_on || term < 0) return;
    render_terminal(~0u);
    raise_win(term);
    struct rect r; outer(&wins[term], &r);
    ndirty = 0;
    render(r);
}

/* ---------------- souris ---------------- */
static int hit(int x, int y) {
    for (int k = norder - 1; k >= 0; k--) {
        struct rect o; outer(&wins[order[k]], &o);
        if (x >= o.x && y >= o.y && x < o.x + o.w && y < o.y + o.h) return order[k];
    }
    return -1;
}

static void handle_mouse(const struct mouse_ev *e) {
    int ox = mx, oy = my, was = mbtn;
    mx += e->dx; my += e->dy;
    if (mx < 0) mx = 0;
    if (my < 0) my = 0;
    if (mx > screen.w - 1) mx = screen.w - 1;
    if (my > screen.h - 1) my = screen.h - 1;
    mbtn = e->buttons;
    dirty_add(ox, oy, 12, 20); dirty_add(mx, my, 12, 20);
    int down = (mbtn & 1) && !(was & 1), up = !(mbtn & 1) && (was & 1);

    if (drag >= 0 && (mbtn & 1)) {                       /* déplacement d'une fenêtre */
        struct window *w = &wins[drag];
        dirty_win(drag);
        w->x = mx - drag_dx; w->y = my - drag_dy;
        if (w->y < TOPBAR_H) w->y = TOPBAR_H;
        if (w->y > screen.h - TITLE_H) w->y = screen.h - TITLE_H;
        if (w->x < 40 - (w->w + 2)) w->x = 40 - (w->w + 2);
        if (w->x > screen.w - 40) w->x = screen.w - 40;
        dirty_win(drag);
    }
    if (down) {
        if (my < TOPBAR_H) {
            for (int k = 0; k < NBAR; k++) if (mx >= bar_x(k) && mx < bar_x(k) + gfx_text_width(bar_items[k]) + 14) launch(k);
            return;
        }
        int i = hit(mx, my);
        if (i < 0) return;
        raise_win(i);
        struct window *w = &wins[i];
        if (my < w->y + TITLE_H) {
            if (w->kind != WK_TERM && mx >= w->x + w->w + 2 - 22 && mx < w->x + w->w + 2 - 6) {
                w->closed = 1;                           /* fermeture */
                if (w->kind == WK_USER) { push_event(i, EV_CLOSE, 0, 0, 0); task_kill(w->owner); }
            } else { drag = i; drag_dx = mx - w->x; drag_dy = my - w->y; }
        } else { press_in = i; push_event(i, EV_DOWN, mx - w->x - 1, my - w->y - TITLE_H, 1); }
    } else if (up) {
        if (press_in >= 0 && wins[press_in].used) { struct window *w = &wins[press_in]; push_event(press_in, EV_UP, mx - w->x - 1, my - w->y - TITLE_H, 0); }
        drag = -1; press_in = -1;
    } else if ((e->dx || e->dy) && press_in >= 0 && wins[press_in].used) {
        struct window *w = &wins[press_in];
        push_event(press_in, EV_MOVE, mx - w->x - 1, my - w->y - TITLE_H, mbtn & 1);
    }
}

/* Simulation (tests, et commande « souris ») : position absolue + boutons */
void wm_mouse_set(int x, int y, int buttons) {
    struct mouse_ev e = { x - mx, y - my, buttons };
    handle_mouse(&e);
}

static void bureau(void *a) {
    (void)a;
    u32 last = 0;
    for (;;) {
        struct mouse_ev e;
        while (mouse_poll(&e)) handle_mouse(&e);
        u32 rows = console_take_dirty();
        if (rows) render_terminal(rows);
        u32 now = time_unix();
        if (now != last) {
            last = now; struct rtc_time t; time_from_unix(now, &t);
            snprintf(clock_str, sizeof clock_str, "%02d:%02d:%02d", t.hour, t.min, t.sec);
            dirty_add(screen.w - 130, 0, 130, TOPBAR_H);
        }
        flush();
        sleep_ms(15);
    }
}

void wm_init(void) {
    mx = screen.w / 2; my = screen.h / 2;
    term = find(wm_create("Terminal - shell Hermès", 640, 400, WK_TERM, 0));
    if (term >= 0) { wins[term].x = 24; wins[term].y = TOPBAR_H + 16; }
    dirty_add(0, 0, screen.w, screen.h);
    task_create("bureau", bureau, NULL);
}

void wm_list(void) {
    kprintf("  ID  TITRE                          X    Y    L    H  PROPRIÉTAIRE\n");
    for (int k = norder - 1; k >= 0; k--) {
        struct window *w = &wins[order[k]];
        kprintf("  %2d  %-28s %4d %4d %4d %4d  %s %d%s\n", w->id, w->title, w->x, w->y, w->w, w->h,
                w->kind == WK_USER ? "programme" : "noyau", w->owner, order[k] == focus ? "  [actif]" : "");
    }
    kprintf("%d fenêtre(s), souris en %d,%d\n", norder, mx, my);
}
