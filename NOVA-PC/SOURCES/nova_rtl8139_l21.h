#ifndef NOVA_RTL8139_L21_H
#define NOVA_RTL8139_L21_H
#include "nova_xhci.h"
/* L21 : pilote natif Realtek RTL8139 (10ec:8139), interrogation sans IRQ,
 * acces par la BAR memoire (MMIO). Reference : fiche technique RTL8139D.
 * Cible validee : QEMU rtl8139. Cartes physiques : NON VALIDEES.
 * Le RTL8139 n'adresse que 32 bits : toute memoire DMA au-dela de 4 Gio
 * est refusee plutot que tronquee. */
enum {NOVA_RTL_OK=0,NOVA_RTL_ARGUMENT=1,NOVA_RTL_ABSENT=2,NOVA_RTL_BAR=3,NOVA_RTL_RESET=4,
      NOVA_RTL_DMA=5,NOVA_RTL_MAC=6};
#define NOVA_RTL_RX_RING 8192u
typedef struct {
    NOVA_XHCI_PLATFORM io;
    uint64_t base;
    uint8_t *rx,*tx;
    uint32_t initial_command,rx_packets,tx_packets,dropped;
    uint16_t rx_offset;
    uint8_t mac[6],bus,dev,fn,running,link,tx_next,tx_used;
    int status;
} NOVA_RTL8139_L21;
static inline uint8_t nova_rtl_r8(NOVA_RTL8139_L21 *r,uint32_t o){return *(volatile uint8_t *)(uintptr_t)(r->base+o);}
static inline uint16_t nova_rtl_r16(NOVA_RTL8139_L21 *r,uint32_t o){return *(volatile uint16_t *)(uintptr_t)(r->base+o);}
static inline uint32_t nova_rtl_r32(NOVA_RTL8139_L21 *r,uint32_t o){return *(volatile uint32_t *)(uintptr_t)(r->base+o);}
static inline void nova_rtl_w8(NOVA_RTL8139_L21 *r,uint32_t o,uint8_t v){*(volatile uint8_t *)(uintptr_t)(r->base+o)=v;}
static inline void nova_rtl_w16(NOVA_RTL8139_L21 *r,uint32_t o,uint16_t v){*(volatile uint16_t *)(uintptr_t)(r->base+o)=v;}
static inline void nova_rtl_w32(NOVA_RTL8139_L21 *r,uint32_t o,uint32_t v){*(volatile uint32_t *)(uintptr_t)(r->base+o)=v;}
static inline int nova_rtl8139_l21_start(NOVA_RTL8139_L21 *r,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    if(!r)return NOVA_RTL_ARGUMENT;
    nova_xhci_zero(r,sizeof(*r));r->status=NOVA_RTL_ARGUMENT;
    if(!io||!io->pci_read32||!io->pci_write32||!io->now_ms||!a||!boot||!nova_boot_info_valid(boot))return r->status;
    r->io=*io;int found=0;
    for(unsigned b=0;b<256u&&!found;b++)for(unsigned d=0;d<32u&&!found;d++)for(unsigned f=0;f<8u;f++){
        uint32_t id=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,0);
        if((id&65535u)==65535u){if(f==0)break;continue;}
        if(id!=0x813910ecu)continue;
        r->bus=(uint8_t)b;r->dev=(uint8_t)d;r->fn=(uint8_t)f;found=1;break;
    }
    if(!found){r->status=NOVA_RTL_ABSENT;return r->status;}
    r->initial_command=io->pci_read32(io->context,r->bus,r->dev,r->fn,4)&65535u;
    io->pci_write32(io->context,r->bus,r->dev,r->fn,4,r->initial_command&~6u);
    uint32_t bar=io->pci_read32(io->context,r->bus,r->dev,r->fn,0x14u);   /* BAR1 = MMIO */
    r->status=NOVA_RTL_BAR;
    if((bar&1u)||!(bar&~15u))goto fail0;
    io->pci_write32(io->context,r->bus,r->dev,r->fn,0x14u,UINT32_MAX);
    uint32_t mask=io->pci_read32(io->context,r->bus,r->dev,r->fn,0x14u);
    io->pci_write32(io->context,r->bus,r->dev,r->fn,0x14u,bar);
    uint64_t bytes=((~(uint64_t)(mask&~15u))&UINT32_MAX)+1u;
    r->base=bar&~15u;
    if(bytes<0x100u||bytes>0x10000u||!nova_xhci_bar_safe(boot,r->base,bytes)){r->base=0;goto fail0;}
    io->pci_write32(io->context,r->bus,r->dev,r->fn,4,(r->initial_command&~0x400u)|6u);
    nova_rtl_w8(r,0x52u,0);                                  /* CONFIG1 : sortie de veille */
    nova_rtl_w8(r,0x37u,0x10u);                              /* reinitialisation logicielle */
    r->status=NOVA_RTL_RESET;
    {uint64_t t0=io->now_ms(io->context);
     while(nova_rtl_r8(r,0x37u)&0x10u){uint64_t n=io->now_ms(io->context);if(n<t0||n-t0>=500u)goto fail;}}
    for(unsigned i=0;i<6u;i++)r->mac[i]=nova_rtl_r8(r,i);
    {unsigned any=0;for(unsigned i=0;i<6u;i++)any|=r->mac[i];
     r->status=NOVA_RTL_MAC;if(!any||(r->mac[0]&1u))goto fail;}
    r->status=NOVA_RTL_DMA;
    r->rx=nova_arena_alloc(a,NOVA_RTL_RX_RING+16u+1536u,256u);
    r->tx=nova_arena_alloc(a,4u*2048u,256u);
    if(!r->rx||!r->tx)goto fail;
    {uint64_t ra=(uint64_t)(uintptr_t)r->rx,ta=(uint64_t)(uintptr_t)r->tx;
     if(ra+NOVA_RTL_RX_RING+16u+1536u>UINT32_MAX||ta+8192u>UINT32_MAX)goto fail;
     nova_xhci_zero(r->rx,NOVA_RTL_RX_RING+16u+1536u);nova_xhci_zero(r->tx,8192u);
     nova_rtl_w16(r,0x3cu,0);                                /* IMR : aucune interruption */
     nova_rtl_w16(r,0x3eu,0xffffu);
     nova_rtl_w32(r,0x30u,(uint32_t)ra);                     /* RBSTART */
     for(unsigned i=0;i<4u;i++)nova_rtl_w32(r,0x20u+4u*i,(uint32_t)(ta+2048u*i));}
    nova_xhci_fence();
    nova_rtl_w8(r,0x37u,0x0cu);                              /* RE + TE */
    nova_rtl_w32(r,0x44u,0x0000008eu);                       /* WRAP, AB, AM, APM, 8 Kio */
    nova_rtl_w32(r,0x40u,0x03000700u);                       /* TCR : IFG standard, DMA 2048 */
    nova_rtl_w16(r,0x38u,(uint16_t)(0u-16u));                /* CAPR */
    r->link=(uint8_t)((nova_rtl_r8(r,0x58u)&4u)==0u);       /* MSR.LINKB=0 : lien present */
    r->running=1;r->status=NOVA_RTL_OK;return r->status;
