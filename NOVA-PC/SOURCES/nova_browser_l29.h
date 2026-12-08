#ifndef NOVA_BROWSER_L29_H
#define NOVA_BROWSER_L29_H
/* MJOS NOVA - L29 : NOVA WEB, navigateur au rendu "normal" (code MJ Technology).
 * Police lisse (Inter, OFL), theme clair comme les navigateurs courants :
 * barre d'outils grise, adresse dans une pastille blanche, page BLANCHE,
 * texte noir, liens bleus soulignes et cliquables, titres en gras.
 * Accueil : embleme MJ NOVA et grande barre de recherche AU MILIEU.
 * Chargement (DNS, HTTP, HTTPS) : celui de L26/L27. */
#include "nova_font_l29.h"

enum { L28_BACK=400, L28_FWD, L28_RELOAD, L28_HOME, L28_ADDR, L28_SEARCH, L28_GO, L28_KBD,
       L28_STAR, L28_SCROLLBAR, L28_PGUP, L28_PGDN, L28_TILE=420, L28_LINK=500, L28_END=700 };

/* Couleurs (theme clair) */
#define NW_TITLE   0x15375a
#define NW_TOOL    0xf1f3f4
#define NW_LINE    0xdadce0
#define NW_PAGE    0xffffff
#define NW_TEXT    0x202124
#define NW_GREY    0x5f6368
#define NW_LIGHT   0x9aa0a6
#define NW_LINK    0x1a0dab
#define NW_BLUE    0x1a73e8
#define NW_GREEN   0x188038
#define NW_NAVY    0x0b2a4a
#define NW_CYAN    0x00a8c6

typedef struct { int x,y; uint32_t off; uint16_t len,w; uint8_t face,kind,link; } NOVA_L28_FRAG;
#define NOVA_L28_FRAGS 16384
static NOVA_L28_FRAG nova_l28_frag[NOVA_L28_FRAGS];
static const NOVA_NF_FACE *nova_l28_facetab[8];
static int nova_l28_frags,nova_l28_doc_h,nova_l28_lay_page=-1,nova_l28_lay_w=-1,nova_l28_lay_base=-1;
static int nova_l28_fresh;
static int nova_l28_scroll,nova_l28_home=1,nova_l28_seen_page=-1,nova_l28_secure,nova_l28_click_y,nova_l28_track_y,nova_l28_track_h=1,nova_l28_view_h=1;

static const struct { const char *label,*url; char letter; uint32_t color; } nova_l28_tiles[]={
    {"Wikipédia","fr.wikipedia.org",'W',0x3367d6},
    {"CNN Lite","lite.cnn.com",'C',0xd93025},
    {"NPR Texte","text.npr.org",'N',0x188038},
    {"CERN","info.cern.ch",'E',0x8430ce},
};
#define NOVA_L28_TILES 4

/* ---------- geometrie ---------- */
typedef struct { int wx,wy,ww,wh, ty,th, bx,by, ax,aw, cx,cy,cw,ch, sx, stat_y; } NOVA_L28_GEO;
static NOVA_L28_GEO nova_l28_geo(const NOVA_FRAMEBUFFER *f){
    NOVA_L28_GEO g;window_rect(f,&g.wx,&g.wy,&g.ww,&g.wh);
    g.ty=g.wy+49;g.th=48;                       /* barre d'outils */
    g.by=g.ty+6;g.bx=g.wx+14;
    g.ax=g.bx+4*40+8;g.aw=g.wx+g.ww-14-2*40-8-g.ax;
    g.cx=g.wx+3;g.cy=g.ty+g.th+1;g.cw=g.ww-6-12;g.ch=g.wy+g.wh-26-g.cy;
    g.sx=g.cx+g.cw;g.stat_y=g.wy+g.wh-26;
    return g;
}
static int nova_l28_body_px(int mode){return mode==DISPLAY_XL?21:mode==DISPLAY_NORMAL?14:16;}

/* ---------- styles ---------- */
static void nova_l28_style(uint32_t off,uint8_t *kind,uint8_t *link){
    *kind=0;*link=0;
    for(unsigned i=0;i<nova_r7_page.span_count;i++){
        if(off<nova_r7_page.spans[i].start||off>=nova_r7_page.spans[i].end)continue;
        uint8_t k=nova_r7_page.spans[i].kind;
        if(k==NOVA_R7_SPAN_LINK){*kind=k;*link=nova_r7_page.spans[i].link;return;}
        if(!*kind||k<*kind)*kind=k;
    }
}
static int nova_l28_face_index(uint8_t kind){return kind==NOVA_R7_SPAN_H1?1:kind==NOVA_R7_SPAN_H2?2:kind==NOVA_R7_SPAN_H3?3:0;}
static void nova_l28_faces(int body){
    nova_l28_facetab[0]=nova_nf_face(body,0);
    nova_l28_facetab[1]=nova_nf_face(body*2-2,1);
    nova_l28_facetab[2]=nova_nf_face(body*3/2,1);
    nova_l28_facetab[3]=nova_nf_face(body+3,1);
}
static uint32_t nova_l28_kind_color(uint8_t kind){return kind==NOVA_R7_SPAN_LINK?NW_LINK:NW_TEXT;}

