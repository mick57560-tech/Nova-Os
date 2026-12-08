#ifndef NOVA_WIFI_IWM_L35_H
#define NOVA_WIFI_IWM_L35_H
/* MJOS NOVA - L35 : pilote Wi-Fi natif Intel Wireless 7260 (8086:08B1/08B2).
 * ETAPE 1 : allumer la puce, charger le microprogramme Intel, calibrer la
 * radio et ECOUTER les reseaux autour (recherche passive). Aucune emission
 * de donnees, aucune connexion, aucun mot de passe, rien sur les disques.
 *
 * Ecrit pour MJOS NOVA par MJ Technology en suivant le pilote OpenBSD iwm(4)
 * (licence ISC, Stefan Sperling, genua gmbh, Fixup Software, Damien
 * Bergamini) et les modules sous licence BSD du pilote iwlwifi d'Intel.
 * Fonctionnement par interrogation (pas d'interruption), memoire DMA statique
 * (adresse physique = adresse virtuelle dans NOVA). */
#include "nova_iwm_compat.h"
#include "nova_iwm_reg.h"
#include "nova_iwm_fw_7260.h"

#define NW_RX_N 256u
#define NW_TX_N 256u
#define NW_MAXNET 40
#define NW_LOGN 24

/* ---------------- memoire DMA (statique, alignee) ---------------- */
static uint8_t  nw_rxbuf[NW_RX_N][4096] __attribute__((aligned(4096)));
static uint32_t nw_rxdesc[NW_RX_N] __attribute__((aligned(256)));
static struct iwm_rb_status nw_rxstat __attribute__((aligned(16)));
static struct iwm_tfd nw_cmd_tfd[NW_TX_N] __attribute__((aligned(256)));
static struct iwm_tfd nw_aux_tfd[NW_TX_N] __attribute__((aligned(256)));
static struct iwm_tfd nw_idle_tfd[NW_TX_N] __attribute__((aligned(256)));
static struct iwm_device_cmd nw_cmdbuf[NW_TX_N] __attribute__((aligned(64)));
static uint8_t  nw_bigcmd[4096] __attribute__((aligned(64)));
static uint8_t  nw_kw[4096] __attribute__((aligned(4096)));
static struct iwm_agn_scd_bc_tbl nw_sched[IWM_MAX_QUEUES] __attribute__((aligned(1024)));
static uint8_t  nw_fwdma[IWM_FWDMASEGSZ] __attribute__((aligned(4096)));
static uint8_t  nw_resp[4096] __attribute__((aligned(16)));
static uint8_t  nw_phydb[20][4096]; /* L46 : 4096 (une calibration peut depasser 2048 octets) */

typedef struct { const uint8_t *data; uint32_t len,devoff; } NW_SECT;
typedef struct { char ssid[33]; uint8_t bssid[6]; int rssi,chan,secure,hidden; } NW_NET;
typedef struct {
    NOVA_XHCI_PLATFORM io; uint8_t bus,dev,fn; uint16_t devid; uint64_t bar; uint32_t hw_rev;
    int found,step,failed,rfkill,fw_error; uint32_t fw_error_code,fw_error_cmd;
    char log[NW_LOGN][96]; int nlog;
    /* microprogramme */
    NW_SECT sect[3][16]; int nsect[3]; uint32_t capa[4],api[2],phy_config,capaflags,n_scan_ch;
    int cur_type;
    /* etat */
    int nic_locks,cmdq,uc_ok,uc_intr,init_flags; uint32_t sched_base;
    unsigned rx_cur,cmd_cur,cmd_queued; int cmd_done[NW_TX_N],want_idx,resp_len;
    uint16_t phydb_len[20];
    /* NVM */
    uint8_t mac[6]; uint16_t sku; int band5;
    /* resultats */
    struct iwm_rx_phy_info last_phy; NW_NET net[NW_MAXNET]; int nnet,scan_done,frames;
    /* L43 : diagnostic du chargement du microprogramme (pour le rapport) */
    uint32_t chunk_us[12],chunk_dst[12],chunk_len[12],chunk_flags[12]; int nchunk;
    uint32_t dg_int,dg_fh,dg_gp,dg_reset,dg_rxclosed,dg_tssr,dg_txerr,dg_hwif; int dg_valid;
    /* L44 : releve au moment ou une commande reste sans reponse */
    uint32_t cf[16]; int cf_valid,cf_sent,cf_done;
    /* L46 : suivi des calibrations recues et des dernieres commandes */
    uint16_t pdb_seen[20]; uint32_t pdb_count,pdb_other,pdb_max,pdb_last_type; int pdb_missing;
    uint32_t ct_code[48]; uint8_t ct_res[48]; uint32_t ct_n;
    /* L50 : diagnostic de la recherche (essai portable L49 : 2 reseaux seulement,
     * Freebox absente). Ecoute toujours passive : rien n'est emis. */
    uint32_t sc_mpdu,sc_crc_bad,sc_ms[3]; int sc_passes,sc_sent,sc_done_n,sc_iter_n,sc_off_n,sc_dwell[3];
    uint8_t sc_iter_scanned,sc_iter_status,sc_iter_last,sc_off_status;
    uint16_t sc_chan_hits[200];
} NOVA_IWM;
static NOVA_IWM nova_iwm;

/* ---------------- outils ---------------- */
static void nw_delay_us(uint64_t us){
    uint64_t per_ms=nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u;
    uint64_t t0=nova_read_tsc(),n=us*per_ms/1000u;while(nova_read_tsc()-t0<n)__asm__ __volatile__("pause");
}
static uint32_t NR(NOVA_IWM *w,uint32_t r){return *(volatile uint32_t *)(uintptr_t)(w->bar+r);}
static void NWR(NOVA_IWM *w,uint32_t r,uint32_t v){*(volatile uint32_t *)(uintptr_t)(w->bar+r)=v;}
static void NWR1(NOVA_IWM *w,uint32_t r,uint8_t v){*(volatile uint8_t *)(uintptr_t)(w->bar+r)=v;}
static void NSET(NOVA_IWM *w,uint32_t r,uint32_t b){NWR(w,r,NR(w,r)|b);}
static void NCLR(NOVA_IWM *w,uint32_t r,uint32_t b){NWR(w,r,NR(w,r)&~b);}
static uint64_t nw_pa(const void *p){return (uint64_t)(uintptr_t)p;}
static void nw_zero(void *p,uint64_t n){uint8_t *d=(uint8_t *)p;while(n--)*d++=0;}
static void nw_copy(void *dst,const void *src,uint64_t n){uint8_t *d=(uint8_t *)dst;const uint8_t *s=(const uint8_t *)src;while(n--)*d++=*s++;}
static int nw_isset(const uint32_t *b,unsigned i){return (b[i>>5]>>(i&31))&1u;}
static void nw_log(NOVA_IWM *w,const char *a,uint32_t v,int hex){
    if(w->nlog>=NW_LOGN)return;char *o=w->log[w->nlog++];int p=0;
    while(*a&&p<76)o[p++]=*a++;
    if(hex>=0){o[p++]=' ';
        if(hex){o[p++]='0';o[p++]='x';for(int s=28;s>=0;s-=4){unsigned d=(v>>s)&15u;o[p++]=(char)(d<10?'0'+d:'a'+d-10);}}
        else{char t[12];int n=0;do{t[n++]=(char)('0'+v%10u);v/=10u;}while(v&&n<11);while(n)o[p++]=t[--n];}}
    o[p]=0;
}
static int nw_poll_bit(NOVA_IWM *w,uint32_t reg,uint32_t bits,uint32_t mask,int timo_us){
    for(;;){if((NR(w,reg)&mask)==(bits&mask))return 1;if(timo_us<10)return 0;timo_us-=10;nw_delay_us(10);}
}
static int nw_lock(NOVA_IWM *w){
    if(w->nic_locks>0){w->nic_locks++;return 1;}
    NSET(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_MAC_ACCESS_REQ);
    if(nw_poll_bit(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_VAL_MAC_ACCESS_EN,
        IWM_CSR_GP_CNTRL_REG_FLAG_MAC_CLOCK_READY|IWM_CSR_GP_CNTRL_REG_FLAG_GOING_TO_SLEEP,150000)){w->nic_locks++;return 1;}
    return 0;
}
static void nw_unlock(NOVA_IWM *w){
    if(w->nic_locks>0&&--w->nic_locks==0)NCLR(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_MAC_ACCESS_REQ);
}
static uint32_t nw_rprph(NOVA_IWM *w,uint32_t a){NWR(w,IWM_HBUS_TARG_PRPH_RADDR,(a&0x000fffffu)|(3u<<24));return NR(w,IWM_HBUS_TARG_PRPH_RDAT);}
static void nw_wprph(NOVA_IWM *w,uint32_t a,uint32_t v){NWR(w,IWM_HBUS_TARG_PRPH_WADDR,(a&0x000fffffu)|(3u<<24));NWR(w,IWM_HBUS_TARG_PRPH_WDAT,v);}
static int nw_prph_mask(NOVA_IWM *w,uint32_t reg,uint32_t bits,uint32_t mask){
    if(!nw_lock(w))return 0;nw_wprph(w,reg,(nw_rprph(w,reg)&mask)|bits);nw_unlock(w);return 1;
}
static int nw_write_mem(NOVA_IWM *w,uint32_t addr,const uint32_t *vals,int n){
    if(!nw_lock(w))return 0;NWR(w,IWM_HBUS_TARG_MEM_WADDR,addr);
    for(int i=0;i<n;i++)NWR(w,IWM_HBUS_TARG_MEM_WDAT,vals?vals[i]:0);nw_unlock(w);return 1;
}

