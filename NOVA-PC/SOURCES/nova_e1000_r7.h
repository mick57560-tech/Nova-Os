#ifndef NOVA_E1000_R7_H
#define NOVA_E1000_R7_H
#include "nova_xhci.h"

/* Native polling driver deliberately limited to QEMU's 82540EM 8086:100e.
 * Register/descriptor layout: Intel 8254x SDM chapters 3, 4 and 13.
 * No imported implementation; no claim for physical Ethernet hardware.
 * DMA identity mappings/cache coherence follow the existing x86 boot contract.
 * All resources remain owned by the single boot session. */
enum {NOVA_E1000_R7_OK=0,NOVA_E1000_R7_ARGUMENT=1,NOVA_E1000_R7_ABSENT=2,
      NOVA_E1000_R7_UNSUPPORTED=3,NOVA_E1000_R7_BAR=4,
      NOVA_E1000_R7_RESET=5,NOVA_E1000_R7_DMA=6,NOVA_E1000_R7_MAC=7};
typedef struct {uint64_t address;uint16_t length,checksum;uint8_t status,errors;uint16_t special;} NOVA_E1000_R7_RX;
typedef struct {uint64_t address;uint16_t length;uint8_t cso,command,status,css;uint16_t special;} NOVA_E1000_R7_TX;
_Static_assert(sizeof(NOVA_E1000_R7_RX)==16,"e1000 RX descriptor ABI");
_Static_assert(sizeof(NOVA_E1000_R7_TX)==16,"e1000 TX descriptor ABI");
typedef struct {
    NOVA_XHCI_PLATFORM io;
    uint64_t base;
    NOVA_E1000_R7_RX *rx;
    NOVA_E1000_R7_TX *tx;
    uint8_t *buffers;
    uint8_t mac[6],bus,dev,fn,link,running,rx_next,tx_next;
    int status;
    uint32_t initial_command,rx_packets,tx_packets,dropped;
    uint16_t model; /* L21 : identifiant PCI du modele Intel reellement pilote */
    /* L22 : diagnostic des puces PCH (I217/I218), affiche a l'ecran. */
    uint8_t pch,pch_fw_valid,pch_ulp,pch_phy_ok,pch_toggled,pch_step;
    uint16_t pch_phy_id;
    uint32_t pch_link_ms,pch_fwsm;
} NOVA_E1000_R7;
/* L21 : famille Intel compatible descripteurs "legacy" et BAR 128 Kio,
 * tous emules par QEMU : 82540EM (e1000, d'origine), 82544GC, 82545EM et
 * 82574L (e1000e).
 * L22 : puces LAN integrees au chipset Intel (PCH "Lynx Point") des tours et
 * portables Haswell : I217-LM/V et I218-LM/V. Meme format de descripteurs,
 * mais demarrage different (veille ULP, semaphore logiciel, PHY via MDIC).
 * NON EMULEES PAR QEMU : chemin ecrit d'apres la fiche Intel, valide seulement
 * sur un modele simule. Les I219 (Skylake et suivants) restent refusees. */
static inline int nova_e1000_r7_is_pch(uint32_t id){
    if((id&65535u)!=0x8086u)return 0;
    switch(id>>16){
    case 0x153au:case 0x153bu:              /* I217-LM, I217-V */
    case 0x155au:case 0x1559u:              /* I218-LM, I218-V */
    case 0x15a0u:case 0x15a1u:case 0x15a2u:case 0x15a3u: /* I218 LM2/V2/LM3/V3 */
        return 1;
    default:return 0;
    }
}
static inline int nova_e1000_r7_supported(uint32_t id){
    return id==0x100e8086u||id==0x100c8086u||id==0x100f8086u||id==0x10d38086u||
           nova_e1000_r7_is_pch(id);
}
typedef void (*NOVA_E1000_R7_RECEIVE)(void *,const uint8_t *,size_t);
static inline uint32_t nova_e1000_r7_read(NOVA_E1000_R7 *e,uint32_t reg){
    return e->io.mmio_read32(e->io.context,e->base+reg);
}
static inline void nova_e1000_r7_write(NOVA_E1000_R7 *e,uint32_t reg,uint32_t value){
    e->io.mmio_write32(e->io.context,e->base+reg,value);
}
static inline void nova_e1000_r7_pci_command(NOVA_E1000_R7 *e,uint32_t value){
    e->io.pci_write32(e->io.context,e->bus,e->dev,e->fn,4,value&65535u);
}
/* ---------- L22 : aides PCH (I217/I218) ----------
 * Registres : CTRL 0x0, STATUS 0x8, CTRL_EXT 0x18, MDIC 0x20, EXTCNF_CTRL 0xF00,
 * H2ME 0x5B50, FWSM 0x5B54. Aucune ecriture en memoire non volatile (NVM/flash).
 * Toutes les attentes sont bornees : rien ne peut bloquer le demarrage. */
