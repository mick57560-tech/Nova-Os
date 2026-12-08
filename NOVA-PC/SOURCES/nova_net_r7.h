#ifndef NOVA_NET_R7_H
#define NOVA_NET_R7_H
#include "nova_uefi.h"
/* Single numeric IPv4 transaction on a static /24 Ethernet subnet. No routing,
 * DNS, DHCP, TLS, IP fragments, receive reassembly or concurrent connections.
 * Caller owns this ~36KiB object (use static storage), supplies monotonic ms,
 * and polls its hardware independently. send returns nonzero on accepted frame.
 * API calls never wait. DONE records either an in-sequence peer FIN or explicit
 * caller-validated application framing through finish(). This transport does
 * not parse HTTP and never infers completion from Content-Length. request copied.
 */
enum { NOVA_NET_R7_IDLE, NOVA_NET_R7_ARP, NOVA_NET_R7_SYN,
       NOVA_NET_R7_RECEIVING, NOVA_NET_R7_DONE, NOVA_NET_R7_ERROR };
enum { NOVA_NET_R7_COMPLETION_NONE, NOVA_NET_R7_APPLICATION_FRAMED,
       NOVA_NET_R7_PEER_FIN };
enum { NOVA_NET_R7_OK, NOVA_NET_R7_ARGUMENT, NOVA_NET_R7_SEND_ERROR,
       NOVA_NET_R7_TIMEOUT, NOVA_NET_R7_CLOCK, NOVA_NET_R7_RESET,
       NOVA_NET_R7_OVERFLOW };
