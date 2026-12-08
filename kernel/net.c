/* Hermès OS - pile réseau : Ethernet, ARP, IPv4, ICMP, UDP, DHCP, DNS
 *
 * Une tâche noyau « réseau » lit la carte toutes les 10 ms et traite les
 * paquets reçus. Les autres tâches envoient directement et attendent les
 * réponses dans des tables partagées (ARP, ping, sockets UDP, TCP). */
#include "hermes.h"

struct netif net;
static int net_pid = -1;

static inline u16 htons(u16 v) { return __builtin_bswap16(v); }
static inline u32 htonl(u32 v) { return __builtin_bswap32(v); }
#define ntohs htons
#define ntohl htonl

static const u8 BCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

/* ---------------- utilitaires ---------------- */
u16 net_checksum(const void *data, u32 len, u32 sum) {
    const u8 *p = data;
    while (len > 1) { sum += (u32)(p[0] << 8 | p[1]); p += 2; len -= 2; }
    if (len) sum += (u32)(p[0] << 8);
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (u16)~sum;
}
void ip_fmt(u32 ip, char *b) { snprintf(b, 16, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255); }
int ip_parse(const char *s, u32 *ip) {
    u32 v = 0; int parts = 0;
    while (parts < 4) {
        if (*s < '0' || *s > '9') return -1;
        u32 n = 0; while (*s >= '0' && *s <= '9') { n = n * 10 + (u32)(*s++ - '0'); if (n > 255) return -1; }
        v = v << 8 | n; parts++;
        if (parts < 4) { if (*s != '.') return -1; s++; }
    }
    if (*s && *s != ':') return -1;
    *ip = v;
    return 0;
}
static int in_net_task(void) { return task_current_id() == net_pid; }

/* ---------------- Ethernet ---------------- */
struct eth { u8 dst[6], src[6]; u16 type; } __attribute__((packed));
static int eth_send(const u8 *dst, u16 type, const void *payload, u32 len) {
    u8 frame[1514];
    if (len > 1500) return -1;
    struct eth *e = (struct eth *)frame;
    memcpy(e->dst, dst, 6); memcpy(e->src, net.mac, 6); e->type = htons(type);
    memcpy(frame + 14, payload, len);
    if (e1000_send(frame, 14 + len)) return -1;
    net.tx++; net.tx_bytes += 14 + len;
    return 0;
}

/* ---------------- ARP ---------------- */
struct arp { u16 htype, ptype; u8 hlen, plen; u16 op; u8 sha[6]; u32 spa; u8 tha[6]; u32 tpa; } __attribute__((packed));
#define NARP 16
static struct { u32 ip; u8 mac[6]; int valid; } arpt[NARP];

static void arp_learn(u32 ip, const u8 *mac) {
    if (!ip) return;
    u32 f = irq_save();
    int slot = -1;
    for (int i = 0; i < NARP; i++) if (arpt[i].valid && arpt[i].ip == ip) slot = i;
    for (int i = 0; i < NARP && slot < 0; i++) if (!arpt[i].valid) slot = i;
    if (slot < 0) slot = (int)(ip % NARP);
    arpt[slot].ip = ip; memcpy(arpt[slot].mac, mac, 6); arpt[slot].valid = 1;
    irq_restore(f);
}
static int arp_cached(u32 ip, u8 *mac) {
    u32 f = irq_save();
    for (int i = 0; i < NARP; i++) if (arpt[i].valid && arpt[i].ip == ip) { memcpy(mac, arpt[i].mac, 6); irq_restore(f); return 1; }
    irq_restore(f);
    return 0;
}
static void arp_request(u32 ip) {
    struct arp a = { htons(1), htons(0x0800), 6, 4, htons(1), {0}, htonl(net.ip), {0}, htonl(ip) };
    memcpy(a.sha, net.mac, 6);
    eth_send(BCAST, 0x0806, &a, sizeof a);
}
/* Adresse physique de « ip » ; attend jusqu'à 1 s, sauf depuis la tâche réseau */
static int arp_resolve(u32 ip, u8 *mac) {
    if (arp_cached(ip, mac)) return 0;
    if (in_net_task()) { arp_request(ip); return -1; }
    for (int t = 0; t < 100; t++) {
        if (t % 30 == 0) arp_request(ip);
        sleep_ms(10);
        if (arp_cached(ip, mac)) return 0;
    }
    return -1;
}
static void arp_input(const u8 *p, u32 len) {
    if (len < sizeof(struct arp)) return;
    const struct arp *a = (const void *)p;
    u32 spa = ntohl(a->spa), tpa = ntohl(a->tpa);
    if (ntohs(a->ptype) != 0x0800) return;
    arp_learn(spa, a->sha);
    if (ntohs(a->op) == 1 && net.ip && tpa == net.ip) {         /* on nous demande notre adresse */
        struct arp r = { htons(1), htons(0x0800), 6, 4, htons(2), {0}, htonl(net.ip), {0}, a->spa };
        memcpy(r.sha, net.mac, 6); memcpy(r.tha, a->sha, 6);
        eth_send(a->sha, 0x0806, &r, sizeof r);
    }
}