/* ---------- mise en page (cache par page, largeur, taille) ---------- */
static int nova_l28_line_start,nova_l28_line_h,nova_l28_line_asc,nova_l28_y;
static void nova_l28_close_line(void){
    if(!nova_l28_line_h){nova_l28_line_h=nova_nf_line(nova_l28_facetab[0]);nova_l28_line_asc=nova_l28_facetab[0]->ascent;}
    for(int i=nova_l28_line_start;i<nova_l28_frags;i++)
        nova_l28_frag[i].y=nova_l28_y+nova_l28_line_asc-nova_l28_facetab[nova_l28_frag[i].face]->ascent;
    nova_l28_y+=nova_l28_line_h;nova_l28_line_start=nova_l28_frags;nova_l28_line_h=0;nova_l28_line_asc=0;
}
static void nova_l28_layout(int width,int body){
    nova_l28_faces(body);
    nova_l28_frags=0;nova_l28_line_start=0;nova_l28_line_h=0;nova_l28_line_asc=0;nova_l28_y=8;
    const uint8_t *t=(const uint8_t *)nova_r7_page.text;uint32_t n=nova_r7_page.text_length;
    int x=0,space=0,blank=0;uint32_t pos=0;int para=body/2;
    while(pos<n){
        uint8_t c=t[pos];
        if(c=='\n'){
            if(x>0||nova_l28_line_h){nova_l28_close_line();nova_l28_y+=para;blank=0;}
            else if(!blank){nova_l28_y+=para;blank=1;}
            x=0;space=0;pos++;continue;
        }
        if(c==' '||c=='\t'||c=='\r'){space=1;pos++;continue;}
        uint32_t start=pos;while(pos<n&&t[pos]!=' '&&t[pos]!='\n'&&t[pos]!='\t'&&t[pos]!='\r')pos++;
        uint8_t kind,link;nova_l28_style(start,&kind,&link);
        int fi=nova_l28_face_index(kind);const NOVA_NF_FACE *face=nova_l28_facetab[fi];
        int gap=(space&&x>0)?(nova_nf_glyph(face,' ')->adv64>>6):0;
        uint32_t w0=start;
        while(w0<pos){
            int ww=(nova_nf_width64(face,t+w0,pos-w0)+63)>>6;
            if(x>0&&x+gap+ww>width){nova_l28_close_line();x=0;gap=0;}
            uint32_t end=pos;
            if(ww>width-x){ /* mot trop long : couper */
                int acc=0;uint32_t o=w0;
                while(o<pos){uint32_t cp;size_t used;if(!nova_utf8_next(t+o,pos-o,&cp,&used)){o++;continue;}
                    const NOVA_NF_GLYPH *g=nova_nf_glyph(face,cp);if(!g)g=nova_nf_glyph(face,'?');
                    if(((acc+g->adv64)>>6)>width-x&&o>w0)break;acc+=g->adv64;o+=(uint32_t)used;}
                end=o;ww=(acc+63)>>6;
            }
            if(nova_l28_frags>=NOVA_L28_FRAGS)goto done;
            NOVA_L28_FRAG *fr=&nova_l28_frag[nova_l28_frags++];
            fr->x=x+gap;fr->y=nova_l28_y;fr->off=w0;fr->len=(uint16_t)(end-w0>65535u?65535u:end-w0);fr->w=(uint16_t)ww;
            fr->face=(uint8_t)fi;fr->kind=kind;fr->link=link;
            x+=gap+ww;
            if(nova_nf_line(face)>nova_l28_line_h)nova_l28_line_h=nova_nf_line(face);
            if(face->ascent>nova_l28_line_asc)nova_l28_line_asc=face->ascent;
            w0=end;space=0;blank=0;gap=0;
            if(w0<pos){nova_l28_close_line();x=0;}
        }
    }
    if(x>0||nova_l28_line_h)nova_l28_close_line();
done:
    nova_l28_doc_h=nova_l28_y+24;
}
static int nova_l28_text_w(const NOVA_L28_GEO *g){int w=g->cw-48;if(w>900)w=900;return w;}
static int nova_l28_text_x(const NOVA_L28_GEO *g){int w=nova_l28_text_w(g);return g->cx+(g->cw-w)/2;}
static void nova_l28_ensure_layout(const NOVA_L28_GEO *g,int body){
    int w=nova_l28_text_w(g);
    if(nova_l28_lay_page==web_state.page_id&&nova_l28_lay_w==w&&nova_l28_lay_base==body)return;
    nova_l28_layout(w,body);nova_l28_lay_page=web_state.page_id;nova_l28_lay_w=w;nova_l28_lay_base=body;
}
static void nova_l28_clamp_scroll(void){
    int max=nova_l28_doc_h-nova_l28_view_h;if(max<0)max=0;
    if(nova_l28_scroll>max)nova_l28_scroll=max;if(nova_l28_scroll<0)nova_l28_scroll=0;
}