#define NOVA_NET_R7_RESPONSE_CAPACITY 32768u
#define NOVA_NET_R7_REQUEST_CAPACITY 1460u
typedef int (*NOVA_NET_R7_SEND)(void *,const uint8_t *,size_t);
typedef struct {
    unsigned status,error,completion;
    size_t response_length;
    uint8_t response[NOVA_NET_R7_RESPONSE_CAPACITY];
    uint64_t tx_bytes,rx_bytes;
    uint8_t mac[6],peer_mac[6],request[NOVA_NET_R7_REQUEST_CAPACITY],frame[1514];
    uint32_t local_ip,remote_ip,initial_seq,send_next,send_acked,receive_next,generation;
    uint16_t remote_port,local_port,ip_id,peer_mss,peer_window;
    size_t request_length;
    uint64_t started_ms,last_ms,retry_ms;
    unsigned retries,response_started,fin_acked,peer_fin_received;
    NOVA_NET_R7_SEND send;
    void *ctx;
    /* L26 : configuration appliquee (DHCP) : masque et passerelle. Sans
     * passerelle, comportement R7 d'origine (meme sous-reseau /24 seulement). */
    uint32_t mask,gateway,next_hop;
} NOVA_NET_R7;
static inline void nova_net_r7_copy(uint8_t *d,const uint8_t *s,size_t len) { size_t i;for(i=0;i<len;i++)d[i]=s[i]; }
static inline int nova_net_r7_equal(const uint8_t *a,const uint8_t *b,size_t len) { size_t i;for(i=0;i<len;i++)if(a[i]!=b[i])return 0;return 1; }
static inline uint16_t nova_net_r7_get16(const uint8_t *p) { return (uint16_t)(((uint16_t)p[0]<<8)|p[1]); }
static inline uint32_t nova_net_r7_get32(const uint8_t *p) { return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3]; }
static inline void nova_net_r7_put16(uint8_t *p,uint16_t x) { p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x; }
static inline void nova_net_r7_put32(uint8_t *p,uint32_t x) { p[0]=(uint8_t)(x>>24);p[1]=(uint8_t)(x>>16);p[2]=(uint8_t)(x>>8);p[3]=(uint8_t)x; }
static inline uint32_t nova_net_r7_sum(const uint8_t *p,size_t len,uint32_t sum) {
    while(len>=2u) { sum+=nova_net_r7_get16(p);p+=2;len-=2; }
    if(len)sum+=(uint32_t)p[0]<<8;
    return sum;
}
static inline uint16_t nova_net_r7_checksum(const uint8_t *p,size_t len,uint32_t sum) {
    sum=nova_net_r7_sum(p,len,sum);while(sum>>16)sum=(sum&65535u)+(sum>>16);return (uint16_t)~sum;
}
static inline void nova_net_r7_fail(NOVA_NET_R7 *n,unsigned error) { n->error=error;n->status=NOVA_NET_R7_ERROR; }
static inline int nova_net_r7_emit(NOVA_NET_R7 *n,size_t len) {
    if(!n->send || !n->send(n->ctx,n->frame,len)) { nova_net_r7_fail(n,NOVA_NET_R7_SEND_ERROR);return 0; }
    n->tx_bytes+=len;return 1;
}
static inline void nova_net_r7_arp(NOVA_NET_R7 *n) {
    uint8_t *f=n->frame;size_t i;
    for(i=0;i<42;i++)f[i]=0;
    for(i=0;i<6;i++)f[i]=255;
    nova_net_r7_copy(f+6,n->mac,6);nova_net_r7_put16(f+12,0x806);
    nova_net_r7_put16(f+14,1);nova_net_r7_put16(f+16,0x800);f[18]=6;f[19]=4;nova_net_r7_put16(f+20,1);
    nova_net_r7_copy(f+22,n->mac,6);nova_net_r7_put32(f+28,n->local_ip);nova_net_r7_put32(f+38,n->next_hop);
    (void)nova_net_r7_emit(n,42);
}
static inline void nova_net_r7_tcp(NOVA_NET_R7 *n,uint32_t seq,uint8_t flags,const uint8_t *data,size_t len) {
    uint8_t *f=n->frame,*ip=f+14,*tcp=f+34;size_t i,thl=(flags&2)?24u:20u;uint32_t pseudo;
    for(i=0;i<34+thl;i++)f[i]=0;
    nova_net_r7_copy(f,n->peer_mac,6);nova_net_r7_copy(f+6,n->mac,6);nova_net_r7_put16(f+12,0x800);
    ip[0]=0x45;nova_net_r7_put16(ip+2,(uint16_t)(20+thl+len));nova_net_r7_put16(ip+4,n->ip_id++);nova_net_r7_put16(ip+6,0x4000);ip[8]=64;ip[9]=6;
    nova_net_r7_put32(ip+12,n->local_ip);nova_net_r7_put32(ip+16,n->remote_ip);nova_net_r7_put16(ip+10,nova_net_r7_checksum(ip,20,0));
    nova_net_r7_put16(tcp,n->local_port);nova_net_r7_put16(tcp+2,n->remote_port);nova_net_r7_put32(tcp+4,seq);
    if(flags&0x10)nova_net_r7_put32(tcp+8,n->receive_next);
    tcp[12]=(uint8_t)((thl/4u)<<4);tcp[13]=flags;nova_net_r7_put16(tcp+14,(uint16_t)(NOVA_NET_R7_RESPONSE_CAPACITY-n->response_length));
    if(flags&2) { tcp[20]=2;tcp[21]=4;nova_net_r7_put16(tcp+22,1460); }
    if(len)nova_net_r7_copy(tcp+thl,data,len);
    pseudo=nova_net_r7_sum(ip+12,8,6u+(uint32_t)(thl+len));
    nova_net_r7_put16(tcp+16,nova_net_r7_checksum(tcp,thl+len,pseudo));
    (void)nova_net_r7_emit(n,34+thl+len);
}
/* Stop-and-wait request segments: at most one data frame per call, including
 * tiny peer MSS/window values. Retries resend only bytes still unacknowledged. */