fail:
    io->pci_write32(io->context,r->bus,r->dev,r->fn,4,r->initial_command&~4u&65535u);
fail0:
    return r->status;
}
static inline int nova_rtl8139_l21_send(NOVA_RTL8139_L21 *r,const void *bytes,size_t n){
    if(!r||!r->running||r->status||!bytes||n<14u||n>1514u)return 0;
    r->link=(uint8_t)((nova_rtl_r8(r,0x58u)&4u)==0u);if(!r->link)return 0;
    unsigned slot=r->tx_next;
    uint32_t tsd=nova_rtl_r32(r,0x10u+4u*slot);
    if((r->tx_used&(1u<<slot))&&!(tsd&(1u<<13)))return 0;   /* OWN : DMA encore en cours */
    uint8_t *buf=r->tx+2048u*slot;const uint8_t *src=bytes;
    for(size_t i=0;i<n;i++)buf[i]=src[i];
    size_t padded=n<60u?60u:n;for(size_t i=n;i<padded;i++)buf[i]=0;
    nova_xhci_fence();
    nova_rtl_w32(r,0x10u+4u*slot,(uint32_t)padded);
    r->tx_used|=(uint8_t)(1u<<slot);r->tx_next=(uint8_t)((slot+1u)%4u);r->tx_packets++;
    return 1;
}
typedef void (*NOVA_RTL_RECEIVE)(void *,const uint8_t *,size_t);
static inline unsigned nova_rtl8139_l21_poll(NOVA_RTL8139_L21 *r,NOVA_RTL_RECEIVE receive,void *ctx,unsigned budget){
    if(!r||!r->running||r->status||!receive)return 0;
    r->link=(uint8_t)((nova_rtl_r8(r,0x58u)&4u)==0u);
    unsigned got=0;
    while(got<budget&&!(nova_rtl_r8(r,0x37u)&1u)){              /* CR.BUFE=0 : donnees presentes */
        nova_xhci_fence();
        const uint8_t *h=r->rx+r->rx_offset;
        uint16_t st=(uint16_t)(h[0]|(h[1]<<8)),len=(uint16_t)(h[2]|(h[3]<<8));
        if(len<18u||len>1518u){r->dropped++;r->running=0;r->status=NOVA_RTL_DMA;return got;}
        if((st&1u)&&!(st&0x1eu)){receive(ctx,h+4u,(size_t)len-4u);r->rx_packets++;got++;}
        else r->dropped++;
        r->rx_offset=(uint16_t)(((r->rx_offset+len+4u+3u)&~3u)%NOVA_RTL_RX_RING);
        nova_rtl_w16(r,0x38u,(uint16_t)(r->rx_offset-16u));
        nova_rtl_w16(r,0x3eu,0x0001u);
    }
    return got;
}
#endif
