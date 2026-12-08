#ifndef NOVA_NATIVE_UI_R7_H
#define NOVA_NATIVE_UI_R7_H
/* Included once after the native UI primitives. The R7 build explicitly sets
 * NOVA_NATIVE_R7=1; the historical LAB/R6 test profile remains selectable.
 * No host bridge, firmware service or disk write is used by these windows. */
static NOVA_E1000_R7 nova_r7_ethernet;
/* L21 : si aucune carte Intel compatible, carte Realtek RTL8139. L'objet
 * nova_r7_ethernet sert alors de facade d'etat (running/status/link/mac)
 * pour la pile reseau existante ; ses pointeurs DMA Intel restent nuls. */
#include "nova_rtl8139_l21.h"
static NOVA_RTL8139_L21 nova_l21_rtl;
static int nova_l21_use_rtl;
static NOVA_NET_R7 nova_r7_transport;
static NOVA_R7_PAGE nova_r7_page;
static NOVA_R7_PAGE nova_r7_candidate_page;
static NOVA_R7_URL nova_r7_pending_url;
static NOVA_R7_READER nova_r7_docs,nova_r7_photos;
static int nova_r7_readers_ready[2],nova_r7_pending,nova_r7_keyboard,nova_r7_candidate_ready;
static int nova_r7_history_count,nova_r7_history_position,nova_r7_history_target;
static char nova_r7_history[8][193],nova_r7_favorite[193];
static char nova_r7_reader_status[2][96];
static char nova_r7_lines[256][217];
static unsigned nova_r7_line_count,nova_r7_columns;
#if NOVA_NATIVE_R8
static uint32_t nova_r8_line_start[256],nova_r8_web_anchor,nova_r8_history_anchor[8];
#endif
static uint32_t nova_r7_http_confirmed,nova_r7_last_http,nova_r7_booted;
static size_t nova_r7_examined_length;
enum {N7_READER_BACK=1,N7_READER_PREV,N7_READER_NEXT,N7_READER_LEAVE,
      N7_READER_SMALLER,N7_READER_LARGER,N7_READER_OPEN};
enum {N7_WEB_MARK=200,N7_WEB_FAVORITE,N7_WEB_KEY=300};
#if NOVA_VIRTUAL_AZERTY_R816
#include "nova_virtual_keyboard.h"
static NOVA_VIRTUAL_KEYBOARD nova_r816_keyboard;
#if NOVA_VKEY_ABOUT_RESEARCH
static int nova_vkey_about_open;
#endif
#else
static const char nova_r7_keys[]="1234567890.:/abcdefghijklmnopqrstuvwxyz-_"
#if NOVA_NATIVE_R87
 "?=&+"
#endif
 ;
#endif

static void nova_r7_trace(const char *tag,uint32_t a,uint32_t b,uint32_t c){
    if(!nova_diag_enabled)return;
    char line[96];copy_text(line,sizeof(line),"NOVA7|");int p=6;
    for(unsigned i=0;tag[i]&&i<24u;i++)line[p++]=tag[i];
    line[p++]='|';append_uint(line,&p,a);line[p++]='|';append_uint(line,&p,b);line[p++]='|';append_uint(line,&p,c);line[p]=0;nova_diag_emit(line);
}
static int nova_r7_transmit(void *ctx,const uint8_t *bytes,size_t n){
    if(nova_l21_use_rtl)return nova_rtl8139_l21_send(&nova_l21_rtl,bytes,n);
    return nova_e1000_r7_send((NOVA_E1000_R7 *)ctx,bytes,n);
}
static void nova_r7_prepare(void){
    nova_r7_zero(&nova_r7_ethernet,sizeof(nova_r7_ethernet));
    nova_r7_ethernet.status=NOVA_E1000_R7_ABSENT;
    uint8_t mac[6]={0};nova_net_r7_init(&nova_r7_transport,mac,0x0a00020fu,nova_r7_transmit,&nova_r7_ethernet);
#if NOVA_NATIVE_R8
    nova_r8_netdiag_init(mac,nova_r7_transmit,&nova_r7_ethernet);
#endif
    nova_r7_zero(&nova_r7_page,sizeof(nova_r7_page));
    nova_r7_zero(&nova_r7_docs,sizeof(nova_r7_docs));nova_r7_zero(&nova_r7_photos,sizeof(nova_r7_photos));
    nova_r7_zero(nova_r7_readers_ready,sizeof(nova_r7_readers_ready));
    nova_r7_zero(nova_r7_reader_status,sizeof(nova_r7_reader_status));
    nova_r7_history_count=0;nova_r7_history_position=-1;nova_r7_history_target=-1;
    nova_r7_pending=nova_r7_keyboard=nova_r7_candidate_ready=0;nova_r7_favorite[0]=0;nova_r7_examined_length=0;
#if NOVA_VIRTUAL_AZERTY_R816
    nova_r816_keyboard.shifted=0;
#endif
    nova_r7_columns=nova_r7_line_count=nova_r7_http_confirmed=nova_r7_last_http=nova_r7_booted=0;
#if NOVA_NATIVE_R8
    nova_r8_web_anchor=0;nova_r7_zero(nova_r8_history_anchor,sizeof(nova_r8_history_anchor));
#endif
    web_reset();
}
static void nova_r7_network_boot(const NOVA_XHCI_PLATFORM *platform){
    /* A single owner, exactly one start. UI refresh never reinitializes DMA. */
    if(nova_r7_booted)return;nova_r7_booted=1;
    int status=nova_e1000_r7_start(&nova_r7_ethernet,platform,&nova_system_arena,&nova_boot_context);
    if(status==NOVA_E1000_R7_ABSENT||status==NOVA_E1000_R7_UNSUPPORTED){
        int rs=nova_rtl8139_l21_start(&nova_l21_rtl,platform,&nova_system_arena,&nova_boot_context);
        nova_r7_trace("RTL8139",(uint32_t)rs,nova_l21_rtl.link,0u);
        if(rs==NOVA_RTL_OK){
            nova_r7_zero(&nova_r7_ethernet,sizeof(nova_r7_ethernet));
            for(unsigned i=0;i<6u;i++)nova_r7_ethernet.mac[i]=nova_l21_rtl.mac[i];
            nova_r7_ethernet.running=1;nova_r7_ethernet.link=nova_l21_rtl.link;
            nova_r7_ethernet.model=0x8139u;nova_l21_use_rtl=1;status=NOVA_E1000_R7_OK;
            nova_r7_ethernet.status=NOVA_E1000_R7_OK;
        }
    }
    if(!status)nova_net_r7_init(&nova_r7_transport,nova_r7_ethernet.mac,0x0a00020fu,nova_r7_transmit,&nova_r7_ethernet);
#if NOVA_NATIVE_R8
    nova_r8_netdiag_init(nova_r7_ethernet.mac,nova_r7_transmit,&nova_r7_ethernet);
#endif
    nova_r7_trace("ETHERNET",(uint32_t)status,nova_r7_ethernet.link,0u);
}
#if NOVA_NATIVE_R8
/* L26 : reseau complet. La configuration DHCP (adresse, masque, box, DNS)
 * est APPLIQUEE au transport HTTP ; les noms sont resolus par DNS. */
