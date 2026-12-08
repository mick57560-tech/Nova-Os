#ifndef NOVA_TLS_L27_H
#define NOVA_TLS_L27_H
/* MJOS NOVA - L27 : HTTPS natif (code MJ Technology).
 * TLS 1.0 a 1.2 par la bibliotheque BearSSL (licence MIT, Thomas Pornin),
 * au-dessus du TCP en flux nova_tcp_l27.h.
 * SECURITE : le certificat du site est TOUJOURS verifie (autorites racines
 * publiques Mozilla, nom du site, dates). Aucun contournement possible :
 * certificat refuse = page refusee. Sans horloge valide = refus.
 * Hasard cryptographique : instruction RDRAND du processeur si presente,
 * melangee a des mesures fines du compteur TSC. */
#include "bearssl.h"
#include "nova_tcp_l27.h"
#include "nova_tls_roots_l27.h"
#if NOVA_L27_BANC_TEST
#include "nova_tls_banc_l27.h"   /* autorite du banc QEMU (jamais dans la version cle) */
#endif

/* Fonctions memoire demandees par BearSSL (memcpy/memset existent deja). */
void *memmove(void *d,const void *s,size_t n){
    unsigned char *a=(unsigned char *)d;const unsigned char *b=(const unsigned char *)s;
    if(a<b){for(size_t i=0;i<n;i++)a[i]=b[i];}else if(a>b){while(n){n--;a[n]=b[n];}}
    return d;
}
int memcmp(const void *x,const void *y,size_t n){
    const unsigned char *a=(const unsigned char *)x,*b=(const unsigned char *)y;
    for(size_t i=0;i<n;i++)if(a[i]!=b[i])return a[i]<b[i]?-1:1;
    return 0;
}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}

enum { NOVA_TLS27_IDLE, NOVA_TLS27_RUNNING, NOVA_TLS27_DONE, NOVA_TLS27_ERROR };
/* Erreurs propres (negatives) ; positives = codes BearSSL (BR_ERR_...). */
#define NOVA_TLS27_E_ARGUMENT  (-1)
#define NOVA_TLS27_E_TCP       (-2)
#define NOVA_TLS27_E_EOF       (-3)
#define NOVA_TLS27_E_OVERFLOW  (-4)
#define NOVA_TLS27_E_CLOCK     (-5)
#define NOVA_TLS27_OUT_MAX NOVA_R7_RAW_MAX

typedef struct {
    int state,error,eof,overflow,rdrand,handshake_done;
    br_ssl_client_context sc;
    br_x509_minimal_context xc;
    unsigned char iobuf[BR_SSL_BUFSIZE_BIDI];
    uint8_t request[1024];size_t request_length,request_sent;
    uint8_t out[NOVA_TLS27_OUT_MAX];size_t out_len;
    char host[64];
} NOVA_TLS27;

#if NOVA_L27_BANC_TEST
static br_x509_trust_anchor nova_l27_all_tas[NOVA_L27_TAS_NUM+1];
#endif