/* ---------------- microprogramme (format TLV) ---------------- */
static int nw_parse_fw(NOVA_IWM *w){
    const uint8_t *d=nova_iwm_fw_data;uint64_t len=sizeof(nova_iwm_fw_data);
    const struct iwm_tlv_ucode_header *h=(const struct iwm_tlv_ucode_header *)d;
    if(*(const uint32_t *)d!=0||h->magic!=IWM_TLV_UCODE_MAGIC)return 0;
    w->n_scan_ch=40;
    const uint8_t *p=h->data;len-=sizeof(*h);
    while(len>=8){
        uint32_t type=((const uint32_t *)p)[0],tl=((const uint32_t *)p)[1];p+=8;len-=8;if(len<tl)return 0;
        const uint8_t *v=p;
        switch(type){
        case IWM_UCODE_TLV_FLAGS:w->capaflags=*(const uint32_t *)v;break;
        case IWM_UCODE_TLV_SEC_RT:case IWM_UCODE_TLV_SEC_INIT:{
            int t=type==IWM_UCODE_TLV_SEC_RT?IWM_UCODE_TYPE_REGULAR:IWM_UCODE_TYPE_INIT;
            if(w->nsect[t]>=16||tl<4)return 0;NW_SECT *s=&w->sect[t][w->nsect[t]++];
            s->devoff=*(const uint32_t *)v;s->data=v+4;s->len=tl-4;break;}
        case IWM_UCODE_TLV_PHY_SKU:w->phy_config=*(const uint32_t *)v;break;
        case IWM_UCODE_TLV_API_CHANGES_SET:{uint32_t i=((const uint32_t *)v)[0],b=((const uint32_t *)v)[1];if(i<2)w->api[i]=b;break;}
        case IWM_UCODE_TLV_ENABLED_CAPABILITIES:{uint32_t i=((const uint32_t *)v)[0],b=((const uint32_t *)v)[1];if(i<4)w->capa[i]=b;break;}
        case IWM_UCODE_TLV_N_SCAN_CHANNELS:w->n_scan_ch=*(const uint32_t *)v;break;
        default:break;
        }
        uint32_t r=(tl+3u)&~3u;if(r>len)break;p+=r;len-=r;
    }
    return w->nsect[IWM_UCODE_TYPE_INIT]>0&&w->nsect[IWM_UCODE_TYPE_REGULAR]>0&&w->n_scan_ch>=13&&w->n_scan_ch<=64;
}
/* Calibration par defaut : stockee a part (copie exacte des 2 mots). */
static uint32_t nw_calib[3][2];
static void nw_parse_calib(void){
    const uint8_t *d=nova_iwm_fw_data;uint64_t len=sizeof(nova_iwm_fw_data);
    const struct iwm_tlv_ucode_header *h=(const struct iwm_tlv_ucode_header *)d;const uint8_t *p=h->data;len-=sizeof(*h);
    while(len>=8){uint32_t type=((const uint32_t *)p)[0],tl=((const uint32_t *)p)[1];p+=8;len-=8;if(len<tl)return;
        if(type==IWM_UCODE_TLV_DEF_CALIB&&tl==12){uint32_t t=((const uint32_t *)p)[0];if(t<3){nw_calib[t][0]=((const uint32_t *)p)[1];nw_calib[t][1]=((const uint32_t *)p)[2];}}
        uint32_t r=(tl+3u)&~3u;if(r>len)break;p+=r;len-=r;}
}

/* ---------------- materiel : allumage ---------------- */
static int nw_set_hw_ready(NOVA_IWM *w){
    NSET(w,IWM_CSR_HW_IF_CONFIG_REG,IWM_CSR_HW_IF_CONFIG_REG_BIT_NIC_READY);
    int ok=nw_poll_bit(w,IWM_CSR_HW_IF_CONFIG_REG,IWM_CSR_HW_IF_CONFIG_REG_BIT_NIC_READY,IWM_CSR_HW_IF_CONFIG_REG_BIT_NIC_READY,50);
    if(ok)NSET(w,IWM_CSR_MBOX_SET_REG,IWM_CSR_MBOX_SET_REG_OS_ALIVE);return ok;
}
static int nw_prepare_card(NOVA_IWM *w){
    if(nw_set_hw_ready(w))return 1;
    NSET(w,IWM_CSR_DBG_LINK_PWR_MGMT_REG,IWM_CSR_RESET_LINK_PWR_MGMT_DISABLED);nw_delay_us(1000);
    int t=0;
    for(int n=0;n<10;n++){NSET(w,IWM_CSR_HW_IF_CONFIG_REG,IWM_CSR_HW_IF_CONFIG_REG_PREPARE);
        do{if(nw_set_hw_ready(w))return 1;nw_delay_us(200);t+=200;}while(t<150000);nw_delay_us(25000);}
    return 0;
}
static int nw_apm_init(NOVA_IWM *w){
    NSET(w,IWM_CSR_GIO_CHICKEN_BITS,IWM_CSR_GIO_CHICKEN_BITS_REG_BIT_DIS_L0S_EXIT_TIMER);
    NSET(w,IWM_CSR_GIO_CHICKEN_BITS,IWM_CSR_GIO_CHICKEN_BITS_REG_BIT_L1A_NO_L0S_RX);
    NSET(w,IWM_CSR_DBG_HPET_MEM_REG,IWM_CSR_DBG_HPET_MEM_REG_VAL);
    NSET(w,IWM_CSR_HW_IF_CONFIG_REG,IWM_CSR_HW_IF_CONFIG_REG_BIT_HAP_WAKE_L1A);
    /* apm_config : lien PCIe (capacite lue au demarrage) */
    {uint32_t cap=0,ptr=w->io.pci_read32(w->io.context,w->bus,w->dev,w->fn,0x34)&0xfcu;
     for(int g=0;ptr&&g<48;g++){uint32_t hdr=w->io.pci_read32(w->io.context,w->bus,w->dev,w->fn,(uint16_t)ptr);if((hdr&0xffu)==0x10u){cap=ptr;break;}ptr=(hdr>>8)&0xfcu;}
     uint32_t lctl=cap?w->io.pci_read32(w->io.context,w->bus,w->dev,w->fn,(uint16_t)(cap+0x10)):0;
     if(lctl&2u)NSET(w,IWM_CSR_GIO_REG,IWM_CSR_GIO_REG_VAL_L0S_ENABLED);else NCLR(w,IWM_CSR_GIO_REG,IWM_CSR_GIO_REG_VAL_L0S_ENABLED);}
    NSET(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_INIT_DONE);
    if(!nw_poll_bit(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_MAC_CLOCK_READY,IWM_CSR_GP_CNTRL_REG_FLAG_MAC_CLOCK_READY,25000))return 0;
    /* 7260 : oscillateur (host_interrupt_operation_mode) */
    if(nw_lock(w)){(void)nw_rprph(w,IWM_OSC_CLK);(void)nw_rprph(w,IWM_OSC_CLK);nw_unlock(w);}
    if(!nw_prph_mask(w,IWM_OSC_CLK,IWM_OSC_CLK_FORCE_CONTROL,~0u))return 0;
    if(nw_lock(w)){(void)nw_rprph(w,IWM_OSC_CLK);(void)nw_rprph(w,IWM_OSC_CLK);nw_unlock(w);}
    if(nw_lock(w)){nw_wprph(w,IWM_APMG_CLK_EN_REG,IWM_APMG_CLK_VAL_DMA_CLK_RQT);nw_unlock(w);}
    nw_delay_us(20);
    if(!nw_prph_mask(w,IWM_APMG_PCIDEV_STT_REG,IWM_APMG_PCIDEV_STT_VAL_L1_ACT_DIS,~0u))return 0;
    if(nw_lock(w)){nw_wprph(w,IWM_APMG_RTC_INT_STT_REG,IWM_APMG_RTC_INT_STT_RFKILL);nw_unlock(w);}
    return 1;
}
static void nw_apm_stop(NOVA_IWM *w){
    NSET(w,IWM_CSR_DBG_LINK_PWR_MGMT_REG,IWM_CSR_RESET_LINK_PWR_MGMT_DISABLED);
    NSET(w,IWM_CSR_HW_IF_CONFIG_REG,IWM_CSR_HW_IF_CONFIG_REG_PREPARE|IWM_CSR_HW_IF_CONFIG_REG_ENABLE_PME);
    nw_delay_us(1000);NCLR(w,IWM_CSR_DBG_LINK_PWR_MGMT_REG,IWM_CSR_RESET_LINK_PWR_MGMT_DISABLED);nw_delay_us(5000);
    NSET(w,IWM_CSR_RESET,IWM_CSR_RESET_REG_FLAG_STOP_MASTER);
    (void)nw_poll_bit(w,IWM_CSR_RESET,IWM_CSR_RESET_REG_FLAG_MASTER_DISABLED,IWM_CSR_RESET_REG_FLAG_MASTER_DISABLED,100);
    NCLR(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_INIT_DONE);
}
static int nw_check_rfkill(NOVA_IWM *w){w->rfkill=(NR(w,IWM_CSR_GP_CNTRL)&IWM_CSR_GP_CNTRL_REG_FLAG_HW_RF_KILL_SW)==0;return w->rfkill;}
static int nw_start_hw(NOVA_IWM *w){
    if(!nw_prepare_card(w))return 0;
    NWR(w,IWM_CSR_RESET,IWM_CSR_RESET_REG_FLAG_SW_RESET);nw_delay_us(5000);
    if(!nw_apm_init(w))return 0;
    NWR(w,IWM_CSR_INT_MASK,IWM_CSR_INT_BIT_RF_KILL);(void)nw_check_rfkill(w);return 1;
}
static void nw_disable_rx_dma(NOVA_IWM *w){
    if(!nw_lock(w))return;NWR(w,IWM_FH_MEM_RCSR_CHNL0_CONFIG_REG,0);
    for(int n=0;n<1000;n++){if(NR(w,IWM_FH_MEM_RSSR_RX_STATUS_REG)&IWM_FH_RSSR_CHNL0_RX_STATUS_CHNL_IDLE)break;nw_delay_us(10);}
    nw_unlock(w);
}
static void nw_stop_device(NOVA_IWM *w){
    NWR(w,IWM_CSR_INT_MASK,0);NWR(w,IWM_CSR_INT,~0u);
    if(nw_lock(w)){nw_wprph(w,IWM_SCD_TXFACT,0);
        for(int c=0;c<IWM_FH_TCSR_CHNL_NUM;c++){NWR(w,IWM_FH_TCSR_CHNL_TX_CONFIG_REG(c),0);
            for(int n=0;n<200;n++){if(NR(w,IWM_FH_TSSR_TX_STATUS_REG)&IWM_FH_TSSR_TX_STATUS_REG_MSK_CHNL_IDLE(c))break;nw_delay_us(20);}}
        nw_unlock(w);}
    nw_disable_rx_dma(w);
    if(nw_lock(w)){nw_wprph(w,IWM_APMG_CLK_DIS_REG,IWM_APMG_CLK_VAL_DMA_CLK_RQT);nw_unlock(w);}nw_delay_us(5);
    NCLR(w,IWM_CSR_GP_CNTRL,IWM_CSR_GP_CNTRL_REG_FLAG_MAC_ACCESS_REQ);w->nic_locks=0;
    nw_apm_stop(w);NWR(w,IWM_CSR_RESET,IWM_CSR_RESET_REG_FLAG_SW_RESET);nw_delay_us(5000);
    NWR(w,IWM_CSR_INT_MASK,0);NWR(w,IWM_CSR_INT,~0u);(void)nw_prepare_card(w);
}