static inline void nova_e1000_pch_sleep(NOVA_E1000_R7 *e,uint32_t ms){
    uint64_t s=e->io.now_ms(e->io.context);
    for(uint32_t k=0;k<400000000u;k++){uint64_t n=e->io.now_ms(e->io.context);if(n<s||n-s>=ms)return;}
}
static inline int nova_e1000_pch_wait(NOVA_E1000_R7 *e,uint32_t reg,uint32_t mask,uint32_t want,uint32_t ms){
    uint64_t s=e->io.now_ms(e->io.context);
    for(uint32_t k=0;k<50000000u;k++){
        if((nova_e1000_r7_read(e,reg)&mask)==want)return 1;
        uint64_t n=e->io.now_ms(e->io.context);if(n<s||n-s>=ms)return 0;
    }
    return 0;
}
static inline void nova_e1000_pch_trace(NOVA_E1000_R7 *e,const char *tag,uint32_t a,uint32_t b,uint32_t c){
    if(e->io.trace)e->io.trace(e->io.context,tag,a,b,c);
}
/* Semaphore logiciel/firmware (EXTCNF_CTRL.SWFLAG) avant acces PHY ou reset. */
static inline int nova_e1000_pch_lock(NOVA_E1000_R7 *e){
    if(!nova_e1000_pch_wait(e,0xf00u,1u<<5,0u,200u))return 0;
    nova_e1000_r7_write(e,0xf00u,nova_e1000_r7_read(e,0xf00u)|(1u<<5));
    return nova_e1000_pch_wait(e,0xf00u,1u<<5,1u<<5,200u);
}
static inline void nova_e1000_pch_unlock(NOVA_E1000_R7 *e){
    nova_e1000_r7_write(e,0xf00u,nova_e1000_r7_read(e,0xf00u)&~(1u<<5));
}
/* Lecture d'un registre PHY (adresse PHY 2 sur PCH). Renvoie -1 si erreur. */
static inline int32_t nova_e1000_pch_phy_read(NOVA_E1000_R7 *e,uint32_t reg){
    nova_e1000_r7_write(e,0x20u,(reg<<16)|(2u<<21)|(2u<<26));
    uint64_t s=e->io.now_ms(e->io.context);
    for(uint32_t k=0;k<5000000u;k++){
        uint32_t m=nova_e1000_r7_read(e,0x20u);
        if(m&(1u<<28))return (m&(1u<<30))?-1:(int32_t)(m&65535u);
        uint64_t n=e->io.now_ms(e->io.context);if(n<s||n-s>=20u)break;
    }
    return -1;
}
/* 1 = PHY repond ; 0 = PHY muet ; -1 = semaphore indisponible (rien conclu). */
static inline int nova_e1000_pch_phy_id(NOVA_E1000_R7 *e){
    if(!nova_e1000_pch_lock(e))return -1;
    int32_t id1=nova_e1000_pch_phy_read(e,2u);
    int32_t id2=id1>=0?nova_e1000_pch_phy_read(e,3u):-1;
    nova_e1000_pch_unlock(e);
    if(id1<0||id2<0||id1==0xffff||id1==0)return 0;
    e->pch_phy_id=(uint16_t)id1;
    return 1;
}
/* Sortie de la veille "ULP" laissee par Windows et verification du PHY. */
static inline void nova_e1000_pch_wake(NOVA_E1000_R7 *e){
    e->pch_step=1;
    e->pch_fwsm=nova_e1000_r7_read(e,0x5b54u);
    e->pch_fw_valid=(uint8_t)((e->pch_fwsm>>15)&1u);
    if(e->pch_fw_valid){
        /* Demande au firmware de gestion (ME) de quitter ULP. */
        uint32_t h=nova_e1000_r7_read(e,0x5b50u);
        nova_e1000_r7_write(e,0x5b50u,(h&~(1u<<11))|(1u<<12));
        e->pch_ulp=(uint8_t)(nova_e1000_pch_wait(e,0x5b54u,1u<<10,0u,300u)?1u:2u);
        nova_e1000_r7_write(e,0x5b50u,nova_e1000_r7_read(e,0x5b50u)&~(1u<<12));
    }
    e->pch_step=2;
    int phy=nova_e1000_pch_phy_id(e);
    e->pch_phy_ok=(uint8_t)(phy==1);
    if(phy==0){
        /* PHY muet (et seulement dans ce cas) : retour au mode PCIe, cycle LANPHYPC. */
        nova_e1000_r7_write(e,0x18u,nova_e1000_r7_read(e,0x18u)&~(1u<<11));
        uint32_t c=nova_e1000_r7_read(e,0u);
        nova_e1000_r7_write(e,0u,(c|(1u<<16))&~(1u<<17));
        (void)nova_e1000_r7_read(e,8u);
        nova_e1000_pch_sleep(e,1u);
        nova_e1000_r7_write(e,0u,nova_e1000_r7_read(e,0u)&~(1u<<16));
        (void)nova_e1000_pch_wait(e,0x18u,1u<<2,1u<<2,20u);
        nova_e1000_pch_sleep(e,30u);
        e->pch_toggled=1;
        e->pch_phy_ok=(uint8_t)(nova_e1000_pch_phy_id(e)==1);
    }
    e->pch_step=3;
    nova_e1000_pch_trace(e,"NOVA6_PCH_WAKE",e->pch_fwsm,
                         ((uint32_t)e->pch_fw_valid<<8)|((uint32_t)e->pch_ulp<<4)|e->pch_toggled,
                         ((uint32_t)e->pch_phy_ok<<16)|e->pch_phy_id);
}
static inline int nova_e1000_r7_start(NOVA_E1000_R7 *e,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    if(!e)return NOVA_E1000_R7_ARGUMENT;
    nova_xhci_zero(e,sizeof(*e));e->status=NOVA_E1000_R7_ARGUMENT;
    if(!io||!io->pci_read32||!io->pci_write32||!io->mmio_read32||
       !io->mmio_write32||!io->now_ms||!a||!a->base||!boot||!nova_boot_info_valid(boot)||
       a->base!=boot->arena_base||a->capacity>boot->arena_bytes||a->used>a->capacity)
        return e->status;
    e->io=*io;
    /* Detect a frozen/regressing clock before any PCI mutation. */
    uint64_t start=io->now_ms(io->context),now=start;unsigned clock_reads;
    for(clock_reads=0;clock_reads<100000u;clock_reads++){
        now=io->now_ms(io->context);
        if(now<start)break;
        if(now>start)break;
    }
    if(now<=start){e->status=NOVA_E1000_R7_RESET;return e->status;}
    int found=0,other=0;
    for(unsigned b=0;b<256u&&!found;b++)for(unsigned d=0;d<32u&&!found;d++)for(unsigned f=0;f<8u;f++){
        uint32_t id=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,0);
        if((id&65535u)==65535u)continue;
        uint32_t cls=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,8);
        if((cls>>8)!=0x020000u)continue;
        if(!nova_e1000_r7_supported(id)){other=1;continue;}
        e->model=(uint16_t)(id>>16);e->pch=(uint8_t)nova_e1000_r7_is_pch(id);
        e->bus=(uint8_t)b;e->dev=(uint8_t)d;e->fn=(uint8_t)f;found=1;break;
    }
    if(!found){e->status=other?NOVA_E1000_R7_UNSUPPORTED:NOVA_E1000_R7_ABSENT;return e->status;}
    e->initial_command=io->pci_read32(io->context,e->bus,e->dev,e->fn,4)&65535u;
    nova_e1000_r7_pci_command(e,e->initial_command&~6u);
    uint32_t bar=io->pci_read32(io->context,e->bus,e->dev,e->fn,16);
    e->status=NOVA_E1000_R7_BAR;
    /* The selected emulated model has a 32-bit, 128KiB memory BAR. */
    if((bar&15u)||!bar)return e->status;
    e->base=bar;
    io->pci_write32(io->context,e->bus,e->dev,e->fn,16,UINT32_MAX);
    uint32_t mask=io->pci_read32(io->context,e->bus,e->dev,e->fn,16);
    io->pci_write32(io->context,e->bus,e->dev,e->fn,16,bar);
    uint64_t bytes=((~(uint64_t)(mask&~15u))&UINT32_MAX)+1u;
    if(bytes!=0x20000u||(e->base&(bytes-1u))||
       !nova_xhci_bar_safe(boot,e->base,bytes)||
       nova_xhci_overlap(e->base,bytes,(uint64_t)(uintptr_t)boot->memory_map,boot->memory_map_bytes)||
       (boot->initrd&&nova_xhci_overlap(e->base,bytes,(uint64_t)(uintptr_t)boot->initrd,boot->initrd_bytes)))
        goto fail;
    nova_e1000_r7_pci_command(e,(e->initial_command&~4u)|2u);
    nova_e1000_r7_write(e,0xd8u,UINT32_MAX); /* IMC: interrupts always masked. */
    nova_e1000_r7_write(e,0x100u,0);nova_e1000_r7_write(e,0x400u,0);
    int pch_locked=0;
    if(e->pch){
        nova_e1000_pch_wake(e);
        nova_e1000_r7_write(e,0x400u,8u);           /* TCTL.PSP seul, file arretee */
        (void)nova_e1000_r7_read(e,8u);
        nova_e1000_pch_sleep(e,10u);
        pch_locked=nova_e1000_pch_lock(e);
        e->pch_step=4;
    }
    nova_e1000_r7_write(e,0,nova_e1000_r7_read(e,0)|0x04000000u);
    if(e->pch)nova_e1000_pch_sleep(e,20u);
    e->status=NOVA_E1000_R7_RESET;
    start=io->now_ms(io->context);
    for(unsigned k=0;k<100000u;k++){
        uint32_t ctl=nova_e1000_r7_read(e,0);
        now=io->now_ms(io->context);
        if(now<start||now-start>=1000u)goto fail;
        if(!(ctl&0x04000000u))break;
        if(k==99999u)goto fail;
    }
    if(e->pch){
        if(pch_locked)nova_e1000_pch_unlock(e);
        /* Fin de chargement de la configuration depuis la NVM (STATUS.LAN_INIT_DONE). */
        (void)nova_e1000_pch_wait(e,8u,1u<<9,1u<<9,150u);
        nova_e1000_r7_write(e,8u,nova_e1000_r7_read(e,8u)&~(1u<<9));
        nova_e1000_r7_write(e,0x18u,nova_e1000_r7_read(e,0x18u)|(1u<<28)); /* DRV_LOAD */
        e->pch_step=5;
    }
    nova_e1000_r7_write(e,0xd8u,UINT32_MAX);
    (void)nova_e1000_r7_read(e,0xc0u); /* ICR clear. */
    uint32_t lo=nova_e1000_r7_read(e,0x5400u),hi=nova_e1000_r7_read(e,0x5404u);
    for(unsigned i=0;i<4u;i++)e->mac[i]=(uint8_t)(lo>>(i*8u));
    e->mac[4]=(uint8_t)hi;e->mac[5]=(uint8_t)(hi>>8);
    unsigned any=0;for(unsigned i=0;i<6u;i++)any|=e->mac[i];
    e->status=NOVA_E1000_R7_MAC;
    if(!any||(e->mac[0]&1u))goto fail;
    e->status=NOVA_E1000_R7_DMA;
    /* 8 descriptors per ring => 128-byte multiple, aligned to 128. */
    e->rx=nova_arena_alloc(a,128u,128u);e->tx=nova_arena_alloc(a,128u,128u);
    e->buffers=nova_arena_alloc(a,16u*2048u,16u);
    if(!e->rx||!e->tx||!e->buffers)goto fail;
    nova_xhci_zero(e->rx,128u);nova_xhci_zero(e->tx,128u);nova_xhci_zero(e->buffers,16u*2048u);
    for(unsigned i=0;i<8u;i++){
        e->rx[i].address=(uint64_t)(uintptr_t)(e->buffers+i*2048u);
        e->tx[i].address=(uint64_t)(uintptr_t)(e->buffers+(i+8u)*2048u);
        e->tx[i].status=1u;
    }
    uint64_t rx=(uint64_t)(uintptr_t)e->rx,tx=(uint64_t)(uintptr_t)e->tx;
    nova_e1000_r7_write(e,0x2800u,(uint32_t)rx);nova_e1000_r7_write(e,0x2804u,(uint32_t)(rx>>32));
    nova_e1000_r7_write(e,0x2808u,128u);nova_e1000_r7_write(e,0x2810u,0u);nova_e1000_r7_write(e,0x2818u,7u);
    nova_e1000_r7_write(e,0x3800u,(uint32_t)tx);nova_e1000_r7_write(e,0x3804u,(uint32_t)(tx>>32));
    nova_e1000_r7_write(e,0x3808u,128u);nova_e1000_r7_write(e,0x3810u,0u);nova_e1000_r7_write(e,0x3818u,0u);
    for(unsigned i=0;i<128u;i++)nova_e1000_r7_write(e,0x5200u+i*4u,0u);
    nova_e1000_r7_write(e,0x5404u,hi|0x80000000u);
    if(e->pch){
        /* TXDCTL/RXDCTL : granularite en descripteurs, bit 22 requis sur PCH. */
        nova_e1000_r7_write(e,0x3828u,nova_e1000_r7_read(e,0x3828u)|(1u<<22)|(1u<<24));
        nova_e1000_r7_write(e,0x2828u,nova_e1000_r7_read(e,0x2828u)|(1u<<24));
    }
    nova_e1000_r7_write(e,0x410u,10u|(8u<<10)|(6u<<20));
    nova_e1000_r7_write(e,0,nova_e1000_r7_read(e,0)|0x40u);
    nova_xhci_fence();
    nova_e1000_r7_pci_command(e,e->initial_command|6u);
    nova_e1000_r7_write(e,0x100u,2u|0x8000u|0x04000000u); /* EN,BAM,SECRC; 2048-byte RX. */
    nova_e1000_r7_write(e,0x400u,0x400fau); /* EN,PSP,collision threshold/distance. */
    e->link=(uint8_t)((nova_e1000_r7_read(e,8u)&2u)!=0);
    if(e->pch){
        /* L'autonegociation d'un vrai cable prend 1 a 3 s : attente bornee 4,5 s. */
        uint64_t t0=io->now_ms(io->context);
        e->link=(uint8_t)nova_e1000_pch_wait(e,8u,2u,2u,4500u);
        e->pch_link_ms=(uint32_t)(io->now_ms(io->context)-t0);
        e->pch_step=6;
        nova_e1000_pch_trace(e,"NOVA6_PCH_LINK",e->model,e->link,e->pch_link_ms);
    }
    e->running=1;e->status=NOVA_E1000_R7_OK;return e->status;
