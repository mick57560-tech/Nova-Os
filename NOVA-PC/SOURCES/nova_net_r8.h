#ifndef NOVA_NET_R8_H
#define NOVA_NET_R8_H
#include "nova_net_r7.h"
/* Local/offline protocol milestone. No boot-time activation, sockets, heap,
 * firmware service, disk access or hidden host fallback. Caller polls hardware,
 * supplies monotonic milliseconds and explicitly authorizes each start().
 * Address integers use network significance, e.g. 10.0.2.15 = 0x0a00020f.
 *
 * UDP/IPv4: Ethernet MTU 1500, no fragments/VLAN/routing/reassembly.
 * DHCP: one directly attached server, initial allocation and lease expiry only;
 * no renewal/rebinding, relay, option overload/concatenation, conflict probe/DECLINE,
 * persistent leases or randomized startup/backoff. Deliberately NOT a complete
 * production DHCP client. ACK options alone form the final configuration.
 * DNS: one explicit IPv4 server/next hop, A/IN <=512-byte UDP, one query at a time.
 * No CNAME following, TCP fallback, IPv6, EDNS, DNSSEC, search suffix or cache.
 * All received names are restricted to ASCII letters/digits/hyphens and dots;
 * records with other valid DNS label bytes (e.g. underscores) reject the packet.
 * ID and source port are caller-supplied, NOT generated with secure entropy here.
 * Without an entropy source and TCP fallback this is not an Internet resolver.
 * TTL zero is a valid immediate result; TTL is exposed, never used for caching.
 * TLS/HTTPS and certificate verification are absent; this module cannot bypass
 * them. References: RFC 768, 1035, 2131, 2132, 5452, 6842 (network R8 document).
 */
enum {NOVA_R8_OK,NOVA_R8_ARGUMENT,NOVA_R8_SEND_ERROR,NOVA_R8_TIMEOUT,
      NOVA_R8_CLOCK,NOVA_R8_DHCP_NAK,NOVA_R8_LEASE_EXPIRED,
      NOVA_R8_DNS_NXDOMAIN,NOVA_R8_DNS_NODATA,NOVA_R8_DNS_TRUNCATED,
      NOVA_R8_DNS_ALIAS,NOVA_R8_DNS_RCODE};
enum {NOVA_R8_DHCP_IDLE,NOVA_R8_DHCP_SELECTING,NOVA_R8_DHCP_REQUESTING,
      NOVA_R8_DHCP_BOUND,NOVA_R8_DHCP_EXPIRED,NOVA_R8_DHCP_ERROR};
enum {NOVA_R8_DNS_IDLE,NOVA_R8_DNS_ARP,NOVA_R8_DNS_WAIT,
      NOVA_R8_DNS_DONE,NOVA_R8_DNS_ERROR};
typedef struct {uint32_t address,mask,router,dns,server,lease_s;} NOVA_R8_IPV4_CONFIG;
typedef struct {
    const uint8_t *data;size_t size;uint32_t source,destination;
    uint16_t source_port,destination_port;
} NOVA_R8_UDP_VIEW;
typedef struct {
    unsigned state,error,retries;NOVA_R8_IPV4_CONFIG config;
    uint8_t mac[6],frame[1514];uint32_t xid,offered,server;
    uint64_t started_ms,last_ms,retry_ms,request_ms;
    NOVA_NET_R7_SEND send;void *ctx;
} NOVA_R8_DHCP;
typedef struct {
    unsigned state,error,retries;uint32_t address,ttl_s;
    uint32_t local_ip,server_ip,next_hop_ip;
    uint16_t id,port,ip_id;uint8_t mac[6],peer_mac[6],frame[1514],query[271];
    char host[254];size_t query_size;
    uint64_t started_ms,last_ms,retry_ms;
    NOVA_NET_R7_SEND send;void *ctx;
} NOVA_R8_DNS;
static inline void nova_r8_zero(void *p,size_t n){uint8_t *b=p;for(size_t i=0;i<n;i++)b[i]=0;}
static inline int nova_r8_mac_valid(const uint8_t *m){
    return m&&!(m[0]&1u)&&(m[0]|m[1]|m[2]|m[3]|m[4]|m[5]);
}
static inline int nova_r8_broadcast_mac(const uint8_t *m){
    for(unsigned i=0;i<6u;i++)if(m[i]!=255u)return 0;return 1;
}
static inline int nova_r8_unicast(uint32_t ip){return (ip>>24)!=0u&&(ip>>24)!=127u&&(ip>>24)<224u;}
static inline int nova_r8_same_name(const char *a,const char *b){
    for(size_t i=0;i<254u;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}return 0;
}
/* View is borrowed until the caller returns the RX descriptor. An absent UDP
 * checksum is legal in IPv4; every nonzero checksum is validated. Ethernet
 * padding is ignored, but UDP length must equal the complete IPv4 payload. */
