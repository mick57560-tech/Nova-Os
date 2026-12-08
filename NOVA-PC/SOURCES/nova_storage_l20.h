#ifndef NOVA_STORAGE_L20_H
#define NOVA_STORAGE_L20_H
#include "nova_xhci.h"
/* L20 : pilotes natifs de STOCKAGE en LECTURE SEULE, interrogation sans IRQ.
 *  - AHCI (SATA) : specification AHCI 1.3.1 + ATA8-ACS (IDENTIFY, READ DMA EXT).
 *  - NVMe : specification NVM Express 1.4 (Identify, Read sur file d'E/S 1).
 * Securite : AUCUNE commande d'ecriture, de formatage ou d'effacement n'existe
 * dans ce fichier. Seuls IDENTIFY et la lecture du secteur 0 sont emis.
 * Cible validee : QEMU q35 (ich9-ahci 8086:2922, nvme 1b36:0010).
 * Disques physiques : NON VALIDES. */
enum {NOVA_STO_OK=0,NOVA_STO_ARGUMENT=1,NOVA_STO_ABSENT=2,NOVA_STO_BAR=3,NOVA_STO_RESET=4,
      NOVA_STO_NO_DISK=5,NOVA_STO_DMA=6,NOVA_STO_COMMAND=7,NOVA_STO_TIMEOUT=8};
typedef struct {
    NOVA_XHCI_PLATFORM io;
    uint64_t base,sectors;
    uint32_t initial_command,sector_bytes,sector0_sum;
    uint16_t sector0_sig;
    uint8_t bus,dev,fn,running,port,disks,raid,controller;
    int status;
    char model[41];
} NOVA_STORAGE_L20;
static inline uint32_t nova_sto_r32(uint64_t a){return *(volatile uint32_t *)(uintptr_t)a;}
static inline void nova_sto_w32(uint64_t a,uint32_t v){*(volatile uint32_t *)(uintptr_t)a=v;}
static inline int nova_sto_wait(NOVA_STORAGE_L20 *s,uint64_t a,uint32_t mask,uint32_t want,uint32_t ms){
    uint64_t t0=s->io.now_ms(s->io.context);
    for(uint32_t k=0;k<50000000u;k++){
        if((nova_sto_r32(a)&mask)==want)return 1;
        uint64_t n=s->io.now_ms(s->io.context);if(n<t0||n-t0>=ms)return 0;
    }
    return 0;
}
static inline void nova_sto_trace(NOVA_STORAGE_L20 *s,const char *t,uint32_t a,uint32_t b,uint32_t c){
    if(s->io.trace)s->io.trace(s->io.context,t,a,b,c);
}
static inline void nova_sto_sector0(NOVA_STORAGE_L20 *s,const uint8_t *b){
    uint32_t sum=0;for(unsigned i=0;i<512u;i++)sum=sum*31u+b[i];
    s->sector0_sum=sum;s->sector0_sig=(uint16_t)(b[510]|((uint16_t)b[511]<<8));
}
/* Recherche PCI par classe exacte ; renvoie la BAR memoire demandee (32/64 bits). */
/* L23 : cls24 = 0x010400 designe le mode RAID Intel (RST) : seule une puce
 * Intel est acceptee, car son interface AHCI reste lisible a la BAR5.
 * 'which' saute les N premiers controleurs de la meme famille. */