/* ---------------- anneaux DMA ---------------- */
static void nw_rings_reset(NOVA_IWM *w){
    nw_zero(&nw_rxstat,sizeof(nw_rxstat));
    for(unsigned i=0;i<NW_RX_N;i++){nw_rxdesc[i]=(uint32_t)(nw_pa(nw_rxbuf[i])>>8);nw_zero(nw_rxbuf[i],16);}
    nw_zero(nw_cmd_tfd,sizeof(nw_cmd_tfd));nw_zero(nw_aux_tfd,sizeof(nw_aux_tfd));nw_zero(nw_idle_tfd,sizeof(nw_idle_tfd));
    nw_zero(nw_sched,sizeof(nw_sched));nw_zero(nw_kw,sizeof(nw_kw));
    w->rx_cur=0;w->cmd_cur=0;w->cmd_queued=0;for(unsigned i=0;i<NW_TX_N;i++)w->cmd_done[i]=1;w->want_idx=-1;
}
static void nw_nic_config(NOVA_IWM *w){
    uint32_t t=(w->phy_config&IWM_FW_PHY_CFG_RADIO_TYPE)>>IWM_FW_PHY_CFG_RADIO_TYPE_POS,
             s=(w->phy_config&IWM_FW_PHY_CFG_RADIO_STEP)>>IWM_FW_PHY_CFG_RADIO_STEP_POS,
             d=(w->phy_config&IWM_FW_PHY_CFG_RADIO_DASH)>>IWM_FW_PHY_CFG_RADIO_DASH_POS;
    uint32_t v=(IWM_CSR_HW_REV_STEP(w->hw_rev)<<IWM_CSR_HW_IF_CONFIG_REG_POS_MAC_STEP)|(IWM_CSR_HW_REV_DASH(w->hw_rev)<<IWM_CSR_HW_IF_CONFIG_REG_POS_MAC_DASH)|
        (t<<IWM_CSR_HW_IF_CONFIG_REG_POS_PHY_TYPE)|(s<<IWM_CSR_HW_IF_CONFIG_REG_POS_PHY_STEP)|(d<<IWM_CSR_HW_IF_CONFIG_REG_POS_PHY_DASH);
    uint32_t mask=IWM_CSR_HW_IF_CONFIG_REG_MSK_MAC_DASH|IWM_CSR_HW_IF_CONFIG_REG_MSK_MAC_STEP|IWM_CSR_HW_IF_CONFIG_REG_MSK_PHY_STEP|
        IWM_CSR_HW_IF_CONFIG_REG_MSK_PHY_DASH|IWM_CSR_HW_IF_CONFIG_REG_MSK_PHY_TYPE|IWM_CSR_HW_IF_CONFIG_REG_BIT_RADIO_SI|IWM_CSR_HW_IF_CONFIG_REG_BIT_MAC_SI;
    NWR(w,IWM_CSR_HW_IF_CONFIG_REG,(NR(w,IWM_CSR_HW_IF_CONFIG_REG)&~mask)|v);
    (void)nw_prph_mask(w,IWM_APMG_PS_CTRL_REG,IWM_APMG_PS_CTRL_EARLY_PWR_OFF_RESET_DIS,~IWM_APMG_PS_CTRL_EARLY_PWR_OFF_RESET_DIS);
}
static int nw_nic_init(NOVA_IWM *w){
    if(!nw_apm_init(w))return 0;
    (void)nw_prph_mask(w,IWM_APMG_PS_CTRL_REG,IWM_APMG_PS_CTRL_VAL_PWR_SRC_VMAIN,~IWM_APMG_PS_CTRL_MSK_PWR_SRC);
    nw_nic_config(w);
    /* reception (ancien modele, 256 tampons de 4 Ko) */
    nw_rings_reset(w);nw_disable_rx_dma(w);
    if(!nw_lock(w))return 0;
    NWR(w,IWM_FH_MEM_RCSR_CHNL0_RBDCB_WPTR,0);NWR(w,IWM_FH_MEM_RCSR_CHNL0_FLUSH_RB_REQ,0);
    NWR(w,IWM_FH_RSCSR_CHNL0_RDPTR,0);NWR(w,IWM_FH_RSCSR_CHNL0_RBDCB_WPTR_REG,0);
    NWR(w,IWM_FH_RSCSR_CHNL0_RBDCB_BASE_REG,(uint32_t)(nw_pa(nw_rxdesc)>>8));
    NWR(w,IWM_FH_RSCSR_CHNL0_STTS_WPTR_REG,(uint32_t)(nw_pa(&nw_rxstat)>>4));
    NWR(w,IWM_FH_MEM_RCSR_CHNL0_CONFIG_REG,IWM_FH_RCSR_RX_CONFIG_CHNL_EN_ENABLE_VAL|IWM_FH_RCSR_CHNL0_RX_IGNORE_RXF_EMPTY|
        IWM_FH_RCSR_CHNL0_RX_CONFIG_IRQ_DEST_INT_HOST_VAL|(IWM_RX_RB_TIMEOUT<<IWM_FH_RCSR_RX_CONFIG_REG_IRQ_RBTH_POS)|
        IWM_FH_RCSR_RX_CONFIG_REG_VAL_RB_SIZE_4K|(IWM_RX_QUEUE_SIZE_LOG<<IWM_FH_RCSR_RX_CONFIG_RBDCB_SIZE_POS));
    NWR1(w,IWM_CSR_INT_COALESCING,IWM_HOST_INT_TIMEOUT_DEF);
    NSET(w,IWM_CSR_INT_COALESCING,IWM_HOST_INT_OPER_MODE);
    nw_unlock(w);
    NWR(w,IWM_FH_RSCSR_CHNL0_WPTR,8);
    /* emission */
    if(!nw_lock(w))return 0;
    nw_wprph(w,IWM_SCD_TXFACT,0);NWR(w,IWM_FH_KW_MEM_ADDR_REG,(uint32_t)(nw_pa(nw_kw)>>4));
    for(int q=0;q<IWM_MAX_QUEUES;q++){
        const void *ring=q==w->cmdq?(const void *)nw_cmd_tfd:q==IWM_DQA_AUX_QUEUE?(const void *)nw_aux_tfd:(const void *)nw_idle_tfd;
        NWR(w,IWM_FH_MEM_CBBC_QUEUE(q),(uint32_t)(nw_pa(ring)>>8));
    }
    nw_unlock(w);
    if(!nw_prph_mask(w,IWM_SCD_GP_CTRL,IWM_SCD_GP_CTRL_AUTO_ACTIVE_MODE|IWM_SCD_GP_CTRL_ENABLE_31_QUEUES,~0u))return 0;
    NSET(w,IWM_CSR_MAC_SHADOW_REG_CTRL,0x800fffffu);
    return 1;
}