static NOVA_R8_DNS nova_l26_dns;
static int nova_l26_net_ready,nova_l26_dns_pending,nova_l26_dns_history;
static uint32_t nova_l26_dns_server,nova_l26_gateway,nova_l26_mask;
static NOVA_R7_URL nova_l26_dns_url;
static uint16_t nova_l26_dns_id;
/* L27 : HTTPS (TCP en flux + TLS BearSSL, certificats verifies). */
#include "nova_tls_l27.h"
static NOVA_TCP27 nova_l27_tcp;
static NOVA_TLS27 nova_l27_tls;
static int nova_l27_active;
static size_t nova_l27_examined;
/* Heure UTC pour verifier les certificats (horloge du PC lue au demarrage). */
static int nova_l27_utc(unsigned *y,unsigned *mo,unsigned *d,unsigned *h,unsigned *mi,unsigned *sec){
    NOVA_EFI_TIME t;
    if(!nova_wall.valid||!nova_wall_read(&nova_wall,nova_read_tsc(),nova_clock_ticks_per_ms,&t))return 0;
    int64_t secs=(int64_t)t.Hour*3600+t.Minute*60+t.Second;int64_t days=0;
    if(t.TimeZone!=2047)secs+=(int64_t)t.TimeZone*60; /* UEFI : local = UTC - TimeZone */
    while(secs<0){secs+=86400;days--;}while(secs>=86400){secs-=86400;days++;}
    unsigned yy=t.Year,mm=t.Month,dd=t.Day;
    if(days<0){if(dd>1)dd--;else{if(mm>1)mm--;else{mm=12;yy--;}dd=nova_wall_days(yy,mm);}}
    else if(days>0){if(dd<nova_wall_days(yy,mm))dd++;else{dd=1;if(mm<12)mm++;else{mm=1;yy++;}}}
    *y=yy;*mo=mm;*d=dd;*h=(unsigned)(secs/3600);*mi=(unsigned)((secs/60)%60);*sec=(unsigned)(secs%60);return 1;
}
#endif
static void nova_r7_rx(void *ctx,const uint8_t *bytes,size_t n){
    (void)ctx;nova_net_r7_receive(&nova_r7_transport,bytes,n,nova_usb_now_ms(0));
#if NOVA_NATIVE_R8
    nova_r8_netdiag_receive(bytes,n,nova_usb_now_ms(0));
    if(nova_l26_dns_pending)nova_r8_dns_receive(&nova_l26_dns,bytes,n,nova_usb_now_ms(0));
    if(nova_l27_active)nt27_receive(&nova_l27_tcp,bytes,n,nova_usb_now_ms(0));
#endif
}
static const char *nova_r7_browser_error(NOVA_R7_RESULT result){
    switch(result){
    case NOVA_R7_HTTPS_UNSUPPORTED:return "HTTPS NON IMPLEMENTE : aucun certificat contourne.";
    case NOVA_R7_DNS_NOTYET:return
#if NOVA_NATIVE_R8
        "DNS NON DISPONIBLE DANS LA DEMO : utilisez l'adresse IPv4 du test.";
#else
        "DNS NON IMPLEMENTE : utilisez l'adresse IPv4 du test.";
#endif
    case NOVA_R7_LIMIT:return "Page trop grande pour NOVA WEB.";
    case NOVA_R7_HTTP_UNSUPPORTED:return "Ce type de contenu n'est pas encore pris en charge.";
    case NOVA_R7_TRUNCATED:return "Réponse incomplète du site.";
    case NOVA_R7_UTF8_INVALID:return "Ce site utilise un encodage pas encore pris en charge.";
    default:return "Ce site a envoyé une réponse illisible.";
    }
}
#if NOVA_NATIVE_R8
static int nova_r8_web_row(void *ctx,uint32_t index,uint32_t start,uint32_t end){
    const NOVA_R7_PAGE *page=(const NOVA_R7_PAGE *)ctx;
    if(index>=256u||!nova_r8_text_row(nova_r7_lines[index],sizeof(nova_r7_lines[index]),(const uint8_t *)page->text,start,end))return 0;
    nova_r8_line_start[index]=start;return 1;
}
static unsigned nova_r8_anchor_row(uint32_t anchor){
    unsigned row=0;for(unsigned i=1;i<nova_r7_line_count;i++){if(nova_r8_line_start[i]>anchor)break;row=i;}return row;
}
#endif
static void nova_r7_reflow(unsigned columns){
    if(columns<16u)columns=16u;if(columns>54u)columns=54u;
    if(columns==nova_r7_columns)return;
#if NOVA_NATIVE_R8
    uint32_t count=0;
    if(nova_r8_text_walk((const uint8_t *)nova_r7_page.text,nova_r7_page.text_length,columns,256u,nova_r8_web_row,&nova_r7_page,&count)!=NOVA_R8_LAYOUT_OK){
        web_error("Page trop grande pour NOVA WEB.");return;
    }
    nova_r7_columns=columns;nova_r7_line_count=count;
#else
    nova_r7_columns=columns;nova_r7_line_count=0;
    for(unsigned row=0;row<nova_r7_page.line_count;row++){
        const uint8_t *line=(const uint8_t *)nova_r7_page.lines[row];
        size_t length=nova_r7_len((const char *)line,97u),at=0,used=0;
        unsigned width=0;
        if(nova_r7_line_count>=256u)break;
        char *out=nova_r7_lines[nova_r7_line_count];
        do{
            if(at==length){out[used]=0;nova_r7_line_count++;break;}
            uint32_t cp=0;size_t n=0;
            if(!nova_utf8_next(line+at,length-at,&cp,&n))break;
            (void)cp;
            if(width>=columns||used+n>=217u){
                out[used]=0;if(++nova_r7_line_count>=256u)return;
                out=nova_r7_lines[nova_r7_line_count];used=0;width=0;
            }
            for(size_t i=0;i<n;i++)out[used++]=(char)line[at+i];
            at+=n;width++;
        }while(1);
    }
#endif
}
static void nova_r7_web_page(int mode,int offset){
    if(!web_state.loaded)return;
    unsigned total=mode?nova_r7_page.link_count:nova_r7_line_count;
    if(offset<0||(total&&(unsigned)offset>=total)||(!total&&offset))return;
    web_state.mode=mode!=0;web_state.offset=offset;web_state.count=0;web_state.selected=0;
#if NOVA_NATIVE_R8
    if(!mode)nova_r8_web_anchor=total?nova_r8_line_start[(unsigned)offset]:0;
#endif
    web_state.text_total=(int)nova_r7_line_count;web_state.links_total=nova_r7_page.link_count;
    unsigned cap=(unsigned)web_page_capacity(mode);
    for(unsigned i=(unsigned)offset;i<total&&web_state.count<(int)cap;i++){
        int row=web_state.count++;
        if(mode){
            copy_text(web_state.labels[row],sizeof(web_state.labels[row]),nova_r7_page.links[i].label);
            copy_text(web_state.domains[row],sizeof(web_state.domains[row]),"HTTP NATIF - SERVEUR DE TEST ISOLE");
            web_state.link_ids[row]=(int)i;
        }else copy_text(web_state.lines[row],sizeof(web_state.lines[row]),nova_r7_lines[i]);
    }
    web_state.can_back=nova_r7_history_position>0;
    web_state.can_forward=nova_r7_history_position+1<nova_r7_history_count;
}
#if NOVA_NATIVE_R8
static void nova_r8_web_restore(int mode,int link_offset){
    uint32_t anchor=nova_r8_web_anchor;
    nova_r7_web_page(mode,mode?link_offset:(int)nova_r8_anchor_row(anchor));
    nova_r8_web_anchor=anchor;
}
#endif
static void nova_r7_web_start(void){
#if NOVA_L28_BROWSER
    if(!nova_web_fake_active()){if(!web_state.loaded&&!nova_r7_pending){web_state.status[0]=0;web_state.focus=1;}return;}
#endif
    if(!web_state.loaded&&!nova_r7_pending){
        copy_text(web_state.status,sizeof(web_state.status),
#if NOVA_NATIVE_R8
            "HTTP NATIF DE TEST. DNS / HTTPS INDISPONIBLES DANS LA DEMO. CSS / JAVASCRIPT NON IMPLEMENTES."
#else
            "HTTP NATIF DE TEST. DNS / HTTPS / CSS / JAVASCRIPT : NON IMPLEMENTES."
#endif
        );
        web_state.focus=1;
    }else web_state.focus=0;
}
#if NOVA_NATIVE_R8
/* L27 : lance une requete HTTPS (certificat verifie). 1 = lancee. */
static int nova_l27_https_start(const NOVA_R7_URL *url,int history_target){
    char request[640];size_t n=0;NOVA_R7_RESULT result=nova_r7_request(url,request,sizeof(request),&n);
    if(result){web_error(nova_r7_browser_error(result));return 0;}
    unsigned y=0,mo=0,d=0,h=0,mi=0,sec=0;int have=nova_l27_utc(&y,&mo,&d,&h,&mi,&sec);
    nt27_init(&nova_l27_tcp,nova_r7_transport.mac,nova_r7_transmit,&nova_r7_ethernet);
    if(!nt27_configure(&nova_l27_tcp,nova_r7_transport.local_ip,nova_l26_mask,nova_l26_gateway)){
        web_error("Pas encore connecté au réseau.");return 0;}
    uint64_t now=nova_usb_now_ms(0);uint64_t tsc=nova_read_tsc();
    if(!nova_tls27_start(&nova_l27_tls,url->host,(const uint8_t *)request,n,have,y,mo,d,h,mi,sec,tsc^now)){
        web_error(nova_tls27_message(nova_l27_tls.error));return 0;}
    if(!nt27_connect(&nova_l27_tcp,url->ip,url->port,now,(uint32_t)(tsc^(tsc>>32)))){
        web_error("Connexion impossible vers ce site.");return 0;}
    nova_l27_active=1;nova_l27_examined=0;
    nova_r7_pending_url=*url;nova_r7_history_target=history_target;nova_r7_pending=1;nova_r7_candidate_ready=0;
    web_state.loading=1;web_state.focus=0;nova_r7_keyboard=0;
    copy_text(web_state.status,sizeof(web_state.status),have?"Connexion sécurisée au site...":"Heure du PC inconnue...");
    nova_r7_trace("TLS_START",url->ip,url->port,(uint32_t)nova_l27_tls.rdrand|(have?2u:0u));
    return 1;
}
#endif
static int nova_l27_redirects,nova_l27_redirecting,nova_l27_page_cut;
static void nova_r7_load(const char *address,int history_target){
    if(!nova_l27_redirecting)nova_l27_redirects=0;
    nova_l27_page_cut=0;
#if NOVA_NATIVE_R8
    nova_r7_lenient=nova_l26_net_ready; /* vrais sites : lecture tolerante */
#endif
#if NOVA_NATIVE_R8
    if(nova_r8_netdiag_busy()){web_error("Connexion au réseau en cours, patientez.");return;}
#endif
    if(nova_r7_pending){web_error("Une page est déjà en cours de chargement.");return;}
#if NOVA_NATIVE_R8
    size_t address_bytes=nova_r7_len(address,193u);
    /* L26 : "info.cern.ch" devient "http://info.cern.ch" (un point, sans espace). */
    static char nova_l26_full[193];
    if(address&&address_bytes<186u&&!nova_r7_starts(address,address_bytes,"http://")&&!nova_r7_starts(address,address_bytes,"https://")){
        int dot=0,space=0;for(size_t i=0;i<address_bytes;i++){if(address[i]=='.')dot=1;if(address[i]==' ')space=1;}
        if(!dot||space){
            /* L27 : recherche web (DuckDuckGo, version legere sans JavaScript). */
            static const char hex[]="0123456789ABCDEF";const char *base="https://lite.duckduckgo.com/lite/?q=";
            size_t at=0;while(base[at]){nova_l26_full[at]=base[at];at++;}
            for(size_t i=0;i<address_bytes;i++){
                unsigned char c=(unsigned char)address[i];
                if(at+4>=sizeof(nova_l26_full)){web_error("Recherche trop longue.");return;}
                if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')nova_l26_full[at++]=(char)c;
                else if(c==' ')nova_l26_full[at++]='+';
                else{nova_l26_full[at++]='%';nova_l26_full[at++]=hex[c>>4];nova_l26_full[at++]=hex[c&15];}
            }
            nova_l26_full[at]=0;address=nova_l26_full;address_bytes=at;
            nova_r7_trace("RECHERCHE",(uint32_t)at,0,0);
        }else{
        /* L27 : un nom devient https:// ; une adresse numerique reste http://. */
        int numeric=1;for(size_t i=0;i<address_bytes&&address[i]!='/'&&address[i]!=':';i++)if((address[i]<'0'||address[i]>'9')&&address[i]!='.')numeric=0;
        const char *scheme=numeric?"http://":"https://";int sl=numeric?7:8;
        copy_text(nova_l26_full,sizeof(nova_l26_full),scheme);
        copy_text(nova_l26_full+sl,(int)sizeof(nova_l26_full)-sl,address);
        address=nova_l26_full;address_bytes=nova_r7_len(address,193u);
        }
    }
#endif
    NOVA_R7_URL url;NOVA_R7_RESULT result=nova_r7_url_parse(address,&url);
    if(result){web_error(nova_r7_browser_error(result));return;}
#if NOVA_NATIVE_R8
    /* L26 : sans configuration DHCP appliquee, seul l'ancien serveur de test. */
    if(!nova_l26_net_ready&&(url.ip!=0x0a000204u||url.port!=80u)){
        web_error("Pas encore connecté au réseau. Branchez le câble et patientez.");return;}
#else
    if(url.ip!=0x0a000204u||url.port!=80u){web_error("MODE ISOLE : seul http://10.0.2.4/ est autorise.");return;}
#endif
    if(!nova_r7_ethernet.running||nova_r7_ethernet.status){web_error("Aucune carte réseau compatible.");return;}
    if(!nova_r7_ethernet.link){web_error("Câble réseau débranché.");return;}
#if NOVA_NATIVE_R8
    if(!url.ip){
        if(nova_l26_dns_pending){web_error("Recherche déjà en cours.");return;}
        uint32_t server=nova_l26_dns_server;
        uint32_t hop=(server&nova_l26_mask)==(nova_r7_transport.local_ip&nova_l26_mask)?server:nova_l26_gateway;
        nova_r8_dns_init(&nova_l26_dns,nova_r7_ethernet.mac,nova_r7_transport.local_ip,server,hop,nova_r7_transmit,&nova_r7_ethernet);
        nova_l26_dns_id++;
        if(!nova_r8_dns_start(&nova_l26_dns,url.host,(uint16_t)(0x4e00u+(nova_l26_dns_id&255u)),
                              (uint16_t)(50000u+(nova_l26_dns_id&1023u)),nova_usb_now_ms(0))){
            web_error("Adresse invalide ou réseau sans DNS.");return;}
        nova_l26_dns_url=url;nova_l26_dns_history=history_target;nova_l26_dns_pending=1;
        web_state.loading=1;web_state.focus=0;nova_r7_keyboard=0;
        copy_text(web_state.status,sizeof(web_state.status),"Recherche du site...");
        nova_r7_trace("DNS_START",0,0,0);return;
    }
#endif
#if NOVA_NATIVE_R8
    if(url.secure){(void)nova_l27_https_start(&url,history_target);return;}
#endif
    char request[640];size_t n=0;result=nova_r7_request(&url,request,sizeof(request),&n);
    if(result){web_error(nova_r7_browser_error(result));return;}
    if(!nova_net_r7_start(&nova_r7_transport,url.ip,url.port,(const uint8_t *)request,n,nova_usb_now_ms(0))){
        web_error("Envoi réseau impossible.");return;
    }
    nova_r7_pending_url=url;nova_r7_history_target=history_target;nova_r7_pending=1;nova_r7_examined_length=0;nova_r7_candidate_ready=0;
    web_state.loading=1;web_state.focus=0;nova_r7_keyboard=0;
    copy_text(web_state.status,sizeof(web_state.status),"Connexion au site...");
    nova_r7_trace("HTTP_START",0,0,0);
}
#if NOVA_NATIVE_R8
/* L27 : redirections HTTP (301/302/303/307/308 + Location), 5 au plus. */
static int nova_l27_lower(int c){return c>='A'&&c<='Z'?c+32:c;}
static int nova_l27_name(const uint8_t *s,size_t n,const char *name){
    size_t k=0;while(name[k])k++;if(n!=k)return 0;
    for(size_t i=0;i<n;i++)if(nova_l27_lower(s[i])!=name[i])return 0;return 1;
}
static unsigned nova_l27_location(const uint8_t *s,size_t n,char *out,size_t cap){
    if(n<13||nova_l27_lower(s[0])!='h'||s[8]!=' ')return 0;
    unsigned st=(unsigned)(s[9]-'0')*100u+(unsigned)(s[10]-'0')*10u+(unsigned)(s[11]-'0');
    if(st!=301u&&st!=302u&&st!=303u&&st!=307u&&st!=308u)return 0;
    size_t i=0;while(i+1<n&&!(s[i]=='\r'&&s[i+1]=='\n'))i++;i+=2;
    while(i+1<n){
        size_t a=i;while(i+1<n&&!(s[i]=='\r'&&s[i+1]=='\n'))i++;
        size_t e=i;i+=2;if(e==a)break;
        size_t c=a;while(c<e&&s[c]!=':')c++;if(c==e)continue;
        if(!nova_l27_name(s+a,c-a,"location"))continue;
        size_t v=c+1;while(v<e&&(s[v]==' '||s[v]=='\t'))v++;while(e>v&&(s[e-1]==' '||s[e-1]=='\t'))e--;
        if(e==v||e-v>=cap)return 0;
        for(size_t k=v;k<e;k++)out[k-v]=(char)s[k];out[e-v]=0;return st;
    }
    return 0;
}
static int nova_l27_try_redirect(const uint8_t *s,size_t n,int history){
    char loc[193];unsigned st=nova_l27_location(s,n,loc,sizeof(loc));if(!st)return 0;
    if(nova_l27_redirects>=5){web_state.loading=0;web_error("Trop de redirections.");return 1;}
    NOVA_R7_URL u;if(nova_r7_url_resolve(&nova_r7_pending_url,loc,&u)){web_state.loading=0;web_error("Le site redirige vers une adresse non prise en charge.");return 1;}
    nova_l27_redirects++;nova_r7_trace("REDIRECTION",st,(uint32_t)nova_l27_redirects,u.secure);
    nova_l27_redirecting=1;nova_r7_load(u.canonical,history);nova_l27_redirecting=0;return 1;
}
/* L27 : page plus longue que le lecteur (128 Ko) : on affiche le DEBUT.
 * Longueur annoncee neutralisee, coupure apres la derniere balise complete
 * et sur un caractere UTF8 entier. Le texte affiche est signale "tronque". */