static inline int nova_sto_class_match(uint32_t id,uint32_t cls,uint32_t cls24){
    if(cls24==0x010601u)return (cls>>8)==0x010601u||((cls>>8)==0x010400u&&(id&65535u)==0x8086u);
    return (cls>>8)==cls24;
}
static inline int nova_sto_find(NOVA_STORAGE_L20 *s,uint32_t cls24,uint16_t bar_off,const NOVA_BOOT_INFO *boot,
                                uint64_t min_bytes,unsigned which){
    const NOVA_XHCI_PLATFORM *io=&s->io;int found=0;
    for(unsigned b=0;b<256u&&!found;b++)for(unsigned d=0;d<32u&&!found;d++)for(unsigned f=0;f<8u;f++){
        uint32_t id=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,0);
        if((id&65535u)==65535u){if(f==0)break;continue;}
        uint32_t cls=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,8);
        if(!nova_sto_class_match(id,cls,cls24))continue;
        if(which){which--;continue;}
        s->raid=(uint8_t)((cls>>8)==0x010400u);
        s->bus=(uint8_t)b;s->dev=(uint8_t)d;s->fn=(uint8_t)f;found=1;break;
    }
    if(!found){s->status=NOVA_STO_ABSENT;return 0;}
    s->initial_command=io->pci_read32(io->context,s->bus,s->dev,s->fn,4)&65535u;
    io->pci_write32(io->context,s->bus,s->dev,s->fn,4,s->initial_command&~6u);
    uint32_t lo=io->pci_read32(io->context,s->bus,s->dev,s->fn,bar_off),hi=0;
    s->status=NOVA_STO_BAR;
    if(lo&1u)return 0;
    if(((lo>>1)&3u)==2u)hi=io->pci_read32(io->context,s->bus,s->dev,s->fn,(uint16_t)(bar_off+4u));
    uint64_t bar=((uint64_t)hi<<32)|(lo&~15u);
    io->pci_write32(io->context,s->bus,s->dev,s->fn,bar_off,UINT32_MAX);
    uint32_t mask=io->pci_read32(io->context,s->bus,s->dev,s->fn,bar_off);
    io->pci_write32(io->context,s->bus,s->dev,s->fn,bar_off,lo);
    uint64_t bytes=((~(uint64_t)(mask&~15u))&UINT32_MAX)+1u;
    if(!bar||bytes<min_bytes||bytes>0x1000000u||!nova_xhci_bar_safe(boot,bar,bytes)||
       nova_xhci_overlap(bar,bytes,(uint64_t)(uintptr_t)boot->memory_map,boot->memory_map_bytes)||
       (boot->initrd&&nova_xhci_overlap(bar,bytes,(uint64_t)(uintptr_t)boot->initrd,boot->initrd_bytes)))
        return 0;
    s->base=bar;
    io->pci_write32(io->context,s->bus,s->dev,s->fn,4,(s->initial_command&~0x400u)|6u);
    return 1;
}
static inline int nova_sto_fail(NOVA_STORAGE_L20 *s,int st,const char *tag){
    s->status=st;s->running=0;
    if(s->base)s->io.pci_write32(s->io.context,s->bus,s->dev,s->fn,4,s->initial_command&~4u&65535u);
    nova_sto_trace(s,tag,(uint32_t)st,s->disks,0);
    return st;
}
static inline void nova_sto_text(char *dst,const uint8_t *src,unsigned n,int swap){
    unsigned j=0;
    for(unsigned i=0;i<n&&j<40u;i++){
        char c=(char)src[swap?(i^1u):i];
        dst[j++]=(c>=32&&c<127)?c:' ';
    }
    while(j&&dst[j-1]==' ')j--;
    dst[j]=0;
}

