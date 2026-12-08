#ifndef NOVA_FONT_L29_H
#define NOVA_FONT_L29_H
/* MJOS NOVA - L29 : texte lisse (anticrenele) et formes adoucies.
 * Moteur de rendu : code MJ Technology. Dessins des lettres : police Inter
 * (SIL OFL 1.1), pre-rendue en 16 niveaux par nova_font_l29_data.h.
 * Le texte est fondu sur une couleur de fond CONNUE (pas de relecture de
 * l'ecran) : rapide et sans effet de bord. */
typedef struct { uint16_t adv64; int8_t xo,yo; uint8_t w,h; uint32_t off; } NOVA_NF_GLYPH;
typedef struct { uint8_t px,ascent,descent,bold; const NOVA_NF_GLYPH *g; } NOVA_NF_FACE;
#include "nova_font_l29_data.h"
/* Cible EFI (convention MSVC) : symbole exige des qu il y a des nombres a virgule. */
int _fltused=0;

static const NOVA_NF_FACE *nova_nf_face(int px,int bold){
    const NOVA_NF_FACE *best=0;
    for(int i=0;i<NOVA_NF_FACES;i++){
        const NOVA_NF_FACE *f=&nova_nf_faces[i];if((f->bold!=0)!=(bold!=0))continue;
        if(!best||((int)f->px<=px&&(int)f->px>(int)best->px)||((int)best->px>px&&(int)f->px<(int)best->px))best=f;
    }
    return best?best:&nova_nf_faces[0];
}
static int nova_nf_line(const NOVA_NF_FACE *f){return f->ascent+f->descent+f->px/4;}
static const NOVA_NF_GLYPH *nova_nf_glyph(const NOVA_NF_FACE *f,uint32_t cp){
    if(cp==0xa0)cp=' ';
    int lo=0,hi=NOVA_NF_COUNT-1;
    while(lo<=hi){int mid=(lo+hi)/2;if(nova_nf_cps[mid]==cp)return &f->g[mid];if(nova_nf_cps[mid]<cp)lo=mid+1;else hi=mid-1;}
    return 0;
}
/* Largeur en 1/64 de pixel. */
static int nova_nf_width64(const NOVA_NF_FACE *f,const uint8_t *s,size_t n){
    int w=0;size_t o=0;
    while(o<n){uint32_t cp;size_t used;if(!nova_utf8_next(s+o,n-o,&cp,&used)){o++;continue;}
        const NOVA_NF_GLYPH *g=nova_nf_glyph(f,cp);if(!g)g=nova_nf_glyph(f,'?');w+=g->adv64;o+=used;}
    return w;
}
static int nova_nf_width(const NOVA_NF_FACE *f,const char *s){size_t n=0;while(s[n])n++;return (nova_nf_width64(f,(const uint8_t *)s,n)+63)>>6;}
static uint32_t nova_nf_mix(uint32_t bg,uint32_t fg,unsigned a,unsigned max){
    uint32_t r=(((bg>>16)&255)*(max-a)+((fg>>16)&255)*a)/max,g=(((bg>>8)&255)*(max-a)+((fg>>8)&255)*a)/max,b=((bg&255)*(max-a)+(fg&255)*a)/max;
    return (r<<16)|(g<<8)|b;
}
/* Dessine au plus maxw pixels ; y = haut de la ligne. Renvoie la largeur dessinee. */
static int nova_nf_draw(const NOVA_FRAMEBUFFER *fb,const NOVA_NF_FACE *f,int x,int y,int maxw,const uint8_t *s,size_t n,uint32_t color,uint32_t bg){
    uint32_t pal[16];for(unsigned a=0;a<16;a++)pal[a]=px(fb,nova_nf_mix(bg,color,a,15));
    volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)fb->address;
    int W=(int)fb->width,H=(int)fb->height,pen64=0;size_t o=0;
    while(o<n){
        uint32_t cp;size_t used;if(!nova_utf8_next(s+o,n-o,&cp,&used)){o++;continue;}o+=used;
        const NOVA_NF_GLYPH *g=nova_nf_glyph(f,cp);if(!g)g=nova_nf_glyph(f,'?');
        int gx=x+(pen64>>6)+g->xo;
        if(((pen64+g->adv64)>>6)>maxw)break;
        const uint8_t *d=nova_nf_data+g->off;
        for(int r=0;r<g->h;r++){
            int yy=y+g->yo+r;if(yy<0||yy>=H)continue;
            for(int c=0;c<g->w;c++){
                int i=r*g->w+c;unsigned a=(i&1)?(d[i>>1]&15u):(d[i>>1]>>4);if(!a)continue;
                int xx=gx+c;if(xx<0||xx>=W)continue;
                p[(uint64_t)yy*fb->stride+(uint32_t)xx]=pal[a];
            }
        }
        pen64+=g->adv64;
    }
    return (pen64+63)>>6;
}
static int nova_nf_text(const NOVA_FRAMEBUFFER *fb,int x,int y,int maxw,const char *s,int size,int bold,uint32_t color,uint32_t bg){
    size_t n=0;while(s[n])n++;return nova_nf_draw(fb,nova_nf_face(size,bold),x,y,maxw,(const uint8_t *)s,n,color,bg);
}
/* Texte centre dans une boite. */
static void nova_nf_center(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,const char *s,int size,int bold,uint32_t color,uint32_t bg){
    const NOVA_NF_FACE *f=nova_nf_face(size,bold);int tw=nova_nf_width(f,s);if(tw>w)tw=w;
    size_t n=0;while(s[n])n++;
    nova_nf_draw(fb,f,x+(w-tw)/2,y+(h-(f->ascent+f->descent))/2,w,(const uint8_t *)s,n,color,bg);
}

