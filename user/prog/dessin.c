/* dessin : petit logiciel de dessin à la souris (programme isolé, anneau 3) */
#include "../hermes_u.h"

#define W 480
#define H 360
#define BAR 28
static const u32 colors[] = { 0x1B1F27, 0xE5484D, 0xF5A524, 0xFFE060, 0x2F9E6F, 0x2F6FDE, 0x8E4EC6, 0xFFFFFF };
#define NCOL 8
static struct canvas cv;
static int sel = 1;

static void draw_bar(void) {
    canvas_fill(&cv, 0, 0, W, BAR, 0xD9DDE3);
    for (int i = 0; i < NCOL; i++) {
        int x = 6 + i * 34;
        canvas_fill(&cv, x - 2, 2, 30, 24, i == sel ? 0x000000 : 0xD9DDE3);
        canvas_fill(&cv, x, 4, 26, 20, colors[i]);
    }
    /* bouton « tout effacer » : corbeille stylisée */
    int x = W - 34;
    canvas_fill(&cv, x, 4, 28, 20, 0x4A5160);
    canvas_line(&cv, x + 8, 8, x + 20, 20, 0xFFFFFF, 2);
    canvas_line(&cv, x + 20, 8, x + 8, 20, 0xFFFFFF, 2);
}
static void clear(void) { canvas_fill(&cv, 0, BAR, W, H - BAR, 0xFFFFFF); draw_bar(); }

int main(void) {
    int win = win_create(W, H, "Dessin");
    if (win < 0) { printf("dessin : %s\n", strerror(win)); return 1; }
    cv.w = W; cv.h = H; cv.px = malloc(W * H * 4);
    if (!cv.px) return 1;
    clear();
    win_blit(win, &cv, 0, 0, W, H);
    int drawing = 0, lx = 0, ly = 0;
    for (;;) {
        struct event e;
        if (win_event(win, &e) != 1) { sleep(10); continue; }
        if (e.type == EV_CLOSE) return 0;
        if (e.type == EV_KEY && (e.key == 'e' || e.key == 'E')) { clear(); win_blit(win, &cv, 0, 0, W, H); continue; }
        if (e.type == EV_DOWN && e.y < BAR) {
            if (e.x >= W - 34) clear();
            else if ((e.x - 4) / 34 < NCOL) { sel = (e.x - 4) / 34; draw_bar(); }
            win_blit(win, &cv, 0, 0, W, H);
            continue;
        }
        if (e.type == EV_DOWN) { drawing = 1; lx = e.x; ly = e.y; }
        if (e.type == EV_UP) drawing = 0;
        if (drawing && (e.type == EV_DOWN || e.type == EV_MOVE)) {
            int y0 = ly < BAR + 3 ? BAR + 3 : ly, y1 = e.y < BAR + 3 ? BAR + 3 : e.y;
            int t = colors[sel] == 0xFFFFFF ? 16 : 5;            /* la gomme est plus large */
            canvas_line(&cv, lx, y0, e.x, y1, colors[sel], t);
            int x = (lx < e.x ? lx : e.x) - t, y = (y0 < y1 ? y0 : y1) - t;
            int w = (lx > e.x ? lx - e.x : e.x - lx) + 2 * t + 1, h = (y0 > y1 ? y0 - y1 : y1 - y0) + 2 * t + 1;
            if (y < BAR) { h -= BAR - y; y = BAR; }
            win_blit(win, &cv, x, y, w, h);
            lx = e.x; ly = e.y;
        }
    }
}