/* ------------------------------ AHCI ------------------------------ */
static inline int nova_ahci_cmd(NOVA_STORAGE_L20 *s,uint64_t p,uint8_t *table,uint32_t *clist,
                                uint8_t command,uint64_t lba,uint8_t *buf){
    for(unsigned i=0;i<256u;i++)table[i]=0;
    uint8_t *f=table;
    f[0]=0x27u;f[1]=0x80u;f[2]=command;
    f[4]=(uint8_t)lba;f[5]=(uint8_t)(lba>>8);f[6]=(uint8_t)(lba>>16);f[7]=0x40u;
    f[8]=(uint8_t)(lba>>24);f[9]=(uint8_t)(lba>>32);f[10]=(uint8_t)(lba>>40);
    f[12]=command==0xecu?0u:1u;
    uint64_t ba=(uint64_t)(uintptr_t)buf;
    uint32_t *prd=(uint32_t *)(table+0x80u);
    prd[0]=(uint32_t)ba;prd[1]=(uint32_t)(ba>>32);prd[2]=0;prd[3]=511u;
    uint64_t ta=(uint64_t)(uintptr_t)table;
    clist[0]=5u|(1u<<16);clist[1]=0;clist[2]=(uint32_t)ta;clist[3]=(uint32_t)(ta>>32);
    for(unsigned i=4;i<8u;i++)clist[i]=0;
    nova_xhci_fence();
    if(!nova_sto_wait(s,p+0x20u,0x88u,0u,1000u))return 0;    /* BSY/DRQ libres */
    nova_sto_w32(p+0x10u,UINT32_MAX);
    nova_sto_w32(p+0x38u,1u);
    if(!nova_sto_wait(s,p+0x38u,1u,0u,3000u))return 0;
    if((nova_sto_r32(p+0x10u)&(1u<<30))||(nova_sto_r32(p+0x20u)&1u))return 0;
    nova_xhci_fence();
    return 1;
}
static inline int nova_ahci_l20_start_nth(NOVA_STORAGE_L20 *s,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot,unsigned which){
    if(!s)return NOVA_STO_ARGUMENT;
    nova_xhci_zero(s,sizeof(*s));s->status=NOVA_STO_ARGUMENT;
    if(!io||!io->pci_read32||!io->pci_write32||!io->now_ms||!a||!boot||!nova_boot_info_valid(boot))return s->status;
    s->io=*io;
    if(!nova_sto_find(s,0x010601u,0x24u,boot,0x100u,which)){
        if(s->status!=NOVA_STO_ABSENT)return nova_sto_fail(s,s->status,"NOVA6_AHCI_FAIL");
        return s->status;
    }
    uint64_t abar=s->base;
    nova_sto_w32(abar+0x04u,nova_sto_r32(abar+0x04u)|0x80000000u);   /* GHC.AE */
    nova_sto_w32(abar+0x04u,nova_sto_r32(abar+0x04u)&~2u);           /* pas d'interruption */
    uint32_t pi=nova_sto_r32(abar+0x0cu);
    uint8_t *mem=nova_arena_alloc(a,1024u+256u+256u+512u,1024u);
    if(!mem)return nova_sto_fail(s,NOVA_STO_DMA,"NOVA6_AHCI_FAIL");
    uint32_t *clist=(uint32_t *)mem;uint8_t *fis=mem+1024u,*table=mem+1280u,*buf=mem+1536u;
    for(unsigned i=0;i<2048u;i++)mem[i]=0;
    for(unsigned port=0;port<32u;port++){
        if(!(pi&(1u<<port)))continue;
        uint64_t p=abar+0x100u+0x80u*port;
        if((nova_sto_r32(p+0x28u)&0xfu)!=3u)continue;                /* lien SATA etabli */
        nova_sto_w32(p+0x18u,nova_sto_r32(p+0x18u)&~1u);
        if(!nova_sto_wait(s,p+0x18u,1u<<15,0u,600u))continue;
        nova_sto_w32(p+0x18u,nova_sto_r32(p+0x18u)&~(1u<<4));
        if(!nova_sto_wait(s,p+0x18u,1u<<14,0u,600u))continue;
        uint64_t cl=(uint64_t)(uintptr_t)clist,fb=(uint64_t)(uintptr_t)fis;
        nova_sto_w32(p+0x00u,(uint32_t)cl);nova_sto_w32(p+0x04u,(uint32_t)(cl>>32));
        nova_sto_w32(p+0x08u,(uint32_t)fb);nova_sto_w32(p+0x0cu,(uint32_t)(fb>>32));
        nova_sto_w32(p+0x30u,UINT32_MAX);nova_sto_w32(p+0x10u,UINT32_MAX);nova_sto_w32(p+0x14u,0);
        nova_sto_w32(p+0x18u,nova_sto_r32(p+0x18u)|(1u<<4));
        /* La signature du peripherique arrive apres activation de la reception FIS. */
        uint64_t t0=io->now_ms(io->context);
        while(nova_sto_r32(p+0x24u)==UINT32_MAX){uint64_t n=io->now_ms(io->context);if(n<t0||n-t0>=1000u)break;}
        uint32_t sig=nova_sto_r32(p+0x24u);
        nova_sto_trace(s,"NOVA6_AHCI_PORT",port,nova_sto_r32(p+0x28u),sig);
        if(sig!=0x00000101u){nova_sto_w32(p+0x18u,nova_sto_r32(p+0x18u)&~(1u<<4));continue;} /* pas un disque ATA */
        s->disks++;
        nova_sto_w32(p+0x18u,nova_sto_r32(p+0x18u)|1u);
        if(!nova_ahci_cmd(s,p,table,clist,0xecu,0,buf))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_AHCI_FAIL");
        const uint16_t *id=(const uint16_t *)buf;
        s->sectors=(id[83]&(1u<<10))?((uint64_t)id[100]|((uint64_t)id[101]<<16)|((uint64_t)id[102]<<32)|((uint64_t)id[103]<<48))
                                     :((uint64_t)id[60]|((uint64_t)id[61]<<16));
        s->sector_bytes=512u;
        nova_sto_text(s->model,buf+54u,40u,1);
        if(!nova_ahci_cmd(s,p,table,clist,0x25u,0,buf))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_AHCI_FAIL");
        nova_sto_sector0(s,buf);
        s->port=(uint8_t)port;s->running=1;s->status=NOVA_STO_OK;
        return s->status;
    }
    return nova_sto_fail(s,NOVA_STO_NO_DISK,"NOVA6_AHCI_FAIL");
}