/* ---------- icones ---------- */
static void nova_l28_icon(const NOVA_FRAMEBUFFER *f,int x,int y,int icon,int enabled,uint32_t bg){
    uint32_t c=enabled?NW_GREY:0xbdc1c6;float cx=(float)x+18,cy=(float)y+18;
    if(icon==0||icon==1){float d=icon==0?-1.f:1.f;
        nova_aa_line(f,cx-7*d,cy,cx+7*d,cy,2.2f,c,bg);nova_aa_line(f,cx+7*d,cy,cx+1*d,cy-6,2.2f,c,bg);nova_aa_line(f,cx+7*d,cy,cx+1*d,cy+6,2.2f,c,bg);}
    else if(icon==2){nova_aa_ring(f,cx,cy,7.5f,2.2f,c,bg);fill(f,(int)cx+1,(int)cy-10,9,9,bg);
        nova_aa_line(f,cx+2,cy-8,cx+8,cy-8,2.0f,c,bg);nova_aa_line(f,cx+8,cy-8,cx+8,cy-2,2.0f,c,bg);}
    else if(icon==3){nova_aa_line(f,cx-8,cy-1,cx,cy-8,2.2f,c,bg);nova_aa_line(f,cx,cy-8,cx+8,cy-1,2.2f,c,bg);
        nova_aa_line(f,cx-5,cy-2,cx-5,cy+7,2.2f,c,bg);nova_aa_line(f,cx+5,cy-2,cx+5,cy+7,2.2f,c,bg);nova_aa_line(f,cx-5,cy+7,cx+5,cy+7,2.2f,c,bg);}
    else if(icon==4){nova_nf_center(f,x,y,36,36,(enabled&&nova_r7_favorite[0])?"\xe2\x98\x85":"\xe2\x98\x86",21,0,(enabled&&nova_r7_favorite[0])?0xf9ab00:c,bg);}
    else if(icon==5){nova_aa_round(f,(int)cx-10,(int)cy-7,20,14,3,c,bg);nova_aa_round(f,(int)cx-8,(int)cy-5,16,10,2,bg,c);
        for(int r=0;r<2;r++)for(int k=0;k<4;k++)fill(f,(int)cx-7+k*4,(int)cy-4+r*3,2,2,c);fill(f,(int)cx-5,(int)cy+2,10,2,c);}
}
static void nova_l28_lock(const NOVA_FRAMEBUFFER *f,int x,int y,uint32_t c,uint32_t bg){
    nova_aa_ring(f,(float)x+6,(float)y+6,4.5f,1.8f,c,bg);fill(f,x,y+6,13,1,bg);
    nova_aa_round(f,x,y+6,13,10,2,c,bg);
}
static void nova_l28_magnifier(const NOVA_FRAMEBUFFER *f,int x,int y,uint32_t c,uint32_t bg){
    nova_aa_ring(f,(float)x+8,(float)y+8,7,2.2f,c,bg);nova_aa_line(f,(float)x+13,(float)y+13,(float)x+19,(float)y+19,2.6f,c,bg);
}