static inline int nova_tls27_cpu_rdrand(void){
    uint32_t a,b,c,d;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1u),"c"(0u));
    (void)a;(void)b;(void)d;return (c>>30)&1u;
}
static inline int nova_tls27_rdrand64(uint64_t *v){
    unsigned char ok;uint64_t x;
    __asm__ volatile("rdrand %0; setc %1":"=r"(x),"=qm"(ok)::"cc");
    *v=x;return ok;
}
static inline uint64_t nova_tls27_tsc(void){
    uint32_t lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return ((uint64_t)hi<<32)|lo;
}
/* Jours depuis le 1er janvier de l'an 0 (calendrier gregorien), format BearSSL. */
static inline uint32_t nova_tls27_days(unsigned y,unsigned m,unsigned d){
    int64_t yy=(int64_t)y-(m<=2u?1:0);int64_t era=(yy>=0?yy:yy-399)/400;
    unsigned yoe=(unsigned)(yy-era*400);unsigned mp=(m+9u)%12u;
    unsigned doy=(153u*mp+2u)/5u+d-1u;unsigned doe=yoe*365u+yoe/4u-yoe/100u+doy;
    int64_t unix_days=era*146097+(int64_t)doe-719468;
    return (uint32_t)(unix_days+719528);
}
static int nova_tls27_start(NOVA_TLS27 *t,const char *host,const uint8_t *req,size_t n,int have_time,
                            unsigned y,unsigned mo,unsigned d,unsigned h,unsigned mi,unsigned sec,uint64_t seed){
    t->state=NOVA_TLS27_ERROR;t->error=0;t->eof=0;t->overflow=0;t->out_len=0;t->request_sent=0;t->handshake_done=0;
    size_t hn=host?strlen(host):0;
    if(!req||!n||n>sizeof(t->request)||!hn||hn>=sizeof(t->host)){t->error=NOVA_TLS27_E_ARGUMENT;return 0;}
    if(!have_time){t->error=NOVA_TLS27_E_CLOCK;return 0;}
    memcpy(t->host,host,hn+1);memcpy(t->request,req,n);t->request_length=n;
#if NOVA_L27_BANC_TEST
    for(unsigned i=0;i<NOVA_L27_TAS_NUM;i++)nova_l27_all_tas[i]=nova_l27_tas[i];
    nova_l27_all_tas[NOVA_L27_TAS_NUM]=nova_l27_banc_ta;
    br_ssl_client_init_full(&t->sc,&t->xc,nova_l27_all_tas,NOVA_L27_TAS_NUM+1);
#else
    br_ssl_client_init_full(&t->sc,&t->xc,nova_l27_tas,NOVA_L27_TAS_NUM);
#endif
    br_x509_minimal_set_time(&t->xc,nova_tls27_days(y,mo,d),h*3600u+mi*60u+sec);
    br_ssl_engine_set_buffer(&t->sc.eng,t->iobuf,sizeof(t->iobuf),1);
    /* Hasard : RDRAND (64 x 64 bits) + 256 mesures TSC + graine fournie. */
    uint64_t pool[64+256+1];size_t k=0;
    t->rdrand=nova_tls27_cpu_rdrand();
    if(t->rdrand){for(int i=0;i<64;i++){uint64_t v=0;int tries=0;while(!nova_tls27_rdrand64(&v)&&++tries<16){}pool[k++]=v;}}
    for(int i=0;i<256;i++){uint64_t a=nova_tls27_tsc();volatile uint32_t spin=0;for(uint32_t j=0;j<(uint32_t)(a&63u)+8u;j++)spin+=j;pool[k++]=nova_tls27_tsc()-a+(a<<17);}
    pool[k++]=seed;
    br_ssl_engine_inject_entropy(&t->sc.eng,pool,k*sizeof(pool[0]));
    memset(pool,0,sizeof(pool));
    if(!br_ssl_client_reset(&t->sc,t->host,0)){t->error=br_ssl_engine_last_error(&t->sc.eng);if(!t->error)t->error=NOVA_TLS27_E_ARGUMENT;return 0;}
    t->state=NOVA_TLS27_RUNNING;return 1;
}
/* Fait avancer TLS : enregistrements vers/depuis TCP, requete, reponse. */
static int nova_tls27_pump(NOVA_TLS27 *t,NOVA_TCP27 *c){
    if(t->state!=NOVA_TLS27_RUNNING)return 0;
    br_ssl_engine_context *e=&t->sc.eng;int progress=0;
    for(int guard=0;guard<256;guard++){
        unsigned st=br_ssl_engine_current_state(e);
        if(st&BR_SSL_CLOSED){
            int err=br_ssl_engine_last_error(e);
            if(err==BR_ERR_OK&&t->handshake_done)t->state=NOVA_TLS27_DONE;
            else{t->error=err?err:NOVA_TLS27_E_EOF;t->state=NOVA_TLS27_ERROR;}
            return 1;
        }
        if(st&BR_SSL_SENDREC){
            size_t len;unsigned char *b=br_ssl_engine_sendrec_buf(e,&len);
            size_t w=nt27_write(c,b,len);
            if(w){br_ssl_engine_sendrec_ack(e,w);progress=1;continue;}
        }
        if(st&BR_SSL_RECVAPP){
            size_t len;unsigned char *b=br_ssl_engine_recvapp_buf(e,&len);
            size_t room=NOVA_TLS27_OUT_MAX-t->out_len;
            if(!room){t->overflow=1;t->error=NOVA_TLS27_E_OVERFLOW;t->state=NOVA_TLS27_ERROR;return 1;}
            if(len>room)len=room;
            memcpy(t->out+t->out_len,b,len);t->out_len+=len;br_ssl_engine_recvapp_ack(e,len);progress=1;continue;
        }
        if((st&BR_SSL_SENDAPP)&&t->request_sent<t->request_length){
            t->handshake_done=1;
            size_t len;unsigned char *b=br_ssl_engine_sendapp_buf(e,&len);
            size_t left=t->request_length-t->request_sent;if(len>left)len=left;
            memcpy(b,t->request+t->request_sent,len);br_ssl_engine_sendapp_ack(e,len);t->request_sent+=len;
            if(t->request_sent==t->request_length)br_ssl_engine_flush(e,0);
            progress=1;continue;
        }
        if(st&BR_SSL_RECVREC){
            size_t len;unsigned char *b=br_ssl_engine_recvrec_buf(e,&len);
            size_t r=nt27_read(c,b,len);
            if(r){br_ssl_engine_recvrec_ack(e,r);progress=1;continue;}
            if(nt27_eof(c)){
                /* Le serveur a ferme sans message de fin TLS : accepte seulement
                 * apres la poignee de main et si une reponse est arrivee. */
                t->eof=1;
                if(t->handshake_done&&t->out_len)t->state=NOVA_TLS27_DONE;
                else{t->error=NOVA_TLS27_E_EOF;t->state=NOVA_TLS27_ERROR;}
                return 1;
            }
        }
        break;
    }
    if(c->state==NT27_ERROR){t->error=NOVA_TLS27_E_TCP;t->state=NOVA_TLS27_ERROR;return 1;}
    nt27_output(c,c->last_ms);
    return progress;
}
static const char *nova_tls27_message(int error){
    switch(error){
    case NOVA_TLS27_E_CLOCK:return "Heure du PC inconnue : impossible de vérifier le certificat.";
    case NOVA_TLS27_E_TCP:return "Le site ne répond pas (délai dépassé).";
    case NOVA_TLS27_E_EOF:return "Le site a fermé la connexion.";
    case NOVA_TLS27_E_OVERFLOW:return "Page trop grande pour NOVA WEB.";
    case NOVA_TLS27_E_ARGUMENT:return "Adresse invalide.";
    case BR_ERR_X509_EXPIRED:return "Connexion refusée : certificat expiré (ou date du PC fausse).";
    case BR_ERR_X509_BAD_SERVER_NAME:return "Connexion refusée : le certificat appartient à un autre site.";
    case BR_ERR_X509_NOT_TRUSTED:return "Connexion refusée : certificat non reconnu.";
    default:
        if(error>=32&&error<64)return "Connexion refusée : certificat invalide.";
        if(error>=256)return "Le site a refusé la connexion sécurisée.";
        return "Échec de la connexion sécurisée.";
    }
}
#endif