static inline int nova_r8_udp_read(const uint8_t *f,size_t n,const uint8_t mac[6],int broadcast,NOVA_R8_UDP_VIEW *v){
    if(!f||!mac||!v||n<42u||n>1514u||!nova_r8_mac_valid(f+6)||
       (!nova_net_r7_equal(f,mac,6)&&!(broadcast&&nova_r8_broadcast_mac(f)))||nova_net_r7_get16(f+12)!=0x800u)return 0;
    const uint8_t *ip=f+14;size_t ihl=(size_t)(ip[0]&15u)*4u,total=nova_net_r7_get16(ip+2);
    if((ip[0]>>4)!=4u||ihl<20u||ihl>60u||total<ihl+8u||total>1500u||total>n-14u||
       (nova_net_r7_get16(ip+6)&0xbfffu)||ip[9]!=17u||!ip[8]||nova_net_r7_checksum(ip,ihl,0)||!nova_r8_unicast(nova_net_r7_get32(ip+12)))return 0;
    const uint8_t *u=ip+ihl;size_t size=nova_net_r7_get16(u+4);
    if(size<8u||size!=total-ihl)return 0;
    uint32_t sum=nova_net_r7_sum(ip+12,8,17u+(uint32_t)size);
    if(nova_net_r7_get16(u+6)&&nova_net_r7_checksum(u,size,sum))return 0;
    v->data=u+8;v->size=size-8;v->source=nova_net_r7_get32(ip+12);v->destination=nova_net_r7_get32(ip+16);
    v->source_port=nova_net_r7_get16(u);v->destination_port=nova_net_r7_get16(u+2);return 1;
}
/* Payload must not alias frame: DHCP writes its payload at frame+42 beforehand
 * and passes that exact address; the byte copy remains safe for that case. */