/* ---------- barre de titre et barre d'outils ---------- */
static void nova_l28_titlebar(const NOVA_FRAMEBUFFER *f,const NOVA_L28_GEO *g){
    fill(f,g->wx+12,g->wy+8,g->ww-70,34,NW_TITLE);
    char t[110];int p=0;
    if(!nova_l28_home&&web_state.loaded&&web_state.title[0]){
        for(int i=0;web_state.title[i]&&p<80;i++)t[p++]=web_state.title[i];
        const char *s=" - NOVA WEB";for(int i=0;s[i];i++)t[p++]=s[i];
    }else{const char *s="NOVA WEB";for(int i=0;s[i];i++)t[p++]=s[i];}
    t[p]=0;
    nova_nf_text(f,g->wx+18,g->wy+15,g->ww-90,t,16,1,0xeafaff,NW_TITLE);
    /* bouton fermer adouci (meme zone de clic que le systeme) */
    fill(f,g->wx+g->ww-50,g->wy+5,38,36,NW_TITLE);
    nova_aa_round(f,g->wx+g->ww-46,g->wy+8,32,30,8,0x24527c,NW_TITLE);
    float qx=(float)(g->wx+g->ww-30),qy=(float)(g->wy+23);
    nova_aa_line(f,qx-6,qy-6,qx+6,qy+6,2.2f,0xeafaff,0x24527c);nova_aa_line(f,qx+6,qy-6,qx-6,qy+6,2.2f,0xeafaff,0x24527c);
}
static void nova_l28_toolbar(const NOVA_FRAMEBUFFER *f,const NOVA_L28_GEO *g){
    fill(f,g->wx+3,g->ty,g->ww-6,g->th,NW_TOOL);fill(f,g->wx+3,g->ty+g->th,g->ww-6,1,NW_LINE);
    nova_l28_icon(f,g->bx,g->by,0,nova_r7_history_position>0,NW_TOOL);
    nova_l28_icon(f,g->bx+40,g->by,1,nova_r7_history_position+1<nova_r7_history_count,NW_TOOL);
    nova_l28_icon(f,g->bx+80,g->by,2,web_state.loaded,NW_TOOL);
    nova_l28_icon(f,g->bx+120,g->by,3,1,NW_TOOL);
    int focus_top=web_state.focus&&!nova_l28_home;
    if(focus_top)nova_aa_frame(f,g->ax,g->by,g->aw,36,18,2,NW_BLUE,NW_PAGE,NW_TOOL);
    else nova_aa_round(f,g->ax,g->by,g->aw,36,18,NW_PAGE,NW_TOOL);
    int tx=g->ax+16;
    if(!nova_l28_home&&web_state.loaded&&!focus_top){
        if(nova_l28_secure){nova_l28_lock(f,g->ax+14,g->by+9,NW_GREEN,NW_PAGE);tx+=22;}
        else{nova_nf_text(f,g->ax+12,g->by+9,90,"Non sécurisé",13,0,NW_GREY,NW_PAGE);tx+=100;}
    }
    int maxw=g->ax+g->aw-14-tx;const NOVA_NF_FACE *face=nova_nf_face(16,0);
    const char *shown;int len;
    if(focus_top){shown=web_state.address;len=web_state.address_len;}
    else if(!nova_l28_home&&web_state.loaded){shown=web_state.final_url;len=(int)nova_r7_len(shown,sizeof(web_state.final_url));}
    else{shown="";len=0;}
    if(len){
        int start=0;
        if(focus_top)while(start<len&&((nova_nf_width64(face,(const uint8_t *)shown+start,(size_t)(len-start))+63)>>6)>maxw-4)start++;
        int w=nova_nf_draw(f,face,tx,g->by+8,maxw,(const uint8_t *)shown+start,(size_t)(len-start),NW_TEXT,NW_PAGE);
        if(focus_top&&((nova_usb_now_ms(0)/530u)&1u)==0)fill(f,tx+w+1,g->by+8,2,20,NW_BLUE);
    }else{
        nova_nf_text(f,tx,g->by+9,maxw,nova_l28_home?"Rechercher ou saisir une adresse":"Adresse ou recherche",15,0,NW_LIGHT,NW_PAGE);
        if(focus_top&&((nova_usb_now_ms(0)/530u)&1u)==0)fill(f,tx-3,g->by+8,2,20,NW_BLUE);
    }
    nova_l28_icon(f,g->wx+g->ww-14-80,g->by,4,web_state.loaded&&!nova_l28_home,NW_TOOL);
    if(nova_r7_keyboard)nova_aa_round(f,g->wx+g->ww-14-40,g->by,36,36,18,0xd2e3fc,NW_TOOL);
    nova_l28_icon(f,g->wx+g->ww-14-40,g->by,5,1,nova_r7_keyboard?0xd2e3fc:NW_TOOL);
    if(web_state.loading){
        int w=g->ww-6,seg=w/3,pos=(int)((nova_usb_now_ms(0)/3u)%(uint64_t)(w+seg))-seg;
        int a=pos<0?0:pos,b=pos+seg>w?w:pos+seg;if(b>a)fill(f,g->wx+3+a,g->ty+g->th-2,b-a,3,NW_BLUE);
    }
}

