#ifndef NOVA_HDA_L19_H
#define NOVA_HDA_L19_H
#include "nova_xhci.h"
/* L19 : pilote natif AUDIO Intel High Definition Audio (HDA), sortie seule,
 * en interrogation (aucune interruption). Reference : Intel HD Audio
 * Specification 1.0a, chapitres 3 (controleur) et 7 (verbes codec).
 * Cible validee : QEMU ich9-intel-hda / intel-hda + codec hda-output/duplex.
 * Cartes son physiques : chemin generique, NON VALIDE.
 * Aucun code importe. Memoire DMA dans l'arene privee (identite x86). */
enum {NOVA_HDA_OK=0,NOVA_HDA_ARGUMENT=1,NOVA_HDA_ABSENT=2,NOVA_HDA_BAR=3,
      NOVA_HDA_RESET=4,NOVA_HDA_NO_CODEC=5,NOVA_HDA_VERB=6,NOVA_HDA_NO_OUTPUT=7,
      NOVA_HDA_DMA=8,NOVA_HDA_STREAM=9,NOVA_HDA_TIMEOUT=10};
#define NOVA_HDA_RATE 48000u
#define NOVA_HDA_SEG_BYTES 8192u
#define NOVA_HDA_SEGS 4u
#define NOVA_HDA_RING_BYTES (NOVA_HDA_SEG_BYTES*NOVA_HDA_SEGS)
#define NOVA_HDA_STREAM_TAG 1u
#define NOVA_HDA_FORMAT 0x0011u /* 48 kHz, 16 bits, 2 canaux */
typedef struct {uint64_t address;uint32_t length,ioc;} NOVA_HDA_BDL;
_Static_assert(sizeof(NOVA_HDA_BDL)==16,"HDA BDL ABI");
typedef struct {
    NOVA_XHCI_PLATFORM io;
    uint64_t base,sd;
    uint32_t *corb;
    uint64_t *rirb;
    NOVA_HDA_BDL *bdl;
    int16_t *ring;
    uint32_t initial_command,codec_vendor,verbs,played_ms,frames_played;
    uint16_t gcap,corb_entries,rirb_entries,corb_wp,rirb_rp;
    uint8_t bus,dev,fn,codec,afg,dacs,pins,running,immediate,playing,analog,hdmi;
    int status;
} NOVA_HDA_L19;
/* Le controleur HDA a des registres de 8/16/32 bits : acces naturels. */
static inline uint8_t nova_hda_r8(NOVA_HDA_L19 *h,uint32_t r){return *(volatile uint8_t *)(uintptr_t)(h->base+r);}
static inline uint16_t nova_hda_r16(NOVA_HDA_L19 *h,uint32_t r){return *(volatile uint16_t *)(uintptr_t)(h->base+r);}
static inline uint32_t nova_hda_r32(NOVA_HDA_L19 *h,uint32_t r){return *(volatile uint32_t *)(uintptr_t)(h->base+r);}
static inline void nova_hda_w8(NOVA_HDA_L19 *h,uint32_t r,uint8_t v){*(volatile uint8_t *)(uintptr_t)(h->base+r)=v;}
static inline void nova_hda_w16(NOVA_HDA_L19 *h,uint32_t r,uint16_t v){*(volatile uint16_t *)(uintptr_t)(h->base+r)=v;}
static inline void nova_hda_w32(NOVA_HDA_L19 *h,uint32_t r,uint32_t v){*(volatile uint32_t *)(uintptr_t)(h->base+r)=v;}
static inline uint64_t nova_hda_now(NOVA_HDA_L19 *h){return h->io.now_ms(h->io.context);}
static inline void nova_hda_sleep(NOVA_HDA_L19 *h,uint32_t ms){
    uint64_t s=nova_hda_now(h);for(uint32_t k=0;k<200000000u;k++){uint64_t n=nova_hda_now(h);if(n<s||n-s>=ms)return;}
}
/* Attend (reg & mask)==want, en 8/16/32 bits, avec delai maximal. */
static inline int nova_hda_wait(NOVA_HDA_L19 *h,uint32_t r,unsigned width,uint32_t mask,uint32_t want,uint32_t ms){
    uint64_t s=nova_hda_now(h);
    for(uint32_t k=0;k<50000000u;k++){
        uint32_t v=width==8?nova_hda_r8(h,r):width==16?nova_hda_r16(h,r):nova_hda_r32(h,r);
        if((v&mask)==want)return 1;
        uint64_t n=nova_hda_now(h);if(n<s||n-s>=ms)return 0;
    }
    return 0;
}
static inline void nova_hda_trace(NOVA_HDA_L19 *h,const char *t,uint32_t a,uint32_t b,uint32_t c){
    if(h->io.trace)h->io.trace(h->io.context,t,a,b,c);
}
/* Envoi d'un verbe : CORB/RIRB, ou commande immediate si le CORB ne repond pas. */
static inline int nova_hda_verb(NOVA_HDA_L19 *h,uint32_t verb,uint32_t *response){
    h->verbs++;
    if(!h->immediate){
        uint16_t wp=(uint16_t)((h->corb_wp+1u)%h->corb_entries);
        h->corb[wp]=verb;nova_xhci_fence();
        nova_hda_w16(h,0x48u,wp);h->corb_wp=wp;
        uint64_t s=nova_hda_now(h);
        for(uint32_t k=0;k<20000000u;k++){
            uint16_t rwp=(uint16_t)(nova_hda_r16(h,0x58u)&0xffu);
            while(h->rirb_rp!=rwp){
                h->rirb_rp=(uint16_t)((h->rirb_rp+1u)%h->rirb_entries);
                uint64_t e=h->rirb[h->rirb_rp];
                if((e>>36)&1u)continue; /* reponse non sollicitee ignoree */
                nova_hda_w8(h,0x5du,5u);
                if(response)*response=(uint32_t)e;
                return 1;
            }
            uint64_t n=nova_hda_now(h);if(n<s||n-s>=50u)break;
        }
        /* Pas de reponse par anneau : arret propre du DMA, bascule immediate. */
        nova_hda_w8(h,0x4cu,0);nova_hda_w8(h,0x5cu,0);h->immediate=1;
        nova_hda_trace(h,"NOVA6_HDA_IMMEDIATE",verb,((uint32_t)nova_hda_r16(h,0x4au)<<16)|nova_hda_r16(h,0x58u),((uint32_t)nova_hda_r8(h,0x5du)<<16)|nova_hda_r16(h,0x5au));
    }
    if(!nova_hda_wait(h,0x68u,16,1u,0u,50u))return 0;
    nova_hda_w16(h,0x68u,2u);           /* efface IRV */
    nova_hda_w32(h,0x60u,verb);
    nova_hda_w16(h,0x68u,1u);           /* ICB : envoyer */
    if(!nova_hda_wait(h,0x68u,16,3u,2u,50u))return 0;
    if(response)*response=nova_hda_r32(h,0x64u);
    nova_hda_w16(h,0x68u,2u);
    return 1;
}
static inline uint32_t nova_hda_v12(NOVA_HDA_L19 *h,uint8_t nid,uint32_t verb,uint32_t payload){
    return ((uint32_t)h->codec<<28)|((uint32_t)nid<<20)|((verb&0xfffu)<<8)|(payload&0xffu);
}
static inline uint32_t nova_hda_v4(NOVA_HDA_L19 *h,uint8_t nid,uint32_t verb,uint32_t payload){
    return ((uint32_t)h->codec<<28)|((uint32_t)nid<<20)|((verb&0xfu)<<16)|(payload&0xffffu);
}
static inline int nova_hda_param(NOVA_HDA_L19 *h,uint8_t nid,uint32_t p,uint32_t *out){
    return nova_hda_verb(h,nova_hda_v12(h,nid,0xf00u,p),out);
}
/* Gain = decalage 0 dB indique par les capacites d'ampli, non muet. */
static inline void nova_hda_unmute(NOVA_HDA_L19 *h,uint8_t nid,uint32_t wcaps,uint32_t afg_out,uint32_t afg_in){
    uint32_t r=0,oc=afg_out,ic=afg_in;
    if(wcaps&(1u<<3)){
        if(nova_hda_param(h,nid,0x12u,&r)&&r)oc=r;
        if(nova_hda_param(h,nid,0x0du,&r)&&r)ic=r;
    }
    if(wcaps&(1u<<2))(void)nova_hda_verb(h,nova_hda_v4(h,nid,0x3u,0xb000u|(oc&0x7fu)),0);
    if(wcaps&(1u<<1)){
        uint32_t len=0;(void)nova_hda_param(h,nid,0x0eu,&len);
        unsigned n=len&0x7fu;if(n>16u)n=16u;if(!n)n=1u;
        for(unsigned i=0;i<n;i++)
            (void)nova_hda_verb(h,nova_hda_v4(h,nid,0x3u,0x7000u|(i<<8)|(ic&0x7fu)),0);
    }
}
static inline int nova_hda_fail(NOVA_HDA_L19 *h,int status){
    h->status=status;h->running=0;
    if(h->base){nova_hda_w8(h,0x4cu,0);nova_hda_w8(h,0x5cu,0);}
    if(h->bus|h->dev|h->fn||h->initial_command)
        h->io.pci_write32(h->io.context,h->bus,h->dev,h->fn,4,h->initial_command&~4u&65535u);
    nova_hda_trace(h,"NOVA6_HDA_FAIL",(uint32_t)status,h->verbs,0);
    return status;
}
/* L23 : 'which' choisit la N-ieme carte audio HD (0 = premiere). Un PC peut en
 * avoir deux : sortie HDMI de l'affichage et vraie carte (haut-parleurs). */