/* ---------------- IPv4 ---------------- */
struct ipv4 { u8 vihl, tos; u16 len, id, frag; u8 ttl, proto; u16 csum; u32 src, dst; } __attribute__((packed));
static u16 ip_id = 1;

int ip_send(u32 dst, u8 proto, const void *payload, u32 len) {
    u8 pkt[1500], mac[6];
    if (len > 1480) return -1;
    struct ipv4 *h = (struct ipv4 *)pkt;
    h->vihl = 0x45; h->tos = 0; h->len = htons((u16)(20 + len)); h->id = htons(ip_id++); h->frag = htons(0x4000);
    h->ttl = 64; h->proto = proto; h->csum = 0; h->src = htonl(net.ip); h->dst = htonl(dst);
    h->csum = htons(net_checksum(h, 20, 0));
    memcpy(pkt + 20, payload, len);
    if (dst == 0xFFFFFFFFu) memcpy(mac, BCAST, 6);
    else {
        u32 hop = (dst & net.mask) == (net.ip & net.mask) ? dst : net.gw;
        if (arp_resolve(hop, mac)) return -2;
    }
    return eth_send(mac, 0x0800, pkt, 20 + len);
}

/* ---------------- ICMP (ping) ---------------- */
struct icmp { u8 type, code; u16 csum, id, seq; } __attribute__((packed));
static volatile u16 ping_id, ping_seq;
static volatile int ping_got;

static void icmp_input(u32 src, const u8 *p, u32 len) {
    if (len < sizeof(struct icmp)) return;
    const struct icmp *ic = (const void *)p;
    if (ic->type == 8) {                                          /* demande d'écho : on répond */
        u8 r[1480]; if (len > sizeof r) return;
        memcpy(r, p, len);
        struct icmp *ri = (struct icmp *)r;
        ri->type = 0; ri->csum = 0; ri->csum = htons(net_checksum(r, len, 0));
        ip_send(src, 1, r, len);
        net.pings_answered++;
    } else if (ic->type == 0 && ntohs(ic->id) == ping_id && ntohs(ic->seq) == ping_seq) ping_got = 1;
}

/* Envoie un écho ICMP et attend la réponse ; 0 et temps aller-retour en ms, ou < 0 */
int net_ping(u32 ip, u16 seq, u32 timeout_ms, u32 *rtt) {
    u8 pkt[8 + 32];
    struct icmp *ic = (struct icmp *)pkt;
    ping_id = 0x4845; ping_seq = seq; ping_got = 0;
    ic->type = 8; ic->code = 0; ic->id = htons(ping_id); ic->seq = htons(seq); ic->csum = 0;
    memcpy(pkt + 8, "Hermes OS : ping ecrit de zero!!", 32);
    ic->csum = htons(net_checksum(pkt, sizeof pkt, 0));
    u32 t0 = timer_ticks();
    if (ip_send(ip, 1, pkt, sizeof pkt)) return -2;               /* destinataire introuvable (ARP) */
    while (!ping_got) {
        if ((timer_ticks() - t0) * (1000 / timer_hz()) >= timeout_ms || task_should_die()) return -1;
        sleep_ms(5);
    }
    *rtt = (timer_ticks() - t0) * (1000 / timer_hz());
    return 0;
}