/* ---------- page d'accueil ---------- */
typedef struct { int sx,sy,sw,sh, tx,ty,tw,th,tgap, ly; } NOVA_L28_HOME;
static NOVA_L28_HOME nova_l28_home_geo(const NOVA_L28_GEO *g){
    NOVA_L28_HOME h;
    h.sw=g->cw-60;if(h.sw>640)h.sw=640;h.sh=50;
    h.sx=g->cx+(g->cw-h.sw)/2;h.sy=g->cy+g->ch/2-h.sh/2+10;
    h.tgap=18;h.tw=96;h.th=96;
    int total=4*h.tw+3*h.tgap;h.tx=g->cx+(g->cw-total)/2;h.ty=h.sy+h.sh+34;
    if(h.ty+h.th>g->cy+g->ch-4)h.ty=g->cy+g->ch-4-h.th;
    h.ly=h.sy-100;if(h.ly<g->cy+6)h.ly=g->cy+6;
    return h;
}
static void nova_l28_draw_home(const NOVA_FRAMEBUFFER *f,const NOVA_L28_GEO *g){
    fill(f,g->cx,g->cy,g->cw+12,g->ch,NW_PAGE);
    NOVA_L28_HOME h=nova_l28_home_geo(g);
    /* embleme : disque MJ + NOVA */
    const NOVA_NF_FACE *big=nova_nf_face(52,1);int word=nova_nf_width(big,"NOVA");
    int group=64+16+word,gx=g->cx+(g->cw-group)/2,ecy=h.ly+34;
    nova_aa_disk(f,(float)gx+32,(float)ecy,32,NW_NAVY,NW_PAGE);
    nova_aa_ring(f,(float)gx+32,(float)ecy,29,2,NW_CYAN,NW_NAVY);
    nova_nf_center(f,gx,ecy-32,64,64,"MJ",25,1,0xffffff,NW_NAVY);
    nova_nf_text(f,gx+80,ecy-big->ascent/2-big->descent-6+4,word+8,"NOVA",52,1,NW_NAVY,NW_PAGE);
    /* barre de recherche au milieu */
    int focus=web_state.focus&&nova_l28_home;
    nova_aa_round(f,h.sx-1,h.sy+1,h.sw+2,h.sh+2,(h.sh+2)/2,0xe8eaed,NW_PAGE);
    if(focus)nova_aa_frame(f,h.sx,h.sy,h.sw,h.sh,h.sh/2,2,NW_BLUE,NW_PAGE,NW_PAGE);
    else nova_aa_frame(f,h.sx,h.sy,h.sw,h.sh,h.sh/2,1,0xdfe1e5,NW_PAGE,NW_PAGE);
    nova_l28_magnifier(f,h.sx+18,h.sy+14,NW_LIGHT,NW_PAGE);
    int bw=118,tx=h.sx+52,maxw=h.sw-52-bw-18;const NOVA_NF_FACE *face=nova_nf_face(16,0);
    if(nova_l28_home&&web_state.address_len){
        int start=0,len=web_state.address_len;
        while(start<len&&((nova_nf_width64(face,(const uint8_t *)web_state.address+start,(size_t)(len-start))+63)>>6)>maxw-4)start++;
        int w=nova_nf_draw(f,face,tx,h.sy+15,maxw,(const uint8_t *)web_state.address+start,(size_t)(len-start),NW_TEXT,NW_PAGE);
        if(focus&&((nova_usb_now_ms(0)/530u)&1u)==0)fill(f,tx+w+1,h.sy+14,2,22,NW_BLUE);
    }else{
        nova_nf_text(f,tx,h.sy+15,maxw,"Rechercher sur le Web ou saisir une adresse",16,0,0x70757a,NW_PAGE);
        if(focus&&((nova_usb_now_ms(0)/530u)&1u)==0)fill(f,tx-3,h.sy+14,2,22,NW_BLUE);
    }
    nova_aa_round(f,h.sx+h.sw-bw-7,h.sy+7,bw,h.sh-14,(h.sh-14)/2,NW_BLUE,NW_PAGE);
    nova_nf_center(f,h.sx+h.sw-bw-7,h.sy+7,bw,h.sh-14,"Rechercher",15,1,0xffffff,NW_BLUE);
    /* raccourcis */
    for(int i=0;i<NOVA_L28_TILES;i++){
        int x=h.tx+i*(h.tw+h.tgap);
        nova_aa_disk(f,(float)x+h.tw/2,(float)h.ty+30,26,NW_TOOL,NW_PAGE);
        char l[2]={nova_l28_tiles[i].letter,0};
        nova_nf_center(f,x+h.tw/2-26,h.ty+4,52,52,l,21,1,nova_l28_tiles[i].color,NW_TOOL);
        nova_nf_center(f,x,h.ty+62,h.tw,22,nova_l28_tiles[i].label,13,0,NW_TEXT,NW_PAGE);
    }
    const char *msg=web_state.loading?"Chargement en cours...":web_state.status;
    if(msg[0]){const NOVA_NF_FACE *mf=nova_nf_face(14,0);int mw=nova_nf_width(mf,msg);if(mw>h.sw)mw=h.sw;
        nova_nf_text(f,g->cx+(g->cw-mw)/2,h.sy+h.sh+9,h.sw,msg,14,0,web_state.loading?NW_BLUE:0xc5221f,NW_PAGE);}
}

