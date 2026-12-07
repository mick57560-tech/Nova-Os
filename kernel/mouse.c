/* Hermès OS - souris PS/2 (port auxiliaire du contrôleur 8042) */
#include "hermes.h"

#define MBUF 64
static volatile struct mouse_ev buf[MBUF];
static volatile u32 head, tail;
static u8 pkt[3];
static int idx;
static u32 irqs, packets, last_tick; static u8 dbg_cfg, dbg_ack[2], dbg_first[4]; static int nfirst;

static void wait_write(void) { for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ; }
static void wait_read(void)  { for (int i = 0; i < 100000 && !(inb(0x64) & 1); i++) ; }
static u8 mouse_cmd(u8 c) { wait_write(); outb(0x64, 0xD4); wait_write(); outb(0x60, c); wait_read(); return inb(0x60); }

static void mouse_irq(struct regs *r) {
    (void)r;
    irqs++;
    if (!(inb(0x64) & 0x20)) { inb(0x60); return; }       /* l'octet vient du clavier, pas de la souris */
    u8 b = inb(0x60);
    if (nfirst < 4) dbg_first[nfirst++] = b;
    u32 now = timer_ticks();
    if (idx && now - last_tick > 5) idx = 0;             /* trou de plus de 50 ms : on se réaligne */
    last_tick = now;
    if (idx == 0 && (b == 0xFA || !(b & 0x08))) return;  /* accusé tardif, ou pas un début de paquet */
    pkt[idx++] = b;
    if (idx < 3) return;
    idx = 0;
    packets++;
    if (pkt[0] & 0xC0) return;                           /* débordement : paquet ignoré */
    int dx = pkt[1] - ((pkt[0] << 4) & 0x100);
    int dy = pkt[2] - ((pkt[0] << 3) & 0x100);
    u32 n = (head + 1) % MBUF;
    if (n == tail) return;
    buf[head].dx = dx; buf[head].dy = -dy; buf[head].buttons = pkt[0] & 7;
    head = n;
}

int mouse_poll(struct mouse_ev *e) {
    u32 f = irq_save();
    if (head == tail) { irq_restore(f); return 0; }
    e->dx = buf[tail].dx; e->dy = buf[tail].dy; e->buttons = buf[tail].buttons;
    tail = (tail + 1) % MBUF;
    irq_restore(f);
    return 1;
}

void mouse_init(void) {
    wait_write(); outb(0x64, 0xA8);                      /* active le port auxiliaire */
    wait_write(); outb(0x64, 0x20); wait_read();
    u8 st = inb(0x60) | 0x02;                            /* IRQ 12 */
    st &= (u8)~0x20;                                     /* horloge souris active */
    dbg_cfg = st;
    wait_write(); outb(0x64, 0x60); wait_write(); outb(0x60, st);
    dbg_ack[0] = mouse_cmd(0xF6);                        /* réglages par défaut */
    dbg_ack[1] = mouse_cmd(0xF4);                        /* envoi des mouvements */
    irq_install(12, mouse_irq);
}
void mouse_debug(void) { kprintf("souris : config 8042=%x, accusés F6=%x F4=%x, %u interruptions, %u paquets, premiers octets %x %x %x %x\n",
            dbg_cfg, dbg_ack[0], dbg_ack[1], irqs, packets, dbg_first[0], dbg_first[1], dbg_first[2], dbg_first[3]); }