static inline int nova_hda_l19_start_nth(NOVA_HDA_L19 *h,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,
                                         const NOVA_BOOT_INFO *boot,unsigned which){
    if(!h)return NOVA_HDA_ARGUMENT;
    nova_xhci_zero(h,sizeof(*h));h->status=NOVA_HDA_ARGUMENT;
    if(!io||!io->pci_read32||!io->pci_write32||!io->now_ms||!a||!a->base||!boot||
       !nova_boot_info_valid(boot)||a->base!=boot->arena_base)return h->status;
    h->io=*io;
    int found=0;
    for(unsigned b=0;b<256u&&!found;b++)for(unsigned d=0;d<32u&&!found;d++)for(unsigned f=0;f<8u;f++){
        uint32_t id=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,0);
        if((id&65535u)==65535u){if(f==0)break;continue;}
        uint32_t cls=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,8);
        if((cls>>8)!=0x040300u)continue; /* classe multimedia / audio HD */
        if(which){which--;continue;}
        h->bus=(uint8_t)b;h->dev=(uint8_t)d;h->fn=(uint8_t)f;found=1;break;
    }
    if(!found){h->status=NOVA_HDA_ABSENT;return h->status;}
    h->initial_command=io->pci_read32(io->context,h->bus,h->dev,h->fn,4)&65535u;
    io->pci_write32(io->context,h->bus,h->dev,h->fn,4,h->initial_command&~6u);
    uint32_t lo=io->pci_read32(io->context,h->bus,h->dev,h->fn,16),hi=0;
    if(lo&1u)return nova_hda_fail(h,NOVA_HDA_BAR);
    if(((lo>>1)&3u)==2u)hi=io->pci_read32(io->context,h->bus,h->dev,h->fn,20);
    uint64_t bar=((uint64_t)hi<<32)|(lo&~15u);
    io->pci_write32(io->context,h->bus,h->dev,h->fn,16,UINT32_MAX);
    uint32_t mask=io->pci_read32(io->context,h->bus,h->dev,h->fn,16);
    io->pci_write32(io->context,h->bus,h->dev,h->fn,16,lo);
    uint64_t bytes=((~(uint64_t)(mask&~15u))&UINT32_MAX)+1u;
    if(!bar||bytes<0x4000u||bytes>0x100000u||(bar&(bytes-1u))||!nova_xhci_bar_safe(boot,bar,bytes)||
       nova_xhci_overlap(bar,bytes,(uint64_t)(uintptr_t)boot->memory_map,boot->memory_map_bytes)||
       (boot->initrd&&nova_xhci_overlap(bar,bytes,(uint64_t)(uintptr_t)boot->initrd,boot->initrd_bytes)))
        return nova_hda_fail(h,NOVA_HDA_BAR);
    h->base=bar;
    io->pci_write32(io->context,h->bus,h->dev,h->fn,4,(h->initial_command&~0x400u)|6u);
    /* Reinitialisation du controleur (GCTL.CRST) puis detection des codecs. */
    nova_hda_w32(h,0x20u,0);                       /* INTCTL : interruptions coupees */
    nova_hda_w8(h,0x4cu,0);nova_hda_w8(h,0x5cu,0);
    nova_hda_w32(h,0x08u,nova_hda_r32(h,0x08u)&~1u);
    if(!nova_hda_wait(h,0x08u,32,1u,0u,100u))return nova_hda_fail(h,NOVA_HDA_RESET);
    nova_hda_sleep(h,2u);
    nova_hda_w32(h,0x08u,nova_hda_r32(h,0x08u)|1u);
    if(!nova_hda_wait(h,0x08u,32,1u,1u,100u))return nova_hda_fail(h,NOVA_HDA_RESET);
    nova_hda_sleep(h,20u);
    h->gcap=nova_hda_r16(h,0x00u);
    uint16_t present=nova_hda_r16(h,0x0eu)&0x7fffu;
    nova_hda_trace(h,"NOVA6_HDA_CTRL",((uint32_t)h->bus<<16)|((uint32_t)h->dev<<8)|h->fn,h->gcap,present);
    if(!present)return nova_hda_fail(h,NOVA_HDA_NO_CODEC);
    while(!(present&(1u<<h->codec)))h->codec++;
    nova_hda_w16(h,0x0eu,present);                 /* acquitte STATESTS */
    /* Anneaux CORB (commandes) et RIRB (reponses). */
    h->corb=nova_arena_alloc(a,1024u,128u);h->rirb=nova_arena_alloc(a,2048u,128u);
    h->bdl=nova_arena_alloc(a,NOVA_HDA_SEGS*sizeof(NOVA_HDA_BDL),128u);
    h->ring=nova_arena_alloc(a,NOVA_HDA_RING_BYTES,128u);
    if(!h->corb||!h->rirb||!h->bdl||!h->ring)return nova_hda_fail(h,NOVA_HDA_DMA);
    nova_xhci_zero(h->corb,1024u);nova_xhci_zero(h->rirb,2048u);nova_xhci_zero(h->ring,NOVA_HDA_RING_BYTES);
    uint8_t cs=nova_hda_r8(h,0x4eu),rs=nova_hda_r8(h,0x5eu);
    unsigned csel=(cs&0x40u)?2u:(cs&0x20u)?1u:0u,rsel=(rs&0x40u)?2u:(rs&0x20u)?1u:0u;
    h->corb_entries=(uint16_t)(csel==2u?256u:csel==1u?16u:2u);
    h->rirb_entries=(uint16_t)(rsel==2u?256u:rsel==1u?16u:2u);
    nova_hda_w8(h,0x4eu,(uint8_t)((cs&0xfcu)|csel));nova_hda_w8(h,0x5eu,(uint8_t)((rs&0xfcu)|rsel));
    uint64_t ca=(uint64_t)(uintptr_t)h->corb,ra=(uint64_t)(uintptr_t)h->rirb;
    nova_hda_w32(h,0x40u,(uint32_t)ca);nova_hda_w32(h,0x44u,(uint32_t)(ca>>32));
    nova_hda_w16(h,0x4au,0x8000u);(void)nova_hda_wait(h,0x4au,16,0x8000u,0x8000u,5u);
    nova_hda_w16(h,0x4au,0);(void)nova_hda_wait(h,0x4au,16,0x8000u,0u,5u);
    nova_hda_w16(h,0x48u,0);h->corb_wp=0;
    nova_hda_w32(h,0x50u,(uint32_t)ra);nova_hda_w32(h,0x54u,(uint32_t)(ra>>32));
    nova_hda_w16(h,0x58u,0x8000u);h->rirb_rp=0;
    /* RINTCNT=1 et indicateur de reponse actif : le drapeau RIRBSTS se leve a
     * chaque reponse et son acquittement relance l'anneau. INTCTL reste a 0,
     * donc aucune interruption n'est reellement delivree au processeur. */
    nova_hda_w16(h,0x5au,1u);
    nova_xhci_fence();
    nova_hda_w8(h,0x4cu,2u);nova_hda_w8(h,0x5cu,3u);
    /* Lecture du codec : fabricant, groupe de fonctions audio (AFG). */
    uint32_t r=0;
    if(!nova_hda_param(h,0,0x00u,&r))return nova_hda_fail(h,NOVA_HDA_VERB);
    h->codec_vendor=r;
    uint32_t sub=0;
    if(!nova_hda_param(h,0,0x04u,&sub))return nova_hda_fail(h,NOVA_HDA_VERB);
    unsigned fg0=(sub>>16)&0xffu,fgn=sub&0xffu;
    for(unsigned n=fg0;n<fg0+fgn&&n<256u;n++){
        uint32_t t=0;
        if(nova_hda_param(h,(uint8_t)n,0x05u,&t)&&(t&0xffu)==1u){h->afg=(uint8_t)n;break;}
    }
    if(!h->afg)return nova_hda_fail(h,NOVA_HDA_NO_OUTPUT);
    (void)nova_hda_verb(h,nova_hda_v12(h,h->afg,0x705u,0),0);   /* AFG en D0 */
    nova_hda_sleep(h,5u);
    uint32_t afg_out=0,afg_in=0,wsub=0;
    (void)nova_hda_param(h,h->afg,0x12u,&afg_out);(void)nova_hda_param(h,h->afg,0x0du,&afg_in);
    if(!nova_hda_param(h,h->afg,0x04u,&wsub))return nova_hda_fail(h,NOVA_HDA_VERB);
    unsigned w0=(wsub>>16)&0xffu,wn=wsub&0xffu;
    for(unsigned n=w0;n<w0+wn&&n<256u;n++){
        uint8_t nid=(uint8_t)n;uint32_t wc=0;
        if(!nova_hda_param(h,nid,0x09u,&wc))continue;
        unsigned type=(wc>>20)&0xfu;
        if(wc&(1u<<10))(void)nova_hda_verb(h,nova_hda_v12(h,nid,0x705u,0),0);
        if(type==0u){                                   /* convertisseur de sortie (DAC) */
            (void)nova_hda_verb(h,nova_hda_v4(h,nid,0x2u,NOVA_HDA_FORMAT),0);
            (void)nova_hda_verb(h,nova_hda_v12(h,nid,0x706u,NOVA_HDA_STREAM_TAG<<4),0);
            nova_hda_unmute(h,nid,wc,afg_out,afg_in);h->dacs++;
        }else if(type==2u||type==3u){                   /* mixeur / selecteur */
            if(type==3u)(void)nova_hda_verb(h,nova_hda_v12(h,nid,0x701u,0),0);
            nova_hda_unmute(h,nid,wc,afg_out,afg_in);
        }else if(type==4u){                             /* broche (prise) */
            uint32_t pc=0;(void)nova_hda_param(h,nid,0x0cu,&pc);
            if(!(pc&(1u<<4)))continue;
            /* Configuration par defaut (verbe F1C) : type de prise et branchement.
             * Analogique = sortie ligne, haut-parleur ou casque, physiquement reliee,
             * et broche sans capacite HDMI ni DisplayPort. */
            uint32_t cfg=0;(void)nova_hda_verb(h,nova_hda_v12(h,nid,0xf1cu,0),&cfg);
            unsigned devtype=(cfg>>20)&15u,conn=(cfg>>30)&3u;
            int digital=(pc&(1u<<7))||(pc&(1u<<24))||devtype==4u||devtype==5u;
            if(digital)h->hdmi++;
            else if(conn!=1u&&devtype<=2u)h->analog++;
            (void)nova_hda_verb(h,nova_hda_v12(h,nid,0x701u,0),0);
            (void)nova_hda_verb(h,nova_hda_v12(h,nid,0x707u,(pc&(1u<<3))?0xc0u:0x40u),0);
            if(pc&(1u<<16))(void)nova_hda_verb(h,nova_hda_v12(h,nid,0x70cu,2u),0);
            nova_hda_unmute(h,nid,wc,afg_out,afg_in);h->pins++;
        }
    }
    nova_hda_trace(h,"NOVA6_HDA_CODEC",h->codec_vendor,((uint32_t)h->dacs<<8)|h->pins,((uint32_t)h->analog<<8)|h->hdmi);
    if(!h->dacs||!h->pins)return nova_hda_fail(h,NOVA_HDA_NO_OUTPUT);
    /* Premier flux de sortie : apres les ISS flux d'entree. */
    unsigned iss=(h->gcap>>8)&0xfu,oss=(h->gcap>>12)&0xfu;
    if(!oss)return nova_hda_fail(h,NOVA_HDA_STREAM);
    h->sd=0x80u+0x20u*iss;
    uint32_t sd=(uint32_t)h->sd;
    nova_hda_w8(h,sd,0);
    nova_hda_w8(h,sd,1u);
    if(!nova_hda_wait(h,sd,8,1u,1u,20u))return nova_hda_fail(h,NOVA_HDA_STREAM);
    nova_hda_w8(h,sd,0);
    if(!nova_hda_wait(h,sd,8,1u,0u,20u))return nova_hda_fail(h,NOVA_HDA_STREAM);
    for(unsigned i=0;i<NOVA_HDA_SEGS;i++){
        h->bdl[i].address=(uint64_t)(uintptr_t)((uint8_t *)h->ring+i*NOVA_HDA_SEG_BYTES);
        h->bdl[i].length=NOVA_HDA_SEG_BYTES;h->bdl[i].ioc=0;
    }
    nova_xhci_fence();
    uint64_t ba=(uint64_t)(uintptr_t)h->bdl;
    nova_hda_w32(h,sd+0x18u,(uint32_t)ba);nova_hda_w32(h,sd+0x1cu,(uint32_t)(ba>>32));
    nova_hda_w32(h,sd+0x08u,NOVA_HDA_RING_BYTES);
    nova_hda_w16(h,sd+0x0cu,(uint16_t)(NOVA_HDA_SEGS-1u));
    nova_hda_w16(h,sd+0x12u,NOVA_HDA_FORMAT);
    nova_hda_w8(h,sd+0x02u,(uint8_t)(NOVA_HDA_STREAM_TAG<<4));
    nova_hda_w8(h,sd+0x03u,0x1cu);
    h->running=1;h->status=NOVA_HDA_OK;
    return h->status;
}
static inline int nova_hda_l19_start(NOVA_HDA_L19 *h,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    return nova_hda_l19_start_nth(h,io,a,boot,0);
}
/* L23 : essaie chaque carte (8 au plus) ; garde la premiere qui a une vraie
 * sortie analogique. Une carte uniquement HDMI est arretee proprement. A
 * defaut d'analogique, garde la premiere carte qui fonctionne (comme L19). */
