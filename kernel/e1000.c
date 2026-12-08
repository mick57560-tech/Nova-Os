/* Hermès OS - pilote de carte réseau Intel e1000 (82540EM et compatibles)
 * Registres accessibles en mémoire (BAR0) ; la carte lit et écrit elle-même
 * les paquets en mémoire (DMA) via deux anneaux de descripteurs. */
#include "hermes.h"

#define CTRL   0x0000
#define STATUS 0x0008
#define EERD   0x0014
#define IMC    0x00D8
#define RCTL   0x0100
#define TCTL   0x0400
#define TIPG   0x0410
#define RDBAL  0x2800
#define RDBAH  0x2804
#define RDLEN  0x2808
#define RDH    0x2810
#define RDT    0x2818
#define TDBAL  0x3800
#define TDBAH  0x3804
#define TDLEN  0x3808
#define TDH    0x3810
#define TDT    0x3818
#define MTA    0x5200
#define RAL    0x5400
#define RAH    0x5404

#define NRX 32
#define NTX 16
#define BUFSZ 2048

struct rxd { u64 addr; u16 len, csum; u8 status, errors; u16 special; } __attribute__((packed));
struct txd { u64 addr; u16 len; u8 cso, cmd, status, css; u16 special; } __attribute__((packed));

static volatile u8 *mmio;
static volatile struct rxd *rx;
static volatile struct txd *tx;
static u8 *rxbuf, *txbuf;
static u32 rx_cur, tx_cur;
static const char *model = "e1000";

static u32  rd(u32 o) { return *(volatile u32 *)(mmio + o); }
static void wr(u32 o, u32 v) { *(volatile u32 *)(mmio + o) = v; }

static u16 eeprom(u8 addr) {
    wr(EERD, (u32)addr << 8 | 1);
    for (int i = 0; i < 100000; i++) { u32 v = rd(EERD); if (v & 0x10) return (u16)(v >> 16); }
    return 0;
}

int e1000_init(u8 mac[6]) {
    static const u16 ids[] = { 0x100E, 0x100F, 0x1004, 0x10D3 };
    int b = 0, d = 0, f = 0, found = 0;
    for (unsigned i = 0; i < sizeof ids / sizeof ids[0] && !found; i++) found = pci_find(0x8086, ids[i], &b, &d, &f);
    if (!found) return -1;
    u32 bar = pci_read(b, d, f, 0x10) & ~0xFu;
    if (!bar || (bar >= USER_BASE && bar < USER_END)) return -2;
    pci_write(b, d, f, 0x04, pci_read(b, d, f, 0x04) | 0x06);   /* accès mémoire + maître du bus (DMA) */
    paging_map_identity(bar, 0x20000);
    mmio = (volatile u8 *)bar;

    wr(IMC, 0xFFFFFFFF);                                  /* on interroge, pas d'interruptions */
    wr(CTRL, rd(CTRL) | (1 << 6) | (1 << 5));             /* lien activé (SLU), vitesse auto */
    u32 lo = rd(RAL), hi = rd(RAH);
    if (hi & 0x80000000u) {
        for (int i = 0; i < 4; i++) mac[i] = (u8)(lo >> (8 * i));
        mac[4] = (u8)hi; mac[5] = (u8)(hi >> 8);
    } else for (int i = 0; i < 3; i++) { u16 w = eeprom((u8)i); mac[2 * i] = (u8)w; mac[2 * i + 1] = (u8)(w >> 8); }
    for (int i = 0; i < 128; i++) wr(MTA + 4 * i, 0);

    rx = frames_alloc_contig(1); tx = frames_alloc_contig(1);
    rxbuf = frames_alloc_contig(NRX * BUFSZ / 4096); txbuf = frames_alloc_contig(NTX * BUFSZ / 4096);
    if (!rx || !tx || !rxbuf || !txbuf) return -3;
    for (int i = 0; i < NRX; i++) { rx[i].addr = (u32)(rxbuf + i * BUFSZ); rx[i].status = 0; }
    for (int i = 0; i < NTX; i++) { tx[i].addr = (u32)(txbuf + i * BUFSZ); tx[i].status = 1; tx[i].cmd = 0; }
    wr(RDBAL, (u32)rx); wr(RDBAH, 0); wr(RDLEN, NRX * 16); wr(RDH, 0); wr(RDT, NRX - 1);
    wr(RCTL, (1 << 1) | (1 << 15) | (1 << 26));           /* actif, diffusion acceptée, CRC retiré, tampons 2 Kio */
    wr(TDBAL, (u32)tx); wr(TDBAH, 0); wr(TDLEN, NTX * 16); wr(TDH, 0); wr(TDT, 0);
    wr(TCTL, (1 << 1) | (1 << 3) | (15 << 4) | (64 << 12)); /* actif, petits paquets complétés */
    wr(TIPG, 0x0060200A);
    rx_cur = 0; tx_cur = 0;
    return 0;
}

int e1000_link_up(void) { return mmio && (rd(STATUS) & 2); }
const char *e1000_model(void) { return model; }

int e1000_send(const void *frame, u32 len) {
    if (!mmio || len > BUFSZ) return -1;
    u32 f = irq_save();
    volatile struct txd *t = &tx[tx_cur];
    for (u32 i = 0; i < 1000000 && !(t->status & 1); i++) ;  /* attend un descripteur libre */
    if (!(t->status & 1)) { irq_restore(f); return -1; }
    memcpy(txbuf + tx_cur * BUFSZ, frame, len);
    t->len = (u16)len; t->cmd = 0x01 | 0x02 | 0x08;       /* fin de paquet, CRC, compte rendu */
    t->status = 0;
    tx_cur = (tx_cur + 1) % NTX;
    wr(TDT, tx_cur);
    irq_restore(f);
    return 0;
}

/* Copie le prochain paquet reçu ; renvoie sa taille ou 0 s'il n'y en a pas */
int e1000_recv(void *buf) {
    if (!mmio) return 0;
    volatile struct rxd *r = &rx[rx_cur];
    if (!(r->status & 1)) return 0;
    int len = r->len;
    if (len > BUFSZ) len = BUFSZ;
    memcpy(buf, rxbuf + rx_cur * BUFSZ, (u32)len);
    r->status = 0;
    wr(RDT, rx_cur);
    rx_cur = (rx_cur + 1) % NRX;
    return len;
}
