#ifndef NOVA_TEXT_H
#define NOVA_TEXT_H
#include "nova_wire.h"

/* Built on NOVA's existing 5x7 glyphs. New readers use an 11-row cell:
 * two accent rows, seven original rows, two cedilla rows. No artwork/font
 * assets are replaced. Unsupported scalars have a visible missing-glyph box. */
static inline unsigned nova_combining_mark(uint32_t cp){
    switch(cp){case 0x300:return 1;case 0x301:return 2;case 0x302:return 3;
    case 0x308:return 4;case 0x303:return 5;case 0x30a:return 6;case 0x327:return 7;default:return 0;}
}

static inline const uint8_t *nova_u8_glyph(uint32_t cp,unsigned *mark){
    static const uint8_t oe[7]={0,0,10,21,23,20,11},OE[7]={15,20,20,22,20,20,15};
    static const uint8_t ae[7]={0,0,26,5,15,20,11},AE[7]={15,20,20,30,20,20,23};
    static const uint8_t euro[7]={7,8,30,8,30,8,7},sharp[7]={12,18,20,26,17,17,22};
    static const uint8_t degree[7]={14,17,17,14,0,0,0},bullet[7]={0,0,4,14,4,0,0};
    static const uint8_t ellipsis[7]={0,0,0,0,0,0,21};
    *mark=0;if(cp<128u)return glyph((char)cp);
#define NOVA_LATIN(code,base,accent) case code:*mark=accent;return glyph(base)
    switch(cp){
    NOVA_LATIN(0xc0,'A',1);NOVA_LATIN(0xc1,'A',2);NOVA_LATIN(0xc2,'A',3);NOVA_LATIN(0xc3,'A',5);NOVA_LATIN(0xc4,'A',4);NOVA_LATIN(0xc5,'A',6);
    NOVA_LATIN(0xe0,'a',1);NOVA_LATIN(0xe1,'a',2);NOVA_LATIN(0xe2,'a',3);NOVA_LATIN(0xe3,'a',5);NOVA_LATIN(0xe4,'a',4);NOVA_LATIN(0xe5,'a',6);
    NOVA_LATIN(0xc7,'C',7);NOVA_LATIN(0xe7,'c',7);
    NOVA_LATIN(0xc8,'E',1);NOVA_LATIN(0xc9,'E',2);NOVA_LATIN(0xca,'E',3);NOVA_LATIN(0xcb,'E',4);
    NOVA_LATIN(0xe8,'e',1);NOVA_LATIN(0xe9,'e',2);NOVA_LATIN(0xea,'e',3);NOVA_LATIN(0xeb,'e',4);
    NOVA_LATIN(0xcc,'I',1);NOVA_LATIN(0xcd,'I',2);NOVA_LATIN(0xce,'I',3);NOVA_LATIN(0xcf,'I',4);
    NOVA_LATIN(0xec,'i',1);NOVA_LATIN(0xed,'i',2);NOVA_LATIN(0xee,'i',3);NOVA_LATIN(0xef,'i',4);
    NOVA_LATIN(0xd1,'N',5);NOVA_LATIN(0xf1,'n',5);
    NOVA_LATIN(0xd2,'O',1);NOVA_LATIN(0xd3,'O',2);NOVA_LATIN(0xd4,'O',3);NOVA_LATIN(0xd5,'O',5);NOVA_LATIN(0xd6,'O',4);NOVA_LATIN(0xd8,'O',8);
    NOVA_LATIN(0xf2,'o',1);NOVA_LATIN(0xf3,'o',2);NOVA_LATIN(0xf4,'o',3);NOVA_LATIN(0xf5,'o',5);NOVA_LATIN(0xf6,'o',4);NOVA_LATIN(0xf8,'o',8);
    NOVA_LATIN(0xd9,'U',1);NOVA_LATIN(0xda,'U',2);NOVA_LATIN(0xdb,'U',3);NOVA_LATIN(0xdc,'U',4);
    NOVA_LATIN(0xf9,'u',1);NOVA_LATIN(0xfa,'u',2);NOVA_LATIN(0xfb,'u',3);NOVA_LATIN(0xfc,'u',4);
    NOVA_LATIN(0xdd,'Y',2);NOVA_LATIN(0xfd,'y',2);NOVA_LATIN(0xff,'y',4);NOVA_LATIN(0x178,'Y',4);
    case 0x153:return oe;case 0x152:return OE;case 0xe6:return ae;case 0xc6:return AE;
    case 0x20ac:return euro;case 0xdf:return sharp;case 0xb0:return degree;case 0x2022:return bullet;case 0x2026:return ellipsis;
    case 0xa0:return glyph(' ');case 0x2018:case 0x2019:return glyph('\'');
    case 0x201c:case 0x201d:return glyph('"');case 0x2013:case 0x2014:return glyph('-');
    default:return 0;
    }
#undef NOVA_LATIN
}

