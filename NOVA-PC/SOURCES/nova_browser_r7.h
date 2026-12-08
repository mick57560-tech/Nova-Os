#ifndef NOVA_BROWSER_R7_H
#define NOVA_BROWSER_R7_H
#include "nova_wire.h"
#if NOVA_NATIVE_R8
#include "nova_text_layout_r8.h"
#endif
/* First native HTTP milestone: no sockets, heap, host bridge, TLS, CSS or JS.
 * IP is a network-order INTEGER, e.g. 10.0.2.2 == 0x0a000202.
 * Inputs are NUL-terminated bounded URL strings or explicit HTTP byte spans.
 * Every public operation preserves caller outputs on rejection. Response uses
 * one static staging page: NOT reentrant, suitable for one guest transaction.
 * Length 32K raw, headers 4K/32 fields/512 bytes each, HTML tag512/depth32.
 * Lines wrap at54 Unicode scalars AND96 UTF8 bytes, without cutting a scalar.
 * Unsupported links remain readable; only same-origin HTTP links are active. */
#if NOVA_NATIVE_R8
#define NOVA_R7_RAW_MAX 131072u /* L28 : pages jusqu a 128 Ko */
#else
#define NOVA_R7_RAW_MAX 32768u
#endif
#define NOVA_R7_LINES_MAX 128u
#define NOVA_R7_LINKS_MAX 16u
#define NOVA_R7_LINKS_BIG 160u /* L28 : liens cliquables en mode tolerant */
#define NOVA_R7_COLUMNS 54u
#define NOVA_R7_SPANS 384u
#ifndef NOVA_L28_BROWSER
#define NOVA_L28_BROWSER NOVA_NATIVE_R8 /* L28 : navigateur graphique */
#endif
enum {NOVA_R7_SPAN_H1=1,NOVA_R7_SPAN_H2,NOVA_R7_SPAN_H3,NOVA_R7_SPAN_LINK};
static int nova_r7_lenient; /* L27 : lecture tolerante des vrais sites (voir nova_r7_html) */
typedef enum { NOVA_R7_OK=0,NOVA_R7_INVALID,NOVA_R7_HTTPS_UNSUPPORTED,NOVA_R7_DNS_NOTYET,NOVA_R7_LIMIT,NOVA_R7_HTTP_UNSUPPORTED,NOVA_R7_TRUNCATED,NOVA_R7_UTF8_INVALID } NOVA_R7_RESULT;
typedef struct { char canonical[193],host[64],path[160]; uint32_t ip; uint16_t port; uint8_t secure; } NOVA_R7_URL; /* L27 : secure = https */
typedef struct {char label[97],url[193];} NOVA_R7_LINK;
typedef struct {char title[65],lines[128][97];NOVA_R7_LINK links[NOVA_R7_LINKS_BIG];uint16_t statuscode,line_count,link_count,unsupported_links;
#if NOVA_NATIVE_R8
    /* R8 keeps semantic source, never the parser's old fixed-width fragments.
     * 32 KiB raw HTTP remains the enclosing bound, including headers/tags. */
    char text[NOVA_R7_RAW_MAX+1u];uint32_t text_length;
    /* L28 : styles pour le navigateur (titres h1-h3, liens). Plages d'octets dans text. */
    uint16_t span_count;struct {uint32_t start,end;uint8_t kind,link;} spans[NOVA_R7_SPANS];
#endif
} NOVA_R7_PAGE;
static inline void nova_r7_copy(void*d,const void*s,size_t n){uint8_t*a=(uint8_t*)d;const uint8_t*b=(const uint8_t*)s;for(size_t i=0;i<n;i++)a[i]=b[i];}
static inline void nova_r7_zero(void*d,size_t n){uint8_t*a=(uint8_t*)d;for(size_t i=0;i<n;i++)a[i]=0;}
static inline size_t nova_r7_len(const char*s,size_t cap){size_t i=0;if(!s)return cap;while(i<cap&&s[i])i++;return i;}
static inline unsigned char nova_r7_lower(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static inline int nova_r7_eq(const uint8_t*s,size_t n,const char*t){size_t i=0;while(t[i]){if(i>=n||nova_r7_lower(s[i])!=(unsigned char)t[i])return 0;i++;}return i==n;}
static inline int nova_r7_starts(const char*s,size_t n,const char*t){size_t i=0;while(t[i]){if(i>=n||nova_r7_lower((unsigned char)s[i])!=(unsigned char)t[i])return 0;i++;}return 1;}
static inline size_t nova_r7_decimal(char*out,uint32_t v){char rev[10];size_t n=0;do{rev[n++]=(char)('0'+v%10u);v/=10u;}while(v);for(size_t i=0;i<n;i++)out[i]=rev[n-1-i];return n;}
/* Reject raw and percent-encoded request control/injection bytes. */
static inline int nova_r7_urlbytes(const char*s,size_t n){
    for(size_t i=0;i<n;i++){
        unsigned char c=(unsigned char)s[i];if(c<=32u||c>=127u||c=='#'||c=='\\'||c=='"'||c=='<'||c=='>')return 0;
        if(c=='%'){if(n-i<3)return 0;int a=nova_wire_nibble((unsigned char)s[i+1]),b=nova_wire_nibble((unsigned char)s[i+2]);if(a<0||b<0)return 0;c=(unsigned char)(a*16+b);if(c<=32u||c==127u||c=='\\')return 0;i+=2;}
    }return 1;
}
/* Normalize dot segments in the path only, preserving query bytes. */
static inline NOVA_R7_RESULT nova_r7_path(const char*s,size_t n,char*out){
    if(!n||s[0]!='/')return NOVA_R7_INVALID;
    size_t q=0;while(q<n&&s[q]!='?')q++;size_t at=0,i=0;
    while(i<q){
        if(q-i>=3&&s[i]=='/'&&s[i+1]=='.'&&s[i+2]=='/'){i+=2;continue;}
        if(q-i==2&&s[i]=='/'&&s[i+1]=='.'){i+=2;if(at>=159)return NOVA_R7_LIMIT;out[at++]='/';continue;}
        if(q-i>=3&&s[i]=='/'&&s[i+1]=='.'&&s[i+2]=='.'&&(q-i==3||s[i+3]=='/')){
            i+=3;while(at&&out[at-1]!='/')at--;if(at)at--;
            if(i==q){if(at>=159)return NOVA_R7_LIMIT;out[at++]='/';}continue;
        }
        size_t end=i+1;while(end<q&&s[end]!='/')end++;
        if(end-i>159-at)return NOVA_R7_LIMIT;nova_r7_copy(out+at,s+i,end-i);at+=end-i;i=end;
    }
    if(!at){out[at++]='/';}if(n-q>159-at)return NOVA_R7_LIMIT;nova_r7_copy(out+at,s+q,n-q);at+=n-q;out[at]=0;return NOVA_R7_OK;
}
static inline NOVA_R7_RESULT nova_r7_url_parse(const char*s,NOVA_R7_URL*out){
    if(!s||!out)return NOVA_R7_INVALID;size_t n=nova_r7_len(s,193);if(n>=193)return NOVA_R7_LIMIT;
    if(!nova_r7_urlbytes(s,n))return NOVA_R7_INVALID;
    /* L27 : https:// accepte (port 443 par defaut). */
    size_t sch;int secure=0;
    if(nova_r7_starts(s,n,"https://")){sch=8;secure=1;}else if(nova_r7_starts(s,n,"http://"))sch=7;else return NOVA_R7_INVALID;
    NOVA_R7_URL u; nova_r7_zero(&u,sizeof(u));size_t end=sch;while(end<n&&s[end]!='/'&&s[end]!='?')end++;
    size_t colon=end;for(size_t i=sch;i<end;i++){if(s[i]=='@')return NOVA_R7_INVALID;if(s[i]==':'){if(colon!=end)return NOVA_R7_INVALID;colon=i;}}
    size_t hn=colon-sch;if(!hn||hn>=64)return NOVA_R7_INVALID;
    int numeric=1;for(size_t i=sch;i<colon;i++)if((s[i]<'0'||s[i]>'9')&&s[i]!='.')numeric=0;
    if(!numeric){for(size_t i=sch;i<colon;i++)if(!((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9')||s[i]=='-'||s[i]=='.'))return NOVA_R7_INVALID;}
    /* L26 : un nom d'hote est accepte ; ip reste 0 et sera resolu par DNS. */
    size_t at=sch;uint32_t ip=0;if(numeric)for(unsigned oct=0;oct<4;oct++){
        size_t start=at;uint32_t v=0;while(at<colon&&s[at]>='0'&&s[at]<='9'){v=v*10u+(unsigned)(s[at++]-'0');if(at-start>3||v>255)return NOVA_R7_INVALID;}
        if(at==start||(at-start>1&&s[start]=='0'))return NOVA_R7_INVALID;ip=(ip<<8)|v;
        if(oct<3){if(at>=colon||s[at++]!='.')return NOVA_R7_INVALID;}else if(at!=colon)return NOVA_R7_INVALID;
    }
    uint16_t defport=secure?443:80;
    u.ip=ip;u.port=defport;u.secure=(uint8_t)secure;nova_r7_copy(u.host,s+sch,hn);
    if(colon<end){uint32_t p=0;at=colon+1;if(at==end||end-at>5)return NOVA_R7_INVALID;for(;at<end;at++){if(s[at]<'0'||s[at]>'9')return NOVA_R7_INVALID;p=p*10u+(unsigned)(s[at]-'0');}if(!p||p>65535)return NOVA_R7_INVALID;u.port=(uint16_t)p;}
    NOVA_R7_RESULT r;if(end==n){u.path[0]='/';}else if(s[end]=='?'){char p[160];size_t remain=n-end;if(remain>158)return NOVA_R7_LIMIT;p[0]='/';nova_r7_copy(p+1,s+end,remain);r=nova_r7_path(p,remain+1,u.path);if(r)return r;}else{r=nova_r7_path(s+end,n-end,u.path);if(r)return r;}
    at=0;nova_r7_copy(u.canonical,secure?"https://":"http://",sch);at=sch;nova_r7_copy(u.canonical+at,u.host,hn);at+=hn;
    if(u.port!=defport){u.canonical[at++]=':';at+=nova_r7_decimal(u.canonical+at,u.port);}
    size_t pn=nova_r7_len(u.path,160);if(pn>192-at)return NOVA_R7_LIMIT;nova_r7_copy(u.canonical+at,u.path,pn+1);nova_r7_copy(out,&u,sizeof(u));return NOVA_R7_OK;
}
static inline NOVA_R7_RESULT nova_r7_valid_url(const NOVA_R7_URL*u,NOVA_R7_URL*checked){
    if(!u||nova_r7_len(u->canonical,193)>=193||nova_r7_len(u->host,64)>=64||nova_r7_len(u->path,160)>=160)return NOVA_R7_INVALID;
    NOVA_R7_RESULT r=nova_r7_url_parse(u->canonical,checked);if(r)return r;
    if((checked->ip&&checked->ip!=u->ip)||checked->port!=u->port||checked->secure!=u->secure)return NOVA_R7_INVALID; /* L26 : nom resolu */
    size_t n=nova_r7_len(checked->host,64);if(n!=nova_r7_len(u->host,64))return NOVA_R7_INVALID;for(size_t i=0;i<n;i++)if(checked->host[i]!=u->host[i])return NOVA_R7_INVALID;
    n=nova_r7_len(checked->path,160);if(n!=nova_r7_len(u->path,160))return NOVA_R7_INVALID;for(size_t i=0;i<n;i++)if(checked->path[i]!=u->path[i])return NOVA_R7_INVALID;return NOVA_R7_OK;
}
static inline NOVA_R7_RESULT nova_r7_url_resolve(const NOVA_R7_URL*base,const char*s,NOVA_R7_URL*out){
    NOVA_R7_URL b,u;NOVA_R7_RESULT r=nova_r7_valid_url(base,&b);if(r||!s||!out)return r?r:NOVA_R7_INVALID;
    size_t n=nova_r7_len(s,193);if(n>=193)return NOVA_R7_LIMIT;if(!n||!nova_r7_urlbytes(s,n))return NOVA_R7_INVALID;
    if(nova_r7_starts(s,n,"http://")||nova_r7_starts(s,n,"https://")){r=nova_r7_url_parse(s,&u);if(r)return r;nova_r7_copy(out,&u,sizeof(u));return NOVA_R7_OK;} /* L27 : liens vers d'autres sites permis (DNS) */
    if(n>1&&s[0]=='/'&&s[1]=='/'){ /* L28 : //site/chemin = meme protocole */
        if(!nova_r7_lenient)return NOVA_R7_INVALID;
        char full[200];size_t sl=b.secure?6u:5u;if(n+sl>=sizeof(full))return NOVA_R7_LIMIT;
        nova_r7_copy(full,b.secure?"https:":"http:",sl);nova_r7_copy(full+sl,s,n+1);
        r=nova_r7_url_parse(full,&u);if(r)return r;nova_r7_copy(out,&u,sizeof(u));return NOVA_R7_OK;
    }
    for(size_t i=0;i<n&&s[i]!='/'&&s[i]!='?';i++)if(s[i]==':')return NOVA_R7_INVALID;
    size_t at=b.secure?8u:7u;char text[353];nova_r7_copy(text,b.secure?"https://":"http://",at);size_t hn=nova_r7_len(b.host,64);nova_r7_copy(text+at,b.host,hn);at+=hn;if(b.port!=(b.secure?443:80)){text[at++]=':';at+=nova_r7_decimal(text+at,b.port);}
    if(s[0]!='/'){size_t pn=0;while(b.path[pn]&&b.path[pn]!='?')pn++;if(s[0]!='?'){while(pn>1&&b.path[pn-1]!='/')pn--;}nova_r7_copy(text+at,b.path,pn);at+=pn;}
    if(n>sizeof(text)-at-1)return NOVA_R7_LIMIT;nova_r7_copy(text+at,s,n+1);r=nova_r7_url_parse(text,&u);if(r)return r;nova_r7_copy(out,&u,sizeof(u));return NOVA_R7_OK;
}
static inline NOVA_R7_RESULT nova_r7_request(const NOVA_R7_URL*url,char*out,size_t cap,size_t*used){
    NOVA_R7_URL u;NOVA_R7_RESULT r=nova_r7_valid_url(url,&u);if(r||!out||!used)return r?r:NOVA_R7_INVALID;
    char request[640];size_t at=0,pn=nova_r7_len(u.path,160),hn=nova_r7_len(u.host,64);
    nova_r7_copy(request,"GET ",4);at=4;nova_r7_copy(request+at,u.path,pn);at+=pn;
    const char *middle=" HTTP/1.0\r\nHost: ";size_t mn=nova_r7_len(middle,40);nova_r7_copy(request+at,middle,mn);at+=mn;nova_r7_copy(request+at,u.host,hn);at+=hn;
    if(u.port!=(u.secure?443:80)){request[at++]=':';at+=nova_r7_decimal(request+at,u.port);}
    const char*tail="\r\nConnection: close\r\nUser-Agent: Mozilla/5.0 (compatible; MJ-NOVA/1.0)\r\nAccept: text/html, text/plain\r\nAccept-Language: fr, en\r\n\r\n";size_t tn=nova_r7_len(tail,200);nova_r7_copy(request+at,tail,tn);at+=tn;if(cap<=at)return NOVA_R7_LIMIT;request[at]=0;nova_r7_copy(out,request,at+1);*used=at;return NOVA_R7_OK;
}
static inline int nova_r7_space(uint32_t c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c==0xa0u;}
static inline int nova_r7_scalar(uint32_t c){return c>=32u&&!(c>=127u&&c<=159u)&&c<=0x10ffffu&&!(c>=0xd800u&&c<=0xdfffu);}
static inline size_t nova_r7_encode(uint32_t c,char*out){if(c<128){out[0]=(char)c;return 1;}if(c<2048){out[0]=(char)(0xc0u|(c>>6));out[1]=(char)(0x80u|(c&63));return 2;}if(c<65536){out[0]=(char)(0xe0u|(c>>12));out[1]=(char)(0x80u|((c>>6)&63));out[2]=(char)(0x80u|(c&63));return 3;}out[0]=(char)(0xf0u|(c>>18));out[1]=(char)(0x80u|((c>>12)&63));out[2]=(char)(0x80u|((c>>6)&63));out[3]=(char)(0x80u|(c&63));return 4;}
/* Entity decoder consumes exactly one scalar or one recognized reference.
 * Unknown named entities are literal text; malformed numeric scalars reject. */
static inline NOVA_R7_RESULT nova_r7_char(const uint8_t*s,size_t n,uint32_t*c,size_t*used){
    if(!nova_utf8_next(s,n,c,used))return NOVA_R7_UTF8_INVALID;
    if(*c=='&'){
        size_t e=1;while(e<n&&e<16&&s[e]!=';'&&s[e]!='<'&&s[e]!='&'&&s[e]!=' ')e++;
        if(e<n&&s[e]==';'){
            uint32_t v=0;int known=1;
            if(nova_r7_eq(s+1,e-1,"amp"))v='&';else if(nova_r7_eq(s+1,e-1,"lt"))v='<';else if(nova_r7_eq(s+1,e-1,"gt"))v='>';else if(nova_r7_eq(s+1,e-1,"quot"))v='"';else if(nova_r7_eq(s+1,e-1,"apos"))v='\'';else if(nova_r7_eq(s+1,e-1,"nbsp"))v=' ';
            else if(e>1&&s[1]=='#'){size_t i=2;unsigned base=10;if(i<e&&(s[i]=='x'||s[i]=='X')){base=16;i++;}if(i==e)return NOVA_R7_UTF8_INVALID;for(;i<e;i++){int d=base==16?nova_wire_nibble(s[i]):(s[i]>='0'&&s[i]<='9'?(int)(s[i]-'0'):-1);if(d<0||(unsigned)d>=base||v>(0x10ffffu-(unsigned)d)/base)return NOVA_R7_UTF8_INVALID;v=v*base+(unsigned)d;}}
            else known=0;
            if(known){if(!nova_r7_scalar(v)&&!nova_r7_space(v))return NOVA_R7_UTF8_INVALID;*c=v;*used=e+1;}
        }
    }
    if(!nova_r7_scalar(*c)&&!nova_r7_space(*c))return NOVA_R7_UTF8_INVALID;return NOVA_R7_OK;
}
typedef struct {NOVA_R7_PAGE*p;size_t bytes,columns,titlebytes,labelbytes;int pending,title,anchor;uint16_t anchor_index;
#if NOVA_NATIVE_R8
    int paragraph_empty;
    uint32_t h_start,a_start;uint8_t h_kind; /* L28 */
#endif
} NOVA_R7_TEXT;
static inline void nova_r7_break(NOVA_R7_TEXT*t){
    t->pending=0;
#if NOVA_NATIVE_R8
    if(t->p->text_length&&t->p->text[t->p->text_length-1u]!='\n'&&t->p->text_length<NOVA_R7_RAW_MAX)
        t->p->text[t->p->text_length++]='\n';
    t->bytes=0;t->columns=0;
#else
    if(t->p->line_count&&t->bytes){t->bytes=0;t->columns=0;}
#endif
}
static inline NOVA_R7_RESULT nova_r7_linechar(NOVA_R7_TEXT*t,uint32_t c){
    char utf[4];size_t n=nova_r7_encode(c,utf);
#if NOVA_NATIVE_R8
    if(n>NOVA_R7_RAW_MAX-t->p->text_length)return NOVA_R7_LIMIT;
    nova_r7_copy(t->p->text+t->p->text_length,utf,n);t->p->text_length+=(uint32_t)n;
    t->p->text[t->p->text_length]=0;t->bytes+=n;t->columns++;return NOVA_R7_OK;
#else
    if(!t->p->line_count||!t->bytes){if(t->p->line_count>=128)return NOVA_R7_LIMIT;t->p->line_count++;t->bytes=0;t->columns=0;}
    else if(t->columns>=NOVA_R7_COLUMNS||n>96-t->bytes){if(t->p->line_count>=128)return NOVA_R7_LIMIT;t->p->line_count++;t->bytes=0;t->columns=0;}
    char *line=t->p->lines[t->p->line_count-1];nova_r7_copy(line+t->bytes,utf,n);t->bytes+=n;line[t->bytes]=0;t->columns++;return NOVA_R7_OK;
#endif
}
static inline NOVA_R7_RESULT nova_r7_textchar(NOVA_R7_TEXT*t,uint32_t c){
    char utf[4];size_t n=nova_r7_encode(c,utf);
    if(t->title){if(nova_r7_space(c)){if(t->titlebytes&&t->p->title[t->titlebytes-1]!=' '){if(t->titlebytes>=64)return NOVA_R7_LIMIT;t->p->title[t->titlebytes++]=' ';}}else{if(n>64-t->titlebytes)return NOVA_R7_LIMIT;nova_r7_copy(t->p->title+t->titlebytes,utf,n);t->titlebytes+=n;}return NOVA_R7_OK;}
    if(t->anchor){char*label=t->p->links[t->anchor_index].label;if(nova_r7_space(c)){if(t->labelbytes&&label[t->labelbytes-1]!=' '){if(t->labelbytes>=96)return NOVA_R7_LIMIT;label[t->labelbytes++]=' ';}}else{if(n>96-t->labelbytes)return NOVA_R7_LIMIT;nova_r7_copy(label+t->labelbytes,utf,n);t->labelbytes+=n;}}
    if(nova_r7_space(c)){t->pending=t->bytes!=0;return NOVA_R7_OK;}
#if NOVA_NATIVE_R8
    t->paragraph_empty=0;
#endif
    if(t->pending){t->pending=0;
#if NOVA_NATIVE_R8
        NOVA_R7_RESULT r=nova_r7_linechar(t,' ');if(r)return r;
#else
        if(t->columns>=NOVA_R7_COLUMNS||n+1>96-t->bytes){nova_r7_break(t);}else{NOVA_R7_RESULT r=nova_r7_linechar(t,' ');if(r)return r;}
#endif
    }return nova_r7_linechar(t,c);
}
static inline int nova_r7_namechar(uint8_t c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c==':';}
#if NOVA_NATIVE_R8
static inline void nova_r7_span(NOVA_R7_PAGE*p,uint32_t a,uint32_t e,uint8_t kind,uint8_t link){
    if(e>a&&p->span_count<NOVA_R7_SPANS){p->spans[p->span_count].start=a;p->spans[p->span_count].end=e;p->spans[p->span_count].kind=kind;p->spans[p->span_count].link=link;p->span_count++;}
}
#endif
static inline int nova_r7_block(const uint8_t*s,size_t n){
    if(nova_r7_lenient&&(nova_r7_eq(s,n,"h4")||nova_r7_eq(s,n,"h5")||nova_r7_eq(s,n,"h6")||nova_r7_eq(s,n,"ul")||nova_r7_eq(s,n,"ol")||nova_r7_eq(s,n,"table")||
       nova_r7_eq(s,n,"section")||nova_r7_eq(s,n,"article")||nova_r7_eq(s,n,"header")||nova_r7_eq(s,n,"footer")||nova_r7_eq(s,n,"nav")||nova_r7_eq(s,n,"main")||
       nova_r7_eq(s,n,"aside")||nova_r7_eq(s,n,"blockquote")||nova_r7_eq(s,n,"pre")||nova_r7_eq(s,n,"dt")||nova_r7_eq(s,n,"dd")||nova_r7_eq(s,n,"figure")||
       nova_r7_eq(s,n,"form")||nova_r7_eq(s,n,"td")||nova_r7_eq(s,n,"th")))return 1;
    return nova_r7_eq(s,n,"p")||nova_r7_eq(s,n,"div")||nova_r7_eq(s,n,"br")||nova_r7_eq(s,n,"hr")||nova_r7_eq(s,n,"li")||nova_r7_eq(s,n,"tr")||nova_r7_eq(s,n,"h1")||nova_r7_eq(s,n,"h2")||nova_r7_eq(s,n,"h3");}
static inline int nova_r7_void(const uint8_t*s,size_t n){return nova_r7_eq(s,n,"br")||nova_r7_eq(s,n,"hr")||nova_r7_eq(s,n,"img")||nova_r7_eq(s,n,"meta")||nova_r7_eq(s,n,"link")||nova_r7_eq(s,n,"input")||nova_r7_eq(s,n,"wbr")||nova_r7_eq(s,n,"area")||nova_r7_eq(s,n,"base")||nova_r7_eq(s,n,"embed")||nova_r7_eq(s,n,"source")||nova_r7_eq(s,n,"track")||nova_r7_eq(s,n,"col")||nova_r7_eq(s,n,"param");}
/* L27 : mode TOLERANT pour les vrais sites (pages reelles rarement parfaites) :
 * balises non fermees ou mal imbriquees, liens au-dela de 16, attributs
 * inhabituels, page coupee. Le texte reste lu ; rien n'est execute. */
static inline int nova_r7_href_lenient(const uint8_t*s,size_t b,size_t e,char*href){
    size_t k=b;
    while(k<e){
        while(k<e&&(nova_r7_space(s[k])||s[k]=='/'))k++;
        size_t ns=k;while(k<e&&!nova_r7_space(s[k])&&s[k]!='='&&s[k]!='>'&&s[k]!='/')k++;size_t ne=k;
        if(ne==ns){k++;continue;}
        while(k<e&&nova_r7_space(s[k]))k++;
        if(k>=e||s[k]!='=')continue;k++;while(k<e&&nova_r7_space(s[k]))k++;
        uint8_t q=0;if(k<e&&(s[k]=='"'||s[k]=='\''))q=s[k++];size_t vs=k;
        if(q){while(k<e&&s[k]!=q)k++;}else{while(k<e&&!nova_r7_space(s[k]))k++;}
        size_t ve=k;if(q&&k<e)k++;
        if(!nova_r7_eq(s+ns,ne-ns,"href"))continue;
        size_t hn=0;
        {size_t h=vs;while(h<ve&&s[h]!='#')h++;ve=h;} /* ancre #... ignoree */
        for(size_t x=vs;x<ve;){uint32_t c;size_t used;if(nova_r7_char(s+x,ve-x,&c,&used))return 0;char utf[4];size_t z=nova_r7_encode(c,utf);if(z>192-hn)return 0;nova_r7_copy(href+hn,utf,z);hn+=z;x+=used;}
        href[hn]=0;
        /* L28 : lien de resultat DuckDuckGo -> adresse reelle (parametre uddg). */
        const char *ddg="//duckduckgo.com/l/?uddg=";size_t dl=0;while(ddg[dl])dl++;
        if(hn>dl){size_t z=0;while(z<dl&&href[z]==ddg[z])z++;
            if(z==dl){size_t o=0;for(size_t x=dl;x<hn&&href[x]!='&';){
                if(href[x]=='%'&&x+2<hn){int h1=nova_wire_nibble((unsigned char)href[x+1]),h2=nova_wire_nibble((unsigned char)href[x+2]);if(h1<0||h2<0)return 0;href[o++]=(char)(h1*16+h2);x+=3;}
                else href[o++]=href[x++];}
              href[o]=0;hn=o;}}
        return hn>0;
    }
    return 0;
}
static inline NOVA_R7_RESULT nova_r7_html(const uint8_t*s,size_t n,const NOVA_R7_URL*base,NOVA_R7_PAGE*p){
    NOVA_R7_TEXT t;nova_r7_zero(&t,sizeof(t));t.p=p;
    size_t i=0,open_at[32],open_len[32];unsigned depth=0,head=0;int skip=0;
    while(i<n){
        if(skip){size_t end=i;int found=0;for(;end+2<n;end++){if(s[end]=='<'&&s[end+1]=='/'){size_t a=end+2,b=a;while(b<n&&nova_r7_namechar(s[b]))b++;if((skip==1&&nova_r7_eq(s+a,b-a,"script"))||(skip==2&&nova_r7_eq(s+a,b-a,"style"))){i=end;found=1;skip=0;break;}}}if(!found)return NOVA_R7_INVALID;}
        if(s[i]!='<'){uint32_t c;size_t used;NOVA_R7_RESULT r=nova_r7_char(s+i,n-i,&c,&used);if(r)return r;if(!head||t.title){r=nova_r7_textchar(&t,c);if(r)return r;}i+=used;continue;}
        if(n-i>=4&&s[i+1]=='!'&&s[i+2]=='-'&&s[i+3]=='-'){size_t e=i+4;while(e+2<n&&!(s[e]=='-'&&s[e+1]=='-'&&s[e+2]=='>'))e++;if(e+2>=n){if(nova_r7_lenient)break;return NOVA_R7_INVALID;}i=e+3;continue;}
        size_t e=i+1;uint8_t quote=0;for(;e<n;e++){if(e-i>512&&!nova_r7_lenient)return NOVA_R7_LIMIT;if(quote){if(s[e]==quote)quote=0;}else if(s[e]=='\''||s[e]=='"')quote=s[e];else if(s[e]=='>')break;}if(e>=n||quote){if(nova_r7_lenient)break;return NOVA_R7_INVALID;}
        size_t a=i+1;int closing=0;if(a<e&&s[a]=='/'){closing=1;a++;}size_t b=a;while(b<e&&nova_r7_namechar(s[b]))b++;
        if(b==a){if((a<e&&s[a]=='!')||nova_r7_lenient){i=e+1;continue;}return NOVA_R7_INVALID;}
        size_t nn=b-a;int self=e>i+1&&s[e-1]=='/';
        if(!closing&&!self&&!nova_r7_void(s+a,nn)){
            if(depth>=32){if(!nova_r7_lenient)return NOVA_R7_LIMIT;}else{open_at[depth]=a;open_len[depth]=nn;depth++;}
        }else if(closing){
            if(nova_r7_lenient){ /* referme jusqu'a la balise correspondante, sinon ignore */
                for(unsigned d=depth;d>0;d--){if(open_len[d-1]!=nn)continue;size_t z=0;while(z<nn&&nova_r7_lower(s[open_at[d-1]+z])==nova_r7_lower(s[a+z]))z++;if(z==nn){depth=d-1;break;}}
            }else{
            if(!depth||open_len[depth-1]!=nn)return NOVA_R7_INVALID;
            for(size_t z=0;z<nn;z++)if(nova_r7_lower(s[open_at[depth-1]+z])!=nova_r7_lower(s[a+z]))return NOVA_R7_INVALID;depth--;
            }
        }
        if(nova_r7_eq(s+a,nn,"head")){if(closing){head=0;nova_r7_break(&t);}else head=1;}
        if(nova_r7_block(s+a,nn)){
#if NOVA_NATIVE_R8
            /* Adjacent open/close block tags share a paragraph boundary;
             * explicit BR and empty P each request their own blank line. */
            if(nova_r7_eq(s+a,nn,"br")||(closing&&nova_r7_eq(s+a,nn,"p")&&t.paragraph_empty)){
                NOVA_R7_RESULT broken=nova_r7_linechar(&t,'\n');if(broken)return broken;t.pending=0;t.bytes=0;t.columns=0;
            }else nova_r7_break(&t);
            if(nova_r7_eq(s+a,nn,"p"))t.paragraph_empty=!closing;
#else
            nova_r7_break(&t);
#endif
        }
#if NOVA_NATIVE_R8
        if(nn==2&&(s[a]=='h'||s[a]=='H')&&s[a+1]>='1'&&s[a+1]<='6'&&!head){
            uint8_t hk=(uint8_t)(s[a+1]-'0');if(hk>3)hk=3;
            if(!closing){t.h_kind=hk;t.h_start=p->text_length;}
            else if(t.h_kind){nova_r7_span(p,t.h_start,p->text_length,t.h_kind,0);t.h_kind=0;}
        }
        if(!closing&&nova_r7_lenient&&nova_r7_eq(s+a,nn,"li")&&!head){NOVA_R7_RESULT bl=nova_r7_textchar(&t,0x2022u);if(bl)return bl;bl=nova_r7_textchar(&t,' ');if(bl)return bl;}
#endif
        if(nova_r7_eq(s+a,nn,"title")){if(closing){t.title=0;while(t.titlebytes&&p->title[t.titlebytes-1]==' ')p->title[--t.titlebytes]=0;}else{if(t.title||t.titlebytes){if(!nova_r7_lenient)return NOVA_R7_INVALID;}else t.title=1;}}
        if(nova_r7_eq(s+a,nn,"a")){
            if(closing){if(t.anchor){
#if NOVA_NATIVE_R8
                nova_r7_span(p,t.a_start,p->text_length,NOVA_R7_SPAN_LINK,(uint8_t)t.anchor_index);
#endif
                char*label=p->links[t.anchor_index].label;while(t.labelbytes&&label[t.labelbytes-1]==' ')label[--t.labelbytes]=0;t.anchor=0;}}
            else{
                if(t.anchor){if(!nova_r7_lenient)return NOVA_R7_INVALID;
#if NOVA_NATIVE_R8
                nova_r7_span(p,t.a_start,p->text_length,NOVA_R7_SPAN_LINK,(uint8_t)t.anchor_index);
#endif
                char*label=p->links[t.anchor_index].label;while(t.labelbytes&&label[t.labelbytes-1]==' ')label[--t.labelbytes]=0;t.anchor=0;}
                char href[193];size_t hn=0;int has=0;size_t k=b;if(nova_r7_lenient){has=nova_r7_href_lenient(s,b,e,href);k=e;}
                while(k<e){while(k<e&&nova_r7_space(s[k]))k++;if(k>=e||s[k]=='/')break;size_t ns=k;while(k<e&&nova_r7_namechar(s[k]))k++;if(k==ns)return NOVA_R7_INVALID;size_t ne=k;while(k<e&&nova_r7_space(s[k]))k++;if(k>=e||s[k]!='=')continue;k++;while(k<e&&nova_r7_space(s[k]))k++;uint8_t q=0;if(k<e&&(s[k]=='"'||s[k]=='\''))q=s[k++];size_t vs=k;if(q){while(k<e&&s[k]!=q)k++;if(k>=e)return NOVA_R7_INVALID;}else{while(k<e&&!nova_r7_space(s[k]))k++;}size_t ve=k;if(q)k++;
                    if(nova_r7_eq(s+ns,ne-ns,"href")){if(has)return NOVA_R7_INVALID;has=1;for(size_t x=vs;x<ve;){uint32_t c;size_t used;NOVA_R7_RESULT r=nova_r7_char(s+x,ve-x,&c,&used);if(r)return r;char utf[4];size_t z=nova_r7_encode(c,utf);if(z>192-hn)return NOVA_R7_LIMIT;nova_r7_copy(href+hn,utf,z);hn+=z;x+=used;}href[hn]=0;}
                }
                if(has){NOVA_R7_URL u;NOVA_R7_RESULT r=nova_r7_url_resolve(base,href,&u);if(r){p->unsupported_links++;}else{if(p->link_count>=(nova_r7_lenient?NOVA_R7_LINKS_BIG:16u)){if(!nova_r7_lenient)return NOVA_R7_LIMIT;p->unsupported_links++;}else{t.anchor=1;t.anchor_index=p->link_count++;t.labelbytes=0;
#if NOVA_NATIVE_R8
                    t.a_start=p->text_length;
#endif
                    nova_r7_copy(p->links[t.anchor_index].url,u.canonical,nova_r7_len(u.canonical,193)+1);}}}
            }
        }
        if(!closing&&(nova_r7_eq(s+a,nn,"script")||nova_r7_eq(s+a,nn,"style"))){skip=nova_r7_eq(s+a,nn,"script")?1:2;}
        i=e+1;
    }
    if(!nova_r7_lenient&&(depth||t.title||skip||t.anchor))return NOVA_R7_INVALID;return NOVA_R7_OK;
}

static inline NOVA_R7_RESULT nova_r7_headerline(const uint8_t*s,size_t n,size_t*pos,size_t*start,size_t*len){
    *start=*pos;while(*pos<n&&s[*pos]!='\r'){if(s[*pos]=='\n'||s[*pos]==0||(s[*pos]<32&&s[*pos]!='\t')||(s[*pos]>126&&!nova_r7_lenient))return NOVA_R7_INVALID;(*pos)++;if(*pos-*start>(nova_r7_lenient?8192u:512u))return NOVA_R7_LIMIT;}
    if(*pos>=n||n-*pos<2)return NOVA_R7_TRUNCATED;if(s[*pos+1]!='\n')return NOVA_R7_INVALID;*len=*pos-*start;*pos+=2;if(*pos>(nova_r7_lenient?24576u:4096u))return NOVA_R7_LIMIT;return NOVA_R7_OK;
}
static inline int nova_r7_token(uint8_t c){return nova_r7_namechar(c)||c=='!'||c=='#'||c=='$'||c=='%'||c=='&'||c=='\''||c=='*'||c=='+'||c=='.'||c=='^'||c=='_'||c=='`'||c=='|'||c=='~';}
static inline NOVA_R7_RESULT nova_r7_type(const uint8_t*s,size_t n,int*html){
    size_t i=0;while(i<n&&s[i]!=';'&&s[i]!=' '&&s[i]!='\t')i++;
    if(nova_r7_eq(s,i,"text/html"))*html=1;else if(nova_r7_eq(s,i,"text/plain"))*html=0;else return NOVA_R7_HTTP_UNSUPPORTED;
    while(i<n&&(s[i]==' '||s[i]=='\t'))i++;if(i==n)return NOVA_R7_OK;if(s[i++]!=';')return NOVA_R7_HTTP_UNSUPPORTED;
    while(i<n&&(s[i]==' '||s[i]=='\t'))i++;size_t a=i;while(i<n&&nova_r7_namechar(s[i]))i++;if(!nova_r7_eq(s+a,i-a,"charset"))return NOVA_R7_HTTP_UNSUPPORTED;
    while(i<n&&(s[i]==' '||s[i]=='\t'))i++;if(i>=n||s[i++]!='=')return NOVA_R7_HTTP_UNSUPPORTED;while(i<n&&(s[i]==' '||s[i]=='\t'))i++;uint8_t q=0;if(i<n&&(s[i]=='"'||s[i]=='\''))q=s[i++];a=i;if(q){while(i<n&&s[i]!=q)i++;}else while(i<n&&s[i]!=' '&&s[i]!='\t')i++;
    if(!nova_r7_eq(s+a,i-a,"utf-8"))return NOVA_R7_HTTP_UNSUPPORTED;if(q){if(i>=n||s[i++]!=q)return NOVA_R7_HTTP_UNSUPPORTED;}while(i<n&&(s[i]==' '||s[i]=='\t'))i++;return i==n?NOVA_R7_OK:NOVA_R7_HTTP_UNSUPPORTED;
}
static inline NOVA_R7_RESULT nova_r7_response_bound(const uint8_t*s,size_t n,const NOVA_R7_URL*base,NOVA_R7_PAGE*out,int end_of_stream){
    if(!s||!base||!out)return NOVA_R7_INVALID;if(n>NOVA_R7_RAW_MAX)return NOVA_R7_LIMIT;
    NOVA_R7_URL checked;NOVA_R7_RESULT r=nova_r7_valid_url(base,&checked);if(r)return r;
    size_t pos=0,start,len;r=nova_r7_headerline(s,n,&pos,&start,&len);if(r)return r;
    if(len<12||!((nova_r7_eq(s,8,"http/1.0"))||(nova_r7_eq(s,8,"http/1.1")))||s[8]!=' '||s[9]<'1'||s[9]>'5'||s[10]<'0'||s[10]>'9'||s[11]<'0'||s[11]>'9'||(len>12&&s[12]!=' '))return NOVA_R7_INVALID;
    uint16_t status=(uint16_t)((s[9]-'0')*100+(s[10]-'0')*10+s[11]-'0');if(status<200)return NOVA_R7_HTTP_UNSUPPORTED;
    int has_length=0,has_type=0,html=0;size_t content_length=0;unsigned fields=0;
    for(;;){r=nova_r7_headerline(s,n,&pos,&start,&len);if(r)return r;if(!len)break;if(++fields>(nova_r7_lenient?160u:32u))return NOVA_R7_LIMIT;
        size_t colon=0;while(colon<len&&s[start+colon]!=':'){if(!nova_r7_token(s[start+colon]))return NOVA_R7_INVALID;colon++;}if(!colon||colon==len)return NOVA_R7_INVALID;
        size_t a=start+colon+1,end=start+len;while(a<end&&(s[a]==' '||s[a]=='\t'))a++;while(end>a&&(s[end-1]==' '||s[end-1]=='\t'))end--;
        if(nova_r7_eq(s+start,colon,"transfer-encoding"))return NOVA_R7_HTTP_UNSUPPORTED;
        if(nova_r7_eq(s+start,colon,"content-encoding")&&!nova_r7_eq(s+a,end-a,"identity"))return NOVA_R7_HTTP_UNSUPPORTED;
        if(nova_r7_eq(s+start,colon,"content-length")){if(has_length||a==end)return NOVA_R7_INVALID;has_length=1;uint32_t value=0;for(size_t j=a;j<end;j++){if(s[j]<'0'||s[j]>'9'||value>(UINT32_MAX-(s[j]-'0'))/10u)return NOVA_R7_INVALID;value=value*10u+(s[j]-'0');}content_length=value;}
        if(nova_r7_eq(s+start,colon,"content-type")){if(has_type)return NOVA_R7_INVALID;has_type=1;r=nova_r7_type(s+a,end-a,&html);if(r)return r;}
    }
    if(!has_type)return NOVA_R7_HTTP_UNSUPPORTED;
    /* An open TCP stream is complete only with an exact validated length.
     * Close-delimited responses remain legal after a real peer EOF/FIN. */
    if(!has_length&&!end_of_stream)return NOVA_R7_TRUNCATED;
    if(has_length){if(content_length>n-pos)return NOVA_R7_TRUNCATED;if(content_length<n-pos)return NOVA_R7_INVALID;}
    /* Validate ALL body bytes, including ignored HTML, before rendering. */
    for(size_t at=pos;at<n;){uint32_t c;size_t used;if(!nova_utf8_next(s+at,n-at,&c,&used)||(!nova_r7_scalar(c)&&!nova_r7_space(c)))return NOVA_R7_UTF8_INVALID;at+=used;}
    static NOVA_R7_PAGE stage;nova_r7_zero(&stage,sizeof(stage));stage.statuscode=status;
    if(html){r=nova_r7_html(s+pos,n-pos,&checked,&stage);if(r)return r;}
    else{
#if NOVA_NATIVE_R8
        stage.text_length=(uint32_t)(n-pos);nova_r7_copy(stage.text,s+pos,n-pos);stage.text[n-pos]=0;
#else
        NOVA_R7_TEXT t;nova_r7_zero(&t,sizeof(t));t.p=&stage;for(size_t at=pos;at<n;){uint32_t c;size_t used;if(!nova_utf8_next(s+at,n-at,&c,&used))return NOVA_R7_UTF8_INVALID;if(c=='\r'||c=='\n'){nova_r7_break(&t);}else{r=nova_r7_textchar(&t,c);if(r)return r;}at+=used;}
#endif
    }
#if NOVA_NATIVE_R8
    /* Check the narrowest supported reflow before publishing. A page accepted
     * here remains complete at every font size, never silently capped at 256. */
    uint32_t rows=0;
    /* L28 : en mode tolerant, la mise en page du navigateur L28 n'a pas cette limite. */
    if(!nova_r7_lenient&&nova_r8_text_walk((const uint8_t *)stage.text,stage.text_length,16u,256u,0,0,&rows)!=NOVA_R8_LAYOUT_OK)return NOVA_R7_LIMIT;
    stage.line_count=(uint16_t)rows;
#endif
    nova_r7_copy(out,&stage,sizeof(stage));return NOVA_R7_OK;
}
static inline NOVA_R7_RESULT nova_r7_response(const uint8_t*s,size_t n,const NOVA_R7_URL*base,NOVA_R7_PAGE*out){
    return nova_r7_response_bound(s,n,base,out,1);
}
static inline NOVA_R7_RESULT nova_r7_response_open(const uint8_t*s,size_t n,const NOVA_R7_URL*base,NOVA_R7_PAGE*out){
    return nova_r7_response_bound(s,n,base,out,0);
}
#endif


