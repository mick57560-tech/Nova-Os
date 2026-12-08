#ifndef NOVA_TCP_L27_H
#define NOVA_TCP_L27_H
/* MJOS NOVA - L27 : TCP en flux (code MJ Technology).
 * Une connexion IPv4 a la fois, envois et receptions multiples, accuses de
 * reception, fenetre, retransmission (go-back-N), fermeture propre.
 * Utilise par HTTPS (TLS a besoin de plusieurs allers-retours).
 * Limites : pas d'options de fenetre etendue ni SACK ; segments hors ordre
 * ignores (re-demandes par accuse en double). Aucune attente bloquante :
 * l'appelant fournit les trames recues et une horloge en millisecondes. */
#include "nova_net_r7.h"
enum { NT27_IDLE, NT27_ARP, NT27_SYN, NT27_OPEN, NT27_PEER_CLOSED, NT27_CLOSED, NT27_ERROR };
enum { NT27_OK, NT27_ARGUMENT, NT27_SEND_ERROR, NT27_TIMEOUT, NT27_RESET, NT27_CLOCK };
#define NT27_TX 16384u
#define NT27_RX 32768u
typedef struct {
    unsigned state,error;
    uint8_t mac[6],peer_mac[6],frame[1514];
    uint32_t local_ip,remote_ip,mask,gateway,next_hop;
    uint16_t local_port,remote_port,ip_id,peer_mss,last_window;
    uint32_t iss,snd_una,snd_nxt,rcv_nxt,peer_wnd,generation;
    uint8_t tx[NT27_TX];size_t tx_len;       /* tx[0] = octet de numero snd_una */
    uint8_t rx[NT27_RX];size_t rx_head,rx_len;
    int fin_queued,fin_sent,fin_acked,peer_fin;
    uint64_t last_ms,progress_ms,retry_ms,rto_ms;unsigned retries;
    NOVA_NET_R7_SEND send;void *ctx;
    uint64_t tx_bytes,rx_bytes;
} NOVA_TCP27;