/* ---------- page web ---------- */
static void nova_l28_draw_page(const NOVA_FRAMEBUFFER *f,const NOVA_L28_GEO *g,int body){
    fill(f,g->cx,g->cy,g->cw,g->ch,NW_PAGE);
    nova_l28_view_h=g->ch;nova_l28_ensure_layout(g,body);nova_l28_clamp_scroll();
    const uint8_t *t=(const uint8_t *)nova_r7_page.text;int left=nova_l28_text_x(g),top=g->cy,bottom=g->cy+g->ch;
    for(int i=0;i<nova_l28_frags;i++){
        const NOVA_L28_FRAG *fr=&nova_l28_frag[i];const NOVA_NF_FACE *face=nova_l28_facetab[fr->face];
        int y=top+fr->y-nova_l28_scroll,h=face->ascent+face->descent;
        if(y+h<top)continue;if(y>bottom)break;
        if(y<top||y+h>bottom)continue;
        nova_nf_draw(f,face,left+fr->x,y,fr->w+4,t+fr->off,fr->len,nova_l28_kind_color(fr->kind),NW_PAGE);
        if(fr->kind==NOVA_R7_SPAN_LINK){
            int ux=left+fr->x,uw=fr->w;
            if(i>0){const NOVA_L28_FRAG *pv=&nova_l28_frag[i-1];if(pv->kind==NOVA_R7_SPAN_LINK&&pv->link==fr->link&&pv->y==fr->y&&pv->x+pv->w<fr->x){uw+=fr->x-(pv->x+pv->w);ux=left+pv->x+pv->w;}}
            fill(f,ux,y+face->ascent+2,uw,1,NW_LINK);
        }
    }
    /* ascenseur */
    fill(f,g->sx,g->cy,12,g->ch,0xf8f9fa);nova_l28_track_y=g->cy;nova_l28_track_h=g->ch;
    if(nova_l28_doc_h>g->ch){
        int th=g->ch*g->ch/nova_l28_doc_h;if(th<30)th=30;
        int max=nova_l28_doc_h-g->ch,ty=g->cy+(g->ch-th)*nova_l28_scroll/(max>0?max:1);
        nova_aa_round(f,g->sx+3,ty+2,7,th-4,3,0xbdc1c6,0xf8f9fa);
    }
}

/* ---------- clavier a l'ecran (lisse) ---------- */
#if NOVA_VIRTUAL_AZERTY_R816
static void nova_l29_vkey_draw(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h){
    int cw=(w-40)/12,step=(h-344)/4;if(step<22)step=22;if(cw<1)return;
    nova_aa_round(f,x+12,y+184,w-24,step*4+12,10,0xe8eaed,NW_PAGE);
    for(unsigned i=0;i<NOVA_VKEY_COUNT;i++){
        char label[2]={nova_vkey_character(&nova_r816_keyboard,i),0};
        const char *s=i<NOVA_VKEY_TEXT_COUNT?label:i==NOVA_VKEY_SHIFT?"Maj":i==NOVA_VKEY_SPACE?"Espace":
            i==NOVA_VKEY_BACKSPACE?"Effacer":i==NOVA_VKEY_CLEAR?"Vider":"OK";
        int bx=x+20+(int)(i%12u)*cw,by=y+192+(int)(i/12u)*step,bw=cw-4,bh=step-4;
        uint32_t key=(i==NOVA_VKEY_SHIFT&&nova_r816_keyboard.shifted)?0xd2e3fc:i==NOVA_VKEY_CLOSE?NW_BLUE:0xffffff;
        nova_aa_round(f,bx,by,bw,bh,6,key,0xe8eaed);
        nova_nf_center(f,bx,by,bw,bh,s,i<NOVA_VKEY_TEXT_COUNT?17:12,i>=NOVA_VKEY_TEXT_COUNT,i==NOVA_VKEY_CLOSE?0xffffff:NW_TEXT,key);
    }
}
#endif