static uint8_t nova_l27_cut[NOVA_TLS27_OUT_MAX];
static NOVA_R7_RESULT nova_l27_truncated(const uint8_t *s,size_t n){
    if(n>sizeof(nova_l27_cut))n=sizeof(nova_l27_cut);
    for(size_t i=0;i<n;i++)nova_l27_cut[i]=s[i];
    size_t body=0;for(size_t i=0;i+3<n;i++)if(s[i]=='\r'&&s[i+1]=='\n'&&s[i+2]=='\r'&&s[i+3]=='\n'){body=i+4;break;}
    if(!body)return NOVA_R7_LIMIT;
    for(size_t i=0;i<body;){
        size_t a=i;while(i+1<body&&!(s[i]=='\r'&&s[i+1]=='\n'))i++;
        size_t c=a;while(c<i&&s[c]!=':')c++;
        if(c<i&&nova_l27_name(s+a,c-a,"content-length")){const char *x="x-nova-coupure";for(size_t k=0;k<14;k++)nova_l27_cut[a+k]=(uint8_t)x[k];}
        i+=2;
    }
    nova_l27_page_cut=1;NOVA_R7_RESULT r=NOVA_R7_LIMIT;
    /* Trop de lignes pour l'ecran : on reessaie avec un debut plus court. */
    for(size_t limit=n;limit>body+256u&&r==NOVA_R7_LIMIT;limit=body+(limit-body)/2u){
        size_t end=limit;while(end>body&&nova_l27_cut[end-1]!='>')end--;if(end==body)end=limit;
        size_t ok=body;for(size_t at=body;at<end;){uint32_t cp;size_t used;if(!nova_utf8_next(nova_l27_cut+at,end-at,&cp,&used))break;at+=used;ok=at;}
        r=nova_r7_response(nova_l27_cut,ok,&nova_r7_pending_url,&nova_r7_candidate_page);
    }
    return r;
}
#endif
/* L28 : reponse complete selon Content-Length (sinon : attendre la fermeture). */
static int nova_l28_complete(const uint8_t *s,size_t n){
    size_t body=0;for(size_t i=0;i+3<n;i++)if(s[i]=='\r'&&s[i+1]=='\n'&&s[i+2]=='\r'&&s[i+3]=='\n'){body=i+4;break;}
    if(!body)return 0;
    for(size_t i=0;i<body;){
        size_t a=i;while(i+1<body&&!(s[i]=='\r'&&s[i+1]=='\n'))i++;
        size_t c=a;while(c<i&&s[c]!=':')c++;
        if(c<i&&nova_l27_name(s+a,c-a,"content-length")){
            size_t v=c+1,len=0;while(v<i&&s[v]==' ')v++;
            for(;v<i&&s[v]>='0'&&s[v]<='9';v++){len=len*10u+(size_t)(s[v]-'0');if(len>100000000u)return 0;}
            return n>=body+len;
        }
        i+=2;
    }
    return 0;
}
static int nova_r7_service_step(void){
    if(nova_l21_use_rtl){
        (void)nova_rtl8139_l21_poll(&nova_l21_rtl,nova_r7_rx,0,4u);
        nova_r7_ethernet.link=nova_l21_rtl.link;nova_r7_ethernet.running=nova_l21_rtl.running;
    }else if(nova_r7_ethernet.running)(void)nova_e1000_r7_poll(&nova_r7_ethernet,nova_r7_rx,0,4u);
#if NOVA_NATIVE_R8
    if(nova_l26_dns_pending){
        nova_r8_dns_tick(&nova_l26_dns,nova_usb_now_ms(0));
        if(nova_l26_dns.state==NOVA_R8_DNS_DONE){
            nova_l26_dns_pending=0;
            NOVA_R7_URL url=nova_l26_dns_url;url.ip=nova_l26_dns.address;
            nova_r7_trace("DNS_OK",url.ip,nova_l26_dns.ttl_s,0);
            if(url.secure){if(!nova_l27_https_start(&url,nova_l26_dns_history))web_state.loading=0;return 1;}
            char request[640];size_t n=0;NOVA_R7_RESULT result=nova_r7_request(&url,request,sizeof(request),&n);
            if(result){web_state.loading=0;web_error(nova_r7_browser_error(result));return 1;}
            if(!nova_net_r7_start(&nova_r7_transport,url.ip,url.port,(const uint8_t *)request,n,nova_usb_now_ms(0))){
                web_state.loading=0;web_error("Connexion impossible vers ce site.");return 1;}
            nova_r7_pending_url=url;nova_r7_history_target=nova_l26_dns_history;nova_r7_pending=1;
            nova_r7_examined_length=0;nova_r7_candidate_ready=0;
            copy_text(web_state.status,sizeof(web_state.status),"Connexion au site...");
            nova_r7_trace("HTTP_START",url.ip,url.port,0);return 1;
        }
        if(nova_l26_dns.state==NOVA_R8_DNS_ERROR){
            nova_l26_dns_pending=0;web_state.loading=0;
            web_error("Site introuvable. Vérifiez l'adresse.");
            nova_r7_trace("DNS_ERROR",nova_l26_dns.error,0,0);return 1;
        }
    }
#endif
    if(nova_l27_active){
        uint64_t now=nova_usb_now_ms(0);NOVA_R7_RESULT result=NOVA_R7_TRUNCATED;int finished=0;
        nt27_tick(&nova_l27_tcp,now);
        (void)nova_tls27_pump(&nova_l27_tls,&nova_l27_tcp);
        if(nova_l27_tls.state==NOVA_TLS27_RUNNING&&nova_l27_tls.out_len!=nova_l27_examined&&
           nova_l28_complete(nova_l27_tls.out,nova_l27_tls.out_len)){ /* L28 : analyse seulement une fois tout recu */
            nova_l27_examined=nova_l27_tls.out_len;
            result=nova_r7_response_open(nova_l27_tls.out,nova_l27_tls.out_len,&nova_r7_pending_url,&nova_r7_candidate_page);
            if(result==NOVA_R7_OK)finished=1; /* page complete (Content-Length exact) */
            else result=NOVA_R7_TRUNCATED;
        }
        if(!finished&&nova_l27_tls.state==NOVA_TLS27_DONE){
            result=nova_r7_response(nova_l27_tls.out,nova_l27_tls.out_len,&nova_r7_pending_url,&nova_r7_candidate_page);finished=1;
            if(result==NOVA_R7_LIMIT)result=nova_l27_truncated(nova_l27_tls.out,nova_l27_tls.out_len);}
        if(!finished&&nova_l27_tls.state==NOVA_TLS27_ERROR&&nova_l27_tls.overflow){
            nova_l27_active=0;nova_r7_pending=0;nt27_abort(&nova_l27_tcp);
            if(nova_l27_try_redirect(nova_l27_tls.out,nova_l27_tls.out_len,nova_r7_history_target))return 1;
            result=nova_l27_truncated(nova_l27_tls.out,nova_l27_tls.out_len);finished=1;
            nova_r7_trace("TLS_LONG",(uint32_t)nova_l27_tls.out_len,0,(uint32_t)result);
        }
        if(!finished&&nova_l27_tls.state==NOVA_TLS27_ERROR){
            nova_l27_active=0;nova_r7_pending=0;nt27_abort(&nova_l27_tcp);
            web_error(nova_l27_tls.overflow?nova_r7_browser_error(NOVA_R7_LIMIT):nova_tls27_message(nova_l27_tls.error));
            nova_r7_trace("TLS_ERROR",(uint32_t)nova_l27_tls.error,nova_l27_tcp.error,nova_l27_tcp.state);return 1;
        }
        if(!finished)return 0;
        /* Fin propre : message de fermeture TLS puis fin de la connexion. */
        if(nova_l27_active){br_ssl_engine_close(&nova_l27_tls.sc.eng);(void)nova_tls27_pump(&nova_l27_tls,&nova_l27_tcp);
            nt27_output(&nova_l27_tcp,now);nt27_abort(&nova_l27_tcp);}
        nova_l27_active=0;nova_r7_pending=0;
        nova_r7_trace("TLS_OK",(uint32_t)nova_l27_tls.out_len,(uint32_t)nova_l27_tls.eof,(uint32_t)result);
        if(nova_l27_try_redirect(nova_l27_tls.out,nova_l27_tls.out_len,nova_r7_history_target))return 1;
        if(result){web_error(nova_r7_browser_error(result));nova_r7_trace("HTTP_PARSE",(uint32_t)result,0,0);return 1;}
        if(nova_r7_history_position>=0&&nova_r7_history_position<nova_r7_history_count)
            nova_r8_history_anchor[nova_r7_history_position]=nova_r8_web_anchor;
        nova_r7_page=nova_r7_candidate_page;
        nova_r7_http_confirmed++;nova_r7_last_http=nova_r7_page.statuscode;
        goto nova_l27_publish;
    }
    if(!nova_r7_pending)return 0;
    int parsed=0;
    /* A persistent HTTP peer need not send FIN after Content-Length bytes.
     * Validate the entire frame before asking the transport to close locally.
     * The candidate stays private until both parsing and local close succeed;
     * an application-framed close never invents a received peer FIN. */
    if(nova_r7_transport.status==NOVA_NET_R7_RECEIVING&&
       nova_r7_transport.response_length!=nova_r7_examined_length){
        nova_r7_examined_length=nova_r7_transport.response_length;
        NOVA_R7_RESULT ready=nova_r7_response_open(nova_r7_transport.response,nova_r7_transport.response_length,
                                             &nova_r7_pending_url,&nova_r7_candidate_page);
        nova_r7_candidate_ready=ready==NOVA_R7_OK;
    }
    /* A pure ACK may complete request delivery without adding response bytes. */
    if(nova_r7_transport.status==NOVA_NET_R7_RECEIVING&&nova_r7_candidate_ready&&
       nova_net_r7_finish(&nova_r7_transport))parsed=1;
    nova_net_r7_tick(&nova_r7_transport,nova_usb_now_ms(0));
    if(nova_r7_transport.status==NOVA_NET_R7_ERROR){
        nova_r7_pending=0;web_error("Le site ne répond pas (délai dépassé).");
        nova_r7_trace("HTTP_ERROR",nova_r7_transport.error,0,0);return 1;
    }
    if(nova_r7_transport.status!=NOVA_NET_R7_DONE)return 0;
    nova_r7_pending=0;
#if NOVA_NATIVE_R8
    if(nova_l27_try_redirect(nova_r7_transport.response,nova_r7_transport.response_length,nova_r7_history_target))return 1;
#endif
    NOVA_R7_RESULT result=parsed?NOVA_R7_OK:nova_r7_response(nova_r7_transport.response,nova_r7_transport.response_length,&nova_r7_pending_url,&nova_r7_candidate_page);
#if NOVA_NATIVE_R8
    if(result==NOVA_R7_LIMIT&&nova_r7_lenient)result=nova_l27_truncated(nova_r7_transport.response,nova_r7_transport.response_length);
#endif
    if(result){web_error(nova_r7_browser_error(result));nova_r7_trace("HTTP_PARSE",(uint32_t)result,0,0);return 1;}
#if NOVA_NATIVE_R8
    if(nova_r7_history_position>=0&&nova_r7_history_position<nova_r7_history_count)
        nova_r8_history_anchor[nova_r7_history_position]=nova_r8_web_anchor;
#endif
    nova_r7_page=nova_r7_candidate_page;
    nova_r7_http_confirmed++;nova_r7_last_http=nova_r7_page.statuscode;
nova_l27_publish:
    if(nova_r7_history_target>=0&&nova_r7_history_target<nova_r7_history_count)
        nova_r7_history_position=nova_r7_history_target;
    else if(nova_r7_history_position<0||!web_equal(nova_r7_history[nova_r7_history_position],nova_r7_pending_url.canonical)){
        nova_r7_history_count=nova_r7_history_position+1;
        if(nova_r7_history_count==8){
            for(unsigned i=1;i<8u;i++)copy_text(nova_r7_history[i-1u],193,nova_r7_history[i]);
#if NOVA_NATIVE_R8
            for(unsigned i=1;i<8u;i++)nova_r8_history_anchor[i-1u]=nova_r8_history_anchor[i];
#endif
            nova_r7_history_count=7;
        }
        copy_text(nova_r7_history[nova_r7_history_count],193,nova_r7_pending_url.canonical);
#if NOVA_NATIVE_R8
        nova_r8_history_anchor[nova_r7_history_count]=0;
#endif
        nova_r7_history_position=nova_r7_history_count++;
    }
    copy_text(web_state.address,sizeof(web_state.address),nova_r7_pending_url.canonical);
    web_state.address_len=(int)nova_r7_len(web_state.address,sizeof(web_state.address));
    copy_text(web_state.final_url,sizeof(web_state.final_url),nova_r7_pending_url.canonical);
    copy_text(web_state.title,sizeof(web_state.title),nova_r7_page.title[0]?nova_r7_page.title:"REPONSE HTTP NATIVE");
    web_state.loaded=1;web_state.loading=0;web_state.focus=0;web_state.http_status=nova_r7_page.statuscode;web_state.page_id++;
    copy_text(web_state.status,sizeof(web_state.status),nova_r7_page.statuscode>=400u?
        "ERREUR HTTP DU SERVEUR. Contenu recu ; RETOUR ou nouvelle adresse disponibles.":
        nova_r7_page.unsupported_links?"Page chargée. Certains liens ne sont pas pris en charge.":
        "Page chargée (connexion non chiffrée).");
    if(nova_r7_pending_url.secure&&nova_r7_page.statuscode<400u)
        copy_text(web_state.status,sizeof(web_state.status),"Connexion sécurisée, certificat vérifié.");
    if(nova_l27_page_cut&&nova_r7_page.statuscode<400u)
        copy_text(web_state.status,sizeof(web_state.status),"Page longue : seul le début est affiché (128 Ko).");
#if NOVA_NATIVE_R8
    if(nova_r7_page.statuscode>=400u){
        copy_text(web_state.status,sizeof(web_state.status),"Erreur du site, code ");int p=21;append_uint(web_state.status,&p,nova_r7_page.statuscode);
        copy_text(web_state.status+p,(int)sizeof(web_state.status)-p,".");
    }
    unsigned columns=nova_r7_columns?nova_r7_columns:54u;
    nova_r8_web_anchor=nova_r7_history_target>=0?nova_r8_history_anchor[nova_r7_history_position]:0;
    if(nova_r8_web_anchor>nova_r7_page.text_length)nova_r8_web_anchor=nova_r7_page.text_length;
    if(!NOVA_L28_BROWSER){nova_r7_columns=0;nova_r7_reflow(columns);nova_r8_web_restore(0,0);}
#else
    nova_r7_columns=0;nova_r7_reflow(54u);nova_r7_web_page(0,0);
#endif
    nova_r7_trace("HTTP_OK",nova_r7_page.statuscode,(uint32_t)nova_r7_transport.response_length,nova_r7_page.link_count);
    nova_r7_trace("HTTP_COMPLETE",nova_r7_transport.completion,nova_r7_transport.peer_fin_received,0);
    return 1;
}
static int nova_r7_keyboard_input(unsigned index){
#if NOVA_VIRTUAL_AZERTY_R816
    int result=nova_vkey_apply(&nova_r816_keyboard,web_state.address,&web_state.address_len,
                               (int)sizeof(web_state.address),index);
    if(result==NOVA_VKEY_DONE)nova_r7_keyboard=0;
    if(result!=NOVA_VKEY_NONE)web_state.focus=1;
    return result!=NOVA_VKEY_NONE;
#else
    unsigned keys=(unsigned)(sizeof(nova_r7_keys)-1u);
    if(index<keys){
        if(web_state.address_len>=192)return 0;
        web_state.address[web_state.address_len++]=nova_r7_keys[index];web_state.address[web_state.address_len]=0;
    }else if(index==keys){
        if(web_state.address_len)web_state.address[--web_state.address_len]=0;
    }else if(index==keys+1u){web_state.address_len=0;web_state.address[0]=0;}
    else if(index==keys+2u)nova_r7_keyboard=0;else return 0;
    web_state.focus=1;return 1;
#endif
}
static int nova_r7_web_action(int action){
#if NOVA_L28_BROWSER
    if(action>=400&&action<700)return nova_l28_action(action);
#endif
    if(action==WEB_ACT_LEAVE){nova_r7_keyboard=0;return 1;}
    if(action>=N7_WEB_KEY&&action<N7_WEB_KEY+48){(void)nova_r7_keyboard_input((unsigned)(action-N7_WEB_KEY));return 0;}
    if(action==WEB_ACT_PASTE){nova_r7_keyboard=!nova_r7_keyboard;web_state.focus=1;return 0;}
    if(action==WEB_ACT_ADDRESS){web_state.focus=1;return 0;}
    if(action==WEB_ACT_NEW){web_state.address[0]=0;web_state.address_len=0;web_state.focus=1;nova_r7_keyboard=1;return 0;}
    if(action==WEB_ACT_DEMO){copy_text(web_state.address,sizeof(web_state.address),"http://10.0.2.4/");web_state.address_len=(int)nova_r7_len(web_state.address,sizeof(web_state.address));web_state.focus=1;return 0;}
    if(action==WEB_ACT_GO){nova_r7_load(web_state.address,-1);return 0;}
    if(action==N7_WEB_MARK){
        if(web_state.loaded){copy_text(nova_r7_favorite,sizeof(nova_r7_favorite),web_state.final_url);copy_text(web_state.status,sizeof(web_state.status),
#if NOVA_NATIVE_R87
            "FAVORI MEMORISE : PAGE AFFICHEE (SESSION RAM)."
#else
            "FAVORI MEMORISE POUR CETTE SESSION RAM."
#endif
            );}return 0;
    }
    if(action==N7_WEB_FAVORITE){if(nova_r7_favorite[0])nova_r7_load(nova_r7_favorite,-1);else web_error("AUCUN FAVORI. Ouvrez une page puis MARQUER.");return 0;}
    if(!web_state.loaded)return 0;
    if(action==WEB_ACT_TEXT||action==WEB_ACT_LINKS){nova_r7_keyboard=0;
#if NOVA_NATIVE_R8
        nova_r8_web_restore(action==WEB_ACT_LINKS,0);
#else
        nova_r7_web_page(action==WEB_ACT_LINKS,0);
#endif
        return 0;
    }
    int total=web_state.mode?web_state.links_total:web_state.text_total;
    if(action==WEB_ACT_PREV&&web_state.offset>0)nova_r7_web_page(web_state.mode,web_state.offset>web_page_capacity(web_state.mode)?web_state.offset-web_page_capacity(web_state.mode):0);
    else if(action==WEB_ACT_NEXT&&web_state.offset+web_visible_count()<total)nova_r7_web_page(web_state.mode,web_state.offset+web_visible_count());
    else if(action==WEB_ACT_BACK&&nova_r7_history_position>0)nova_r7_load(nova_r7_history[nova_r7_history_position-1],nova_r7_history_position-1);
    else if(action==WEB_ACT_FORWARD&&nova_r7_history_position+1<nova_r7_history_count)nova_r7_load(nova_r7_history[nova_r7_history_position+1],nova_r7_history_position+1);
    else if(web_state.mode&&action>=WEB_ACT_LINK&&action<WEB_ACT_LINK+web_state.count){
        unsigned index=(unsigned)web_state.link_ids[action-WEB_ACT_LINK];
        if(index<nova_r7_page.link_count)nova_r7_load(nova_r7_page.links[index].url,-1);
    }
    return 0;
}
static void nova_r7_button(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,const char *label,int enabled){
#if NOVA_DESIGN_L16
    nova_l16_card(f,x,y,w,h,8,enabled?0x4ee9de:0x367183,enabled?0x102b3f:0x0a1a2c);
#else
    fill(f,x,y,w,h,enabled?0x102b3f:0x0a1a2c);border(f,x,y,w,h,enabled?0x4ee9de:0x367183,1);
#endif
    fit_text(f,x+8,y+(h-14)/2,w-16,label,2,enabled?0xeafaff:0x718292);
}
#if NOVA_VIRTUAL_AZERTY_R816
/* The drawing and hit-test use the same geometry for both supported targets. */
static void nova_vkey_draw_grid(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h){
    int cw=(w-40)/12,step=(h-344)/4;if(step<22)step=22;
    if(cw<1)return;
    fill(f,x+18,y+188,w-36,step*4+4,0x071524);
    for(unsigned i=0;i<NOVA_VKEY_COUNT;i++){
        char label[2]={nova_vkey_character(&nova_r816_keyboard,i),0};
        const char *s=i<NOVA_VKEY_TEXT_COUNT?label:i==NOVA_VKEY_SHIFT?"MAJ":
            i==NOVA_VKEY_SPACE?"ESP":i==NOVA_VKEY_BACKSPACE?"EFF":
            i==NOVA_VKEY_CLEAR?"VIDE":"OK";
        int bx=x+20+(int)(i%12u)*cw,by=y+192+(int)(i/12u)*step;
        int bw=cw-3,bh=step-3;
        fill(f,bx,by,bw,bh,0x102b3f);border(f,bx,by,bw,bh,
            i==NOVA_VKEY_SHIFT&&nova_r816_keyboard.shifted?0xffcf7a:0x4ee9de,1);
        fit_text(f,bx+8,by+(bh-14)/2,bw-16,s,i<NOVA_VKEY_TEXT_COUNT?2:1,0xeafaff);
    }
}
static int nova_vkey_grid_index(int x,int y,int w,int h,int mx,int my){
    int cw=(w-40)/12,step=(h-344)/4;if(step<22)step=22;
    if(cw<1||!inside(mx,my,x+20,y+192,cw*12,step*4))return -1;
    unsigned index=(unsigned)(((my-y-192)/step)*12+(mx-x-20)/cw);
    return index<NOVA_VKEY_COUNT?(int)index:-1;
}
#if NOVA_VKEY_ABOUT_RESEARCH
static int nova_vkey_about_is_open(void){return nova_vkey_about_open;}
static void nova_vkey_about_reset(void){nova_vkey_about_open=0;nova_r816_keyboard.shifted=0;}
static void nova_vkey_about_draw(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    if(nova_vkey_about_open){nova_vkey_draw_grid(f,x,y,w,h);return;}
    nova_r7_button(f,x+w-156,y+302,122,28,"CLAVIER",1);
}
static int nova_vkey_about_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    if(!nova_vkey_about_open){
        if(!inside(mx,my,x+w-156,y+302,122,28))return 0;
        nova_vkey_about_open=1;nova_r816_keyboard.shifted=0;return 1;
    }
    int index=nova_vkey_grid_index(x,y,w,h,mx,my);if(index<0)return 0;
    if(index==NOVA_VKEY_CLOSE){nova_vkey_about_reset();return 1;}
    if(index==NOVA_VKEY_SHIFT){nova_r816_keyboard.shifted=!nova_r816_keyboard.shifted;return 1;}
    if(index==NOVA_VKEY_CLEAR){while(nova_usb_demo_bytes)(void)nova_usb_demo_feed(0,1);return 1;}
    if(index==NOVA_VKEY_BACKSPACE){(void)nova_usb_demo_feed(0,1);return 1;}
    char ch=index==NOVA_VKEY_SPACE?' ':nova_vkey_character(&nova_r816_keyboard,(unsigned)index);
    if(ch)(void)nova_usb_demo_feed((uint32_t)(uint8_t)ch,0);
    return 1;
}
#endif
#endif
static void nova_r7_web_extra(const NOVA_FRAMEBUFFER *f,int mode){
    (void)mode;int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    if(!nova_web_fake_active()){
        nova_r7_button(f,x+274,y+h-48,120,32,"MARQUER",web_state.loaded);
        nova_r7_button(f,x+404,y+h-48,120,32,"FAVORI",nova_r7_favorite[0]!=0);
    }
    if(!nova_r7_keyboard)return;
#if NOVA_VIRTUAL_AZERTY_R816
    nova_vkey_draw_grid(f,x,y,w,h);
#else
    int cw=(w-40)/12,step=(h-344)/4;if(step<22)step=22;
    fill(f,x+18,y+188,w-36,step*4+4,0x071524);
    unsigned keys=(unsigned)sizeof(nova_r7_keys)-1u;
    for(unsigned i=0;i<keys+3u;i++){
        char label[2]={i<keys?nova_r7_keys[i]:0,0};
        const char *s=i<keys?label:i==keys?"EFF":i==keys+1u?"VIDE":"OK";
        nova_r7_button(f,x+20+(int)(i%12u)*cw,y+192+(int)(i/12u)*step,cw-3,step-3,s,1);
    }
#endif
}
static int nova_r7_web_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    if(!nova_web_fake_active()&&inside(mx,my,x+274,y+h-48,120,32))return N7_WEB_MARK;
    if(!nova_web_fake_active()&&inside(mx,my,x+404,y+h-48,120,32))return N7_WEB_FAVORITE;
    if(!nova_r7_keyboard)return -1;