/* ---------------- reception des paquets ---------------- */
static void nw_parse_beacon(NOVA_IWM *w,const uint8_t *f,uint32_t len){
    if(len<36)return;uint8_t fc0=f[0];
    if((fc0&0x0cu)!=0||((fc0&0xf0u)!=0x80u&&(fc0&0xf0u)!=0x50u))return; /* balise ou reponse de sonde */
    w->frames++;
    {unsigned hc=(unsigned)w->last_phy.channel;if(hc<200u&&w->sc_chan_hits[hc]<65535u)w->sc_chan_hits[hc]++;} /* L50 */
    const uint8_t *bssid=f+16;uint16_t cap=(uint16_t)(f[34]|(f[35]<<8));
    char ssid[33];int sl=0,chan=0,rsn=0,hidden=1;ssid[0]=0;
    for(uint32_t o=36;o+2<=len;){uint8_t id=f[o],l=f[o+1];if(o+2u+l>len)break;const uint8_t *v=f+o+2;
        if(id==0){sl=l>32?32:l;int any=0;for(int i=0;i<sl;i++){ssid[i]=(char)(v[i]>=32&&v[i]<127?v[i]:(v[i]>=0x80?v[i]:'?'));if(v[i])any=1;}ssid[sl]=0;hidden=!any;}
        else if(id==3&&l>=1)chan=v[0];
        else if(id==48)rsn=1;
        else if(id==221&&l>=4&&v[0]==0&&v[1]==0x50&&v[2]==0xf2&&v[3]==1)rsn=1;
        o+=2u+l;}
    if(!chan)chan=(int)w->last_phy.channel;
    int e=(int)w->last_phy.non_cfg_phy[IWM_RX_INFO_ENERGY_ANT_ABC_IDX];
    int a=(e&IWM_RX_INFO_ENERGY_ANT_A_MSK)>>IWM_RX_INFO_ENERGY_ANT_A_POS,b=(e&IWM_RX_INFO_ENERGY_ANT_B_MSK)>>IWM_RX_INFO_ENERGY_ANT_B_POS;
    int rssi=-256;if(a&&-a>rssi)rssi=-a;if(b&&-b>rssi)rssi=-b;
    for(int i=0;i<w->nnet;i++){NW_NET *n=&w->net[i];int same=1;for(int k=0;k<6;k++)if(n->bssid[k]!=bssid[k])same=0;
        if(same){if(rssi>n->rssi)n->rssi=rssi;return;}}
    if(w->nnet>=NW_MAXNET)return;
    NW_NET *n=&w->net[w->nnet++];nw_copy(n->bssid,bssid,6);nw_copy(n->ssid,ssid,33);n->rssi=rssi;n->chan=chan;
    n->secure=rsn||(cap&0x10u);n->hidden=hidden;
}
static void nw_cmd_done(NOVA_IWM *w,int idx){
    if(idx<0||idx>=(int)NW_TX_N||w->cmd_done[idx])return;w->cmd_done[idx]=1;
    if(w->cmd_queued&&--w->cmd_queued==0)nw_unlock(w);
}
static void nw_rx_pkt(NOVA_IWM *w,const uint8_t *buf){
    uint32_t off=0;
    while(off+12u<4096u){
        const struct iwm_rx_packet *pkt=(const struct iwm_rx_packet *)(buf+off);
        int qid=pkt->hdr.qid,idx=pkt->hdr.idx;uint32_t code=IWM_WIDE_ID(pkt->hdr.flags,pkt->hdr.code);
        if((qid&~0x80)==0&&idx==0&&code==0)break;
        if(pkt->len_n_flags==IWM_FH_RSCSR_FRAME_INVALID)break;
        /* L45 : une reponse SANS donnees fait 8 octets (longueur + en-tete). L'ancien
         * seuil de 12 la jetait : la reponse a BT_CONFIG n'etait jamais vue (essai
         * portable L44 : file lue par la puce, 2 tampons recus, 0 reponse comptee). */
        uint32_t len=4u+iwm_rx_packet_len(pkt);if(len<8u||len>4096u-off)break;
        uint32_t plen=iwm_rx_packet_payload_len(pkt);
        switch(code){
        case IWM_ALIVE:{
            const uint8_t *d=pkt->data;uint16_t status=0xffff;uint32_t sched=0;
            if(plen==sizeof(struct iwm_alive_resp_v1)){const struct iwm_alive_resp_v1 *r=(const void *)d;status=r->status;sched=r->scd_base_ptr;}
            else if(plen==sizeof(struct iwm_alive_resp_v2)){const struct iwm_alive_resp_v2 *r=(const void *)d;status=r->status;sched=r->scd_base_ptr;}
            else if(plen==sizeof(struct iwm_alive_resp_v3)){const struct iwm_alive_resp_v3 *r=(const void *)d;status=r->status;sched=r->scd_base_ptr;}
            w->sched_base=sched;w->uc_ok=status==IWM_ALIVE_STATUS_OK;w->uc_intr=1;break;}
        case IWM_CALIB_RES_NOTIF_PHY_DB:{
            const struct iwm_calib_res_notif_phy_db *n=(const void *)pkt->data;uint16_t type=n->type,size=n->length,grp=0;int slot=-1;
            if(type==IWM_PHY_DB_CALIB_CHG_PAPD||type==IWM_PHY_DB_CALIB_CHG_TXP)grp=*(const uint16_t *)n->data;
            if(type==IWM_PHY_DB_CFG)slot=0;else if(type==IWM_PHY_DB_CALIB_NCH)slot=1;
            else if(type==IWM_PHY_DB_CALIB_CHG_PAPD&&grp<9)slot=2+grp;else if(type==IWM_PHY_DB_CALIB_CHG_TXP&&grp<9)slot=11+grp;
            w->pdb_count++;w->pdb_last_type=type;if(size>w->pdb_max)w->pdb_max=size;
            if(slot>=0)w->pdb_seen[slot]=size;else w->pdb_other++;
            if(slot>=0&&size<=4096&&(uint32_t)size+4u<=plen){nw_copy(nw_phydb[slot],n->data,size);w->phydb_len[slot]=size;}
            w->init_flags|=IWM_CALIB_COMPLETE;break;}
        case IWM_INIT_COMPLETE_NOTIF:w->init_flags|=IWM_INIT_COMPLETE;break;
        case IWM_REPLY_RX_PHY_CMD:nw_copy(&w->last_phy,pkt->data,sizeof(w->last_phy));break;
        case IWM_REPLY_RX_MPDU_CMD:{
            const struct iwm_rx_mpdu_res_start *r=(const void *)pkt->data;uint32_t fl=r->byte_count;w->sc_mpdu++;
            if(fl+sizeof(*r)+4u<=plen){uint32_t st=*(const uint32_t *)(pkt->data+sizeof(*r)+fl);
                if(!(st&IWM_RX_MPDU_RES_STATUS_CRC_OK))w->sc_crc_bad++;
                if((st&IWM_RX_MPDU_RES_STATUS_CRC_OK)&&(st&IWM_RX_MPDU_RES_STATUS_OVERRUN_OK))nw_parse_beacon(w,pkt->data+sizeof(*r),fl);}
            break;}
        case IWM_SCAN_ITERATION_COMPLETE:{ /* L50 : fin d'un tour de tous les canaux */
            if(plen>=4u){const struct iwm_lmac_scan_complete_notif *n=(const void *)pkt->data;
                w->sc_iter_scanned=n->scanned_channels;w->sc_iter_status=n->status;w->sc_iter_last=n->last_channel;}
            w->sc_iter_n++;w->scan_done=1;break;}
        case IWM_SCAN_OFFLOAD_COMPLETE:{ /* L50 : fin de la recherche demandee */
            if(plen>=4u){const struct iwm_periodic_scan_complete *n=(const void *)pkt->data;w->sc_off_status=n->status;}
            w->sc_off_n++;w->scan_done=1;break;}
        case IWM_REPLY_ERROR:{const struct iwm_error_resp *e=(const void *)pkt->data;w->fw_error=1;w->fw_error_code=e->error_type;w->fw_error_cmd=e->cmd_id;break;}
        default:break;
        }
        if(!(qid&0x80)&&qid==w->cmdq){
            if(idx==w->want_idx&&len<=sizeof(nw_resp)){nw_copy(nw_resp,pkt,len);w->resp_len=(int)len;}
            nw_cmd_done(w,idx);
        }
        off+=(len+IWM_FH_RSCSR_FRAME_ALIGN-1u)&~(IWM_FH_RSCSR_FRAME_ALIGN-1u);
    }
}
static void nw_rx_poll(NOVA_IWM *w){
    uint32_t i=NR(w,IWM_CSR_INT);if(i&IWM_CSR_INT_BIT_SW_ERR)w->fw_error=1;
    if(i&(IWM_CSR_INT_BIT_FH_RX|IWM_CSR_INT_BIT_SW_RX))NWR(w,IWM_CSR_FH_INT_STATUS,IWM_CSR_FH_INT_RX_MASK); /* L43 */
    if(i&~IWM_CSR_INT_BIT_FH_TX)NWR(w,IWM_CSR_INT,i&~IWM_CSR_INT_BIT_FH_TX);
    unsigned hw=(unsigned)(*(volatile uint16_t *)&nw_rxstat.closed_rb_num&0xfffu)&(NW_RX_N-1u);
    if(w->rx_cur==hw)return;
    while(w->rx_cur!=hw){nw_rx_pkt(w,nw_rxbuf[w->rx_cur]);w->rx_cur=(w->rx_cur+1u)&(NW_RX_N-1u);}
    unsigned wp=hw==0?NW_RX_N-1u:hw-1u;NWR(w,IWM_FH_RSCSR_CHNL0_WPTR,wp&~7u);
}

