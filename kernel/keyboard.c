/* Hermès OS - clavier PS/2 (AZERTY français / QWERTY US) et file d'entrée
 * Les touches produisent de l'UTF-8 ; le port série alimente la même file. */
#include "hermes.h"

#define BUF 256
static volatile char buf[BUF];
static volatile u32 head, tail;
static int shift, caps, altgr, ctrl, ext, layout_fr = 1;

void input_push(char c) {
    if (c == 3 && task_foreground() > 0) { task_kill(task_foreground()); return; }
    u32 n = (head + 1) % BUF;
    if (n != tail) { buf[head] = c; head = n; }
    task_wake_input();
}
static void push_str(const char *s) { while (*s) input_push(*s++); }

int input_getc(void) {
    for (;;) {
        if (task_should_die()) return -1;
        u32 f = irq_save();
        if (head != tail) { irq_restore(f); break; }
        task_block_input();                          /* vérifier et s'endormir sans trou */
        irq_restore(f);
        task_yield();
    }
    cli();
    char c = buf[tail]; tail = (tail + 1) % BUF;
    sti();
    return (u8)c;
}

/* Tables jeu 1 : chaque entrée est une chaîne UTF-8 (0 = rien) */
static const char *us_n[0x3A] = {
    0,"\033","1","2","3","4","5","6","7","8","9","0","-","=","\b","\t",
    "q","w","e","r","t","y","u","i","o","p","[","]","\n",0,
    "a","s","d","f","g","h","j","k","l",";","'","`",0,"\\",
    "z","x","c","v","b","n","m",",",".","/",0,"*",0," " };
static const char *us_s[0x3A] = {
    0,"\033","!","@","#","$","%","^","&","*","(",")","_","+","\b","\t",
    "Q","W","E","R","T","Y","U","I","O","P","{","}","\n",0,
    "A","S","D","F","G","H","J","K","L",":","\"","~",0,"|",
    "Z","X","C","V","B","N","M","<",">","?",0,"*",0," " };
static const char *fr_n[0x3A] = {
    0,"\033","&","é","\"","'","(","-","è","_","ç","à",")","=","\b","\t",
    "a","z","e","r","t","y","u","i","o","p","^","$","\n",0,
    "q","s","d","f","g","h","j","k","l","m","ù","²",0,"*",
    "w","x","c","v","b","n",",",";",":","!",0,"*",0," " };
static const char *fr_s[0x3A] = {
    0,"\033","1","2","3","4","5","6","7","8","9","0","°","+","\b","\t",
    "A","Z","E","R","T","Y","U","I","O","P","¨","£","\n",0,
    "Q","S","D","F","G","H","J","K","L","M","%","~",0,"µ",
    "W","X","C","V","B","N","?",".","/","§",0,"*",0," " };
static const char *fr_altgr[0x0E] = {
    0,0,0,"~","#","{","[","|","`","\\","^","@","]","}" };

static void kbd_irq(struct regs *r) {
    (void)r;
    u8 sc = inb(0x60);
    if (sc == 0xE0) { ext = 1; return; }
    int rel = sc & 0x80; u8 k = sc & 0x7F;
    int was_ext = ext; ext = 0;
    switch (k) {
    case 0x2A: case 0x36: shift = !rel; return;
    case 0x1D: ctrl = !rel; return;
    case 0x38: if (was_ext) altgr = !rel; return;
    case 0x3A: if (!rel) caps = !caps; return;
    }
    if (rel) return;
    if (was_ext) {                                   /* flèches -> séquences ANSI */
        const char *seq = k == 0x48 ? "\033[A" : k == 0x50 ? "\033[B" : k == 0x4B ? "\033[D"
                        : k == 0x4D ? "\033[C" : k == 0x1C ? "\n" : NULL;
        if (seq && !wm_key(seq)) push_str(seq);     /* comme les autres touches : fenêtre active d'abord */
        return;
    }
    if (k == 0x56 && layout_fr) { input_push(shift ? '>' : '<'); return; }
    if (k >= 0x3A) return;
    const char *s;
    if (altgr && layout_fr && k < 0x0E && fr_altgr[k]) s = fr_altgr[k];
    else {
        int up = shift;
        const char *base = (layout_fr ? fr_n : us_n)[k];
        if (caps && base && base[1] == 0 && base[0] >= 'a' && base[0] <= 'z') up = !up;
        s = (up ? (layout_fr ? fr_s : us_s) : (layout_fr ? fr_n : us_n))[k];
    }
    if (!s) return;
    char ctl[2] = { 0, 0 };                          /* Ctrl+lettre -> code de contrôle (Ctrl+S = 19) */
    if (ctrl && s[1] == 0 && ((s[0] | 0x20) >= 'a' && (s[0] | 0x20) <= 'z')) { ctl[0] = (char)((s[0] | 0x20) - 'a' + 1); s = ctl; }
    if (wm_key(s)) return;                           /* vers la fenêtre graphique active */
    push_str(s);
}

static void serial_irq(struct regs *r) {
    (void)r;
    while (serial_received()) {
        char c = serial_read();
        if (c == '\r') c = '\n';
        if (c == 0x7F) c = '\b';
        input_push(c);
    }
}

void keyboard_init(void) {
    for (int i = 0; i < 64 && (inb(0x64) & 1); i++) inb(0x60);   /* vide le tampon (borné : PC sans PS/2) */
    irq_install(1, kbd_irq);
    irq_install(4, serial_irq);
}
void keyboard_set_layout(int fr) { layout_fr = fr; }
int  keyboard_layout_fr(void) { return layout_fr; }