static inline int nova_hda_l23_start_best(NOVA_HDA_L19 *h,const NOVA_XHCI_PLATFORM *io,NOVA_ARENA *a,const NOVA_BOOT_INFO *boot){
    int first_ok=-1,st=NOVA_HDA_ABSENT;
    for(unsigned k=0;k<8u;k++){
        st=nova_hda_l19_start_nth(h,io,a,boot,k);
        if(st==NOVA_HDA_ABSENT)break;
        nova_hda_trace(h,"NOVA6_HDA_CARTE",k,(uint32_t)st,((uint32_t)h->analog<<8)|h->hdmi);
        if(st==NOVA_HDA_OK&&h->analog)return st;
        if(st==NOVA_HDA_OK&&first_ok<0)first_ok=(int)k;
        if(st==NOVA_HDA_OK)(void)nova_hda_fail(h,NOVA_HDA_NO_OUTPUT); /* arret propre, essai suivant */
    }
    if(first_ok>=0)return nova_hda_l19_start_nth(h,io,a,boot,(unsigned)first_ok);
    return st;
}
/* Source PCM : remplit 'frames' trames stereo 16 bits a partir de 'offset'.
 * Retourne 0 quand le son est termine (le reste est complete par du silence). */
typedef int (*NOVA_HDA_SOURCE)(void *ctx,int16_t *stereo,uint32_t frames,uint32_t offset);
static inline void nova_hda_fill(NOVA_HDA_L19 *h,unsigned seg,NOVA_HDA_SOURCE src,void *ctx,uint32_t *offset,int *more){
    int16_t *p=h->ring+seg*(NOVA_HDA_SEG_BYTES/2u);
    const uint32_t frames=NOVA_HDA_SEG_BYTES/4u;
    nova_xhci_zero(p,NOVA_HDA_SEG_BYTES);
    if(*more){if(!src(ctx,p,frames,*offset))*more=0;*offset+=frames;}
    nova_xhci_fence();
}
/* Lecture bloquante d'au plus max_ms millisecondes de son. */
static inline int nova_hda_l19_play(NOVA_HDA_L19 *h,NOVA_HDA_SOURCE src,void *ctx,uint32_t total_frames,uint32_t max_ms){
    if(!h||!h->running||h->status!=NOVA_HDA_OK||!src||h->playing)return 0;
    h->playing=1;
    uint32_t sd=(uint32_t)h->sd,offset=0;int more=1;
    for(unsigned i=0;i<NOVA_HDA_SEGS;i++)nova_hda_fill(h,i,src,ctx,&offset,&more);
    uint64_t written=NOVA_HDA_RING_BYTES,consumed=0,target=(uint64_t)total_frames*4u+NOVA_HDA_RING_BYTES; /* + un anneau de silence : vide le tampon du codec */
    uint32_t last=nova_hda_r32(h,sd+0x04u)%NOVA_HDA_RING_BYTES;
    nova_hda_w8(h,sd+0x03u,0x1cu);
    nova_hda_w8(h,sd,(uint8_t)(nova_hda_r8(h,sd)|2u));   /* RUN */
    uint64_t start=nova_hda_now(h),moved=start;int ok=1;
    while(consumed<target){
        uint64_t now=nova_hda_now(h);
        if(now<start||now-start>max_ms){ok=0;break;}
        uint32_t pos=nova_hda_r32(h,sd+0x04u)%NOVA_HDA_RING_BYTES;
        if(pos!=last){consumed+=(pos+NOVA_HDA_RING_BYTES-last)%NOVA_HDA_RING_BYTES;last=pos;moved=now;}
        else if(now-moved>300u){ok=0;break;}            /* DMA bloque */
        while(written-consumed<=NOVA_HDA_RING_BYTES-NOVA_HDA_SEG_BYTES){
            nova_hda_fill(h,(unsigned)((written/NOVA_HDA_SEG_BYTES)%NOVA_HDA_SEGS),src,ctx,&offset,&more);
            written+=NOVA_HDA_SEG_BYTES;
        }
    }
    nova_hda_w8(h,sd,(uint8_t)(nova_hda_r8(h,sd)&~2u));  /* STOP */
    (void)nova_hda_wait(h,sd,8,2u,0u,20u);
    h->frames_played=(uint32_t)(consumed/4u);
    h->played_ms=(uint32_t)(nova_hda_now(h)-start);
    h->playing=0;
    if(!ok)h->status=NOVA_HDA_TIMEOUT;
    return ok;
}
/* Repere sonore d'accueil : deux notes douces (Mi5 puis Si5), ~0,45 s. */
static const int16_t nova_hda_sine[256]={
0,804,1608,2410,3212,4011,4808,5602,6393,7179,7962,8739,9512,10278,11039,11793,
12539,13279,14010,14732,15446,16151,16846,17530,18204,18868,19519,20159,20787,21403,22005,22594,
23170,23731,24279,24811,25329,25832,26319,26790,27245,27683,28105,28510,28898,29268,29621,29956,
30273,30571,30852,31113,31356,31580,31785,31971,32137,32285,32412,32521,32609,32678,32728,32757,
32767,32757,32728,32678,32609,32521,32412,32285,32137,31971,31785,31580,31356,31113,30852,30571,
30273,29956,29621,29268,28898,28510,28105,27683,27245,26790,26319,25832,25329,24811,24279,23731,
23170,22594,22005,21403,20787,20159,19519,18868,18204,17530,16846,16151,15446,14732,14010,13279,
12539,11793,11039,10278,9512,8739,7962,7179,6393,5602,4808,4011,3212,2410,1608,804,
0,-804,-1608,-2410,-3212,-4011,-4808,-5602,-6393,-7179,-7962,-8739,-9512,-10278,-11039,-11793,
-12539,-13279,-14010,-14732,-15446,-16151,-16846,-17530,-18204,-18868,-19519,-20159,-20787,-21403,-22005,-22594,
-23170,-23731,-24279,-24811,-25329,-25832,-26319,-26790,-27245,-27683,-28105,-28510,-28898,-29268,-29621,-29956,
-30273,-30571,-30852,-31113,-31356,-31580,-31785,-31971,-32137,-32285,-32412,-32521,-32609,-32678,-32728,-32757,
-32767,-32757,-32728,-32678,-32609,-32521,-32412,-32285,-32137,-31971,-31785,-31580,-31356,-31113,-30852,-30571,
-30273,-29956,-29621,-29268,-28898,-28510,-28105,-27683,-27245,-26790,-26319,-25832,-25329,-24811,-24279,-23731,
-23170,-22594,-22005,-21403,-20787,-20159,-19519,-18868,-18204,-17530,-16846,-16151,-15446,-14732,-14010,-13279,
-12539,-11793,-11039,-10278,-9512,-8739,-7962,-7179,-6393,-5602,-4808,-4011,-3212,-2410,-1608,-804
};
typedef struct {uint32_t phase;} NOVA_HDA_CHIME;
static inline int nova_hda_chime_source(void *ctx,int16_t *out,uint32_t frames,uint32_t offset){
    NOVA_HDA_CHIME *c=ctx;
    const uint32_t n1=8640u,n2=12960u,total=n1+n2;      /* 180 ms + 270 ms */
    for(uint32_t i=0;i<frames;i++){
        uint32_t t=offset+i;int32_t s=0;
        if(t<total){
            uint32_t local=t<n1?t:t-n1,len=t<n1?n1:n2;
            uint32_t step=t<n1?58988691u:88384163u;      /* 659,25 Hz et 987,77 Hz */
            c->phase+=step;
            int32_t amp=6500;
            uint32_t attack=480u;
            int32_t env=local<attack?(int32_t)(local*1024u/attack):
                        (int32_t)(1024u-(local-attack)*1024u/(len-attack));
            s=(int32_t)nova_hda_sine[c->phase>>24]*amp/32767*env/1024;
        }
        out[2u*i]=(int16_t)s;out[2u*i+1u]=(int16_t)s;
    }
    return offset+frames<total;
}
static inline int nova_hda_l19_chime(NOVA_HDA_L19 *h){
    NOVA_HDA_CHIME c={0};
    return nova_hda_l19_play(h,nova_hda_chime_source,&c,21600u,2000u);
}
#endif