static inline size_t nova_r8_udp_frame(uint8_t *f,const uint8_t mac[6],const uint8_t peer[6],uint32_t local,uint32_t remote,uint16_t sport,uint16_t dport,const uint8_t *data,size_t size,uint16_t id){
    if(!f||!mac||!peer||(!data&&size)||size>1472u||!sport||!dport)return 0;
    nova_r8_zero(f,42u);nova_net_r7_copy(f,peer,6);nova_net_r7_copy(f+6,mac,6);nova_net_r7_put16(f+12,0x800u);
    uint8_t *ip=f+14,*u=f+34;ip[0]=0x45;ip[8]=64;ip[9]=17;
    nova_net_r7_put16(ip+2,(uint16_t)(28u+size));nova_net_r7_put16(ip+4,id);nova_net_r7_put16(ip+6,0x4000u);
    nova_net_r7_put32(ip+12,local);nova_net_r7_put32(ip+16,remote);nova_net_r7_put16(ip+10,nova_net_r7_checksum(ip,20,0));
    nova_net_r7_put16(u,sport);nova_net_r7_put16(u+2,dport);nova_net_r7_put16(u+4,(uint16_t)(8u+size));
    if(size)nova_net_r7_copy(u+8,data,size);
    uint16_t c=nova_net_r7_checksum(u,8u+size,nova_net_r7_sum(ip+12,8,17u+(uint32_t)(8u+size)));
    nova_net_r7_put16(u+6,c?c:65535u);return 42u+size;
}
static inline void nova_r8_dhcp_fail(NOVA_R8_DHCP *d,unsigned error){
    d->state=NOVA_R8_DHCP_ERROR;d->error=error;nova_r8_zero(&d->config,sizeof(d->config));
}
static inline int nova_r8_dhcp_clock(NOVA_R8_DHCP *d,uint64_t now){
    if(now<d->last_ms){nova_r8_dhcp_fail(d,NOVA_R8_CLOCK);return 0;}d->last_ms=now;
    if(d->state==NOVA_R8_DHCP_BOUND){
        if(d->config.lease_s!=UINT32_MAX&&now-d->request_ms>=(uint64_t)d->config.lease_s*1000u){
            d->state=NOVA_R8_DHCP_EXPIRED;d->error=NOVA_R8_LEASE_EXPIRED;nova_r8_zero(&d->config,sizeof(d->config));return 0;
        }
    }else if(now-d->started_ms>=32000u){nova_r8_dhcp_fail(d,NOVA_R8_TIMEOUT);return 0;}
    return 1;
}
static inline void nova_r8_dhcp_emit(NOVA_R8_DHCP *d,uint64_t now){
    static const uint8_t broadcast[6]={255,255,255,255,255,255};
    uint8_t *p=d->frame+42;nova_r8_zero(p,300u);p[0]=1;p[1]=1;p[2]=6;
    nova_net_r7_put32(p+4,d->xid);uint64_t secs=(now-d->started_ms)/1000u;
    nova_net_r7_put16(p+8,(uint16_t)(secs>65535u?65535u:secs));nova_net_r7_put16(p+10,0x8000u);nova_net_r7_copy(p+28,d->mac,6);
    nova_net_r7_put32(p+236,0x63825363u);size_t at=240;
    p[at++]=53;p[at++]=1;p[at++]=(uint8_t)(d->state==NOVA_R8_DHCP_SELECTING?1:3);
    p[at++]=61;p[at++]=7;p[at++]=1;nova_net_r7_copy(p+at,d->mac,6);at+=6;
    if(d->state==NOVA_R8_DHCP_REQUESTING){
        p[at++]=50;p[at++]=4;nova_net_r7_put32(p+at,d->offered);at+=4;
        p[at++]=54;p[at++]=4;nova_net_r7_put32(p+at,d->server);at+=4;
    }
    p[at++]=55;p[at++]=4;p[at++]=1;p[at++]=3;p[at++]=6;p[at++]=51;
    p[at++]=57;p[at++]=2;nova_net_r7_put16(p+at,576u);at+=2;p[at]=255;
    size_t n=nova_r8_udp_frame(d->frame,d->mac,broadcast,0,UINT32_MAX,68,67,p,300u,0);
    if(!d->send||!d->send(d->ctx,d->frame,n))nova_r8_dhcp_fail(d,NOVA_R8_SEND_ERROR);
}
static inline void nova_r8_dhcp_init(NOVA_R8_DHCP *d,const uint8_t mac[6],NOVA_NET_R7_SEND send,void *ctx){
    if(!d)return;nova_r8_zero(d,sizeof(*d));if(mac)nova_net_r7_copy(d->mac,mac,6);d->send=send;d->ctx=ctx;
}
static inline int nova_r8_dhcp_start(NOVA_R8_DHCP *d,uint32_t xid,uint64_t now){
    if(!d)return 0;if(d->state==NOVA_R8_DHCP_SELECTING||d->state==NOVA_R8_DHCP_REQUESTING||d->state==NOVA_R8_DHCP_BOUND)return 0;
    nova_r8_zero(&d->config,sizeof(d->config));d->error=0;
    if(!xid||!nova_r8_mac_valid(d->mac)||!d->send){nova_r8_dhcp_fail(d,NOVA_R8_ARGUMENT);return 0;}
    d->xid=xid;d->offered=d->server=0;d->started_ms=d->last_ms=d->retry_ms=now;d->request_ms=0;d->retries=0;d->state=NOVA_R8_DHCP_SELECTING;
    nova_r8_dhcp_emit(d,now);return d->state!=NOVA_R8_DHCP_ERROR;
}
typedef struct {NOVA_R8_IPV4_CONFIG config;unsigned type,seen;} NOVA_R8_DHCP_OPTIONS;
static inline int nova_r8_dhcp_options(const uint8_t *p,size_t n,const uint8_t mac[6],NOVA_R8_DHCP_OPTIONS *o){
    nova_r8_zero(o,sizeof(*o));size_t at=240;
    while(at<n){unsigned tag=p[at++];if(tag==255u)return (o->seen&3u)==3u;if(!tag)continue;
        if(at>=n)return 0;size_t len=p[at++];if(len>n-at)return 0;
        unsigned bit=0;uint32_t *value=0;
        switch(tag){
        case 53:bit=1;if(len!=1u)return 0;o->type=p[at];break;
        case 54:bit=2;value=&o->config.server;break;
        case 1:bit=4;value=&o->config.mask;break;
        case 3:bit=8;value=&o->config.router;if(!len||len%4u)return 0;break;
        case 6:bit=16;value=&o->config.dns;if(!len||len%4u)return 0;break;
        case 51:bit=32;value=&o->config.lease_s;break;
        case 61:bit=64;if(len!=7u||p[at]!=1u||!nova_net_r7_equal(p+at+1,mac,6))return 0;break;
        case 52:return 0; /* option overload is explicitly unsupported */
        default:break;
        }
        if(bit){if(o->seen&bit)return 0;o->seen|=bit;
            if(value){if((tag!=3u&&tag!=6u)&&len!=4u)return 0;*value=nova_net_r7_get32(p+at);}
        }at+=len;
    }return 0;
}
static inline void nova_r8_dhcp_receive(NOVA_R8_DHCP *d,const uint8_t *f,size_t n,uint64_t now){
    if(!d||(d->state!=NOVA_R8_DHCP_SELECTING&&d->state!=NOVA_R8_DHCP_REQUESTING))return;
    if(!nova_r8_dhcp_clock(d,now))return;NOVA_R8_UDP_VIEW v;
    if(!nova_r8_udp_read(f,n,d->mac,1,&v)||v.source_port!=67u||v.destination_port!=68u||v.size<240u)return;
    const uint8_t *p=v.data;uint32_t offered=nova_net_r7_get32(p+16);
    if(p[0]!=2u||p[1]!=1u||p[2]!=6u||p[3]||nova_net_r7_get32(p+4)!=d->xid||
       nova_net_r7_get32(p+12)||nova_net_r7_get32(p+24)||!nova_net_r7_equal(p+28,d->mac,6)||nova_net_r7_get32(p+236)!=0x63825363u||
       (v.destination!=UINT32_MAX&&v.destination!=offered))return;
    NOVA_R8_DHCP_OPTIONS o;if(!nova_r8_dhcp_options(p,v.size,d->mac,&o)||!nova_r8_unicast(o.config.server)||v.source!=o.config.server)return;
    if(d->state==NOVA_R8_DHCP_SELECTING){
        if(o.type!=2u||!nova_r8_unicast(offered))return;
        d->offered=offered;d->server=o.config.server;d->request_ms=now;d->retry_ms=now;d->retries=0;d->state=NOVA_R8_DHCP_REQUESTING;nova_r8_dhcp_emit(d,now);return;
    }
    if(o.config.server!=d->server)return;
    if(o.type==6u){nova_r8_dhcp_fail(d,NOVA_R8_DHCP_NAK);return;}
    if(o.type!=5u||offered!=d->offered||!(o.seen&32u)||!o.config.lease_s)return;
    if(o.seen&4u){uint32_t inverse=~o.config.mask;if(inverse&(inverse+1u))return;
        if(o.config.mask!=UINT32_MAX&&((offered&inverse)==0u||(offered&inverse)==inverse))return;
    }
    if(((o.seen&8u)&&!nova_r8_unicast(o.config.router))||((o.seen&16u)&&!nova_r8_unicast(o.config.dns)))return;
    o.config.address=offered;d->config=o.config;d->state=NOVA_R8_DHCP_BOUND;
    (void)nova_r8_dhcp_clock(d,now);
}
static inline void nova_r8_dhcp_tick(NOVA_R8_DHCP *d,uint64_t now){
    if(!d||(d->state!=NOVA_R8_DHCP_SELECTING&&d->state!=NOVA_R8_DHCP_REQUESTING&&d->state!=NOVA_R8_DHCP_BOUND))return;
    if(!nova_r8_dhcp_clock(d,now)||d->state==NOVA_R8_DHCP_BOUND)return;
    uint64_t interval=(uint64_t)4000u<<d->retries;
    if(now-d->retry_ms<interval)return;
    if(d->retries>=3u){nova_r8_dhcp_fail(d,NOVA_R8_TIMEOUT);return;}
    d->retries++;d->retry_ms=now;nova_r8_dhcp_emit(d,now);
}
static inline void nova_r8_dns_fail(NOVA_R8_DNS *d,unsigned error){d->state=NOVA_R8_DNS_ERROR;d->error=error;d->address=d->ttl_s=0;}
static inline int nova_r8_dns_clock(NOVA_R8_DNS *d,uint64_t now){
    if(now<d->last_ms){nova_r8_dns_fail(d,NOVA_R8_CLOCK);return 0;}d->last_ms=now;
    if(now-d->started_ms>=8000u){nova_r8_dns_fail(d,NOVA_R8_TIMEOUT);return 0;}return 1;
}
static inline void nova_r8_dns_emit(NOVA_R8_DNS *d){
    size_t n;
    if(d->state==NOVA_R8_DNS_ARP){
        uint8_t *f=d->frame;n=42;nova_r8_zero(f,n);for(unsigned i=0;i<6u;i++)f[i]=255;
        nova_net_r7_copy(f+6,d->mac,6);nova_net_r7_put16(f+12,0x806u);nova_net_r7_put16(f+14,1);nova_net_r7_put16(f+16,0x800u);
        f[18]=6;f[19]=4;nova_net_r7_put16(f+20,1);nova_net_r7_copy(f+22,d->mac,6);nova_net_r7_put32(f+28,d->local_ip);nova_net_r7_put32(f+38,d->next_hop_ip);
    }else n=nova_r8_udp_frame(d->frame,d->mac,d->peer_mac,d->local_ip,d->server_ip,d->port,53,d->query,d->query_size,d->ip_id++);
    if(!d->send||!d->send(d->ctx,d->frame,n))nova_r8_dns_fail(d,NOVA_R8_SEND_ERROR);
}
static inline void nova_r8_dns_init(NOVA_R8_DNS *d,const uint8_t mac[6],uint32_t local,uint32_t server,uint32_t next_hop,NOVA_NET_R7_SEND send,void *ctx){
    if(!d)return;nova_r8_zero(d,sizeof(*d));if(mac)nova_net_r7_copy(d->mac,mac,6);
    d->local_ip=local;d->server_ip=server;d->next_hop_ip=next_hop;d->send=send;d->ctx=ctx;
}
/* ASCII host names only, with an optional final root dot. Canonical lowercase
 * form is retained for matching; this is not an IDNA implementation. */