/* ---------------- commandes vers le microprogramme ---------------- */
static void nw_update_sched(int q,unsigned idx,uint16_t len){
    len=(uint16_t)(len+IWM_TX_CRC_SIZE+IWM_TX_DELIMITER_SIZE);
    nw_sched[q].tfd_offset[idx]=len;if(idx<IWM_TFD_QUEUE_SIZE_BC_DUP)nw_sched[q].tfd_offset[IWM_TFD_QUEUE_SIZE_MAX+idx]=len;
}
/* flags : 1 = sans attente ; resp : copie de la reponse dans nw_resp. */
static int nw_cmd(NOVA_IWM *w,uint32_t code,int async,int want,const void *d0,uint16_t l0,const void *d1,uint16_t l1){
    unsigned idx=w->cmd_cur;struct iwm_tfd *desc=&nw_cmd_tfd[idx];
    uint32_t group=iwm_cmd_groupid(code);uint32_t paylen=(uint32_t)l0+l1;
    uint32_t hdrlen=group?sizeof(struct iwm_cmd_header_wide):sizeof(struct iwm_cmd_header);
    uint32_t datasz=group?sizeof(nw_cmdbuf[0].data_wide):sizeof(nw_cmdbuf[0].data);
#define NW_CT(r) do{w->ct_code[w->ct_n%48u]=code;w->ct_res[w->ct_n%48u]=(uint8_t)(r);w->ct_n++;}while(0)
    uint8_t *base;if(paylen>datasz){if(hdrlen+paylen>sizeof(nw_bigcmd)){NW_CT(3);return 0;}base=nw_bigcmd;}else base=(uint8_t *)&nw_cmdbuf[idx];
    nw_zero(base,hdrlen);
    if(group){struct iwm_cmd_header_wide *h=(struct iwm_cmd_header_wide *)base;h->opcode=iwm_cmd_opcode(code);h->group_id=(uint8_t)group;
        h->qid=(uint8_t)w->cmdq;h->idx=(uint8_t)idx;h->length=(uint16_t)paylen;h->version=iwm_cmd_version(code);}
    else{struct iwm_cmd_header *h=(struct iwm_cmd_header *)base;h->code=(uint8_t)code;h->flags=0;h->qid=(uint8_t)w->cmdq;h->idx=(uint8_t)idx;}
    if(l0)nw_copy(base+hdrlen,d0,l0);if(l1)nw_copy(base+hdrlen+l0,d1,l1);
    uint64_t pa=nw_pa(base);uint32_t lo=(uint32_t)pa;
    nw_zero(desc,sizeof(*desc));nw_copy(&desc->tbs[0].lo,&lo,4);
    desc->tbs[0].hi_n_len=(uint16_t)(iwm_get_dma_hi_addr(pa)|((hdrlen+paylen)<<4));desc->num_tbs=1;
    if(w->cmd_queued==0&&!nw_lock(w)){NW_CT(2);return 0;}
    w->cmd_done[idx]=0;w->want_idx=want?(int)idx:-1;w->resp_len=0;
    nw_update_sched(w->cmdq,idx,0);
    w->cmd_queued++;w->cmd_cur=(w->cmd_cur+1u)%NW_TX_N;
    __asm__ __volatile__("mfence":::"memory");
    NWR(w,IWM_HBUS_TARG_WRPTR,((uint32_t)w->cmdq<<8)|w->cmd_cur);
    if(async&&base!=nw_bigcmd){NW_CT(5);return 1;} /* un seul tampon pour les grosses commandes : on attend */
    uint64_t t0=nova_read_tsc(),lim=(nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u)*2000u;
    w->cf_sent++;
    while(!w->cmd_done[idx]){nw_rx_poll(w);if(nova_read_tsc()-t0>lim){
        if(!w->cf_valid){uint32_t *g=w->cf;int q=w->cmdq;w->cf_valid=1;
            g[0]=code;g[1]=idx;g[2]=NR(w,IWM_CSR_INT);g[3]=NR(w,IWM_CSR_FH_INT_STATUS);g[4]=NR(w,IWM_CSR_GP_CNTRL);
            g[5]=(uint32_t)(*(volatile uint16_t *)&nw_rxstat.closed_rb_num);g[6]=w->rx_cur;g[7]=(uint32_t)w->fw_error;
            g[8]=nw_rprph(w,IWM_SCD_QUEUE_RDPTR(q));g[9]=nw_rprph(w,IWM_SCD_QUEUE_WRPTR(q));g[10]=nw_rprph(w,IWM_SCD_QUEUE_STATUS_BITS(q));
            g[11]=nw_rprph(w,IWM_SCD_TXFACT);g[12]=nw_rprph(w,IWM_SCD_EN_CTRL);g[13]=NR(w,IWM_FH_TSSR_TX_STATUS_REG);g[14]=NR(w,IWM_FH_TSSR_TX_ERROR_REG);
            g[15]=w->sched_base;}
        NW_CT(1);return 0;}}
    w->cf_done++;
    if(want){const struct iwm_rx_packet *p=(const void *)nw_resp;if(w->resp_len<12||(p->hdr.flags&IWM_CMD_FAILED_MSK)){NW_CT(4);return 0;}}
    NW_CT(0);return 1;
}
static int nw_cmd_status(NOVA_IWM *w,uint32_t code,const void *d,uint16_t l,uint32_t *status){
    if(!nw_cmd(w,code,0,1,d,l,0,0))return 0;
    const struct iwm_rx_packet *p=(const void *)nw_resp;
    if(iwm_rx_packet_payload_len(p)!=sizeof(struct iwm_cmd_response))return 0;
    *status=((const struct iwm_cmd_response *)p->data)->status;return 1;
}

/* ---------------- chargement du microprogramme ---------------- */
static int nw_load_chunk(NOVA_IWM *w,uint32_t dst,const uint8_t *chunk,uint32_t n){
    nw_copy(nw_fwdma,chunk,n);
    int ext=dst>=IWM_FW_MEM_EXTENDED_START&&dst<=IWM_FW_MEM_EXTENDED_END;
    if(ext&&!nw_prph_mask(w,IWM_LMPM_CHICK,IWM_LMPM_CHICK_EXTENDED_ADDR_SPACE,~0u))return 0;
    /* L43 : FH_TX dans CSR_INT est le resume de CSR_FH_INT_STATUS. Tant que ce
     * dernier n'est pas acquitte, FH_TX reste leve : NOVA croyait alors chaque
     * morceau suivant deja copie et relancait la copie par-dessus la precedente
     * (microprogramme abime -> pas de reponse ALIVE). Linux et OpenBSD acquittent
     * CSR_FH_INT_STATUS a chaque fin de morceau ; NOVA aussi desormais. */
    NWR(w,IWM_CSR_FH_INT_STATUS,IWM_CSR_FH_INT_TX_MASK);
    NWR(w,IWM_CSR_INT,IWM_CSR_INT_BIT_FH_TX);
    uint32_t stale=NR(w,IWM_CSR_INT)&IWM_CSR_INT_BIT_FH_TX; /* doit etre 0 avant de lancer */
    if(!nw_lock(w))return 0;
    uint64_t pa=nw_pa(nw_fwdma);
    NWR(w,IWM_FH_TCSR_CHNL_TX_CONFIG_REG(IWM_FH_SRVC_CHNL),IWM_FH_TCSR_TX_CONFIG_REG_VAL_DMA_CHNL_PAUSE);
    NWR(w,IWM_FH_SRVC_CHNL_SRAM_ADDR_REG(IWM_FH_SRVC_CHNL),dst);
    NWR(w,IWM_FH_TFDIB_CTRL0_REG(IWM_FH_SRVC_CHNL),(uint32_t)(pa&IWM_FH_MEM_TFDIB_DRAM_ADDR_LSB_MSK));
    NWR(w,IWM_FH_TFDIB_CTRL1_REG(IWM_FH_SRVC_CHNL),((uint32_t)iwm_get_dma_hi_addr(pa)<<IWM_FH_MEM_TFDIB_REG1_ADDR_BITSHIFT)|n);
    NWR(w,IWM_FH_TCSR_CHNL_TX_BUF_STS_REG(IWM_FH_SRVC_CHNL),(1u<<IWM_FH_TCSR_CHNL_TX_BUF_STS_REG_POS_TB_NUM)|
        (1u<<IWM_FH_TCSR_CHNL_TX_BUF_STS_REG_POS_TB_IDX)|IWM_FH_TCSR_CHNL_TX_BUF_STS_REG_VAL_TFDB_VALID);
    NWR(w,IWM_FH_TCSR_CHNL_TX_CONFIG_REG(IWM_FH_SRVC_CHNL),IWM_FH_TCSR_TX_CONFIG_REG_VAL_DMA_CHNL_ENABLE|
        IWM_FH_TCSR_TX_CONFIG_REG_VAL_DMA_CREDIT_DISABLE|IWM_FH_TCSR_TX_CONFIG_REG_VAL_CIRQ_HOST_ENDTFD);
    nw_unlock(w);
    int ok=0;uint64_t per=(nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u),t0=nova_read_tsc(),lim=per*5000u; /* 5 s comme Linux */
    while(nova_read_tsc()-t0<lim){if(NR(w,IWM_CSR_INT)&IWM_CSR_INT_BIT_FH_TX){ok=1;break;}}
    uint64_t dt=nova_read_tsc()-t0;
    NWR(w,IWM_CSR_FH_INT_STATUS,IWM_CSR_FH_INT_TX_MASK);
    NWR(w,IWM_CSR_INT,IWM_CSR_INT_BIT_FH_TX);
    /* ceinture et bretelles : le canal de service doit etre au repos avant le morceau suivant */
    int idle=0;
    if(nw_lock(w)){for(int k=0;k<20000;k++){if(NR(w,IWM_FH_TSSR_TX_STATUS_REG)&IWM_FH_TSSR_TX_STATUS_REG_MSK_CHNL_IDLE(IWM_FH_SRVC_CHNL)){idle=1;break;}nw_delay_us(10);}nw_unlock(w);}
    if(w->nchunk<12){int c=w->nchunk++;w->chunk_us[c]=(uint32_t)(dt*1000u/per);w->chunk_dst[c]=dst;w->chunk_len[c]=n;
        w->chunk_flags[c]=(ok?1u:0u)|(idle?2u:0u)|(stale?4u:0u)|((uint32_t)w->cur_type<<8);}
    if(ext)(void)nw_prph_mask(w,IWM_LMPM_CHICK,0,~IWM_LMPM_CHICK_EXTENDED_ADDR_SPACE);
    return ok;
}
static int nw_load_ucode(NOVA_IWM *w,int type){
    w->cur_type=type;w->uc_ok=w->uc_intr=0;w->init_flags=0;
    w->cmdq=nw_isset(w->capa,IWM_UCODE_TLV_CAPA_DQA_SUPPORT)?IWM_DQA_CMD_QUEUE:IWM_CMD_QUEUE;
    NWR(w,IWM_CSR_INT,~0u);
    if(!nw_nic_init(w)){nw_log(w,"Échec : initialisation des anneaux DMA",0,-1);return 0;}
    NWR(w,IWM_CSR_UCODE_DRV_GP1_CLR,IWM_CSR_UCODE_SW_BIT_RFKILL);NWR(w,IWM_CSR_UCODE_DRV_GP1_CLR,IWM_CSR_UCODE_DRV_GP1_BIT_CMD_BLOCKED);
    NWR(w,IWM_CSR_INT,~0u);NWR(w,IWM_CSR_INT_MASK,IWM_CSR_INT_BIT_FH_TX);
    NWR(w,IWM_CSR_UCODE_DRV_GP1_CLR,IWM_CSR_UCODE_SW_BIT_RFKILL);NWR(w,IWM_CSR_UCODE_DRV_GP1_CLR,IWM_CSR_UCODE_SW_BIT_RFKILL);
    /* Comme iwlwifi : on s'arrete au separateur CPU1/CPU2 (0xFFFFCCCC) ou de
     * pagination (0xAAAABBBB) ; le 7260 n'a qu'un processeur. L35 chargeait
     * aussi ce separateur de 32 octets : le microprogramme ne demarrait pas. */
    for(int i=0;i<w->nsect[type];i++){const NW_SECT *s=&w->sect[type][i];
        if(s->devoff==0xFFFFCCCCu||s->devoff==0xAAAABBBBu)break;
        for(uint32_t o=0;o<s->len;){uint32_t n=s->len-o;if(n>IWM_FH_MEM_TB_MAX_LENGTH)n=IWM_FH_MEM_TB_MAX_LENGTH;
            if(!nw_load_chunk(w,s->devoff+o,s->data+o,n)){nw_log(w,"Échec : copie du microprogramme, morceau",(uint32_t)i,0);return 0;}o+=n;}}
    NWR(w,IWM_CSR_INT_MASK,0);NWR(w,IWM_CSR_RESET,0);
    uint64_t t0=nova_read_tsc(),lim=(nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u)*2000u;
    while(!w->uc_intr&&nova_read_tsc()-t0<lim)nw_rx_poll(w);
    if(!w->uc_intr){
        w->dg_int=NR(w,IWM_CSR_INT);w->dg_fh=NR(w,IWM_CSR_FH_INT_STATUS);w->dg_gp=NR(w,IWM_CSR_GP_CNTRL);w->dg_reset=NR(w,IWM_CSR_RESET);
        w->dg_hwif=NR(w,IWM_CSR_HW_IF_CONFIG_REG);w->dg_rxclosed=*(volatile uint16_t *)&nw_rxstat.closed_rb_num;
        if(nw_lock(w)){w->dg_tssr=NR(w,IWM_FH_TSSR_TX_STATUS_REG);w->dg_txerr=NR(w,IWM_FH_TSSR_TX_ERROR_REG);nw_unlock(w);}
        w->dg_valid=1;
        nw_log(w,"Échec : le microprogramme ne répond pas (ALIVE)",w->dg_int,1);return 0;}
    if(!w->uc_ok){nw_log(w,"Échec : microprogramme démarré en erreur",0,-1);return 0;}
    /* post_alive */
    if(!nw_lock(w))return 0;(void)nw_rprph(w,IWM_SCD_SRAM_BASE_ADDR);nw_unlock(w);
    if(!nw_write_mem(w,w->sched_base+IWM_SCD_CONTEXT_MEM_LOWER_BOUND,0,
        (IWM_SCD_TRANS_TBL_MEM_UPPER_BOUND-IWM_SCD_CONTEXT_MEM_LOWER_BOUND)/4))return 0;
    if(!nw_lock(w))return 0;
    nw_wprph(w,IWM_SCD_DRAM_BASE_ADDR,(uint32_t)(nw_pa(nw_sched)>>10));nw_wprph(w,IWM_SCD_CHAINEXT_EN,0);
    /* file de commandes */
    {int q=w->cmdq;NWR(w,IWM_HBUS_TARG_WRPTR,(uint32_t)q<<8);
     nw_wprph(w,IWM_SCD_QUEUE_STATUS_BITS(q),(0u<<IWM_SCD_QUEUE_STTS_REG_POS_ACTIVE)|(1u<<IWM_SCD_QUEUE_STTS_REG_POS_SCD_ACT_EN));
     nw_wprph(w,IWM_SCD_AGGR_SEL,nw_rprph(w,IWM_SCD_AGGR_SEL)&~(1u<<q));
     nw_wprph(w,IWM_SCD_QUEUE_RDPTR(q),0);
     uint32_t z=0,win=((IWM_FRAME_LIMIT<<IWM_SCD_QUEUE_CTX_REG2_WIN_SIZE_POS)&IWM_SCD_QUEUE_CTX_REG2_WIN_SIZE_MSK)|
        ((IWM_FRAME_LIMIT<<IWM_SCD_QUEUE_CTX_REG2_FRAME_LIMIT_POS)&IWM_SCD_QUEUE_CTX_REG2_FRAME_LIMIT_MSK);
     (void)nw_write_mem(w,w->sched_base+IWM_SCD_CONTEXT_QUEUE_OFFSET(q),&z,1);
     (void)nw_write_mem(w,w->sched_base+IWM_SCD_CONTEXT_QUEUE_OFFSET(q)+4,&win,1);
     nw_wprph(w,IWM_SCD_QUEUE_STATUS_BITS(q),(1u<<IWM_SCD_QUEUE_STTS_REG_POS_ACTIVE)|(IWM_TX_FIFO_CMD<<IWM_SCD_QUEUE_STTS_REG_POS_TXF)|
        (1u<<IWM_SCD_QUEUE_STTS_REG_POS_WSL)|IWM_SCD_QUEUE_STTS_REG_MSK);
     nw_wprph(w,IWM_SCD_EN_CTRL,nw_rprph(w,IWM_SCD_EN_CTRL)|(1u<<q));}
    nw_wprph(w,IWM_SCD_TXFACT,0xff);
    for(int c=0;c<IWM_FH_TCSR_CHNL_NUM;c++)NWR(w,IWM_FH_TCSR_CHNL_TX_CONFIG_REG(c),
        IWM_FH_TCSR_TX_CONFIG_REG_VAL_DMA_CHNL_ENABLE|IWM_FH_TCSR_TX_CONFIG_REG_VAL_DMA_CREDIT_ENABLE);
    NSET(w,IWM_FH_TX_CHICKEN_BITS_REG,IWM_FH_TX_CHICKEN_BITS_SCD_AUTO_RETRY_EN);
    nw_unlock(w);
    (void)nw_prph_mask(w,IWM_APMG_PCIDEV_STT_REG,0,~IWM_APMG_PCIDEV_STT_VAL_L1_ACT_DIS);
    return 1;
}