fail:
    if(e->pch)nova_e1000_pch_trace(e,"NOVA6_PCH_FAIL",(uint32_t)e->status,e->pch_step,e->pch_fwsm);
    /* No DMA owner is ever released; disable bus mastering on failed init. */
    nova_e1000_r7_pci_command(e,e->initial_command&~4u);return e->status;
}
static inline int nova_e1000_r7_send(NOVA_E1000_R7 *e,const void *bytes,size_t n){
    if(!e||!e->running||e->status||!bytes||n<14u||n>1514u)return 0;
    e->link=(uint8_t)((nova_e1000_r7_read(e,8u)&2u)!=0);if(!e->link)return 0;
    uint8_t next=(uint8_t)((e->tx_next+1u)%8u);
    /* Leave one slot empty: HEAD==TAIL means empty to the controller. */
    if(next==(nova_e1000_r7_read(e,0x3810u)&65535u))return 0;
    volatile NOVA_E1000_R7_TX *t=e->tx+e->tx_next;
    if(!(t->status&1u))return 0;
    uint8_t *buffer=e->buffers+(e->tx_next+8u)*2048u;
    const uint8_t *src=bytes;for(size_t i=0;i<n;i++)buffer[i]=src[i];
    size_t padded=n<60u?60u:n;for(size_t i=n;i<padded;i++)buffer[i]=0;
    t->address=(uint64_t)(uintptr_t)buffer;t->length=(uint16_t)padded;
    t->cso=0;t->css=0;t->special=0;t->command=0x0bu; /* EOP,IFCS,RS */
    t->status=0;nova_xhci_fence();
    e->tx_next=next;nova_e1000_r7_write(e,0x3818u,e->tx_next);
    e->tx_packets++;return 1;
}
static inline unsigned nova_e1000_r7_poll(NOVA_E1000_R7 *e,NOVA_E1000_R7_RECEIVE receive,void *ctx,unsigned budget){
    if(!e||!e->running||e->status||!receive||!budget)return 0;
    if(budget>8u)budget=8u;
    e->link=(uint8_t)((nova_e1000_r7_read(e,8u)&2u)!=0);
    unsigned delivered=0;
    for(unsigned k=0;k<budget;k++){
        unsigned index=e->rx_next;volatile NOVA_E1000_R7_RX *r=e->rx+index;
        if(!(r->status&1u))break;
        nova_xhci_fence();size_t length=r->length;uint8_t status=r->status,errors=r->errors;
        uint8_t *data=e->buffers+index*2048u;
        if((status&2u)&&!errors&&length>=14u&&length<=1514u&&r->address==(uint64_t)(uintptr_t)data){
            receive(ctx,data,length);delivered++;e->rx_packets++;
        }else e->dropped++;
        r->address=(uint64_t)(uintptr_t)data;r->length=0;r->checksum=0;r->errors=0;r->special=0;
        r->status=0;nova_xhci_fence();nova_e1000_r7_write(e,0x2818u,index);
        e->rx_next=(uint8_t)((index+1u)%8u);
    }
    return delivered;
}
#endif