#if NOVA_VIRTUAL_AZERTY_R816
    int index=nova_vkey_grid_index(x,y,w,h,mx,my);
    return index<0?-1:N7_WEB_KEY+index;
#else
    int cw=(w-40)/12,step=(h-344)/4;if(step<22)step=22;
    if(inside(mx,my,x+20,y+192,cw*12,step*4)){
        int col=(mx-x-20)/cw,row=(my-y-192)/step;
        unsigned index=(unsigned)(row*12+col);
        return index<sizeof(nova_r7_keys)+2u?N7_WEB_KEY+(int)index:WEB_ACT_NONE;
    }
    return -1;
#endif
}
#if NOVA_L28_BROWSER
#include "nova_browser_l29.h"
#endif
static void nova_r7_web_draw(const NOVA_FRAMEBUFFER *f,int mode){
#if NOVA_L28_BROWSER
    if(!nova_web_fake_active()){nova_l28_draw(f,mode);return;}
#endif
    web_display_mode=mode;int wx,wy,ww,wh,x,y,w,h;window_rect(f,&wx,&wy,&ww,&wh);
    int scale=mode==DISPLAY_XL?3:2;
    unsigned columns=(unsigned)((ww-40)/(6*scale));
    if(columns<16u)columns=16u;if(columns>54u)columns=54u;
    if(!nova_web_fake_active()&&web_state.loaded&&columns!=nova_r7_columns){nova_r7_reflow(columns);
#if NOVA_NATIVE_R8
        nova_r8_web_restore(web_state.mode,web_state.offset);
#else
        nova_r7_web_page(web_state.mode,0);
#endif
    }
    web_button_rect(f,WEB_ACT_ADDRESS,&x,&y,&w,&h);
    fill(f,x,y,w,h,0x071524);border(f,x,y,w,h,web_state.focus?0xffcf7a:0x367183,2);
    int count=(w-20)/12,start=web_state.address_len>count?web_state.address_len-count:0;
    fit_text(f,x+10,y+13,w-20,web_state.address_len?web_state.address+start:nova_web_fake_active()?"Adresse ou recherche":"Adresse HTTP IPv4",2,0xeafaff);
    web_button(f,WEB_ACT_GO,"ALLER",1,0);web_button(f,WEB_ACT_NEW,"ADRESSE",1,0);
    web_button(f,WEB_ACT_PASTE,"CLAVIER",1,nova_r7_keyboard);
    web_button(f,WEB_ACT_TEXT,"TEXTE",web_state.loaded,!web_state.mode);
    web_button(f,WEB_ACT_LINKS,"LIENS",web_state.loaded,web_state.mode);
    web_button(f,WEB_ACT_BACK,"RETOUR",web_state.can_back,0);web_button(f,WEB_ACT_FORWARD,"SUIVANT",web_state.can_forward,0);
    const char *title=web_state.loaded?web_state.title:nova_web_fake_active()?"PONT WINDOWS - TEST FICTIF":
#if NOVA_NATIVE_R8
        "LECTEUR WEB NATIF R8 - TEST HTTP ISOLE";
#else
        "LECTEUR WEB NATIF R7 - TEST HTTP ISOLE";
#endif
    nova_text_u8(f,wx+20,wy+148,ww-40,(const uint8_t *)title,nova_r7_len(title,65u),2,0x8ffff8);
    fit_text(f,wx+20,wy+170,ww-40,nova_web_fake_active()?(nova_com2_local_active()?"PONT LOCAL FICTIF | AUCUN INTERNET":"PONT WINDOWS FICTIF | LECTEUR TEXTE LIMITE"):web_state.loaded?web_state.final_url:nova_l26_net_ready?"HTTP + HTTPS + DNS | PAS ENCORE DE CSS, IMAGES OU JAVASCRIPT":"RESEAU EN ATTENTE (DHCP)",1,0x9abbd0);
    if(web_state.loaded){
        if(web_state.mode)for(int i=0;i<web_state.count;i++){
            web_button_rect(f,WEB_ACT_LINK+i,&x,&y,&w,&h);
            fill(f,x,y,w,h,i==web_state.selected?0x1b3e51:0x102337);border(f,x,y,w,h,0x367183,1);
            nova_text_u8(f,x+8,y+4,w-16,(const uint8_t *)web_state.labels[i],nova_r7_len(web_state.labels[i],97u),2,0xeafaff);
            fit_text(f,x+8,y+25,w-16,web_state.domains[i],1,0x8ffff8);
        }else for(int i=0;i<web_visible_count();i++)
            nova_text_u8(f,wx+20,wy+192+i*(NOVA_NATIVE_R8?(mode==DISPLAY_XL?33:22):(mode==DISPLAY_XL?27:20)),ww-40,(const uint8_t *)web_state.lines[i],nova_r7_len(web_state.lines[i],217u),scale,0xeafaff);
    }else{
#if NOVA_DESIGN_L16
        if(wh>=470){
            nova_l16_web_home_draw(f,wx,wy,ww,wh);
            if(!nova_web_fake_active())web_button(f,WEB_ACT_DEMO,"HTTP DE TEST",1,0);
        }else
#endif
        {
            web_prose(f,wx+20,wy+192,ww-40,nova_web_fake_active()?"PONT WINDOWS : SIMULATION LOCALE SANS RESEAU.":"SERVEUR DEMO puis ALLER : vraie reponse HTTP depuis le reseau Ethernet virtuel.",3);
            web_prose(f,wx+20,wy+254,ww-40,nova_web_fake_active()?"CLAVIER : SAISIE A LA SOURIS. LECTEUR TEXTE SANS JAVASCRIPT.":"CLAVIER permet la saisie a la souris. Le serveur de test est local et controle.",3);
            if(!nova_web_fake_active())web_button(f,WEB_ACT_DEMO,"SERVEUR DEMO",1,0);
        }
    }
    web_button(f,WEB_ACT_PREV,"< AVANT",web_state.offset>0,0);
    web_button(f,WEB_ACT_NEXT,"APRES >",web_state.offset+web_visible_count()<(web_state.mode?web_state.links_total:web_state.text_total),0);
    char page[64];copy_text(page,sizeof(page),web_state.mode?"LIENS ":"TEXTE ");int p=6;
    append_uint(page,&p,(uint32_t)(web_state.count?web_state.offset+1:0));page[p++]='-';
    append_uint(page,&p,(uint32_t)(web_state.offset+web_visible_count()));page[p++]='/';
    append_uint(page,&p,(uint32_t)(web_state.mode?web_state.links_total:web_state.text_total));page[p]=0;
    fit_text(f,wx+154,wy+wh-132,ww-308,page,2,0x8ffff8);
    web_prose(f,wx+20,wy+wh-100,ww-40,web_state.loading?(nova_web_fake_active()?"PONT FICTIF EN COURS... SOURIS DISPONIBLE.":"CHARGEMENT HTTP NATIF... BUREAU ET SOURIS DISPONIBLES."):web_state.status,2);
    web_button(f,WEB_ACT_LEAVE,
#if NOVA_NATIVE_R8
        flow_return_label(),
#else
        "RETOUR AU BUREAU",
#endif
        1,0);nova_r7_web_extra(f,mode);
}
/* L14 visual authentication *prototype*. No wireless credentials are
 * retained: only a character count is kept for masked input until confirm. */