/* ---------------- commandes de configuration ---------------- */
static uint8_t nw_tx_ant(NOVA_IWM *w){return (uint8_t)((w->phy_config&IWM_FW_PHY_CFG_TX_CHAIN)>>IWM_FW_PHY_CFG_TX_CHAIN_POS);}
static uint8_t nw_rx_ant(NOVA_IWM *w){return (uint8_t)((w->phy_config&IWM_FW_PHY_CFG_RX_CHAIN)>>IWM_FW_PHY_CFG_RX_CHAIN_POS);}
static int nw_send_tx_ant(NOVA_IWM *w){struct iwm_tx_ant_cfg_cmd c;nw_zero(&c,sizeof(c));c.valid=nw_tx_ant(w);return nw_cmd(w,IWM_TX_ANT_CONFIGURATION_CMD,0,0,&c,sizeof(c),0,0);}
static int nw_send_phy_cfg(NOVA_IWM *w){
    struct iwm_phy_cfg_cmd c;nw_zero(&c,sizeof(c));c.phy_cfg=w->phy_config;
    c.calib_control.event_trigger=nw_calib[w->cur_type][1];c.calib_control.flow_trigger=nw_calib[w->cur_type][0];
    return nw_cmd(w,IWM_PHY_CONFIGURATION_CMD,0,0,&c,sizeof(c),0,0);
}
static int nw_send_bt(NOVA_IWM *w){struct iwm_bt_coex_cmd c;nw_zero(&c,sizeof(c));c.mode=IWM_BT_COEX_WIFI;c.enabled_modules=IWM_BT_COEX_HIGH_BAND_RET;return nw_cmd(w,IWM_BT_CONFIG,0,0,&c,sizeof(c),0,0);}
static int nw_send_sf_init_off(NOVA_IWM *w){
    struct iwm_sf_cfg_cmd c;nw_zero(&c,sizeof(c));c.state=IWM_SF_INIT_OFF;
    c.watermark[IWM_SF_LONG_DELAY_ON]=IWM_SF_W_MARK_SCAN;c.watermark[IWM_SF_FULL_ON]=IWM_SF_W_MARK_MIMO2;
    static const uint32_t def[IWM_SF_NUM_SCENARIO][IWM_SF_NUM_TIMEOUT_TYPES]={
        {IWM_SF_SINGLE_UNICAST_AGING_TIMER_DEF,IWM_SF_SINGLE_UNICAST_IDLE_TIMER_DEF},
        {IWM_SF_AGG_UNICAST_AGING_TIMER_DEF,IWM_SF_AGG_UNICAST_IDLE_TIMER_DEF},
        {IWM_SF_MCAST_AGING_TIMER_DEF,IWM_SF_MCAST_IDLE_TIMER_DEF},
        {IWM_SF_BA_AGING_TIMER_DEF,IWM_SF_BA_IDLE_TIMER_DEF},
        {IWM_SF_TX_RE_AGING_TIMER_DEF,IWM_SF_TX_RE_IDLE_TIMER_DEF}};
    for(int i=0;i<IWM_SF_NUM_SCENARIO;i++)for(int j=0;j<IWM_SF_NUM_TIMEOUT_TYPES;j++){c.long_delay_timeouts[i][j]=IWM_SF_LONG_DELAY_AGING_TIMER;c.full_on_timeouts[i][j]=def[i][j];}
    return nw_cmd(w,IWM_REPLY_SF_CFG_CMD,1,0,&c,sizeof(c),0,0);
}
static int nw_nvm_read(NOVA_IWM *w,uint16_t section,uint8_t *out,uint16_t max,uint16_t *got){
    struct iwm_nvm_access_cmd c;nw_zero(&c,sizeof(c));c.offset=0;c.length=2048;c.type=section;c.op_code=0;
    *got=0;if(!nw_cmd(w,IWM_NVM_ACCESS_CMD,0,1,&c,sizeof(c),0,0))return 0;
    const struct iwm_rx_packet *p=(const void *)nw_resp;const struct iwm_nvm_access_resp *r=(const void *)p->data;
    if(r->status||r->offset!=0)return 0;uint16_t n=r->length;if(n>max)n=max;
    if(8u+sizeof(*r)+n>(unsigned)w->resp_len)return 0;nw_copy(out,r->data,n);*got=n;return 1;
}
static uint8_t nw_nvm_hw[2048],nw_nvm_sw[2048];
static int nw_nvm(NOVA_IWM *w){
    uint16_t lh=0,ls=0;
    if(!nw_nvm_read(w,IWM_NVM_SECTION_TYPE_HW,nw_nvm_hw,sizeof(nw_nvm_hw),&lh)||lh<2*(IWM_HW_ADDR+3))return 0;
    if(!nw_nvm_read(w,IWM_NVM_SECTION_TYPE_SW,nw_nvm_sw,sizeof(nw_nvm_sw),&ls)||ls<2*(IWM_SKU+1))return 0;
    const uint8_t *a=nw_nvm_hw+2*IWM_HW_ADDR;
    w->mac[0]=a[1];w->mac[1]=a[0];w->mac[2]=a[3];w->mac[3]=a[2];w->mac[4]=a[5];w->mac[5]=a[4];
    w->sku=(uint16_t)(nw_nvm_sw[2*IWM_SKU]|(nw_nvm_sw[2*IWM_SKU+1]<<8));w->band5=(w->sku&IWM_NVM_SKU_CAP_BAND_52GHZ)!=0;
    return 1;
}
static int nw_send_phy_db(NOVA_IWM *w){
    static const uint16_t types[20]={IWM_PHY_DB_CFG,IWM_PHY_DB_CALIB_NCH,
        IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,
        IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,IWM_PHY_DB_CALIB_CHG_PAPD,
        IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,
        IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP,IWM_PHY_DB_CALIB_CHG_TXP};
    if(!w->phydb_len[0]||!w->phydb_len[1])w->pdb_missing=1; /* L46 : note, ne bloque plus */
    for(int s=0;s<20;s++){if(!w->phydb_len[s])continue;
        struct iwm_phy_db_cmd c;c.type=types[s];c.length=w->phydb_len[s];
        if(!nw_cmd(w,IWM_PHY_DB_CMD,1,0,&c,sizeof(c),nw_phydb[s],w->phydb_len[s]))return 0;
        nw_delay_us(1000);for(int k=0;k<20;k++)nw_rx_poll(w);}
    return 1;
}
static int nw_enable_aux_queue(NOVA_IWM *w){
    int q=IWM_DQA_AUX_QUEUE;NWR(w,IWM_HBUS_TARG_WRPTR,(uint32_t)q<<8);
    struct iwm_scd_txq_cfg_cmd c;nw_zero(&c,sizeof(c));c.tid=IWM_MAX_TID_COUNT;c.scd_queue=(uint8_t)q;c.enable=1;
    c.sta_id=IWM_AUX_STA_ID;c.tx_fifo=IWM_TX_FIFO_MCAST;c.aggregate=0;c.ssn=0;c.window=IWM_FRAME_LIMIT;
    return nw_cmd(w,IWM_SCD_QUEUE_CFG,0,0,&c,sizeof(c),0,0);
}
static int nw_add_aux_sta(NOVA_IWM *w){
    struct iwm_add_sta_cmd c;nw_zero(&c,sizeof(c));c.sta_id=IWM_AUX_STA_ID;
    int typed=nw_isset(w->api,IWM_UCODE_TLV_API_STA_TYPE);if(typed)c.station_type=IWM_STA_AUX_ACTIVITY;
    c.mac_id_n_color=IWM_FW_CMD_ID_AND_COLOR(IWM_MAC_INDEX_AUX,0);c.tfd_queue_msk=1u<<IWM_DQA_AUX_QUEUE;c.tid_disable_tx=0xffff;
    uint32_t st=0;if(!nw_cmd_status(w,IWM_ADD_STA,&c,(uint16_t)(typed?sizeof(c):sizeof(struct iwm_add_sta_cmd_v7)),&st))return 0;
    return (st&IWM_ADD_STA_STATUS_MASK)==IWM_ADD_STA_SUCCESS;
}
static int nw_phy_ctxt(NOVA_IWM *w,int id){
    struct iwm_phy_context_cmd c;nw_zero(&c,sizeof(c));
    c.id_and_color=IWM_FW_CMD_ID_AND_COLOR(id,0);c.action=IWM_FW_CTXT_ACTION_ADD;c.apply_time=0;
    c.ci.band=IWM_PHY_BAND_24;c.ci.channel=1;c.ci.width=IWM_PHY_VHT_CHANNEL_MODE20;c.ci.ctrl_pos=IWM_PHY_VHT_CTRL_POS_1_BELOW;
    c.rxchain_info=((uint32_t)nw_rx_ant(w)<<IWM_PHY_RX_CHAIN_VALID_POS)|(1u<<IWM_PHY_RX_CHAIN_CNT_POS)|(1u<<IWM_PHY_RX_CHAIN_MIMO_CNT_POS);
    c.txchain_info=nw_tx_ant(w);
    return nw_cmd(w,IWM_PHY_CONTEXT_CMD,0,0,&c,sizeof(c),0,0);
}
static int nw_scan(NOVA_IWM *w,uint16_t passive_dwell,int reset){
    static const uint8_t ch24[13]={1,2,3,4,5,6,7,8,9,10,11,12,13};
    static const uint8_t ch5[24]={36,40,44,48,52,56,60,64,100,104,108,112,116,120,124,128,132,136,140,149,153,157,161,165};
    uint32_t nch=w->n_scan_ch;
    uint32_t req_len=sizeof(struct iwm_scan_req_lmac)+sizeof(struct iwm_scan_channel_cfg_lmac)*nch+sizeof(struct iwm_scan_probe_req_v1);
    static uint8_t buf[4096];if(req_len>IWM_MAX_CMD_PAYLOAD_SIZE||req_len>sizeof(buf))return 0;nw_zero(buf,req_len);
    struct iwm_scan_req_lmac *r=(struct iwm_scan_req_lmac *)buf;
    r->active_dwell=10;r->passive_dwell=passive_dwell;r->fragmented_dwell=44;r->extended_dwell=90; /* L50 : 110 = valide L49 */
    r->scan_prio=IWM_SCAN_PRIORITY_HIGH;
    uint8_t ra=nw_rx_ant(w);r->rx_chain_select=(uint16_t)((ra<<IWM_PHY_RX_CHAIN_VALID_POS)|(ra<<IWM_PHY_RX_CHAIN_FORCE_MIMO_SEL_POS)|
        (ra<<IWM_PHY_RX_CHAIN_FORCE_SEL_POS)|(1u<<IWM_PHY_RX_CHAIN_DRIVER_FORCE_POS));
    r->iter_num=1;r->delay=0;
    /* L52 : recherche ACTIVE. On retire IWM_LMAC_SCAN_FLAG_PASSIVE pour que la
     * puce emette des probe requests sur chaque canal (comme Windows). Une box
     * faible (ex. Freebox canal 11) repond alors tout de suite, au lieu de
     * dependre du hasard d'une balise captee au vol. */
    r->scan_flags=IWM_LMAC_SCAN_FLAG_PASS_ALL|IWM_LMAC_SCAN_FLAG_ITER_COMPLETE|IWM_LMAC_SCAN_FLAG_EXTENDED_DWELL;
    r->flags=IWM_PHY_BAND_24|(w->band5?IWM_PHY_BAND_5:0);
    r->filter_flags=IWM_MAC_FILTER_ACCEPT_GRP|IWM_MAC_FILTER_IN_BEACON;
    uint8_t ta=nw_tx_ant(w);int ai=0;while(ai<3&&!(ta&(1u<<ai)))ai++;if(ai>=3)ai=0;
    for(int b=0;b<2;b++){r->tx_cmd[b].tx_flags=IWM_TX_CMD_FLG_SEQ_CTL|IWM_TX_CMD_FLG_BT_DIS;
        r->tx_cmd[b].rate_n_flags=IWM_RATE_6M_PLCP|((1u<<ai)<<IWM_RATE_MCS_ANT_POS);r->tx_cmd[b].sta_id=IWM_AUX_STA_ID;}
    struct iwm_scan_channel_cfg_lmac *c=(struct iwm_scan_channel_cfg_lmac *)r->data;uint32_t n=0;
    /* L52 : bit (1<<1) = sonder le SSID generique de direct_scan[0] (mis a zero
     * = SSID vide = "tous les reseaux"). C'est ce qui declenche l'emission. */
    for(int i=0;i<13&&n<nch;i++,n++){c[n].channel_num=ch24[i];c[n].iter_count=1;c[n].iter_interval=0;c[n].flags=IWM_UNIFIED_SCAN_CHANNEL_PARTIAL|(1u<<1);}
    if(w->band5)for(int i=0;i<24&&n<nch;i++,n++){c[n].channel_num=ch5[i];c[n].iter_count=1;c[n].iter_interval=0;c[n].flags=IWM_UNIFIED_SCAN_CHANNEL_PARTIAL|(1u<<1);}
    r->n_channels=(uint8_t)n;
    struct iwm_scan_probe_req_v1 *pq=(struct iwm_scan_probe_req_v1 *)(r->data+sizeof(struct iwm_scan_channel_cfg_lmac)*nch);
    uint8_t *f=pq->buf;f[0]=0x40;f[1]=0;for(int i=0;i<6;i++){f[4+i]=0xff;f[10+i]=w->mac[i];f[16+i]=0xff;}
    uint8_t *q=f+24; /* L52 : plus de SSID ici ; la puce l'insere depuis direct_scan (SSID generique) */
    pq->mac_header.offset=0;pq->mac_header.len=(uint16_t)(q-f);
    pq->band_data[0].offset=(uint16_t)(q-f);
    {static const uint8_t rates[8]={0x82,0x84,0x8b,0x96,0x0c,0x12,0x18,0x24},xr[4]={0x30,0x48,0x60,0x6c};
     *q++=1;*q++=8;for(int i=0;i<8;i++)*q++=rates[i];*q++=50;*q++=4;for(int i=0;i<4;i++)*q++=xr[i];}
    pq->band_data[0].len=(uint16_t)(q-f-pq->band_data[0].offset);
    if(w->band5){pq->band_data[1].offset=(uint16_t)(q-f);static const uint8_t r5[8]={0x8c,0x12,0x98,0x24,0xb0,0x48,0x60,0x6c};
        *q++=1;*q++=8;for(int i=0;i<8;i++)*q++=r5[i];pq->band_data[1].len=10;}
    pq->common_data.offset=(uint16_t)(q-f);pq->common_data.len=0;
    r->schedule[0].iterations=1;r->schedule[0].full_scan_mul=1;r->channel_opt[0].non_ebs_ratio=1;r->channel_opt[1].non_ebs_ratio=1;
    w->scan_done=0;if(reset){w->nnet=0;w->frames=0;}
    return nw_cmd(w,IWM_SCAN_OFFLOAD_REQUEST_CMD,0,0,buf,(uint16_t)req_len,0,0);
}