/* ---------------- UDP ---------------- */
struct udp { u16 sport, dport, len, csum; } __attribute__((packed));
#define NUDP 4
#define UQ 4
static struct udpsock { int used; u16 port; u8 data[UQ][1472]; u16 len[UQ]; u32 from[UQ]; volatile u32 head, tail; } udps[NUDP];

static int udp_bind(u16 port) {
    u32 f = irq_save();
    for (int i = 0; i < NUDP; i++) if (!udps[i].used) { udps[i].used = 1; udps[i].port = port; udps[i].head = udps[i].tail = 0; irq_restore(f); return i; }
    irq_restore(f);
    return -1;
}
static void udp_unbind(int s) { udps[s].used = 0; }
int udp_send(u32 dst, u16 sport, u16 dport, const void *data, u32 len) {
    u8 pkt[1480];
    if (len > sizeof pkt - 8) return -1;
    struct udp *u = (struct udp *)pkt;
    u->sport = htons(sport); u->dport = htons(dport); u->len = htons((u16)(8 + len)); u->csum = 0;
    memcpy(pkt + 8, data, len);
    return ip_send(dst, 17, pkt, 8 + len);
}
static int udp_recv(int s, void *buf, u32 *from, u32 timeout_ms) {
    u32 t0 = timer_ticks();
    struct udpsock *k = &udps[s];
    while (k->head == k->tail) {
        if ((timer_ticks() - t0) * (1000 / timer_hz()) >= timeout_ms || task_should_die()) return -1;
        sleep_ms(5);
    }
    u32 i = k->tail % UQ;
    int n = k->len[i];
    memcpy(buf, k->data[i], (u32)n);
    if (from) *from = k->from[i];
    k->tail++;
    return n;
}
static void udp_input(u32 src, const u8 *p, u32 len) {
    if (len < 8) return;
    const struct udp *u = (const void *)p;
    u16 port = ntohs(u->dport);
    u32 n = ntohs(u->len); if (n < 8 || n > len) return;
    n -= 8;
    for (int i = 0; i < NUDP; i++) {
        struct udpsock *k = &udps[i];
        if (!k->used || k->port != port) continue;
        if (k->head - k->tail >= UQ || n > sizeof k->data[0]) return;   /* file pleine : perdu */
        u32 slot = k->head % UQ;
        memcpy(k->data[slot], p + 8, n); k->len[slot] = (u16)n; k->from[slot] = src;
        k->head++;
        return;
    }
}

/* ---------------- réception ---------------- */
static void ip_input(const struct eth *e, const u8 *p, u32 len) {
    if (len < 20) return;
    const struct ipv4 *h = (const void *)p;
    u32 hl = (u32)(h->vihl & 15) * 4, tot = ntohs(h->len);
    if ((h->vihl >> 4) != 4 || hl < 20 || tot > len || tot < hl) return;
    u32 src = ntohl(h->src), dst = ntohl(h->dst);
    if (net.ip && dst != net.ip && dst != 0xFFFFFFFFu) return;
    if (net.ip && src) arp_learn((src & net.mask) == (net.ip & net.mask) ? src : net.gw, e->src);
    const u8 *pl = p + hl; u32 pn = tot - hl;
    if (h->proto == 1) icmp_input(src, pl, pn);
    else if (h->proto == 17) udp_input(src, pl, pn);
    else if (h->proto == 6) { u32 f = irq_save(); tcp_input(src, dst, pl, pn); irq_restore(f); }
}