static void nova_l14_wifi_form_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
    if(nova_wifi_form_l14.phase==NOVA_WIFI_FORM_LIST)return;
    if(nova_wifi_choice_l14.index<0||nova_wifi_choice_l14.index>=nova_wifi_host.received)return;
    int x,y,w,h;nova_l14_form_rect(f,&x,&y,&w,&h);
#if NOVA_DESIGN_L16
    round_frame(f,x,y,w,h,16,3,0x63e5ff,0x0b2948);
#else
    fill(f,x,y,w,h,0x0b2948);border(f,x,y,w,h,0x63e5ff,3);
#endif
    fit_text(f,x+16,y+15,w-32,"WI-FI - ESSAI DE CONNEXION",display_mode==DISPLAY_XL?3:2,0xf4faff);
    fit_text(f,x+16,y+47,w-32,nova_wifi_host.ssids[nova_wifi_choice_l14.index],display_mode==DISPLAY_XL?2:2,0x8ffff8);
    fit_text(f,x+16,y+77,w-32,"MODE PROTOTYPE : AUCUN RESEAU MODIFIE",1,0xffcf7a);
    if(nova_wifi_form_l14.phase==NOVA_WIFI_FORM_ENTRY){
        fit_text(f,x+16,y+100,w-32,"MOT DE PASSE - SAISIE MASQUEE",1,0xeafaff);
        fill(f,x+16,y+117,w-32,30,0x092038);border(f,x+16,y+117,w-32,30,0x44bce5,2);
        char stars[27];unsigned n=nova_wifi_form_l14.count;
        if(n>23u)n=23u;
        for(unsigned i=0;i<n;i++)stars[i]='*';
        if(nova_wifi_form_l14.count>23u){stars[n++]='+';}
        stars[n]=0;
        fit_text(f,x+24,y+124,w-48,n?stars:"CLE DE TEST : 8 CARACTERES MIN.",2,0xeafaff);
        fit_text(f,x+16,y+155,w-32,"PAS DE VERIFICATION NI STOCKAGE",1,0x9abbd0);
    }else{
        fit_text(f,x+16,y+112,w-32,"CONNECTE - MODE PROTOTYPE",display_mode==DISPLAY_XL?2:2,0x8ffff8);
        fit_text(f,x+16,y+147,w-32,"AUTHENTIFICATION REELLE NON FAITE",1,0xffcf7a);
    }
    int bw=(w-48)/2,by=y+h-54;
    nova_r7_button(f,x+12,by,bw,38,nova_wifi_form_l14.phase==NOVA_WIFI_FORM_ENTRY?"CONFIRMER | ENTREE":"OK | ENTREE",1);
    nova_r7_button(f,x+24+bw,by,bw,38,nova_wifi_form_l14.phase==NOVA_WIFI_FORM_ENTRY?"ANNULER | ECHAP":"RESEAUX | ECHAP",1);
}
static void nova_r7_network_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    int scale=ui_body_scale(display_mode);
    fit_text(f,x+24,y+66,w-48,display_mode==DISPLAY_XL?"NOVA RESEAU | E1000 QEMU":
        display_mode==DISPLAY_LARGE?"NOVA RESEAU - ETHERNET VIRTUEL":"NOVA RESEAU - ETHERNET QEMU E1000 (PILOTE R8)",scale,0x8ffff8);
    fit_text(f,x+24,y+108,w-48,nova_r7_ethernet.running?
        (display_mode==DISPLAY_XL?"PILOTE E1000 ACTIF":"E1000 8086:100E ACTIF - QEMU"):
        (display_mode==DISPLAY_XL?"PILOTE E1000 ABSENT":"CARTE ABSENTE / PILOTE NON INITIALISE"),scale,nova_r7_ethernet.running?0xeafaff:0xffcf7a);
    fit_text(f,x+24,y+144,w-48,nova_r7_ethernet.link?"LIEN ETHERNET QEMU PRESENT - INTERNET NON VALIDE":"LIEN ETHERNET VIRTUEL ABSENT",display_mode==DISPLAY_XL?2:1,0x9abbd0);
    fit_text(f,x+24,y+180,w-48,display_mode==DISPLAY_XL?"IP DE TEST : 10.0.2.15":"IP HTTP STATIQUE DE TEST : 10.0.2.15 / 24",scale,0xeafaff);
    /* L11: QEMU COM3 scan is a host-Windows bridge, NEVER a native Wi-Fi
     * driver. The host sends SSIDs to the guest but does not connect/change
     * Windows networks. Only the first 3 are shown pending pagination. */
    char wifi_head[96];int wp=0;
    if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND){
        copy_text(wifi_head,sizeof(wifi_head),"WI-FI WINDOWS (PONT) : ");wp=23;
        append_uint(wifi_head,&wp,(uint32_t)nova_wifi_host.advertised);
        copy_text(wifi_head+wp,(int)sizeof(wifi_head)-wp," RESEAUX");wp+=8;
        if(nova_wifi_choice_l14.index>=0&&nova_wifi_choice_l14.index<nova_wifi_host.received){
            copy_text(wifi_head+wp,(int)sizeof(wifi_head)-wp," / CHOIX ");wp+=8;
            append_uint(wifi_head,&wp,(uint32_t)(nova_wifi_choice_l14.index+1));
        }
    }else{
        const char *message=nova_wifi_host.state==NOVA_HOST_WIFI_SCANNING?"WI-FI WINDOWS : RECHERCHE EN COURS":
            nova_wifi_host.state==NOVA_HOST_WIFI_EMPTY?"WI-FI WINDOWS : AUCUN RESEAU":
            nova_wifi_host.state==NOVA_HOST_WIFI_PERMISSION?"WI-FI WINDOWS : AUTORISATION REQUISE":
            nova_wifi_host.state==NOVA_HOST_WIFI_NO_ADAPTER?"WI-FI WINDOWS : ADAPTATEUR ABSENT":
            nova_wifi_host.state==NOVA_HOST_WIFI_ERROR?"WI-FI WINDOWS : ERREUR DU PONT":
            nova_wifi_host.state==NOVA_HOST_WIFI_FORMAT?"WI-FI WINDOWS : SCAN NON LISIBLE":
            nova_wifi_host.state==NOVA_HOST_WIFI_NO_SERVICE?"WI-FI WINDOWS : SERVICE ARRETE":
            "WI-FI WINDOWS : PONT NON DEMARRE";
        copy_text(wifi_head,sizeof(wifi_head),message);
    }
    /* Connected status is supplied by Windows, not by NOVA's mock form. */
    const char *current=nova_l15_dock_wifi_line(&nova_wifi_host);
    fit_text(f,x+24,y+206,w-210,
             nova_l15_windows_connected(&nova_wifi_host)?"WI-FI SUR WINDOWS : CONNECTE":
             nova_wifi_host.active_state==2?"WI-FI WINDOWS : NON CONNECTE":"WI-FI WINDOWS : ETAT EN COURS",1,
             nova_l15_windows_connected(&nova_wifi_host)?0x8ffff8:0xffcf7a);
    if(nova_l15_windows_connected(&nova_wifi_host))
        fit_text(f,x+24,y+224,w-210,current,2,0xeafaff);
    else fit_text(f,x+24,y+224,w-210,wifi_head,1,0x9abbd0);
    nova_r7_button(f,x+w-176,y+214,152,28,"ACTUALISER | R",1);
    for(unsigned i=0;i<3u;i++){
        char line[80];int pos=0;line[0]=0;
        unsigned j=i+(unsigned)nova_wifi_page_l13*3u;
        if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND && j<(unsigned)nova_wifi_host.received){
            copy_text(line,sizeof(line),"SSID ");pos=5;
            append_uint(line,&pos,j+1u);line[pos++]=' ';line[pos++]=':';line[pos++]=' ';
            copy_text(line+pos,(int)sizeof(line)-pos,nova_wifi_host.ssids[j]);
            int roww=nova_wifi_host.advertised>3?w-226:w-48;
            int ry=y+244+(int)i*22;
            int chosen=nova_wifi_choice_l14.index==(int)j;
            round_frame(f,x+24,ry,roww,22,8,chosen?2:1,
                        chosen?0x8ffff8:0x315c80,chosen?0x164e75:0x102d49);
            fit_text(f,x+30,ry+2,roww-12,line,display_mode==DISPLAY_XL?2:ui_body_scale(display_mode),chosen?0xffcf7a:0xeafaff);
        }
    }
    if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND && nova_wifi_host.advertised>3)
        nova_r7_button(f,x+w-176,y+279,152,28,
                       nova_wifi_page_l13?"< RESEAUX 1-3":"RESEAUX 4-6 >",1);
    /* The 3rd SSID card occupies y+288..310. Never overlay its label.
     * In 4-6 network mode, the right column is free for the warning. */
    if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND && nova_wifi_host.advertised>3)
        fit_text(f,x+w-200,y+248,178,"CHOIX, PAS DE CONNEXION",1,0x89d9ff);
    if(nova_wifi_host.state==NOVA_HOST_WIFI_PERMISSION)
        fit_text(f,x+24,y+294,w-48,"WINDOWS : AUTORISATION WI-FI / LOCALISATION",1,0xffcf7a);
    if(nova_wifi_host.state==NOVA_HOST_WIFI_FORMAT)
        fit_text(f,x+24,y+294,w-48,"SORTIE WINDOWS INCOMPRISE : RECHERCHE ALTERNATIVE",1,0xffcf7a);