static inline void nova_u8_mark(const NOVA_FRAMEBUFFER *f,int x,int y,int s,unsigned mark,uint32_t color){
    if(mark==1){fill(f,x+s,y,s,s,color);fill(f,x+2*s,y+s,s,s,color);}
    else if(mark==2){fill(f,x+3*s,y,s,s,color);fill(f,x+2*s,y+s,s,s,color);}
    else if(mark==3){fill(f,x+2*s,y,s,s,color);fill(f,x+s,y+s,s,s,color);fill(f,x+3*s,y+s,s,s,color);}
    else if(mark==4){fill(f,x+s,y,s,s,color);fill(f,x+3*s,y,s,s,color);}
    else if(mark==5){fill(f,x,y+s,s,s,color);fill(f,x+s,y,s,s,color);fill(f,x+2*s,y+s,s,s,color);fill(f,x+3*s,y,s,s,color);}
    else if(mark==6){fill(f,x+2*s,y,s,s,color);fill(f,x+s,y+s,s,s,color);fill(f,x+3*s,y+s,s,s,color);}
    else if(mark==7){fill(f,x+2*s,y+9*s,s,s,color);fill(f,x+s,y+10*s,s,s,color);}
    else if(mark==8){for(int i=0;i<5;i++)fill(f,x+i*s,y+(8-i)*s,s,s,color);}
}

static inline int nova_text_width_u8(const uint8_t *bytes,size_t length,int scale){
    size_t valid;
    if(scale<1||scale>8||!nova_wire_utf8(bytes,length,&valid))return -1;
    size_t cells=0,offset=0;
    while(offset<length){
        uint32_t cp;size_t used;if(!nova_utf8_next(bytes+offset,length-offset,&cp,&used))return -1;
        if(!(nova_combining_mark(cp)&&cells))cells++;
        if(cells>2147483647u/(6u*(unsigned)scale))return -1;
        offset+=used;
    }
    return (int)(cells*6u*(unsigned)scale);
}

static inline int nova_text_u8(const NOVA_FRAMEBUFFER *f,int x,int y,int max_width,const uint8_t *bytes,size_t length,int scale,uint32_t color){
    if(nova_text_width_u8(bytes,length,scale)<0)return -1;
    int advance=0,cells=0;size_t offset=0;
    while(offset<length){
        uint32_t cp;size_t used;if(!nova_utf8_next(bytes+offset,length-offset,&cp,&used))return -1;
        unsigned combining=nova_combining_mark(cp);
        if(combining&&cells){nova_u8_mark(f,x+advance-6*scale,y,scale,combining,color);offset+=used;continue;}
        if(max_width<6*scale||advance>max_width-6*scale)break;
        unsigned mark;const uint8_t *g=nova_u8_glyph(cp,&mark);
        for(int row=0;row<7;row++)for(int col=0;col<5;col++){
            int set=g?((g[row]&(1u<<(4-col)))!=0):(row==0||row==6||col==0||col==4);
            if(set)fill(f,x+advance+col*scale,y+(row+2)*scale,scale,scale,color);
        }
        nova_u8_mark(f,x+advance,y,scale,mark,color);
        advance+=6*scale;cells++;offset+=used;
    }
    return cells;
}
#endif