/* ---------------- DHCP ---------------- */
struct dhcp {
    u8 op, htype, hlen, hops; u32 xid; u16 secs, flags; u32 ciaddr, yiaddr, siaddr, giaddr;
    u8 chaddr[16]; u8 sname[64], file[128]; u32 magic; u8 opt[312];
} __attribute__((packed));

static void dhcp_send(int type, u32 xid, u32 req_ip, u32 server) {
    struct dhcp d; memset(&d, 0, sizeof d);
    d.op = 1; d.htype = 1; d.hlen = 6; d.xid = xid; d.flags = htons(0x8000);
    memcpy(d.chaddr, net.mac, 6); d.magic = htonl(0x63825363);
    u8 *o = d.opt;
    *o++ = 53; *o++ = 1; *o++ = (u8)type;
    if (req_ip) { u32 v = htonl(req_ip); *o++ = 50; *o++ = 4; memcpy(o, &v, 4); o += 4; }
    if (server) { u32 v = htonl(server); *o++ = 54; *o++ = 4; memcpy(o, &v, 4); o += 4; }
    *o++ = 55; *o++ = 3; *o++ = 1; *o++ = 3; *o++ = 6;
    *o++ = 12; *o++ = 6; memcpy(o, "hermes", 6); o += 6;
    *o++ = 255;
    u32 saved = net.ip; net.ip = 0;
    udp_send(0xFFFFFFFFu, 68, 67, &d, (u32)(o - (u8 *)&d));
    net.ip = saved;
}

/* Déroule DHCP (découverte, offre, demande, accord) ; 0 si configuré */
static int dhcp_run(void) {
    int s = udp_bind(68);
    if (s < 0) return -1;
    u32 xid = htonl(0x48524D00u ^ timer_ticks()), offered = 0, server = 0;
    static struct dhcp d;
    for (int attempt = 0; attempt < 3 && !net.up; attempt++) {
        int step = offered ? 3 : 1;
        dhcp_send(step, xid, offered, server);
        u32 t0 = timer_ticks();
        while ((timer_ticks() - t0) < 2 * timer_hz()) {
            u8 m[1472];
            /* la tâche réseau traite elle-même les paquets pendant l'attente */
            int n; while ((n = e1000_recv(m)) > 0) net_frame(m, (u32)n);
            if (udps[s].head == udps[s].tail) { sleep_ms(10); continue; }
            int len = udp_recv(s, &d, NULL, 0);
            if (len < 240 || d.xid != xid || d.op != 2) continue;
            int type = 0; u32 mask = 0, router = 0, dns = 0, srv = 0;
            for (u8 *o = d.opt; o < d.opt + len - 240 && *o != 255; ) {
                if (*o == 0) { o++; continue; }
                u8 code = o[0], l = o[1]; u32 v = 0; if (l >= 4) { memcpy(&v, o + 2, 4); v = ntohl(v); }
                if (code == 53) type = o[2];
                else if (code == 1) mask = v; else if (code == 3) router = v;
                else if (code == 6) dns = v; else if (code == 54) srv = v;
                o += 2 + l;
            }
            if (type == 2 && !offered) { offered = ntohl(d.yiaddr); server = srv; attempt = -1; break; }  /* offre */
            if (type == 5 && offered) {                                                          /* accord */
                net.ip = ntohl(d.yiaddr); net.mask = mask ? mask : 0xFFFFFF00u; net.gw = router;
                net.dns = dns ? dns : router; net.dns_port = 53; net.dhcp = server; net.up = 1;
                break;
            }
            if (type == 6) { offered = 0; break; }                                               /* refus */
        }
    }
    udp_unbind(s);
    return net.up ? 0 : -1;
}