static inline void nt27_fail(NOVA_TCP27 *n,unsigned e){n->error=e;n->state=NT27_ERROR;}
static inline int nt27_emit(NOVA_TCP27 *n,size_t len){
    if(!n->send||!n->send(n->ctx,n->frame,len)){nt27_fail(n,NT27_SEND_ERROR);return 0;}
    n->tx_bytes+=len;return 1;
}
static inline uint16_t nt27_window(const NOVA_TCP27 *n){size_t f=NT27_RX-n->rx_len;return (uint16_t)(f>65535u?65535u:f);}
static inline void nt27_arp(NOVA_TCP27 *n){
    uint8_t *f=n->frame;size_t i;for(i=0;i<42;i++)f[i]=0;for(i=0;i<6;i++)f[i]=255;
    nova_net_r7_copy(f+6,n->mac,6);nova_net_r7_put16(f+12,0x806);nova_net_r7_put16(f+14,1);nova_net_r7_put16(f+16,0x800);
    f[18]=6;f[19]=4;nova_net_r7_put16(f+20,1);nova_net_r7_copy(f+22,n->mac,6);nova_net_r7_put32(f+28,n->local_ip);nova_net_r7_put32(f+38,n->next_hop);
    (void)nt27_emit(n,42);
}
static inline void nt27_segment(NOVA_TCP27 *n,uint32_t seq,uint8_t flags,const uint8_t *data,size_t len){
    uint8_t *f=n->frame,*ip=f+14,*tcp=f+34;size_t i,thl=(flags&2)?24u:20u;uint32_t pseudo;
    for(i=0;i<34+thl;i++)f[i]=0;
    nova_net_r7_copy(f,n->peer_mac,6);nova_net_r7_copy(f+6,n->mac,6);nova_net_r7_put16(f+12,0x800);
    ip[0]=0x45;nova_net_r7_put16(ip+2,(uint16_t)(20+thl+len));nova_net_r7_put16(ip+4,n->ip_id++);nova_net_r7_put16(ip+6,0x4000);ip[8]=64;ip[9]=6;
    nova_net_r7_put32(ip+12,n->local_ip);nova_net_r7_put32(ip+16,n->remote_ip);nova_net_r7_put16(ip+10,nova_net_r7_checksum(ip,20,0));
    nova_net_r7_put16(tcp,n->local_port);nova_net_r7_put16(tcp+2,n->remote_port);nova_net_r7_put32(tcp+4,seq);
    if(flags&0x10)nova_net_r7_put32(tcp+8,n->rcv_nxt);
    n->last_window=nt27_window(n);
    tcp[12]=(uint8_t)((thl/4u)<<4);tcp[13]=flags;nova_net_r7_put16(tcp+14,n->last_window);
    if(flags&2){tcp[20]=2;tcp[21]=4;nova_net_r7_put16(tcp+22,1460);}
    if(len)nova_net_r7_copy(tcp+thl,data,len);
    pseudo=nova_net_r7_sum(ip+12,8,6u+(uint32_t)(thl+len));
    nova_net_r7_put16(tcp+16,nova_net_r7_checksum(tcp,thl+len,pseudo));
    (void)nt27_emit(n,34+thl+len);
}
static inline void nt27_ack(NOVA_TCP27 *n){nt27_segment(n,n->snd_nxt,0x10,0,0);}
/* Envoie ce que la fenetre du serveur permet (4 segments au plus par appel). */
static inline void nt27_output(NOVA_TCP27 *n,uint64_t now){
    if(n->state!=NT27_OPEN&&n->state!=NT27_PEER_CLOSED)return;
    for(int burst=0;burst<4&&n->state!=NT27_ERROR;burst++){
        uint32_t inflight=n->snd_nxt-n->snd_una-(n->fin_sent?1u:0u);
        size_t unsent=n->tx_len>inflight?n->tx_len-inflight:0;
        if(unsent){
            uint32_t room=n->peer_wnd>inflight?n->peer_wnd-inflight:0;
            if(!room)return; /* fenetre fermee : sonde envoyee par le minuteur */
            size_t len=unsent;if(len>n->peer_mss)len=n->peer_mss;if(len>room)len=room;
            if(inflight==0){n->retry_ms=now;}
            nt27_segment(n,n->snd_nxt,0x18,n->tx+inflight,len);n->snd_nxt+=(uint32_t)len;continue;
        }
        if(n->fin_queued&&!n->fin_sent){
            if(n->snd_una==n->snd_nxt)n->retry_ms=now;
            nt27_segment(n,n->snd_nxt,0x11,0,0);n->snd_nxt++;n->fin_sent=1;
        }
        return;
    }
}
static inline void nt27_init(NOVA_TCP27 *n,const uint8_t mac[6],NOVA_NET_R7_SEND send,void *ctx){
    uint32_t g=n->generation;volatile uint8_t *p=(volatile uint8_t *)n;for(size_t i=0;i<sizeof(*n);i++)p[i]=0;
    n->generation=g;nova_net_r7_copy(n->mac,mac,6);n->send=send;n->ctx=ctx;n->state=NT27_IDLE;n->mask=0xffffff00u;
}
static inline int nt27_configure(NOVA_TCP27 *n,uint32_t ip,uint32_t mask,uint32_t gateway){
    if(!ip||!mask||(mask&(~mask>>1))||(gateway&&(gateway&mask)!=(ip&mask)))return 0;
    n->local_ip=ip;n->mask=mask;n->gateway=gateway;return 1;
}
static inline int nt27_busy(const NOVA_TCP27 *n){return n->state==NT27_ARP||n->state==NT27_SYN||n->state==NT27_OPEN||n->state==NT27_PEER_CLOSED;}
static inline int nt27_connect(NOVA_TCP27 *n,uint32_t ip,uint16_t port,uint64_t now,uint32_t seed){
    if(nt27_busy(n)||!n->local_ip||!ip||!port||ip==n->local_ip||(ip>>24)==127u||(ip>>24)>=224u){nt27_fail(n,NT27_ARGUMENT);return 0;}
    int local=(ip&n->mask)==(n->local_ip&n->mask);
    if(!local&&!n->gateway){nt27_fail(n,NT27_ARGUMENT);return 0;}
    n->next_hop=local?ip:n->gateway;n->remote_ip=ip;n->remote_port=port;n->error=0;
    n->generation++;n->local_port=(uint16_t)(49152u+((seed^(n->generation*7919u))&16383u));
    n->iss=seed*2654435761u+n->generation*65537u;n->snd_una=n->snd_nxt=n->iss;n->rcv_nxt=0;
    n->peer_mss=536;n->peer_wnd=0;n->tx_len=0;n->rx_head=n->rx_len=0;
    n->fin_queued=n->fin_sent=n->fin_acked=n->peer_fin=0;
    n->last_ms=n->progress_ms=n->retry_ms=now;n->rto_ms=1000;n->retries=0;n->state=NT27_ARP;
    nt27_arp(n);return n->state!=NT27_ERROR;
}
static inline size_t nt27_write(NOVA_TCP27 *n,const uint8_t *d,size_t len){
    if((n->state!=NT27_OPEN&&n->state!=NT27_PEER_CLOSED)||n->fin_queued)return 0;
    size_t room=NT27_TX-n->tx_len;if(len>room)len=room;
    nova_net_r7_copy(n->tx+n->tx_len,d,len);n->tx_len+=len;return len;
}
static inline size_t nt27_read(NOVA_TCP27 *n,uint8_t *out,size_t cap){
    size_t got=0;
    while(got<cap&&n->rx_len){out[got++]=n->rx[n->rx_head];n->rx_head=(n->rx_head+1u)%NT27_RX;n->rx_len--;}
    /* Fenetre rouverte nettement : on previent le serveur. */
    if(got&&n->state==NT27_OPEN&&nt27_window(n)>=(uint32_t)n->last_window+2920u)nt27_ack(n);
    return got;
}
/* Plus rien ne viendra : le serveur a ferme et tout a ete lu. */
static inline int nt27_eof(const NOVA_TCP27 *n){return n->peer_fin&&!n->rx_len;}
static inline void nt27_close(NOVA_TCP27 *n){if(n->state==NT27_OPEN||n->state==NT27_PEER_CLOSED)n->fin_queued=1;}
static inline void nt27_abort(NOVA_TCP27 *n){
    if(n->state==NT27_OPEN||n->state==NT27_PEER_CLOSED)nt27_segment(n,n->snd_nxt,0x14,0,0);
    if(n->state!=NT27_ERROR)n->state=NT27_IDLE;
}
static inline void nt27_receive(NOVA_TCP27 *n,const uint8_t *f,size_t len,uint64_t now){
    const uint8_t *ip,*tcp;size_t ihl,total,tlen,thl,payload;uint32_t seq,ack,pseudo;uint8_t flags;
    if(!nt27_busy(n)||!f||len<14u||len>1514u)return;
    if(!nova_net_r7_equal(f,n->mac,6))return;
    if(nova_net_r7_get16(f+12)==0x806u){
        if(n->state!=NT27_ARP||len<42u||nova_net_r7_get16(f+14)!=1||nova_net_r7_get16(f+16)!=0x800||f[18]!=6||f[19]!=4||nova_net_r7_get16(f+20)!=2||
           nova_net_r7_get32(f+28)!=n->next_hop||nova_net_r7_get32(f+38)!=n->local_ip||(f[22]&1))return;
        nova_net_r7_copy(n->peer_mac,f+22,6);n->state=NT27_SYN;n->retry_ms=now;n->retries=0;n->rx_bytes+=len;
        nt27_segment(n,n->iss,2,0,0);return;
    }
    if(n->state==NT27_ARP||nova_net_r7_get16(f+12)!=0x800||len<54u||(f[6]&1u))return;
    ip=f+14;ihl=(size_t)(ip[0]&15u)*4u;total=nova_net_r7_get16(ip+2);
    if((ip[0]>>4)!=4||ihl<20u||ihl>60u||total<ihl+20u||total>1500u||total>len-14u||
       (nova_net_r7_get16(ip+6)&0xbfffu)||ip[9]!=6||nova_net_r7_get32(ip+12)!=n->remote_ip||nova_net_r7_get32(ip+16)!=n->local_ip||nova_net_r7_checksum(ip,ihl,0))return;
    tcp=ip+ihl;tlen=total-ihl;thl=(size_t)(tcp[12]>>4)*4u;
    if(thl<20u||thl>tlen||nova_net_r7_get16(tcp)!=n->remote_port||nova_net_r7_get16(tcp+2)!=n->local_port)return;
    pseudo=nova_net_r7_sum(ip+12,8,6u+(uint32_t)tlen);if(nova_net_r7_checksum(tcp,tlen,pseudo))return;
    seq=nova_net_r7_get32(tcp+4);ack=nova_net_r7_get32(tcp+8);flags=tcp[13];payload=tlen-thl;
    if(n->state==NT27_SYN){
        if(!(flags&0x10)||ack!=n->iss+1u)return;
        if(flags&4){nt27_fail(n,NT27_RESET);return;}
        if((flags&0x13)!=0x12)return;
        uint16_t mss=536;
        for(size_t o=20;o<thl;){uint8_t k=tcp[o];if(!k)break;if(k==1){o++;continue;}if(o+1>=thl)return;uint8_t ol=tcp[o+1];if(ol<2||ol>thl-o)return;
            if(k==2&&ol==4)mss=nova_net_r7_get16(tcp+o+2);o+=ol;}
        n->peer_mss=mss<64?64:mss>1460?1460:mss;n->peer_wnd=nova_net_r7_get16(tcp+14);
        n->rcv_nxt=seq+1u;n->snd_una=n->snd_nxt=n->iss+1u;n->state=NT27_OPEN;n->retries=0;n->rto_ms=1000;
        n->progress_ms=now;n->rx_bytes+=len;nt27_ack(n);nt27_output(n,now);return;
    }
    if(flags&4){ if(seq==n->rcv_nxt)nt27_fail(n,NT27_RESET);return; }
    if(flags&2)return;
    n->rx_bytes+=len;
    if(flags&0x10){
        uint32_t adv=ack-n->snd_una,maxadv=n->snd_nxt-n->snd_una;
        if(adv&&adv<=maxadv){
            uint32_t data=adv;if(n->fin_sent&&ack==n->snd_nxt){data--;n->fin_acked=1;}
            if(data>n->tx_len)data=(uint32_t)n->tx_len;
            for(size_t i=data;i<n->tx_len;i++)n->tx[i-data]=n->tx[i];n->tx_len-=data;
            n->snd_una=ack;n->retries=0;n->rto_ms=1000;n->retry_ms=now;n->progress_ms=now;
        }
        if(adv<=maxadv)n->peer_wnd=nova_net_r7_get16(tcp+14);
    }
    if(payload||(flags&1)){
        const uint8_t *d=tcp+thl;uint32_t off=n->rcv_nxt-seq;
        if(off<=payload&&!n->peer_fin){ /* segment attendu (eventuellement deja en partie recu) */
            size_t fresh=payload-off,room=NT27_RX-n->rx_len,take=fresh<room?fresh:room;
            for(size_t i=0;i<take;i++)n->rx[(n->rx_head+n->rx_len+i)%NT27_RX]=d[off+i];
            n->rx_len+=take;n->rcv_nxt+=(uint32_t)take;if(take)n->progress_ms=now;
            if((flags&1)&&take==fresh){n->rcv_nxt++;n->peer_fin=1;n->progress_ms=now;if(n->state==NT27_OPEN)n->state=NT27_PEER_CLOSED;}
        }
        nt27_ack(n);
    }
    if(n->peer_fin&&n->fin_acked&&n->state!=NT27_ERROR){n->state=NT27_CLOSED;return;}
    nt27_output(n,now);
}
static inline void nt27_tick(NOVA_TCP27 *n,uint64_t now){
    if(!nt27_busy(n))return;
    if(now<n->last_ms){nt27_fail(n,NT27_CLOCK);return;}n->last_ms=now;
    if(now-n->progress_ms>=30000u){nt27_fail(n,NT27_TIMEOUT);return;}
    if(n->state==NT27_ARP||n->state==NT27_SYN){
        if(now-n->retry_ms<1000u)return;
        if(n->retries>=4u){nt27_fail(n,NT27_TIMEOUT);return;}
        n->retries++;n->retry_ms=now;if(n->state==NT27_ARP)nt27_arp(n);else nt27_segment(n,n->iss,2,0,0);return;
    }
    if(n->snd_una!=n->snd_nxt){
        if(now-n->retry_ms<n->rto_ms)return;
        if(n->retries>=6u){nt27_fail(n,NT27_TIMEOUT);return;}
        n->retries++;n->retry_ms=now;if(n->rto_ms<8000u)n->rto_ms*=2u;
        n->snd_nxt=n->snd_una;n->fin_sent=0; /* tout renvoyer depuis le dernier accuse */
        nt27_output(n,now);
    }else if(n->tx_len&&!n->peer_wnd&&now-n->retry_ms>=n->rto_ms){
        n->retry_ms=now;nt27_segment(n,n->snd_nxt,0x18,n->tx,1);n->snd_nxt++; /* sonde de fenetre */
    }else nt27_output(n,now);
}
#endif
