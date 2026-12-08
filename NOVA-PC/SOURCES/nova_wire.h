#ifndef NOVA_WIRE_H
#define NOVA_WIRE_H
#include <stdint.h>
#include <stddef.h>

/* Pure bounded wire primitives. No heap, firmware, port or filesystem access. */
static inline int nova_wire_u32(const char *s,uint32_t *out){
    if(!s||!out||!s[0]||(s[0]=='0'&&s[1]))return 0;
    uint32_t value=0;
    for(size_t i=0;s[i];i++){
        if(s[i]<'0'||s[i]>'9')return 0;
        uint32_t digit=(uint32_t)(s[i]-'0');
        if(value>(UINT32_MAX-digit)/10u)return 0;
        value=value*10u+digit;
    }
    *out=value;return 1;
}

static inline int nova_wire_split(char *line,size_t capacity,char **parts,size_t count_cap){
    if(!line||!parts||!capacity||!count_cap)return 0;
    size_t length=0,count=1;
    while(length<capacity&&line[length]){
        unsigned char c=(unsigned char)line[length];
        if(c<32u||c>126u)return 0;
        if(c=='|')count++;
        length++;
    }
    if(!length||length==capacity||count>count_cap)return 0;
    size_t at=0;parts[at++]=line;
    for(size_t i=0;i<length;i++)if(line[i]=='|'){line[i]=0;parts[at++]=line+i+1;}
    return (int)count;
}

static inline int nova_wire_nibble(unsigned char c){
    if(c>='0'&&c<='9')return (int)(c-'0');
    if(c>='a'&&c<='f')return (int)(c-'a')+10;
    if(c>='A'&&c<='F')return (int)(c-'A')+10;
    return -1;
}

static inline int nova_wire_hex(const char *source,size_t length,uint8_t *target,size_t capacity,size_t *used){
    if(!source||!used||(length&1u)||length/2u>capacity||(length&&!target))return 0;
    for(size_t i=0;i<length;i++)if(nova_wire_nibble((unsigned char)source[i])<0)return 0;
    for(size_t i=0;i<length;i+=2)target[i/2u]=(uint8_t)(nova_wire_nibble((unsigned char)source[i])*16+nova_wire_nibble((unsigned char)source[i+1]));
    *used=length/2u;return 1;
}

/* Decode one shortest UTF-8 scalar. Text controls/NUL are rejected separately
 * by the frame-level policy. Outputs stay untouched on invalid input. */
static inline int nova_utf8_next(const uint8_t *source,size_t length,uint32_t *codepoint,size_t *used){
    if(!source||!length||!codepoint||!used)return 0;
    uint32_t value=source[0],minimum=0;size_t count=1;
    if(value<0x80u){}
    else if(value>=0xc2u&&value<=0xdfu){value&=0x1fu;minimum=0x80u;count=2;}
    else if(value>=0xe0u&&value<=0xefu){value&=0x0fu;minimum=0x800u;count=3;}
    else if(value>=0xf0u&&value<=0xf4u){value&=0x07u;minimum=0x10000u;count=4;}
    else return 0;
    if(count>length)return 0;
    for(size_t i=1;i<count;i++){
        if((source[i]&0xc0u)!=0x80u)return 0;
        value=(value<<6)|(source[i]&0x3fu);
    }
    if(value<minimum||value>0x10ffffu||(value>=0xd800u&&value<=0xdfffu))return 0;
    *codepoint=value;*used=count;return 1;
}

static inline int nova_wire_utf8(const uint8_t *source,size_t length,size_t *columns){
    if(!columns||(!source&&length))return 0;
    size_t offset=0,count=0;
    while(offset<length){
        uint32_t code;size_t used;
        if(!nova_utf8_next(source+offset,length-offset,&code,&used))return 0;
        if(code<32u||(code>=127u&&code<=159u))return 0;
        offset+=used;count++;
    }
    *columns=count;return 1;
}

static inline uint32_t nova_wire_crc32(const uint8_t *bytes,size_t count){
    uint32_t value=UINT32_MAX;
    for(size_t i=0;i<count;i++){
        value^=bytes[i];
        for(unsigned bit=0;bit<8;bit++)value=(value>>1)^((value&1u)?0xedb88320u:0u);
    }
    return value^UINT32_MAX;
}

/* RLE16 is little-endian (run:u16,color:u16). Validate the WHOLE stream before
 * exposing any decoded pixels. RAW payloads are length/CRC-checked by caller. */
static inline int nova_wire_rle16(const uint8_t *source,size_t length,uint16_t *pixels,size_t capacity,size_t expected){
    if(!source||!pixels||!expected||expected>capacity||(length&3u))return 0;
    size_t total=0;
    for(size_t i=0;i<length;i+=4){
        size_t run=(size_t)source[i]|((size_t)source[i+1]<<8);
        if(!run||run>expected-total)return 0;
        total+=run;
    }
    if(total!=expected)return 0;
    total=0;
    for(size_t i=0;i<length;i+=4){
        size_t run=(size_t)source[i]|((size_t)source[i+1]<<8);
        uint16_t color=(uint16_t)((uint16_t)source[i+2]|((uint16_t)source[i+3]<<8));
        for(size_t j=0;j<run;j++)pixels[total++]=color;
    }
    return 1;
}

static inline uint32_t nova_rgb565(uint16_t pixel){
    uint32_t r=(pixel>>11)&31u,g=(pixel>>5)&63u,b=pixel&31u;
    return (((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));
}
#endif