/* ---------- formes adoucies ---------- */
static inline float nova_aa_sqrt(float v){float r;__asm__("sqrtss %1,%0":"=x"(r):"x"(v));return r;}
static inline void nova_aa_put(const NOVA_FRAMEBUFFER *fb,int x,int y,uint32_t c,uint32_t bg,float cov){
    if(cov<=0.02f||x<0||y<0||x>=(int)fb->width||y>=(int)fb->height)return;
    unsigned a=cov>=0.98f?64u:(unsigned)(cov*64.0f);
    volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)fb->address;
    p[(uint64_t)y*fb->stride+(uint32_t)x]=px(fb,nova_nf_mix(bg,c,a,64));
}
/* Disque plein, bord adouci. */
static void nova_aa_disk(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float r,uint32_t c,uint32_t bg){
    int x0=(int)(cx-r-1),x1=(int)(cx+r+1),y0=(int)(cy-r-1),y1=(int)(cy+r+1);
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
        float dx=(float)x+0.5f-cx,dy=(float)y+0.5f-cy,d=nova_aa_sqrt(dx*dx+dy*dy);
        float cov=r-d+0.5f;if(cov>1.0f)cov=1.0f;nova_aa_put(fb,x,y,c,bg,cov);
    }
}
/* Anneau (epaisseur t). */
static void nova_aa_ring(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float r,float t,uint32_t c,uint32_t bg){
    int x0=(int)(cx-r-1),x1=(int)(cx+r+1),y0=(int)(cy-r-1),y1=(int)(cy+r+1);
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
        float dx=(float)x+0.5f-cx,dy=(float)y+0.5f-cy,d=nova_aa_sqrt(dx*dx+dy*dy);
        float a=r-d+0.5f,b=d-(r-t)+0.5f;if(a>1)a=1;if(b>1)b=1;float cov=a<b?a:b;nova_aa_put(fb,x,y,c,bg,cov);
    }
}
/* Trait epais a bouts ronds de (ax,ay) a (bx,by). */
static void nova_aa_line(const NOVA_FRAMEBUFFER *fb,float ax,float ay,float bx,float by,float w,uint32_t c,uint32_t bg){
    float r=w/2;int x0=(int)((ax<bx?ax:bx)-r-1),x1=(int)((ax>bx?ax:bx)+r+1),y0=(int)((ay<by?ay:by)-r-1),y1=(int)((ay>by?ay:by)+r+1);
    float vx=bx-ax,vy=by-ay,l2=vx*vx+vy*vy;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
        float px_=(float)x+0.5f-ax,py_=(float)y+0.5f-ay,t=l2>0?(px_*vx+py_*vy)/l2:0;if(t<0)t=0;if(t>1)t=1;
        float dx=px_-t*vx,dy=py_-t*vy,d=nova_aa_sqrt(dx*dx+dy*dy),cov=r-d+0.5f;if(cov>1)cov=1;
        nova_aa_put(fb,x,y,c,bg,cov);
    }
}
/* Rectangle arrondi plein (interieur rempli d'un coup, coins adoucis). */
static void nova_aa_round(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,int r,uint32_t c,uint32_t bg){
    if(w<=0||h<=0)return;if(r*2>h)r=h/2;if(r*2>w)r=w/2;
    fill(fb,x+r,y,w-2*r,h,c);fill(fb,x,y+r,r,h-2*r,c);fill(fb,x+w-r,y+r,r,h-2*r,c);
    for(int k=0;k<4;k++){
        float cx=(k&1)?(float)(x+w-r):(float)(x+r),cy=(k&2)?(float)(y+h-r):(float)(y+r);
        int bx=(k&1)?x+w-r:x,by=(k&2)?y+h-r:y;
        for(int yy=by;yy<by+r;yy++)for(int xx=bx;xx<bx+r;xx++){
            float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy,d=nova_aa_sqrt(dx*dx+dy*dy),cov=(float)r-d+0.5f;if(cov>1)cov=1;
            nova_aa_put(fb,xx,yy,c,bg,cov);
        }
    }
}
/* Cadre arrondi : bord de couleur b (epaisseur t) + interieur. */
static void nova_aa_frame(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,int r,int t,uint32_t b,uint32_t inner,uint32_t bg){
    nova_aa_round(fb,x,y,w,h,r,b,bg);nova_aa_round(fb,x+t,y+t,w-2*t,h-2*t,r>t?r-t:0,inner,b);
}
#endif