static inline int nova_ahci_l20_start(NOVA_STORAGE_L20 *s,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    return nova_ahci_l20_start_nth(s,io,a,boot,0);
}
/* L23 : essaie chaque controleur SATA (AHCI ou RAID Intel), 8 au plus, et garde
 * le premier qui a un disque lisible. Exemple : la tour a un lecteur optique
 * sur le 1er controleur et ses disques sur le controleur RAID. */
static inline int nova_ahci_l23_start_best(NOVA_STORAGE_L20 *s,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    int best=NOVA_STO_ABSENT;
    for(unsigned k=0;k<8u;k++){
        int st=nova_ahci_l20_start_nth(s,io,a,boot,k);
        if(st==NOVA_STO_ABSENT)break;
        nova_sto_trace(s,"NOVA6_AHCI_CTRL",k,(uint32_t)st,((uint32_t)s->raid<<8)|s->disks);
        s->controller=(uint8_t)k;
        if(st==NOVA_STO_OK)return st;
        best=st;
    }
    if(best!=NOVA_STO_ABSENT){s->status=best;s->running=0;}
    return best;
}
/* ------------------------------ NVMe ------------------------------ */
typedef struct {
    uint32_t *asq,*acq,*iosq,*iocq;uint8_t *data;
    uint16_t asq_tail,acq_head,iosq_tail,iocq_head,cid;uint8_t aphase,iophase;uint32_t stride;
} NOVA_NVME_Q;
static inline int nova_nvme_submit(NOVA_STORAGE_L20 *s,NOVA_NVME_Q *q,int ioq,uint8_t opc,uint32_t nsid,
                                   uint64_t prp,uint32_t c10,uint32_t c11,uint32_t c12){
    uint32_t *sq=ioq?q->iosq:q->asq,*cq=ioq?q->iocq:q->acq;
    uint16_t *tail=ioq?&q->iosq_tail:&q->asq_tail,*head=ioq?&q->iocq_head:&q->acq_head;
    uint8_t *phase=ioq?&q->iophase:&q->aphase;
    uint32_t *e=sq+(*tail)*16u;
    for(unsigned i=0;i<16u;i++)e[i]=0;
    uint16_t cid=++q->cid;
    e[0]=opc|((uint32_t)cid<<16);e[1]=nsid;e[6]=(uint32_t)prp;e[7]=(uint32_t)(prp>>32);
    e[10]=c10;e[11]=c11;e[12]=c12;
    nova_xhci_fence();
    *tail=(uint16_t)((*tail+1u)%8u);
    unsigned qid=ioq?1u:0u;
    nova_sto_w32(s->base+0x1000u+(2u*qid)*q->stride,*tail);
    uint64_t t0=s->io.now_ms(s->io.context);
    for(uint32_t k=0;k<50000000u;k++){
        volatile uint32_t *c=cq+(*head)*4u;
        uint32_t dw3=c[3];
        if(((dw3>>16)&1u)==*phase){
            int ok=((dw3&0xffffu)==cid)&&(((dw3>>17)&0x7fffu)==0u);
            *head=(uint16_t)((*head+1u)%8u);if(!*head)*phase^=1u;
            nova_sto_w32(s->base+0x1000u+(2u*qid+1u)*q->stride,*head);
            nova_xhci_fence();
            return ok;
        }
        uint64_t n=s->io.now_ms(s->io.context);if(n<t0||n-t0>=2000u)return 0;
    }
    return 0;
}
static inline int nova_nvme_l20_start(NOVA_STORAGE_L20 *s,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    if(!s)return NOVA_STO_ARGUMENT;
    nova_xhci_zero(s,sizeof(*s));s->status=NOVA_STO_ARGUMENT;
    if(!io||!io->pci_read32||!io->pci_write32||!io->now_ms||!a||!boot||!nova_boot_info_valid(boot))return s->status;
    s->io=*io;
    if(!nova_sto_find(s,0x010802u,0x10u,boot,0x2000u,0)){
        if(s->status!=NOVA_STO_ABSENT)return nova_sto_fail(s,s->status,"NOVA6_NVME_FAIL");
        return s->status;
    }
    uint64_t b=s->base;
    uint64_t cap=(uint64_t)nova_sto_r32(b)|((uint64_t)nova_sto_r32(b+4u)<<32);
    uint32_t to=(uint32_t)((cap>>24)&0xffu)*500u+500u;if(to>20000u)to=20000u;
    if(((cap>>48)&0xfu)>0u)return nova_sto_fail(s,NOVA_STO_RESET,"NOVA6_NVME_FAIL"); /* pages 4 Kio exigees */
    NOVA_NVME_Q q;nova_xhci_zero(&q,sizeof(q));
    q.stride=4u<<((cap>>32)&0xfu);q.aphase=1u;q.iophase=1u;
    uint8_t *mem=nova_arena_alloc(a,6u*4096u,4096u);
    if(!mem)return nova_sto_fail(s,NOVA_STO_DMA,"NOVA6_NVME_FAIL");
    for(unsigned i=0;i<6u*4096u;i++)mem[i]=0;
    q.asq=(uint32_t *)mem;q.acq=(uint32_t *)(mem+4096u);q.iosq=(uint32_t *)(mem+8192u);
    q.iocq=(uint32_t *)(mem+12288u);q.data=mem+16384u;
    nova_sto_w32(b+0x14u,nova_sto_r32(b+0x14u)&~1u);                  /* CC.EN=0 */
    if(!nova_sto_wait(s,b+0x1cu,1u,0u,to))return nova_sto_fail(s,NOVA_STO_RESET,"NOVA6_NVME_FAIL");
    nova_sto_w32(b+0x0cu,UINT32_MAX);                                   /* INTMS : tout masque */
    nova_sto_w32(b+0x24u,(7u<<16)|7u);                                  /* 8 entrees admin */
    uint64_t asq=(uint64_t)(uintptr_t)q.asq,acq=(uint64_t)(uintptr_t)q.acq;
    nova_sto_w32(b+0x28u,(uint32_t)asq);nova_sto_w32(b+0x2cu,(uint32_t)(asq>>32));
    nova_sto_w32(b+0x30u,(uint32_t)acq);nova_sto_w32(b+0x34u,(uint32_t)(acq>>32));
    nova_xhci_fence();
    nova_sto_w32(b+0x14u,(4u<<20)|(6u<<16)|1u);
    if(!nova_sto_wait(s,b+0x1cu,3u,1u,to))return nova_sto_fail(s,NOVA_STO_RESET,"NOVA6_NVME_FAIL");
    uint64_t data=(uint64_t)(uintptr_t)q.data;
    if(!nova_nvme_submit(s,&q,0,0x06u,0,data,1u,0,0))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_NVME_FAIL");
    nova_sto_text(s->model,q.data+24u,40u,0);
    uint32_t nn=*(uint32_t *)(q.data+516u);
    if(!nn)return nova_sto_fail(s,NOVA_STO_NO_DISK,"NOVA6_NVME_FAIL");
    if(!nova_nvme_submit(s,&q,0,0x06u,1u,data,0,0,0))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_NVME_FAIL");
    s->sectors=*(uint64_t *)q.data;
    uint8_t fl=q.data[26]&0xfu;
    uint32_t lbads=(*(uint32_t *)(q.data+128u+4u*fl)>>16)&0xffu;
    s->sector_bytes=(lbads>=9u&&lbads<=12u)?(1u<<lbads):0u;
    if(!s->sectors||!s->sector_bytes)return nova_sto_fail(s,NOVA_STO_NO_DISK,"NOVA6_NVME_FAIL");
    s->disks=1;
    uint64_t cq=(uint64_t)(uintptr_t)q.iocq,sq=(uint64_t)(uintptr_t)q.iosq;
    if(!nova_nvme_submit(s,&q,0,0x05u,0,cq,(7u<<16)|1u,1u,0))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_NVME_FAIL");
    if(!nova_nvme_submit(s,&q,0,0x01u,0,sq,(7u<<16)|1u,(1u<<16)|1u,0))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_NVME_FAIL");
    for(unsigned i=0;i<4096u;i++)q.data[i]=0;
    if(!nova_nvme_submit(s,&q,1,0x02u,1u,data,0,0,0))return nova_sto_fail(s,NOVA_STO_COMMAND,"NOVA6_NVME_FAIL");
    nova_sto_sector0(s,q.data);
    s->running=1;s->status=NOVA_STO_OK;
    return s->status;
}
#endif