/* ---------------- DNS ---------------- */
int net_resolve(const char *name, u32 *ip) {
    if (!ip_parse(name, ip)) return 0;
    if (!net.up) return -3;
    u8 q[300]; static u16 qid = 0x4801;
    u16 id = qid++;
    u8 *p = q;
    *p++ = (u8)(id >> 8); *p++ = (u8)id; *p++ = 0x01; *p++ = 0x00;       /* récursion demandée */
    *p++ = 0; *p++ = 1; memset(p, 0, 6); p += 6;                          /* une question */
    for (const char *s = name; *s; ) {
        const char *dot = s; while (*dot && *dot != '.') dot++;
        u32 l = (u32)(dot - s);
        if (!l || l > 63 || p + l + 6 > q + sizeof q) return -4;
        *p++ = (u8)l; memcpy(p, s, l); p += l;
        s = *dot ? dot + 1 : dot;
    }
    *p++ = 0; *p++ = 0; *p++ = 1; *p++ = 0; *p++ = 1;                     /* type A, classe IN */
    u16 port = (u16)(50000 + (timer_ticks() & 0x3FF));
    int s = udp_bind(port);
    if (s < 0) return -5;
    static u8 r[1472]; int n = -1;
    for (int attempt = 0; attempt < 2 && n < 0; attempt++) {
        udp_send(net.dns, port, net.dns_port, q, (u32)(p - q));
        n = udp_recv(s, r, NULL, 1500);
        if (n >= 12 && (r[0] << 8 | r[1]) != id) n = -1;
    }
    udp_unbind(s);
    if (n < 12) return -6;                                                /* pas de réponse */
    if ((r[3] & 15) == 3) return -7;                                      /* nom inconnu */
    int qd = r[4] << 8 | r[5], an = r[6] << 8 | r[7];
    u8 *x = r + 12, *end = r + n;
    for (int i = 0; i < qd && x < end; i++) { while (x < end && *x) { if ((*x & 0xC0) == 0xC0) { x++; break; } x += *x + 1; } x += 5; }
    for (int i = 0; i < an && x + 10 < end; i++) {
        if ((*x & 0xC0) == 0xC0) x += 2; else { while (x < end && *x) x += *x + 1; x++; }
        if (x + 10 > end) break;
        u16 type = (u16)(x[0] << 8 | x[1]), rdlen = (u16)(x[8] << 8 | x[9]);
        x += 10;
        if (type == 1 && rdlen == 4 && x + 4 <= end) { *ip = (u32)x[0] << 24 | (u32)x[1] << 16 | (u32)x[2] << 8 | x[3]; return 0; }
        x += rdlen;
    }
    return -7;
}

const char *net_strerror(int e) {
    switch (e) {
    case -1: return "délai dépassé";            case -2: return "machine injoignable (pas de réponse ARP)";
    case -3: return "réseau non configuré";     case -4: return "nom invalide";
    case -5: return "plus de port libre";       case -6: return "le serveur DNS ne répond pas";
    case -7: return "nom inconnu";              case -8: return "connexion refusée";
    case -9: return "connexion coupée";         case -10: return "plus de connexion libre";
    }
    return "erreur réseau";
}

/* ---------------- tâche réseau ---------------- */
void net_frame(const u8 *f, u32 n) {
    if (n < 14) return;
    net.rx++; net.rx_bytes += n;
    const struct eth *e = (const void *)f;
    u16 type = ntohs(e->type);
    if (type == 0x0806) arp_input(f + 14, n - 14);
    else if (type == 0x0800) ip_input(e, f + 14, n - 14);
}

static void net_task(void *a) {
    (void)a;
    static u8 frame[2048];
    if (dhcp_run() != 0) net.dhcp_failed = 1;
    for (;;) {
        int n;
        while ((n = e1000_recv(frame)) > 0) net_frame(frame, (u32)n);
        tcp_tick();
        sleep_ms(10);
    }
}

int net_init(void) {
    memset(&net, 0, sizeof net);
    if (e1000_init(net.mac)) return -1;
    strncpy(net.driver, e1000_model(), sizeof net.driver - 1);
    net_pid = task_create("réseau", net_task, NULL);
    return 0;
}