static inline int nova_r8_dns_query(NOVA_R8_DNS *d,const char *host){
    if(!host)return 0;size_t n=0;while(n<255u&&host[n])n++;if(!n||n>=255u)return 0;
    if(host[n-1]=='.')n--;if(!n||n>253u)return 0;
    nova_r8_zero(d->query,sizeof(d->query));nova_r8_zero(d->host,sizeof(d->host));
    size_t pos=12,at=0;
    while(at<n){size_t start=at;while(at<n&&host[at]!='.')at++;size_t len=at-start;if(!len||len>63u||host[start]=='-'||host[at-1]=='-')return 0;
        d->query[pos++]=(uint8_t)len;
        for(size_t i=start;i<at;i++){uint8_t c=(uint8_t)host[i];if(c>='A'&&c<='Z')c=(uint8_t)(c+32u);
            if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return 0;
            d->host[i]=(char)c;d->query[pos++]=c;
        }
        if(at<n){d->host[at]='.';at++;if(at==n)return 0;}
    }
    d->query[pos++]=0;nova_net_r7_put16(d->query+pos,1);pos+=2;nova_net_r7_put16(d->query+pos,1);pos+=2;d->query_size=pos;return 1;
}
static inline int nova_r8_dns_start(NOVA_R8_DNS *d,const char *host,uint16_t id,uint16_t source_port,uint64_t now){
    if(!d)return 0;if(d->state==NOVA_R8_DNS_ARP||d->state==NOVA_R8_DNS_WAIT)return 0;
    d->error=0;d->address=d->ttl_s=0;
    if(!nova_r8_mac_valid(d->mac)||!nova_r8_unicast(d->local_ip)||!nova_r8_unicast(d->server_ip)||!nova_r8_unicast(d->next_hop_ip)||
       d->local_ip==d->server_ip||d->local_ip==d->next_hop_ip||!d->send||source_port<1024u||!nova_r8_dns_query(d,host)){
        nova_r8_dns_fail(d,NOVA_R8_ARGUMENT);return 0;
    }
    d->id=id;d->port=source_port;d->started_ms=d->last_ms=d->retry_ms=now;d->retries=0;
    nova_net_r7_put16(d->query,id);nova_net_r7_put16(d->query+2,0x100u);nova_net_r7_put16(d->query+4,1);
    d->state=NOVA_R8_DNS_ARP;nova_r8_dns_emit(d);return d->state!=NOVA_R8_DNS_ERROR;
}
/* Decode a DNS name using only backwards compression pointers. Bounded step
 * count, developed size and input offsets prevent cycles and overreads.
 * consumed is wire size before the first jump, not developed string size.
 * Root is valid for records such as OPT, though this client never emits EDNS. */
