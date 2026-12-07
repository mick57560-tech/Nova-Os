/* Hermès OS - applications graphiques intégrées : horloge à aiguilles, moniteur système */
#include "hermes.h"

/* sin(i * 6°) x 1000, pour i = 0..59 (pas de virgule flottante dans le noyau) */
static const int sin60[60] = { 0, 105, 208, 309, 407, 500, 588, 669, 743, 809, 866, 914, 951, 978, 995, 1000, 995, 978, 951, 914, 866, 809, 743, 669, 588, 500, 407, 309, 208, 105, 0, -105, -208, -309, -407, -500, -588, -669, -743, -809, -866, -914, -951, -978, -995, -1000, -995, -978, -951, -914, -866, -809, -743, -669, -588, -500, -407, -309, -208, -105 };
static int sin6(int i) { return sin60[((i % 60) + 60) % 60]; }
static int cos6(int i) { return sin6(i + 15); }

static void circle(struct surface *s, int cx, int cy, int r, u32 c, int thick) {
    for (int t = 0; t < thick; t++) {
        int x = r - t, y = 0, err = 1 - x;
        while (x >= y) {
            int pts[8][2] = { {x,y},{y,x},{-y,x},{-x,y},{-x,-y},{-y,-x},{y,-x},{x,-y} };
            for (int k = 0; k < 8; k++) gfx_fill(s, NULL, cx + pts[k][0], cy + pts[k][1], 1, 1, c);
            y++;
            if (err < 0) err += 2 * y + 1; else { x--; err += 2 * (y - x) + 1; }
        }
    }
}
static void disc(struct surface *s, int cx, int cy, int r, u32 c) {
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r) gfx_fill(s, NULL, cx + x, cy + y, 1, 1, c);
}
static void hand(struct surface *s, int cx, int cy, int pos60, int len, u32 c, int thick) {
    gfx_line(s, NULL, cx, cy, cx + sin6(pos60) * len / 1000, cy - cos6(pos60) * len / 1000, c, thick);
}

static void app_horloge(void *a) {
    (void)a;
    int id = wm_create("Horloge", 220, 240, WK_KERNEL, task_current_id());
    if (id < 0) task_exit();
    struct surface *s = wm_surface(id);
    int cx = 110, cy = 110, R = 96;
    while (!wm_closed(id)) {
        struct rtc_time t; time_from_unix(time_unix(), &t);
        gfx_fill(s, NULL, 0, 0, s->w, s->h, 0xF4F1EA);
        disc(s, cx, cy, R, 0xFFFFFF);
        circle(s, cx, cy, R, 0x22303C, 4);
        for (int i = 0; i < 60; i++) {
            int r1 = i % 5 ? R - 10 : R - 18;
            gfx_line(s, NULL, cx + sin6(i) * r1 / 1000, cy - cos6(i) * r1 / 1000,
                     cx + sin6(i) * (R - 6) / 1000, cy - cos6(i) * (R - 6) / 1000, 0x22303C, i % 5 ? 1 : 3);
        }
        hand(s, cx, cy, (t.hour % 12) * 5 + t.min / 12, R - 45, 0x22303C, 6);
        hand(s, cx, cy, t.min, R - 22, 0x22303C, 4);
        hand(s, cx, cy, t.sec, R - 14, 0xD62828, 2);
        disc(s, cx, cy, 5, 0xD62828);
        char b[16]; snprintf(b, sizeof b, "%02d:%02d:%02d", t.hour, t.min, t.sec);
        gfx_text(s, NULL, cx - 32, 216, b, 0x22303C, GFX_TRANSPARENT, 1);
        wm_invalidate(id, 0, 0, s->w, s->h);
        for (int k = 0; k < 10 && !wm_closed(id); k++) sleep_ms(100);
    }
    wm_destroy(id);
    task_exit();
}

static void app_moniteur(void *a) {
    (void)a;
    int id = wm_create("Moniteur système", 380, 300, WK_KERNEL, task_current_id());
    if (id < 0) task_exit();
    struct surface *s = wm_surface(id);
    static int prev_pid[32]; static u32 prev_ticks[32];
    u32 t0 = timer_ticks();
    while (!wm_closed(id)) {
        for (int k = 0; k < 10 && !wm_closed(id); k++) sleep_ms(100);
        u32 t1 = timer_ticks(), dt = t1 - t0 ? t1 - t0 : 1; t0 = t1;
        struct task tl[32]; int n = task_list(tl, 32);
        gfx_fill(s, NULL, 0, 0, s->w, s->h, 0x1B1F27);
        gfx_text(s, NULL, 10, 8, "Processeur, sur la dernière seconde :", 0x9FB3C8, GFX_TRANSPARENT, 1);
        int y = 30;
        for (int i = 0; i < n && y < 220; i++) {
            u32 before = 0;
            for (int k = 0; k < 32; k++) if (prev_pid[k] == tl[i].id + 1) before = prev_ticks[k];
            u32 used = tl[i].cpu_ticks - before, pct = used * 100 / dt;
            if (pct > 100) pct = 100;
            char b[48]; snprintf(b, sizeof b, "%3d %-10s", tl[i].id, tl[i].name);
            gfx_text(s, NULL, 10, y, b, tl[i].user ? 0x8BE38B : 0xE6E9EF, GFX_TRANSPARENT, 1);
            gfx_fill(s, NULL, 130, y + 2, 200, 12, 0x2E3442);
            gfx_fill(s, NULL, 130, y + 2, (int)pct * 2, 12, pct > 70 ? 0xE5484D : 0x2F9E6F);
            snprintf(b, sizeof b, "%3u%%", pct);
            gfx_text(s, NULL, 336, y, b, 0xE6E9EF, GFX_TRANSPARENT, 1);
            y += 18;
        }
        for (int k = 0; k < 32; k++) { prev_pid[k] = k < n ? tl[k].id + 1 : 0; prev_ticks[k] = k < n ? tl[k].cpu_ticks : 0; }
        u32 total = mem_total_frames(), free_ = mem_free_frames(), used = total - free_;
        char b[64];
        snprintf(b, sizeof b, "Mémoire : %u / %u Mio", used / 256, total / 256);
        gfx_text(s, NULL, 10, 238, b, 0x9FB3C8, GFX_TRANSPARENT, 1);
        gfx_fill(s, NULL, 10, 258, 360, 14, 0x2E3442);
        gfx_fill(s, NULL, 10, 258, (int)(used * 360 / (total ? total : 1)), 14, 0x5A82FF);
        u32 up = timer_ticks() / timer_hz();
        snprintf(b, sizeof b, "Allumé depuis %uh %02um %02us, %d tâches", up / 3600, up / 60 % 60, up % 60, n);
        gfx_text(s, NULL, 10, 278, b, 0x9FB3C8, GFX_TRANSPARENT, 1);
        wm_invalidate(id, 0, 0, s->w, s->h);
    }
    wm_destroy(id);
    task_exit();
}

int apps_open(const char *name) {
    if (!gfx_on) return -1;
    if (!strcmp(name, "horloge"))  return task_create("app-horloge", app_horloge, NULL);
    if (!strcmp(name, "moniteur")) return task_create("app-moniteur", app_moniteur, NULL);
    return -2;
}