/* ---------------- deroulement complet (etape 1) ---------------- */
typedef void (*NW_PROGRESS)(NOVA_IWM *);
static void nw_step(NOVA_IWM *w,NW_PROGRESS pr,const char *t){nw_log(w,t,0,-1);w->step++;if(pr)pr(w);}
static int nova_iwm_scan_run(NOVA_IWM *w,const NOVA_XHCI_PLATFORM *io,NW_PROGRESS pr){
    nw_zero(w,sizeof(*w));w->io=*io;
    for(unsigned b=0;b<256u&&!w->found;b++)for(unsigned d=0;d<32u&&!w->found;d++)for(unsigned f=0;f<8u;f++){
        uint32_t id=io->pci_read32(io->context,(uint8_t)b,(uint8_t)d,(uint8_t)f,0);if((id&0xffffu)==0xffffu){if(!f)break;continue;}
        if((id&0xffffu)==0x8086u&&((id>>16)==0x08b1u||(id>>16)==0x08b2u)){w->bus=(uint8_t)b;w->dev=(uint8_t)d;w->fn=(uint8_t)f;w->devid=(uint16_t)(id>>16);w->found=1;break;}
    }
    if(!w->found){nw_log(w,"Pas de puce Wi-Fi Intel 7260 dans ce PC.",0,-1);if(pr)pr(w);return 0;}
    nw_step(w,pr,"Puce Intel Wireless 7260 trouvée");
    uint32_t r40=io->pci_read32(io->context,w->bus,w->dev,w->fn,0x40);io->pci_write32(io->context,w->bus,w->dev,w->fn,0x40,r40&~0xff00u);
    uint32_t cmd=io->pci_read32(io->context,w->bus,w->dev,w->fn,4);
    io->pci_write32(io->context,w->bus,w->dev,w->fn,4,(cmd&0xffffu)|0x0406u); /* memoire + maitre DMA, interruptions coupees */
    uint32_t b0=io->pci_read32(io->context,w->bus,w->dev,w->fn,0x10),b1=0;
    if((b0&6u)==4u)b1=io->pci_read32(io->context,w->bus,w->dev,w->fn,0x14);
    w->bar=((uint64_t)b1<<32)|(b0&~0xfu);
    if(!w->bar||(b0&1u)){w->failed=1;nw_log(w,"Échec : la puce n'a pas d'adresse mémoire (BAR0)",b0,1);if(pr)pr(w);return 0;}
    if(nw_pa(nw_rxbuf)>>36||nw_pa(nw_fwdma)>>36){w->failed=1;nw_log(w,"Échec : mémoire DMA trop haute",0,-1);if(pr)pr(w);return 0;}
    w->hw_rev=NR(w,IWM_CSR_HW_REV);
    if(w->hw_rev==0xffffffffu){w->failed=1;nw_log(w,"Échec : la puce ne répond pas",0,-1);if(pr)pr(w);return 0;}
    if(!nw_parse_fw(w)){w->failed=1;nw_log(w,"Échec : microprogramme illisible",0,-1);if(pr)pr(w);return 0;}
    nw_parse_calib();
    nw_step(w,pr,"Microprogramme Intel 7260 (version 17) prêt");
    if(!nw_start_hw(w)){w->failed=1;nw_log(w,"Échec : allumage de la puce",NR(w,IWM_CSR_GP_CNTRL),1);if(pr)pr(w);return 0;}
    nw_step(w,pr,"Puce allumée");
    if(w->rfkill){w->failed=1;nw_log(w,"Wi-Fi coupé par l'interrupteur du PC (bouton ou touche avion)",0,-1);if(pr)pr(w);nw_stop_device(w);return 0;}
    /* 1. microprogramme d'initialisation : NVM + calibrations */
    if(!nw_load_ucode(w,IWM_UCODE_TYPE_INIT)){w->failed=1;if(pr)pr(w);nw_stop_device(w);return 0;}
    nw_step(w,pr,"Microprogramme d'initialisation démarré");
    if(!nw_send_bt(w)){w->failed=1;nw_log(w,"Échec : commande BT",0,-1);if(pr)pr(w);nw_stop_device(w);return 0;}
    if(!nw_nvm(w)){w->failed=1;nw_log(w,"Échec : lecture de la mémoire de la carte (NVM)",0,-1);if(pr)pr(w);nw_stop_device(w);return 0;}
    nw_step(w,pr,w->band5?"Mémoire de la carte lue : 2,4 GHz et 5 GHz":"Mémoire de la carte lue : 2,4 GHz");
    (void)nw_send_sf_init_off(w);
    if(!nw_send_tx_ant(w)||!nw_send_phy_cfg(w)){w->failed=1;nw_log(w,"Échec : configuration radio",0,-1);if(pr)pr(w);nw_stop_device(w);return 0;}
    {uint64_t t0=nova_read_tsc(),lim=(nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u)*4000u;
     while((w->init_flags&(IWM_INIT_COMPLETE|IWM_CALIB_COMPLETE))!=(IWM_INIT_COMPLETE|IWM_CALIB_COMPLETE)&&nova_read_tsc()-t0<lim)nw_rx_poll(w);}
    if(!(w->init_flags&IWM_INIT_COMPLETE)){w->failed=1;nw_log(w,"Échec : calibration radio non terminée",(uint32_t)w->init_flags,0);if(pr)pr(w);nw_stop_device(w);return 0;}
    nw_step(w,pr,"Radio calibrée");
    /* 2. microprogramme normal */
    nw_stop_device(w);
    if(!nw_start_hw(w)){w->failed=1;nw_log(w,"Échec : redémarrage de la puce",0,-1);if(pr)pr(w);return 0;}
    if(!nw_load_ucode(w,IWM_UCODE_TYPE_REGULAR)){w->failed=1;if(pr)pr(w);nw_stop_device(w);return 0;}
    nw_step(w,pr,"Microprogramme principal démarré");
    if(!w->phydb_len[0]||!w->phydb_len[1])nw_log(w,"Attention : calibration incomplète, reçues",w->pdb_count,0);
    int ok=nw_lock(w);
    ok=ok&&nw_send_tx_ant(w);
    ok=ok&&nw_send_phy_db(w);
    ok=ok&&nw_send_phy_cfg(w);
    ok=ok&&nw_send_bt(w);
    if(ok&&nw_isset(w->capa,IWM_UCODE_TLV_CAPA_DQA_SUPPORT)){struct iwm_dqa_enable_cmd q;q.cmd_queue=IWM_DQA_CMD_QUEUE;
        ok=nw_cmd(w,iwm_cmd_id(IWM_DQA_ENABLE_CMD,IWM_DATA_PATH_GROUP,0),0,0,&q,sizeof(q),0,0);}
    if(!ok){w->failed=1;nw_log(w,"Échec : configuration du microprogramme principal",w->fw_error_code,1);if(pr)pr(w);nw_unlock(w);nw_stop_device(w);return 0;}
    if(!nw_enable_aux_queue(w)||!nw_add_aux_sta(w)){w->failed=1;nw_log(w,"Échec : station de recherche",w->fw_error_code,1);if(pr)pr(w);nw_unlock(w);nw_stop_device(w);return 0;}
    for(int i=0;i<IWM_NUM_PHY_CTX&&ok;i++)ok=nw_phy_ctxt(w,i);
    if(ok){uint32_t z=0;ok=nw_cmd(w,IWM_REPLY_THERMAL_MNG_BACKOFF,0,0,&z,4,0,0);}
    if(ok){struct iwm_device_power_cmd pc;nw_zero(&pc,sizeof(pc));pc.flags=IWM_DEVICE_POWER_FLAGS_POWER_SAVE_ENA_MSK;ok=nw_cmd(w,IWM_POWER_TABLE_CMD,0,0,&pc,sizeof(pc),0,0);}
    nw_unlock(w);
    if(!ok){w->failed=1;nw_log(w,"Échec : contextes radio",w->fw_error_code,1);if(pr)pr(w);nw_stop_device(w);return 0;}
    nw_step(w,pr,"Radio prête : écoute des réseaux (environ 15 secondes)...");
    /* L50 : trois passages d'ecoute. Le 1er avec les reglages valides en L49
     * (110 ms par canal), les suivants plus longs (150 ms, une balise toutes les
     * ~102 ms) ; si la puce refuse, retour a 110 ms. Les resultats s'ajoutent. */
    {uint64_t per=nova_clock_ticks_per_ms?nova_clock_ticks_per_ms:2000000u;
     for(int pass=0;pass<3;pass++){
        uint16_t dw=pass?150u:110u;int off0=w->sc_off_n;
        int sent=nw_scan(w,dw,pass==0);
        if(!sent&&pass){dw=110u;sent=nw_scan(w,dw,0);}
        if(!sent){if(!pass){w->failed=1;nw_log(w,"Échec : commande de recherche",w->fw_error_code,1);if(pr)pr(w);nw_stop_device(w);return 0;}break;}
        w->sc_passes=pass+1;w->sc_sent++;w->sc_dwell[pass]=dw;
        uint64_t t0=nova_read_tsc(),lim=per*20000u,last=t0,iter_at=0;
        while(w->sc_off_n==off0&&nova_read_tsc()-t0<lim){
            nw_rx_poll(w);
            if(w->scan_done&&!iter_at)iter_at=nova_read_tsc();
            if(iter_at&&nova_read_tsc()-iter_at>per*2000u)break; /* fin de tour vue, fin de recherche absente : on continue */
            if(pr&&nova_read_tsc()-last>per*700u){last=nova_read_tsc();pr(w);}}
        {uint64_t t1=nova_read_tsc();while(nova_read_tsc()-t1<per*300u)nw_rx_poll(w);} /* vider les derniers paquets */
        w->sc_ms[pass]=(uint32_t)((nova_read_tsc()-t0)/per);
        if(!w->scan_done)break;
        w->sc_done_n++;
     }}
    nw_log(w,w->sc_done_n?"Recherche terminée : réseaux trouvés":"Recherche arrêtée (délai) : réseaux trouvés",(uint32_t)w->nnet,0);w->step++;
    if(w->sc_done_n)w->scan_done=1; /* L50 : au moins un passage complet */
    nw_stop_device(w);
    /* tri par force du signal */
    for(int i=1;i<w->nnet;i++){NW_NET t=w->net[i];int j=i-1;while(j>=0&&w->net[j].rssi<t.rssi){w->net[j+1]=w->net[j];j--;}w->net[j+1]=t;}
    if(pr)pr(w);
    return 1;
}
#endif