static inline int nova_r8_dns_name(const uint8_t *p,size_t n,size_t start,char out[254],size_t *consumed){
    size_t at=start,used=0,wire=0;unsigned steps=0;int jumped=0;
    while(at<n&&steps++<256u){unsigned len=p[at++];if(!jumped)wire++;
        if(!len){out[used]=0;*consumed=wire;return 1;}
        if((len&0xc0u)==0xc0u){if(at>=n)return 0;size_t offset=((size_t)(len&63u)<<8)|p[at];
            if(offset<12u||offset>=at-1u)return 0;if(!jumped)wire++;jumped=1;at=offset;continue;
        }
        if(len>63u||len>n-at||used+(used?1u:0u)+len>253u)return 0;
        if(used)out[used++]='.';
        for(unsigned i=0;i<len;i++){uint8_t c=p[at+i];if(c>='A'&&c<='Z')c=(uint8_t)(c+32u);
            if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return 0;out[used++]=(char)c;
        }
        at+=len;if(!jumped)wire+=len;
    }return 0;
}
/* Returns false for malformed or unmatched packets: keep waiting/retrying.
 * A valid matching negative response becomes an explicit terminal error. */
static inline int nova_r8_dns_answer(NOVA_R8_DNS *d,const uint8_t *p,size_t n){
    if(n<12u||n>512u||nova_net_r7_get16(p)!=d->id)return 0;
    uint16_t flags=nova_net_r7_get16(p+2);unsigned answers=nova_net_r7_get16(p+6),authority=nova_net_r7_get16(p+8),additional=nova_net_r7_get16(p+10);
    if(!(flags&0x8000u)||(flags&0x7840u)||nova_net_r7_get16(p+4)!=1u||answers+authority+additional>64u)return 0;
    char name[254];size_t used=0,at=12;
    if(!nova_r8_dns_name(p,n,at,name,&used)||!nova_r8_same_name(name,d->host))return 0;at+=used;
    if(n-at<4u||nova_net_r7_get16(p+at)!=1u||nova_net_r7_get16(p+at+2)!=1u)return 0;at+=4;
    if(flags&0x200u){nova_r8_dns_fail(d,NOVA_R8_DNS_TRUNCATED);return 1;}
    if((flags&15u)==3u){nova_r8_dns_fail(d,NOVA_R8_DNS_NXDOMAIN);return 1;}
    if(flags&15u){nova_r8_dns_fail(d,NOVA_R8_DNS_RCODE);return 1;}
    uint32_t address=0,ttl=0;int alias=0;
    for(unsigned i=0;i<answers+authority+additional;i++){
        if(!nova_r8_dns_name(p,n,at,name,&used))return 0;at+=used;
        if(at>n||n-at<10u)return 0;uint16_t type=nova_net_r7_get16(p+at),cls=nova_net_r7_get16(p+at+2),len=nova_net_r7_get16(p+at+8);
        uint32_t life=nova_net_r7_get32(p+at+4);at+=10;if(len>n-at)return 0;
        int match=i<answers&&cls==1u&&nova_r8_same_name(name,d->host);
        if(type==1u&&cls==1u){if(len!=4u)return 0;if(match&&!address){address=nova_net_r7_get32(p+at);ttl=life;if(!nova_r8_unicast(address))return 0;}}
        if(type==5u&&cls==1u){char target[254];size_t target_used=0;if(!nova_r8_dns_name(p,n,at,target,&target_used)||target_used!=len)return 0;if(match)alias=1;}
        at+=len;
    }
    if(at!=n)return 0;
    if(alias){nova_r8_dns_fail(d,NOVA_R8_DNS_ALIAS);return 1;}
    if(!address){nova_r8_dns_fail(d,NOVA_R8_DNS_NODATA);return 1;}
    d->address=address;d->ttl_s=ttl;d->state=NOVA_R8_DNS_DONE;return 1;
}
static inline void nova_r8_dns_receive(NOVA_R8_DNS *d,const uint8_t *f,size_t n,uint64_t now){
    if(!d||(d->state!=NOVA_R8_DNS_ARP&&d->state!=NOVA_R8_DNS_WAIT))return;
    if(!nova_r8_dns_clock(d,now)||!f)return;
    if(d->state==NOVA_R8_DNS_ARP){
        if(n<42u||n>1514u||!nova_net_r7_equal(f,d->mac,6)||!nova_r8_mac_valid(f+6)||nova_net_r7_get16(f+12)!=0x806u||
           nova_net_r7_get16(f+14)!=1u||nova_net_r7_get16(f+16)!=0x800u||f[18]!=6u||f[19]!=4u||nova_net_r7_get16(f+20)!=2u||
           nova_net_r7_get32(f+28)!=d->next_hop_ip||nova_net_r7_get32(f+38)!=d->local_ip||!nova_net_r7_equal(f+32,d->mac,6)||!nova_net_r7_equal(f+6,f+22,6))return;
        nova_net_r7_copy(d->peer_mac,f+22,6);d->state=NOVA_R8_DNS_WAIT;d->retries=0;d->retry_ms=now;nova_r8_dns_emit(d);return;
    }
    NOVA_R8_UDP_VIEW v;if(!nova_r8_udp_read(f,n,d->mac,0,&v)||v.source!=d->server_ip||v.destination!=d->local_ip||v.source_port!=53u||v.destination_port!=d->port)return;
    (void)nova_r8_dns_answer(d,v.data,v.size);
}
static inline void nova_r8_dns_tick(NOVA_R8_DNS *d,uint64_t now){
    if(!d||(d->state!=NOVA_R8_DNS_ARP&&d->state!=NOVA_R8_DNS_WAIT))return;
    if(!nova_r8_dns_clock(d,now)||now-d->retry_ms<1000u)return;
    if(d->retries>=3u){nova_r8_dns_fail(d,NOVA_R8_TIMEOUT);return;}
    d->retries++;d->retry_ms=now;nova_r8_dns_emit(d);
}
#endif
