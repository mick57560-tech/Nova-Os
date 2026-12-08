/* Hermès OS - TCP (côté client)
 *
 * Ouverture active (SYN, SYN-ACK, ACK), réception dans l'ordre avec accusés
 * immédiats, fenêtre = place libre dans le tampon de 64 Kio, envoi segment par
 * segment avec retransmission (500 ms, 8 essais), fermeture par FIN.
 * La tâche réseau traite les segments reçus ; l'appelant attend et réémet. */
#include "hermes.h"

#define NTCP  8
#define RBUF  65536
#define MSS   1460

enum { T_CLOSED, T_SYN_SENT, T_EST, T_FIN_WAIT };
#define F_FIN 0x01
#define F_SYN 0x02
#define F_RST 0x04
#define F_PSH 0x08
#define F_ACK 0x10

struct tcphdr { u16 sport, dport; u32 seq, ack; u8 off, flags; u16 win, csum, urg; } __attribute__((packed));

static struct tcb {
    int used, state, owner;
    u32 rip; u16 rport, lport;
    u32 snd_una, snd_nxt, rcv_nxt;
    u8 *rbuf; volatile u32 rhead, rtail;            /* octets reçus : [rtail, rhead) */
    volatile int peer_closed, reset;
} tcbs[NTCP];
static u16 next_port = 49152;

static inline u16 htons(u16 v) { return __builtin_bswap16(v); }
static inline u32 htonl(u32 v) { return __builtin_bswap32(v); }
#define ntohs htons
#define ntohl htonl
static int seq_lt(u32 a, u32 b) { return (i32)(a - b) < 0; }

static u32 rfree(struct tcb *t) { return RBUF - (t->rhead - t->rtail); }

static int seg_send(struct tcb *t, u32 seq, u8 flags, const void *data, u32 len) {
    u8 pkt[24 + MSS];
    struct tcphdr *h = (struct tcphdr *)pkt;
    u32 hl = (flags & F_SYN) ? 24 : 20;
    u32 w = rfree(t); if (w > 65535) w = 65535;
    h->sport = htons(t->lport); h->dport = htons(t->rport);
    h->seq = htonl(seq); h->ack = htonl((flags & F_ACK) ? t->rcv_nxt : 0);
    h->off = (u8)((hl / 4) << 4); h->flags = flags; h->win = htons((u16)w); h->csum = 0; h->urg = 0;
    if (hl == 24) { pkt[20] = 2; pkt[21] = 4; pkt[22] = MSS >> 8; pkt[23] = MSS & 255; }   /* option MSS */
    if (len) memcpy(pkt + hl, data, len);
    /* somme de contrôle sur le pseudo-en-tête IP + segment */
    u32 sum = (net.ip >> 16) + (net.ip & 0xFFFF) + (t->rip >> 16) + (t->rip & 0xFFFF) + 6 + hl + len;
    h->csum = htons(net_checksum(pkt, hl + len, sum));
    return ip_send(t->rip, 6, pkt, hl + len);
}
static void send_ack(struct tcb *t) { seg_send(t, t->snd_nxt, F_ACK, NULL, 0); }

/* Envoie un segment puis attend son accusé de réception, en réémettant au besoin */
static int send_reliable(struct tcb *t, u8 flags, const void *data, u32 len) {
    u32 seq = t->snd_nxt, end = seq + len + ((flags & (F_SYN | F_FIN)) ? 1 : 0);
    t->snd_nxt = end;
    for (int attempt = 0; attempt < 8; attempt++) {
        if (seg_send(t, seq, flags, data, len) == -2) return -2;
        for (int w = 0; w < 50; w++) {                       /* 500 ms */
            if (t->reset) return t->reset == 2 ? -8 : -9;
            if (t->state != T_SYN_SENT && !seq_lt(t->snd_una, end)) return 0;
            if (task_should_die()) return -1;
            sleep_ms(10);
        }
    }
    return -1;
}

static struct tcb *get(int s, int owner) {
    if (s < 0 || s >= NTCP || !tcbs[s].used || (owner >= 0 && tcbs[s].owner != owner)) return NULL;
    return &tcbs[s];
}

int tcp_connect(u32 ip, u16 port, int owner) {
    if (!net.up) return -3;
    u32 f = irq_save(); int s = -1;
    for (int i = 0; i < NTCP; i++) if (!tcbs[i].used) { s = i; break; }
    if (s < 0) { irq_restore(f); return -10; }
    struct tcb *t = &tcbs[s];
    memset(t, 0, sizeof *t);
    t->used = 1; t->owner = owner; t->rip = ip; t->rport = port;
    t->lport = next_port++; if (next_port > 65000) next_port = 49152;
    t->snd_una = t->snd_nxt = timer_ticks() * 2654435761u;   /* numéro de séquence initial */
    t->state = T_SYN_SENT;
    irq_restore(f);
    t->rbuf = kmalloc(RBUF);
    if (!t->rbuf) { t->used = 0; return -10; }
    int r = send_reliable(t, F_SYN, NULL, 0);
    if (r == 0 && t->state != T_EST) {                       /* attend la fin de la poignée de main */
        for (int w = 0; w < 100 && t->state != T_EST && !t->reset; w++) sleep_ms(10);
        if (t->state != T_EST) r = t->reset == 2 ? -8 : t->reset ? -9 : -1;
    }
    if (r) { kfree(t->rbuf); t->used = 0; return r; }
    return s;
}