#if NOVA_NATIVE_R8
    nova_r8_diag_draw(f);
#else
    fit_text(f,x+24,y+316,w-48,"DNS / DHCP / HTTPS : NON IMPLEMENTES",1,0xffcf7a);
    fit_text(f,x+24,y+344,w-48,"WI-FI NATIF : NON IMPLEMENTE | AUCUN SCAN WINDOWS",1,0x9abbd0);
#endif
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);nova_r7_button(f,bx,by,bw,bh,
#if NOVA_NATIVE_R8
        flow_return_label(),
#else
        "RETOUR AU BUREAU",
#endif
        1);
    nova_l14_wifi_form_draw(f,display_mode);
}
static void nova_r7_start_app(int app,int mode){
    int kind=app==APP_PHOTOS?1:0;
    NOVA_R7_READER *r=kind?&nova_r7_photos:&nova_r7_docs;
    if(!nova_local_ready){copy_text(nova_r7_reader_status[kind],96,nova_local_fault);return;}
    if(!nova_r7_readers_ready[kind]){
        nova_r7_readers_ready[kind]=nova_r7_reader_init(r,&nova_local_fs,(uint32_t)kind,nova_local_columns(mode));
        if(!nova_r7_readers_ready[kind])copy_text(nova_r7_reader_status[kind],96,"ARCHIVE RAM INVALIDE - AUCUN SECOURS HOTE.");
    }else (void)nova_r7_reader_set_columns(r,nova_local_columns(mode));
}
static void nova_r7_note_context(int app){
    if(app!=APP_DOCUMENTS&&app!=APP_PHOTOS)return;
    NOVA_R7_READER *r=app==APP_PHOTOS?&nova_r7_photos:&nova_r7_docs;
    NOVA_RAMFS_ENTRY e;
    if(!r->opened||r->selected>=r->total||!nova_ramfs_entry(&r->fs,r->ids[r->selected],&e))return;
    size_t n=nova_ramfs_length(e.path);for(size_t i=0;i<n;i++)nova_context_title[i]=(uint8_t)e.path[i];
    nova_context_title[n]=0;nova_context_title_len=n;nova_context_app=app;
}
static int nova_r7_reader_resume(int app,int mode){
    if(app!=APP_DOCUMENTS&&app!=APP_PHOTOS)return 0;
    nova_r7_start_app(app,mode);int kind=app==APP_PHOTOS?1:0;
    NOVA_R7_READER *r=kind?&nova_r7_photos:&nova_r7_docs;
    /* Only an accepted view still retained in RAM can be resumed. The list
     * selection is never treated as a substitute for the previous resource. */
    if(!nova_r7_readers_ready[kind]||!r->opened||nova_r7_reader_valid(r)!=NOVA_LOCAL_OK)return 0;
    nova_r7_note_context(app);return 1;
}
static int nova_r7_reader_command(int app,int action){
    int kind=app==APP_PHOTOS?1:0;NOVA_R7_READER *r=kind?&nova_r7_photos:&nova_r7_docs;
    if(action==N7_READER_LEAVE)return 1;
    if(!nova_r7_readers_ready[kind])return 0;
#if NOVA_NATIVE_R84
    /* A photo reached from Files returns to its actual parent. Direct Photos
     * keeps the existing Back-to-catalog behavior. */
    if(kind&&action==N7_READER_BACK&&nova_route_parent==APP_FILES&&r->opened){
        NOVA_LOCAL_RESULT back=nova_r7_reader_back(r);
        if(back){copy_text(nova_r7_reader_status[kind],96,"RETOUR IMPOSSIBLE - VUE CONSERVEE.");return 0;}
        nova_r7_reader_status[kind][0]=0;
        if(nova_context_app==app){nova_context_app=-1;nova_context_title_len=0;nova_context_title[0]=0;nova_context_id[0]=0;nova_context_catrev=0;}
        nova_r7_trace("PHOTO",0,r->zoom,r->bmp.width);return 1;
    }
#endif
    NOVA_LOCAL_RESULT result=NOVA_LOCAL_OK;
    if(action>=100&&action<106&&!r->opened){
        result=nova_r7_reader_select(r,r->list_offset+(uint32_t)(action-100));
        if(!result)result=nova_r7_reader_open(r);
    }else if(action==N7_READER_OPEN&&!r->opened)result=nova_r7_reader_open(r);
    else if(action==N7_READER_BACK)result=nova_r7_reader_back(r);
    else if(action==N7_READER_PREV||action==N7_READER_NEXT)result=nova_r7_reader_page(r,action==N7_READER_PREV?-1:1);
    else if(action==N7_READER_SMALLER||action==N7_READER_LARGER)result=nova_r7_reader_zoom(r,action==N7_READER_SMALLER?-1:1);
    if(result)copy_text(nova_r7_reader_status[kind],96,result==NOVA_LOCAL_UTF8?"TEXTE UTF8 INVALIDE - VUE PRECEDENTE CONSERVEE.":result==NOVA_LOCAL_FORMAT?"FORMAT NON PRIS EN CHARGE - VUE CONSERVEE.":"ACTION REFUSEE OU LIMITE ATTEINTE - VUE CONSERVEE.");
    else{
        nova_r7_reader_status[kind][0]=0;
        if(action==N7_READER_BACK&&!r->opened&&nova_context_app==app){
            nova_context_app=-1;nova_context_title_len=0;nova_context_title[0]=0;nova_context_id[0]=0;nova_context_catrev=0;
        }else nova_r7_note_context(app);
        nova_r7_trace(kind?"PHOTO":"DOCUMENT",r->opened,kind?r->zoom:r->doc_view.offset,kind?r->bmp.width:r->doc_view.total);
    }
    return 0;
}
static void nova_r7_photo_zoom_rect(const NOVA_FRAMEBUFFER *f,int larger,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    /* The canonical return button owns the center of this footer. */
    *x=larger?wx+ww-120:wx+20;*y=wy+wh-48;*w=100;*h=32;
}
static int nova_r7_reader_mouse(const NOVA_FRAMEBUFFER *f,int app,int mx,int my){
    if(close_at(f,mx,my))return 1;
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);int action=0;
    NOVA_R7_READER *r=app==APP_PHOTOS?&nova_r7_photos:&nova_r7_docs;
    if(inside(mx,my,x+20,y+56,140,36))action=N7_READER_BACK;
    else if(inside(mx,my,x+w-280,y+56,120,36))action=N7_READER_PREV;
    else if(inside(mx,my,x+w-140,y+56,120,36))action=N7_READER_NEXT;
    else if(!r->opened)for(unsigned i=0;i<6u;i++)if(inside(mx,my,x+20,y+136+(int)i*32,w-40,30))action=100+(int)i;
    if(app==APP_PHOTOS&&r->opened){
        int zx,zy,zw,zh;nova_r7_photo_zoom_rect(f,0,&zx,&zy,&zw,&zh);
        if(inside(mx,my,zx,zy,zw,zh))action=N7_READER_SMALLER;
        nova_r7_photo_zoom_rect(f,1,&zx,&zy,&zw,&zh);
        if(inside(mx,my,zx,zy,zw,zh))action=N7_READER_LARGER;
    }
    return action?nova_r7_reader_command(app,action):0;
}
static int nova_r7_reader_key(int app,int action,char input,int backspace,int escape){
    if(escape||input=='q'||input=='Q')return 1;
    NOVA_R7_READER *r=app==APP_PHOTOS?&nova_r7_photos:&nova_r7_docs;
    if(backspace)return nova_r7_reader_command(app,N7_READER_BACK);
    if(action==3||action==4)return nova_r7_reader_command(app,action==3?N7_READER_PREV:N7_READER_NEXT);
    if(action==5)return nova_r7_reader_command(app,N7_READER_OPEN);
    if(!r->opened&&r->total&&(action==1||action==2)){
        uint32_t next=r->selected;
        if(action==1&&next)next--;else if(action==2&&next+1u<r->total)next++;
        (void)nova_r7_reader_select(r,next);
    }
    if(app==APP_PHOTOS&&(input=='+'||input=='-'))return nova_r7_reader_command(app,input=='+'?N7_READER_LARGER:N7_READER_SMALLER);
    return 0;
}
static int nova_r7_compose(const NOVA_FRAMEBUFFER *f,int app,const NOVA_MOUSE *m,int mode,int origin){
    if(app!=APP_DOCUMENTS&&app!=APP_PHOTOS)return 0;
    nova_r7_start_app(app,mode);int kind=app==APP_PHOTOS?1:0;NOVA_R7_READER *r=kind?&nova_r7_photos:&nova_r7_docs;
    flow_cosmos(f);topbar(f,mode,origin==ORIGIN_GAZE);
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
#if NOVA_DESIGN_L16
    nova_l16_shell(f,x,y,w,h);
#else
    fill(f,x+8,y+8,w,h,0x030812);fill(f,x,y,w,h,0x0d1d31);border(f,x,y,w,h,0x4ee9de,2);
#endif
    int header_scale=ui_body_scale(mode);
#if !NOVA_DESIGN_L16
    fill(f,x,y,w,46,0x102b3f);
#endif
    fit_text(f,x+20,y+(46-7*header_scale)/2,w-90,
             kind?"PHOTOS - LECTEUR BMP NATIF":"DOCUMENTS - LECTEUR UTF8 NATIF",header_scale,0xeafaff);
    nova_r7_button(f,x+w-48,y+7,34,32,"X",1);
    const char *back_label="< RETOUR";
#if NOVA_NATIVE_R84
    if(kind&&nova_route_parent==APP_FILES&&r->opened)back_label="< FICHIERS";
#endif
    nova_r7_button(f,x+20,y+56,140,36,back_label,r->opened);
    uint32_t offset=r->opened&&!kind?r->doc_view.offset:r->list_offset;
    uint32_t total=r->opened&&!kind?r->doc_view.total:r->total;
    int pageable=!r->opened||!kind;
    nova_r7_button(f,x+w-280,y+56,120,36,"< AVANT",pageable&&offset>0u);
    nova_r7_button(f,x+w-140,y+56,120,36,"APRES >",pageable&&offset+6u<total);
    fit_text(f,x+20,y+104,w-40,"ARCHIVE RAM PRECHARGEE - LECTURE SEULE - AUCUN DISQUE HOTE",1,0x9abbd0);
    int scale=
#if NOVA_NATIVE_R8
        mode==DISPLAY_XL?3:ui_body_scale(mode);
#else
        ui_body_scale(mode);
#endif
    if(!nova_r7_readers_ready[kind])fit_text(f,x+24,y+158,w-48,"ARCHIVE RAM NON DISPONIBLE",2,0xffcf7a);
    else if(!r->opened){
        for(unsigned i=0;i<6u&&r->list_offset+i<r->total;i++){
            uint32_t index=r->list_offset+i;NOVA_RAMFS_ENTRY e;if(!nova_ramfs_entry(&r->fs,r->ids[index],&e))break;
#if NOVA_DESIGN_L16
            nova_l16_card(f,x+20,y+136+(int)i*32,w-40,30,8,index==r->selected?0xffcf7a:0x285067,index==r->selected?0x173f51:0x102337);
#else
            fill(f,x+20,y+136+(int)i*32,w-40,30,index==r->selected?0x173f51:0x102337);
            border(f,x+20,y+136+(int)i*32,w-40,30,index==r->selected?0xffcf7a:0x285067,1);
#endif
            nova_text_u8(f,x+30,y+141+(int)i*32,w-60,(const uint8_t *)e.path,nova_ramfs_length(e.path),2,0xeafaff);
        }
        if(!r->total)fit_text(f,x+24,y+158,w-48,kind?"AUCUN FICHIER BMP COMPATIBLE":"AUCUN FICHIER TXT / MD / LOG",2,0xffcf7a);
    }else if(!kind){
        nova_text_u8(f,x+20,y+136,w-40,(const uint8_t *)r->doc_view.title,nova_r7_len(r->doc_view.title,96u),2,0x8ffff8);
        for(unsigned i=0;i<r->doc_view.count;i++)nova_text_u8(f,x+20,
#if NOVA_NATIVE_R8
            y+(mode==DISPLAY_XL?164:174)+(int)i*(mode==DISPLAY_XL?33:30),
#else
            y+174+(int)i*30,
#endif
            w-40,(const uint8_t *)r->doc_view.rows[i],nova_r7_len(r->doc_view.rows[i],385u),scale,0xeafaff);
    }
#if NOVA_NATIVE_R811
    else if(!r->bmp.width||r->bmp.width>512u||!r->bmp.height||r->bmp.height>320u||
            (r->zoom!=1u&&r->zoom!=2u&&r->zoom!=4u)){
        fit_text(f,x+24,y+158,w-48,"IMAGE INVALIDE - RETOURNEZ AU CATALOGUE",2,0xffcf7a);
    }
#endif
    else{
        int area_w=w-40,area_h=h-306;
        if(area_h<1)area_h=1;
#if NOVA_NATIVE_R811
        /* Fit the entire picture at 1x using a bounded rational scale; zoom
         * grows that fitted image and crops centrally only at 2x/4x. All
         * products use 64 bits and BMP dimensions were checked at open. */
        if(area_w<1)area_w=1;
        uint64_t fit_w,fit_h;
        if((uint64_t)area_w*r->bmp.height<=(uint64_t)area_h*r->bmp.width){
            fit_w=(uint64_t)area_w;fit_h=(uint64_t)r->bmp.height*fit_w/r->bmp.width;
            if(!fit_h)fit_h=1;
        }else{
            fit_h=(uint64_t)area_h;fit_w=(uint64_t)r->bmp.width*fit_h/r->bmp.height;
            if(!fit_w)fit_w=1;
        }
        uint64_t fullw=fit_w*r->zoom,fullh=fit_h*r->zoom;
        int draw_w=fullw>(uint64_t)area_w?area_w:(int)fullw,draw_h=fullh>(uint64_t)area_h?area_h:(int)fullh;
        uint64_t cropx=(fullw-(uint64_t)draw_w)/2u,cropy=(fullh-(uint64_t)draw_h)/2u;
        int left=x+20+(area_w-draw_w)/2,top=y+138+(area_h-draw_h)/2;
        for(int yy=0;yy<draw_h;yy++)for(int xx=0;xx<draw_w;xx++){
            uint32_t sx=nova_r811_photo_sample(cropx+(uint64_t)xx,fullw,r->bmp.width);
            uint32_t sy=nova_r811_photo_sample(cropy+(uint64_t)yy,fullh,r->bmp.height);
            uint16_t color=nova_r7_bmp_pixel(&r->bmp,sx,sy);
            uint32_t red=(color>>11)&31u,green=(color>>5)&63u,blue=color&31u;
            putp(f,left+xx,top+yy,((red*255u/31u)<<16)|((green*255u/63u)<<8)|(blue*255u/31u));
        }
#else
        unsigned fit=(unsigned)area_w/r->bmp.width,fh=(unsigned)area_h/r->bmp.height;
        if(fh<fit)fit=fh;if(!fit)fit=1;unsigned zoom=fit*r->zoom;
        unsigned fullw=r->bmp.width*zoom,fullh=r->bmp.height*zoom;
        int draw_w=fullw>(unsigned)area_w?area_w:(int)fullw,draw_h=fullh>(unsigned)area_h?area_h:(int)fullh;
        unsigned cropx=(fullw-(unsigned)draw_w)/2u,cropy=(fullh-(unsigned)draw_h)/2u;
        int left=x+20+(area_w-draw_w)/2,top=y+138+(area_h-draw_h)/2;
        for(int yy=0;yy<draw_h;yy++)for(int xx=0;xx<draw_w;xx++){
            uint16_t color=nova_r7_bmp_pixel(&r->bmp,(cropx+(unsigned)xx)/zoom,(cropy+(unsigned)yy)/zoom);
            uint32_t red=(color>>11)&31u,green=(color>>5)&63u,blue=color&31u;
            putp(f,left+xx,top+yy,((red*255u/31u)<<16)|((green*255u/63u)<<8)|(blue*255u/31u));
        }
#endif
        fit_text(f,x+20,y+h-146,w-40,"VRAI FICHIER BMP 24 BITS - ZOOM CENTRE (1 / 2 / 4)",1,0x8ffff8);
        int zx,zy,zw,zh;nova_r7_photo_zoom_rect(f,0,&zx,&zy,&zw,&zh);
        nova_r7_button(f,zx,zy,zw,zh,"ZOOM -",r->zoom>1u);
        nova_r7_photo_zoom_rect(f,1,&zx,&zy,&zw,&zh);
        nova_r7_button(f,zx,zy,zw,zh,"ZOOM +",r->zoom<4u);
    }
    if(!kind||!r->opened){
        char page[64];copy_text(page,sizeof(page),r->opened?"TEXTE ":"FICHIERS ");int p=r->opened?6:9;
        append_uint(page,&p,total?offset+1u:0u);page[p++]='-';uint32_t end=offset+6u;if(end>total)end=total;
        append_uint(page,&p,end);page[p++]='/';append_uint(page,&p,total);page[p]=0;
        fit_text(f,x+20,y+h-140,w-40,page,2,0x8ffff8);
    }
    fit_text(f,x+20,y+h-102,w-40,nova_r7_reader_status[kind][0]?nova_r7_reader_status[kind]:
        kind?"BMP NATIF ; PNG/JPEG CONVERTIS PAR LE LANCEUR":"TXT / MD / LOG UTF8 ; PDF/DOCX NON IMPLEMENTES.",1,0xffcf7a);
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);nova_r7_button(f,bx,by,bw,bh,
#if NOVA_NATIVE_R8
        nova_route_parent==APP_FILES?"RETOUR FICHIERS":flow_return_label(),
#else
        "RETOUR AU BUREAU",
#endif
        1);
    nova_window_contrast(f,app);cursor(f,m);return 1;
}
static int nova_r7_open_file(int action,int origin){
    if(!nova_local_ready||!nova_local_session||nova_local_session->view.kind!=NOVA_LOCAL_DIRECTORY)return -2;
    int row=action==FILE_ACT_SELECT?files_state.selected:action>=FILE_ACT_ROW&&action<FILE_ACT_ROW+files_state.count?action-FILE_ACT_ROW:-1;
    if(row<0||row>=files_state.count)return -2;
    NOVA_RAMFS_CHILD child;uint32_t selected=nova_local_session->view.offset+(uint32_t)row;
    if(!nova_ramfs_child(&nova_local_fs,nova_local_session->stack[nova_local_session->depth].path,selected,&child)||child.is_dir)return -2;
    NOVA_RAMFS_ENTRY entry;if(!nova_ramfs_entry(&nova_local_fs,child.entry_index,&entry)||!nova_r7_reader_matches(entry.path,1u))return -2;
    /* Opening another file is transactional across BACK, SELECT and OPEN.
     * Bounded BSS staging also keeps this 4 KiB candidate off the UI stack. */
    static NOVA_R7_READER candidate;
    if(nova_r7_readers_ready[1])candidate=nova_r7_photos;
    else if(!nova_r7_reader_init(&candidate,&nova_local_fs,1u,nova_local_columns(cfg_text_size())))goto failed;
    if(candidate.opened&&nova_r7_reader_back(&candidate))goto failed;
    for(uint32_t i=0;i<candidate.total;i++)if(candidate.ids[i]==child.entry_index){
        if(nova_r7_reader_select(&candidate,i)||nova_r7_reader_open(&candidate))goto failed;
        nova_r7_photos=candidate;nova_r7_readers_ready[1]=1;nova_r7_reader_status[1][0]=0;
        files_state.selected=row;nova_local_session->view.selected=selected;
        nova_local_session->stack[nova_local_session->depth].selected=selected;
        nova_route_app=APP_PHOTOS;nova_route_parent=APP_FILES;nova_r7_note_context(APP_PHOTOS);
        nova_route_event(NOVA_EVENT_OPEN,APP_PHOTOS,origin,NOVA_EVENT_OK);
        nova_r7_trace("PHOTO",1,candidate.zoom,candidate.bmp.width);return APP_PHOTOS;
    }
failed:
    files_error("BMP INVALIDE OU NON PRIS EN CHARGE. VUE CONSERVEE.");
    nova_route_event(NOVA_EVENT_OPEN,APP_PHOTOS,origin,NOVA_EVENT_FAILED);return APP_FILES;
}
#endif