static void nova_l28_draw(const NOVA_FRAMEBUFFER *f,int mode){
    web_display_mode=mode;NOVA_L28_GEO g=nova_l28_geo(f);int body=nova_l28_body_px(mode);
    if(web_state.page_id!=nova_l28_seen_page){
        nova_l28_seen_page=web_state.page_id;
        if(web_state.loaded){nova_l28_home=0;nova_l28_scroll=0;nova_l28_fresh=1;nova_l28_secure=nova_r7_starts(web_state.final_url,nova_r7_len(web_state.final_url,193),"https://");}
    }
    nova_l28_titlebar(f,&g);
    nova_l28_toolbar(f,&g);
    if(nova_l28_home||!web_state.loaded)nova_l28_draw_home(f,&g);
    else nova_l28_draw_page(f,&g,body);
    /* barre d'etat */
    fill(f,g.wx+3,g.stat_y,g.ww-6,23,NW_TOOL);fill(f,g.wx+3,g.stat_y,g.ww-6,1,NW_LINE);
    const char *st=web_state.loading?"Chargement...":web_state.status;
    nova_nf_text(f,g.wx+14,g.stat_y+4,g.ww-110,st,12,0,NW_GREY,NW_TOOL);
    if(!nova_l28_home&&web_state.loaded){
        char pct[24];int p=0;int max=nova_l28_doc_h-nova_l28_view_h;unsigned v=max>0?(unsigned)(nova_l28_scroll*100/max):100u;
        append_uint(pct,&p,v);pct[p++]=' ';pct[p++]='%';pct[p]=0;
        nova_nf_text(f,g.wx+g.ww-70,g.stat_y+4,60,pct,12,0,NW_GREY,NW_TOOL);
    }
#if NOVA_VIRTUAL_AZERTY_R816
    if(nova_r7_keyboard)nova_l29_vkey_draw(f,g.wx,g.wy,g.ww,g.wh);
#endif
}

/* ---------- souris ---------- */
static int nova_l28_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my){
    NOVA_L28_GEO g=nova_l28_geo(f);
    if(nova_r7_keyboard){
#if NOVA_VIRTUAL_AZERTY_R816
        int index=nova_vkey_grid_index(g.wx,g.wy,g.ww,g.wh,mx,my);if(index>=0)return N7_WEB_KEY+index;
#endif
    }
    for(int i=0;i<4;i++)if(inside(mx,my,g.bx+i*40,g.by,36,36))return L28_BACK+i;
    if(inside(mx,my,g.ax,g.by,g.aw,36))return L28_ADDR;
    if(inside(mx,my,g.wx+g.ww-14-80,g.by,36,36))return L28_STAR;
    if(inside(mx,my,g.wx+g.ww-14-40,g.by,36,36))return L28_KBD;
    if(nova_l28_home||!web_state.loaded){
        NOVA_L28_HOME h=nova_l28_home_geo(&g);
        if(inside(mx,my,h.sx+h.sw-125,h.sy+7,118,h.sh-14))return L28_GO;
        if(inside(mx,my,h.sx,h.sy,h.sw,h.sh))return L28_SEARCH;
        for(int i=0;i<NOVA_L28_TILES;i++)if(inside(mx,my,h.tx+i*(h.tw+h.tgap),h.ty,h.tw,h.th))return L28_TILE+i;
        return WEB_ACT_NONE;
    }
    if(inside(mx,my,g.sx,g.cy,12,g.ch)){nova_l28_click_y=my;return L28_SCROLLBAR;}
    if(inside(mx,my,g.cx,g.cy,g.cw,g.ch)){
        int left=nova_l28_text_x(&g);
        for(int i=0;i<nova_l28_frags;i++){
            const NOVA_L28_FRAG *fr=&nova_l28_frag[i];if(fr->kind!=NOVA_R7_SPAN_LINK)continue;
            const NOVA_NF_FACE *face=nova_l28_facetab[fr->face];
            int y=g.cy+fr->y-nova_l28_scroll;
            if(inside(mx,my,left+fr->x,y,fr->w,face->ascent+face->descent+2))return L28_LINK+fr->link;
        }
    }
    return WEB_ACT_NONE;
}