int tcp_send(int s, const void *buf, u32 n, int owner) {
    struct tcb *t = get(s, owner);
    if (!t) return -15;
    if (t->state != T_EST) return -9;
    u32 done = 0;
    while (done < n) {
        u32 chunk = n - done > MSS ? MSS : n - done;
        int r = send_reliable(t, F_ACK | F_PSH, (const u8 *)buf + done, chunk);
        if (r) return done ? (int)done : r;
        done += chunk;
    }
    return (int)done;
}

/* Lit ce qui est arrivé ; bloque jusqu'à des données, la fin ou le délai. 0 = fin de connexion */
int tcp_recv(int s, void *buf, u32 n, u32 timeout_ms, int owner) {
    struct tcb *t = get(s, owner);
    if (!t) return -15;
    u32 t0 = timer_ticks();
    while (t->rhead == t->rtail) {
        if (t->peer_closed) return 0;
        if (t->reset) return -9;
        if (task_should_die() || (timer_ticks() - t0) * (1000 / timer_hz()) >= timeout_ms) return -1;
        sleep_ms(10);
    }
    u32 before = rfree(t), avail = t->rhead - t->rtail, k = 0;
    if (n > avail) n = avail;
    for (; k < n; k++) ((u8 *)buf)[k] = t->rbuf[(t->rtail + k) % RBUF];
    t->rtail += k;
    if (before < MSS && rfree(t) >= MSS && t->state == T_EST) send_ack(t);   /* la fenêtre se rouvre */
    return (int)k;
}

int tcp_close(int s, int owner) {
    struct tcb *t = get(s, owner);
    if (!t) return -15;
    if (t->state == T_EST && !t->reset) { t->state = T_FIN_WAIT; send_reliable(t, F_FIN | F_ACK, NULL, 0); }
    u32 f = irq_save();
    t->used = 0; t->state = T_CLOSED;
    irq_restore(f);
    kfree(t->rbuf); t->rbuf = NULL;
    return 0;
}

/* Fin brutale d'un processus : ses connexions sont simplement oubliées */
void tcp_abort_owned(int pid) {
    for (int i = 0; i < NTCP; i++) if (tcbs[i].used && tcbs[i].owner == pid) {
        tcbs[i].used = 0; kfree(tcbs[i].rbuf); tcbs[i].rbuf = NULL;
    }
}

/* Segment reçu (tâche réseau) */
void tcp_input(u32 src, u32 dst, const u8 *p, u32 len) {
    (void)dst;
    if (len < 20) return;
    const struct tcphdr *h = (const void *)p;
    u32 hl = (u32)(h->off >> 4) * 4;
    if (hl < 20 || hl > len) return;
    u16 sport = ntohs(h->sport), dport = ntohs(h->dport);
    struct tcb *t = NULL;
    for (int i = 0; i < NTCP; i++)
        if (tcbs[i].used && tcbs[i].rip == src && tcbs[i].rport == sport && tcbs[i].lport == dport) t = &tcbs[i];
    if (!t || !t->rbuf) return;
    u32 seq = ntohl(h->seq), ack = ntohl(h->ack), dlen = len - hl;
    u8 fl = h->flags;
    if (fl & F_RST) { t->reset = t->state == T_SYN_SENT ? 2 : 1; t->state = T_CLOSED; return; }   /* 2 = refusée */
    if (t->state == T_SYN_SENT) {
        if ((fl & (F_SYN | F_ACK)) == (F_SYN | F_ACK) && ack == t->snd_nxt) {
            t->rcv_nxt = seq + 1; t->snd_una = ack; t->state = T_EST;
            send_ack(t);
        }
        return;
    }
    if ((fl & F_ACK) && seq_lt(t->snd_una, ack) && !seq_lt(t->snd_nxt, ack)) t->snd_una = ack;
    if (dlen) {
        if (seq == t->rcv_nxt) {                             /* dans l'ordre : on garde ce qui tient */
            u32 room = rfree(t), k = dlen < room ? dlen : room;
            for (u32 i = 0; i < k; i++) t->rbuf[(t->rhead + i) % RBUF] = p[hl + i];
            t->rhead += k; t->rcv_nxt += k;
            if (k < dlen) { send_ack(t); return; }           /* tampon plein : l'émetteur réessaiera */
        }
        if (!(fl & F_FIN) || seq + dlen != t->rcv_nxt) { send_ack(t); if (!(fl & F_FIN)) return; }
    }
    if ((fl & F_FIN) && seq + dlen == t->rcv_nxt) { t->rcv_nxt++; t->peer_closed = 1; send_ack(t); }
}

void tcp_tick(void) { }

int tcp_count(void) { int n = 0; for (int i = 0; i < NTCP; i++) n += tcbs[i].used; return n; }
