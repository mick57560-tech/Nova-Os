/* editeur [fichier] : éditeur de texte dans une fenêtre (programme isolé)
 *
 * Flèches : déplacer   Entrée / Retour arrière : couper / effacer   clic : placer le curseur
 * Ctrl+S : enregistrer   Ctrl+Q : quitter (deux fois si le texte n'est pas enregistré)
 * Le texte est en UTF-8 ; le curseur avance d'un caractère, pas d'un octet. */
#include "../hermes_u.h"

#define COLS 80
#define ROWS 24                                      /* + 1 ligne d'état */
#define W (COLS * 8)
#define H ((ROWS + 1) * 16)
#define MAX 65536

static char text[MAX];
static int len, cur, top, modified, quit_armed;
static char path[128], status[96];
static struct canvas cv;
static int win;

#define BG   0xFDFBF7
#define FG   0x1B1F27
#define BAR  0x2F6FDE

static int is_cont(int i) { return i < len && ((u8)text[i] & 0xC0) == 0x80; }
static int next_char(int i) { if (i < len) { i++; while (is_cont(i)) i++; } return i; }
static int prev_char(int i) { if (i > 0) { i--; while (i > 0 && is_cont(i)) i--; } return i; }
static int line_start(int i) { while (i > 0 && text[i - 1] != '\n') i--; return i; }
static int line_end(int i) { while (i < len && text[i] != '\n') i++; return i; }
static int column(int i) { int c = 0; for (int p = line_start(i); p < i; p = next_char(p)) c++; return c; }
static int line_no(int i) { int n = 0; for (int p = 0; p < i; p++) if (text[p] == '\n') n++; return n; }
static int nth_line(int n) { int p = 0; while (n > 0 && p < len) { if (text[p++] == '\n') n--; } return p; }
static int at_column(int ls, int col) { int p = ls, le = line_end(ls); while (col-- > 0 && p < le) p = next_char(p); return p; }

static void insert(const char *s, int n) {
    if (len + n >= MAX) { snprintf(status, sizeof status, "Texte trop long (64 Kio max)"); return; }
    for (int i = len - 1; i >= cur; i--) text[i + n] = text[i];
    memcpy(text + cur, s, (size_t)n);
    len += n; cur += n; modified = 1; quit_armed = 0;
}
static void backspace(void) {
    if (!cur) return;
    int p = prev_char(cur), n = cur - p;
    for (int i = cur; i < len; i++) text[i - n] = text[i];
    len -= n; cur = p; modified = 1; quit_armed = 0;
}

static void load(void) {
    int fd = open(path, O_READ);
    if (fd < 0) { snprintf(status, sizeof status, "Nouveau fichier"); return; }
    int n = read(fd, text, MAX - 1);
    close(fd);
    len = n > 0 ? n : 0;
    snprintf(status, sizeof status, "%d octets lus", len);
}
static void save(void) {
    int fd = open(path, O_WRITE | O_CREATE | O_TRUNC);
    if (fd < 0) { snprintf(status, sizeof status, "Erreur : %s", strerror(fd)); return; }
    int n = write(fd, text, (u32)len);
    close(fd);
    if (n != len) { snprintf(status, sizeof status, "Erreur d'écriture"); return; }
    modified = 0;
    snprintf(status, sizeof status, "Enregistré : %d octets", len);
}

static void draw(void) {
    int cl = line_no(cur);
    if (cl < top) top = cl;
    if (cl >= top + ROWS) top = cl - ROWS + 1;
    canvas_fill(&cv, 0, 0, W, ROWS * 16, BG);
    int p = nth_line(top);
    for (int r = 0; r < ROWS && p <= len; r++) {
        int le = line_end(p), col = 0;
        const char *s = text + p;
        while (s < text + le) {
            int at = (int)(s - text);
            u32 cp = utf8_decode(&s);
            if (col < COLS) {
                int here = at == cur;
                canvas_char(&cv, col * 8, r * 16, cp == '\t' ? ' ' : cp437_char(cp), here ? BG : FG, here ? FG : BG);
            }
            col++;
        }
        if (le == cur && col < COLS) canvas_fill(&cv, col * 8, r * 16, 8, 16, FG);   /* curseur en fin de ligne */
        if (le >= len) break;
        p = le + 1;
    }
    char bar[160];
    const char *name = path;
    for (const char *q = path; *q; q++) if (*q == '/') name = q + 1;
    snprintf(bar, sizeof bar, " %s%s | L%d C%d | %s | Ctrl+S enregistrer, Ctrl+Q quitter",
             name, modified ? " *" : "", cl + 1, column(cur) + 1, status);
    canvas_fill(&cv, 0, ROWS * 16, W, 16, BAR);
    canvas_text(&cv, 0, ROWS * 16, bar, 0xFFFFFF, BAR);
    win_blit(win, &cv, 0, 0, W, H);
}

static void key(int k) {
    static int esc;
    if (esc == 1) { esc = k == '[' ? 2 : 0; return; }
    if (esc == 2) {
        esc = 0;
        int col = column(cur);
        if (k == 'D') cur = prev_char(cur);
        else if (k == 'C') cur = next_char(cur);
        else if (k == 'A') { int ls = line_start(cur); if (ls > 0) cur = at_column(line_start(ls - 1), col); }
        else if (k == 'B') { int le = line_end(cur); if (le < len) cur = at_column(le + 1, col); }
        return;
    }
    if (k == 27) { esc = 1; return; }
    if (k == 19) { save(); return; }                                 /* Ctrl+S */
    if (k == 17) {                                                   /* Ctrl+Q */
        if (modified && !quit_armed) { quit_armed = 1; snprintf(status, sizeof status, "Non enregistré ! Ctrl+Q encore pour quitter"); return; }
        exit(0);
    }
    if (k == '\b') { backspace(); return; }
    if (k == '\n') { insert("\n", 1); return; }
    if (k == '\t') { insert("    ", 4); return; }
    if (k >= 32 || k >= 0x80) { char c = (char)k; insert(&c, 1); }
}

int main(int argc, char **argv) {
    const char *arg = argc > 1 ? argv[1] : "/sans-titre.txt";
    size_t n = strlen(arg); if (n > sizeof path - 1) n = sizeof path - 1;
    memcpy(path, arg, n); path[n] = 0;
    char title[48]; snprintf(title, sizeof title, "Éditeur - %s", path);
    win = win_create(W, H, title);
    if (win < 0) { printf("editeur : %s\n", strerror(win)); return 1; }
    cv.w = W; cv.h = H; cv.px = malloc(W * H * 4);
    if (!cv.px) return 1;
    load();
    draw();
    for (;;) {
        struct event e;
        int got = 0;
        while (win_event(win, &e) == 1) {
            got = 1;
            if (e.type == EV_CLOSE) return 0;
            if (e.type == EV_KEY) key(e.key);
            if (e.type == EV_DOWN && e.y < ROWS * 16) {                /* clic : place le curseur */
                int line = top + e.y / 16, ls = nth_line(line);
                if (line <= line_no(len)) cur = at_column(ls, e.x / 8);
            }
        }
        if (got) draw(); else sleep(15);
    }
}
