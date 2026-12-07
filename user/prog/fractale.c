/* fractale : ensemble de Mandelbrot en virgule fixe (pas de flottants) ; clic = zoom x2, « r » = retour */
#include "../hermes_u.h"

#define W 400
#define H 300
#define FP 24                                       /* nombres en 8.24 */
typedef long long i64;
static struct canvas cv;

static u32 color(int it, int max) {
    if (it >= max) return 0x0B0B14;
    int t = it * 255 / max;
    int r = t < 128 ? t * 2 : 255, g = t < 64 ? 0 : t < 192 ? (t - 64) * 2 : 255, b = t < 128 ? 128 + t : 255 - (t - 128);
    return (u32)(r << 16 | g << 8 | b);
}

/* rend la vue centrée en (cx, cy) avec un pas « step » par pixel ; 0 si interrompu */
static int render(int win, i64 cx, i64 cy, i64 step, int maxit) {
    for (int y = 0; y < H; y++) {
        i64 ci = cy + (i64)(y - H / 2) * step;
        for (int x = 0; x < W; x++) {
            i64 cr = cx + (i64)(x - W / 2) * step, zr = 0, zi = 0;
            int it = 0;
            while (it < maxit) {
                i64 zr2 = (zr * zr) >> FP, zi2 = (zi * zi) >> FP;
                if (zr2 + zi2 > (4LL << FP)) break;
                zi = ((zr * zi) >> (FP - 1)) + ci;
                zr = zr2 - zi2 + cr;
                it++;
            }
            cv.px[y * W + x] = color(it, maxit);
        }
        if (y % 6 == 5 || y == H - 1) win_blit(win, &cv, 0, y - y % 6, W, y % 6 + 1);
        struct event e;
        if (win_event(win, &e) == 1 && e.type == EV_CLOSE) return 0;
    }
    return 1;
}

int main(void) {
    int win = win_create(W, H, "Fractale de Mandelbrot");
    if (win < 0) { printf("fractale : %s\n", strerror(win)); return 1; }
    cv.w = W; cv.h = H; cv.px = malloc(W * H * 4);
    i64 cx = -(1LL << FP) / 2 - (1LL << FP) / 4, cy = 0, step = (3LL << FP) / W;
    int maxit = 48;
    u32 t0 = uptime_ms();
    if (!render(win, cx, cy, step, maxit)) return 0;
    printf("fractale : image calculée en %u ms\n", uptime_ms() - t0);
    for (;;) {
        struct event e;
        if (win_event(win, &e) != 1) { sleep(20); continue; }
        if (e.type == EV_CLOSE) return 0;
        if (e.type == EV_DOWN) {
            cx += (i64)(e.x - W / 2) * step; cy += (i64)(e.y - H / 2) * step;
            step /= 2; if (step < 1) step = 1;
            maxit += 16;
        } else if (e.type == EV_KEY && e.key == 'r') {
            cx = -(1LL << FP) / 2 - (1LL << FP) / 4; cy = 0; step = (3LL << FP) / W; maxit = 48;
        } else continue;
        if (!render(win, cx, cy, step, maxit)) return 0;
    }
}