static inline void nova_net_r7_request(NOVA_NET_R7 *n,uint64_t now) {
    size_t offset,len;uint32_t seq;
    if(n->response_started)return;
    if(n->send_acked!=n->send_next) {
        seq=n->send_acked;offset=(uint32_t)(seq-(n->initial_seq+1));len=(uint32_t)(n->send_next-seq);
    } else {
        offset=(uint32_t)(n->send_next-(n->initial_seq+1));
        if(offset>=n->request_length || !n->peer_window)return;
        len=n->request_length-offset;if(len>n->peer_mss)len=n->peer_mss;if(len>n->peer_window)len=n->peer_window;
        seq=n->send_next;n->send_next+=(uint32_t)len;n->retry_ms=now;n->retries=0;
    }
    nova_net_r7_tcp(n,seq,0x18,n->request+offset,len);
}
static inline int nova_net_r7_clock(NOVA_NET_R7 *n,uint64_t now) {
    if(now<n->last_ms) { nova_net_r7_fail(n,NOVA_NET_R7_CLOCK);return 0; }
    n->last_ms=now;
    if(now-n->started_ms>=30000u) { nova_net_r7_fail(n,NOVA_NET_R7_TIMEOUT);return 0; }
    return 1;
}
static inline void nova_net_r7_init(NOVA_NET_R7 *n,const uint8_t mac[6],uint32_t local_ip,NOVA_NET_R7_SEND send,void *ctx) {
    n->status=NOVA_NET_R7_IDLE;n->error=0;n->completion=NOVA_NET_R7_COMPLETION_NONE;n->response_length=0;n->tx_bytes=0;n->rx_bytes=0;
    nova_net_r7_copy(n->mac,mac,6);n->local_ip=local_ip;n->send=send;n->ctx=ctx;n->generation=0;n->ip_id=0;
    n->mask=0xffffff00u;n->gateway=0;n->next_hop=0;
}
/* L26 : applique l'adresse, le masque et la passerelle recus du DHCP. */
static inline int nova_net_r7_configure(NOVA_NET_R7 *n,uint32_t local_ip,uint32_t mask,uint32_t gateway) {
    if(n->status==NOVA_NET_R7_ARP || n->status==NOVA_NET_R7_SYN || n->status==NOVA_NET_R7_RECEIVING)return 0;
    if(!local_ip || !mask || (mask&(~mask>>1)) || (gateway && (gateway&mask)!=(local_ip&mask)))return 0;
    n->local_ip=local_ip;n->mask=mask;n->gateway=gateway;return 1;
}
static inline int nova_net_r7_start(NOVA_NET_R7 *n,uint32_t ip,uint16_t port,const uint8_t *r,size_t len,uint64_t now) {
    if(n->status==NOVA_NET_R7_ARP || n->status==NOVA_NET_R7_SYN || n->status==NOVA_NET_R7_RECEIVING)return 0;
    n->response_length=0;n->error=0;n->completion=NOVA_NET_R7_COMPLETION_NONE;
    int local=(ip&n->mask)==(n->local_ip&n->mask);
    if(!r || !len || len>NOVA_NET_R7_REQUEST_CAPACITY || !port || !n->send || !ip || ip==n->local_ip ||
       (ip>>24)==127u || (ip>>24)>=224u || (local && ((ip&~n->mask)==0 || (ip&~n->mask)==~n->mask)) ||
       (!local && !n->gateway)) {
        nova_net_r7_fail(n,NOVA_NET_R7_ARGUMENT);return 0;
    }
    n->next_hop=local?ip:n->gateway; /* hors du reseau local : via la box */
    nova_net_r7_copy(n->request,r,len);n->request_length=len;n->remote_ip=ip;n->remote_port=port;
    n->generation++;n->initial_seq=0x4e4f0000u+n->generation*65537u;
    n->local_port=(uint16_t)(49152u+((n->generation-1u)&16383u));
    n->send_next=n->initial_seq+1;n->send_acked=n->initial_seq;n->receive_next=0;
    n->peer_mss=536;n->peer_window=0;n->response_started=0;n->fin_acked=0;n->peer_fin_received=0;
    n->started_ms=now;n->last_ms=now;n->retry_ms=now;n->retries=0;n->status=NOVA_NET_R7_ARP;
    nova_net_r7_arp(n);return n->status!=NOVA_NET_R7_ERROR;
}
static inline void nova_net_r7_receive(NOVA_NET_R7 *n,const uint8_t *f,size_t len,uint64_t now) {
    const uint8_t *ip,*tcp;size_t ihl,total,tlen,thl,payload,option;uint32_t seq,ack,pseudo;uint16_t peer_mss=536;uint8_t flags;
    if(n->status==NOVA_NET_R7_IDLE || n->status==NOVA_NET_R7_ERROR || !f || len<14u || len>1514u)return;
    if(n->status!=NOVA_NET_R7_DONE && !nova_net_r7_clock(n,now))return;
    if(!nova_net_r7_equal(f,n->mac,6))return;
    if(nova_net_r7_get16(f+12)==0x806u) {
        if(n->status!=NOVA_NET_R7_ARP || len<42u || nova_net_r7_get16(f+14)!=1 || nova_net_r7_get16(f+16)!=0x800 || f[18]!=6 || f[19]!=4 || nova_net_r7_get16(f+20)!=2 ||
           nova_net_r7_get32(f+28)!=n->next_hop || nova_net_r7_get32(f+38)!=n->local_ip || !nova_net_r7_equal(f+32,n->mac,6) || !nova_net_r7_equal(f+6,f+22,6) || (f[6]&1))return;
        n->rx_bytes+=len;nova_net_r7_copy(n->peer_mac,f+22,6);n->status=NOVA_NET_R7_SYN;n->retry_ms=now;n->retries=0;
        nova_net_r7_tcp(n,n->initial_seq,2,0,0);return;
    }
    /* ARP selects the outgoing next hop, not the incoming IPv4 source MAC:
     * a proxy/router may return this tuple through another unicast MAC.
     * Ethernet source is not authentication; IP/TCP checks below still apply. */
    if(n->status==NOVA_NET_R7_ARP || nova_net_r7_get16(f+12)!=0x800 || len<54u ||
       (f[6]&1u) || !(f[6]|f[7]|f[8]|f[9]|f[10]|f[11]))return;
    ip=f+14;ihl=(size_t)(ip[0]&15u)*4u;total=nova_net_r7_get16(ip+2);
    if((ip[0]>>4)!=4 || ihl<20u || ihl>60u || total<ihl+20u || total>1500u || total>len-14u ||
       (nova_net_r7_get16(ip+6)&0xbfffu) || ip[9]!=6 || nova_net_r7_get32(ip+12)!=n->remote_ip || nova_net_r7_get32(ip+16)!=n->local_ip || nova_net_r7_checksum(ip,ihl,0))return;
    tcp=ip+ihl;tlen=total-ihl;thl=(size_t)(tcp[12]>>4)*4u;
    if(thl<20u || thl>tlen || nova_net_r7_get16(tcp)!=n->remote_port || nova_net_r7_get16(tcp+2)!=n->local_port)return;
    pseudo=nova_net_r7_sum(ip+12,8,6u+(uint32_t)tlen);
    if(nova_net_r7_checksum(tcp,tlen,pseudo))return;
    seq=nova_net_r7_get32(tcp+4);ack=nova_net_r7_get32(tcp+8);flags=tcp[13];payload=tlen-thl;
    if(n->status==NOVA_NET_R7_SYN) {
        if(!(flags&0x10) || ack!=n->send_next)return;
        if(flags&4) { nova_net_r7_fail(n,NOVA_NET_R7_RESET);return; }
        if((flags&0x13)!=0x12 || payload)return;
        for(option=20;option<thl;) {
            uint8_t kind=tcp[option],olen;
            if(!kind)break;
            if(kind==1) { option++;continue; }
            if(option+1>=thl)return;
            olen=tcp[option+1];if(olen<2 || olen>thl-option)return;
            if(kind==2) { if(olen!=4 || !nova_net_r7_get16(tcp+option+2))return;peer_mss=nova_net_r7_get16(tcp+option+2); }
            option+=olen;
        }
        n->peer_mss=peer_mss>1460?1460:peer_mss;
        n->peer_window=nova_net_r7_get16(tcp+14);
        n->rx_bytes+=len;n->receive_next=seq+1;n->send_acked=ack;n->status=NOVA_NET_R7_RECEIVING;
        nova_net_r7_tcp(n,n->send_next,0x10,0,0);if(n->status==NOVA_NET_R7_ERROR)return;
        n->retries=0;n->retry_ms=now;nova_net_r7_request(n,now);return;
    }
    if(n->status==NOVA_NET_R7_RECEIVING && (flags&4)) {
        if(seq==n->receive_next)nova_net_r7_fail(n,NOVA_NET_R7_RESET);
        return;
    }
    /* Valid ACK range is small (<1461), using unsigned distances supports TCP wrap. */
    if(!(flags&0x10) || (uint32_t)(ack-(n->initial_seq+1))>(uint32_t)(n->send_next-(n->initial_seq+1)))return;
    if(n->status==NOVA_NET_R7_DONE) {
        if(ack==n->send_next)n->fin_acked=1;
        if(n->completion==NOVA_NET_R7_APPLICATION_FRAMED && !n->peer_fin_received &&
           (flags&0x17)==0x11 && !payload && seq==n->receive_next) {
            n->peer_fin_received=1;n->receive_next++;
        }
        if((flags&1) && seq+(uint32_t)payload+1==n->receive_next)nova_net_r7_tcp(n,n->send_next-(n->fin_acked?0u:1u),n->fin_acked?0x10:0x11,0,0);
        return;
    }
    if(seq!=n->receive_next) { if(!(flags&4))nova_net_r7_tcp(n,n->send_next,0x10,0,0);return; }
    if(flags&4) { nova_net_r7_fail(n,NOVA_NET_R7_RESET);return; }
    if(flags&2)return;
    n->rx_bytes+=len;
    n->peer_window=nova_net_r7_get16(tcp+14);
    if(ack!=n->send_acked && (uint32_t)(ack-n->send_acked)<0x80000000u) { n->send_acked=ack;n->retry_ms=now;n->retries=0; }
    if(payload || (flags&1)) {
        if(payload>NOVA_NET_R7_RESPONSE_CAPACITY-n->response_length) { nova_net_r7_fail(n,NOVA_NET_R7_OVERFLOW);return; }
        n->response_started=1;nova_net_r7_copy(n->response+n->response_length,tcp+thl,payload);n->response_length+=payload;n->receive_next+=(uint32_t)payload;
        if(flags&1)n->receive_next++;
        nova_net_r7_tcp(n,n->send_next,(flags&1)?0x11:0x10,0,0);
        if((flags&1) && n->status!=NOVA_NET_R7_ERROR) { n->send_next++;n->status=NOVA_NET_R7_DONE;n->completion=NOVA_NET_R7_PEER_FIN;n->peer_fin_received=1; }
    } else if(n->send_acked==n->send_next)nova_net_r7_request(n,now);
}
static inline void nova_net_r7_tick(NOVA_NET_R7 *n,uint64_t now) {
    if(n->status!=NOVA_NET_R7_ARP && n->status!=NOVA_NET_R7_SYN && n->status!=NOVA_NET_R7_RECEIVING)return;
    if(!nova_net_r7_clock(n,now) || now-n->retry_ms<1000u)return;
    if(n->status==NOVA_NET_R7_RECEIVING && (n->response_started ||
       (n->send_acked==n->send_next && (uint32_t)(n->send_next-(n->initial_seq+1))>=n->request_length)))return;
    if(n->retries>=3u) { nova_net_r7_fail(n,NOVA_NET_R7_TIMEOUT);return; }
    n->retries++;n->retry_ms=now;
    if(n->status==NOVA_NET_R7_ARP)nova_net_r7_arp(n);
    else if(n->status==NOVA_NET_R7_SYN)nova_net_r7_tcp(n,n->initial_seq,2,0,0);
    else nova_net_r7_request(n,now);
}
/* Caller MUST first validate complete bounded application framing (e.g. exact
 * HTTP Content-Length). This function does no HTTP parsing and does not claim
 * to have received peer FIN. Invalid/premature finish has no side effects.
 * DONE is idempotent. The next start selects a fresh ephemeral local port. */
static inline int nova_net_r7_finish(NOVA_NET_R7 *n) {
    if(n->status==NOVA_NET_R7_DONE)return 1;
    if(n->status!=NOVA_NET_R7_RECEIVING || !n->response_length ||
       n->send_acked!=n->send_next ||
       (uint32_t)(n->send_next-(n->initial_seq+1))!=n->request_length)return 0;
    nova_net_r7_tcp(n,n->send_next,0x11,0,0);
    if(n->status==NOVA_NET_R7_ERROR)return 0;
    n->send_next++;n->completion=NOVA_NET_R7_APPLICATION_FRAMED;n->status=NOVA_NET_R7_DONE;
    return 1;
}
#endif