/* ---------- actions ---------- */
static void nova_l28_scroll_by(int dy){nova_l28_scroll+=dy;if(nova_l28_scroll<0)nova_l28_scroll=0;}
static int nova_l28_action(int a){
    if(a==L28_BACK){if(nova_r7_history_position>0)nova_r7_load(nova_r7_history[nova_r7_history_position-1],nova_r7_history_position-1);return 0;}
    if(a==L28_FWD){if(nova_r7_history_position+1<nova_r7_history_count)nova_r7_load(nova_r7_history[nova_r7_history_position+1],nova_r7_history_position+1);return 0;}
    if(a==L28_RELOAD){if(web_state.loaded&&nova_r7_history_position>=0)nova_r7_load(nova_r7_history[nova_r7_history_position],nova_r7_history_position);return 0;}
    if(a==L28_HOME){nova_l28_home=1;web_state.address[0]=0;web_state.address_len=0;web_state.focus=1;web_state.status[0]=0;return 0;}
    if(a==L28_ADDR||a==L28_SEARCH){web_state.address[0]=0;web_state.address_len=0;web_state.focus=1;nova_l28_fresh=0;if(a==L28_ADDR&&!web_state.loaded)nova_l28_home=1;return 0;}
    if(a==L28_GO){if(web_state.address_len){nova_l28_fresh=1;nova_r7_load(web_state.address,-1);}return 0;}
    if(a==L28_KBD){nova_r7_keyboard=!nova_r7_keyboard;web_state.focus=1;return 0;}
    if(a==L28_STAR){if(web_state.loaded&&!nova_l28_home){copy_text(nova_r7_favorite,sizeof(nova_r7_favorite),web_state.final_url);copy_text(web_state.status,sizeof(web_state.status),"Page ajoutée aux favoris (pour cette session).");}return 0;}
    if(a==L28_PGUP){nova_l28_scroll_by(-(nova_l28_view_h*9/10));return 0;}
    if(a==L28_PGDN){nova_l28_scroll_by(nova_l28_view_h*9/10);return 0;}
    if(a==L28_SCROLLBAR){
        int max=nova_l28_doc_h-nova_l28_view_h;if(max<0)max=0;
        nova_l28_scroll=(int)((int64_t)(nova_l28_click_y-nova_l28_track_y)*max/(nova_l28_track_h>0?nova_l28_track_h:1));
        if(nova_l28_scroll<0)nova_l28_scroll=0;return 0;
    }
    if(a>=L28_TILE&&a<L28_TILE+NOVA_L28_TILES){nova_r7_load(nova_l28_tiles[a-L28_TILE].url,-1);return 0;}
    if(a>=L28_LINK&&a<L28_LINK+(int)NOVA_R7_LINKS_BIG){unsigned i=(unsigned)(a-L28_LINK);if(i<nova_r7_page.link_count)nova_r7_load(nova_r7_page.links[i].url,-1);return 0;}
    return 0;
}

/* ---------- clavier ---------- */
static int nova_l28_key(int action,char typed,int backspace,int tab){
    if(tab){web_state.focus=!web_state.focus;return WEB_ACT_NONE;}
    if(web_state.focus){
        if(backspace){if(nova_l28_fresh){web_state.address_len=0;web_state.address[0]=0;nova_l28_fresh=0;}
            else if(web_state.address_len>0)web_state.address[--web_state.address_len]=0;return WEB_ACT_NONE;}
        if(action==5)return L28_GO;
        if(nova_l28_fresh&&typed>=32&&typed<=126){web_state.address_len=0;web_state.address[0]=0;}
        if(typed>=32&&typed<=126)nova_l28_fresh=0;
        if(typed>=32&&typed<=126&&web_state.address_len<192){web_state.address[web_state.address_len++]=typed;web_state.address[web_state.address_len]=0;}
        return WEB_ACT_NONE;
    }
    if(nova_l28_home||!web_state.loaded){
        if(typed>32&&typed<=126){web_state.focus=1;nova_l28_fresh=0;web_state.address_len=0;web_state.address[web_state.address_len++]=typed;web_state.address[web_state.address_len]=0;}
        return WEB_ACT_NONE;
    }
    if(action==1){nova_l28_scroll_by(-60);return WEB_ACT_NONE;}
    if(action==2){nova_l28_scroll_by(60);return WEB_ACT_NONE;}
    if(action==3)return L28_PGUP;
    if(action==4||typed==' ')return L28_PGDN;
    if(typed=='n'||typed=='N')return L28_ADDR;
    if(typed=='h'||typed=='H')return L28_HOME;
    if(typed=='r'||typed=='R')return L28_RELOAD;
    if(typed=='b'||typed=='B')return L28_BACK;
    if(typed=='f'||typed=='F')return L28_FWD;
    return WEB_ACT_NONE;
}
#endif
