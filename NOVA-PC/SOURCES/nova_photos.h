#ifndef NOVA_PHOTOS_H
#define NOVA_PHOTOS_H
#include "nova_wire.h"
#include "nova_text.h"

/* IMG1: UART bytes only. No image decoder or filesystem in the guest. */
#define PHOTO_PIXELS 163840u
#define PHOTO_BYTES (PHOTO_PIXELS*2u)
#define PHOTO_GUARD 0x91a2b3c4u
enum {PHOTO_ACT_NONE=0,PHOTO_ACT_BACK=1,PHOTO_ACT_PREV=2,PHOTO_ACT_NEXT=3,
      PHOTO_ACT_ZOOM_PLUS=4,PHOTO_ACT_ZOOM_MINUS=5,PHOTO_ACT_ROTATE=6,
      PHOTO_ACT_FIT=7,PHOTO_ACT_ROOT=8,PHOTO_ACT_PAGE_PREV=9,
      PHOTO_ACT_PAGE_NEXT=10,PHOTO_ACT_LEAVE=11,PHOTO_ACT_ROW=100};
typedef struct {char id[33];uint8_t name[1025];uint32_t name_len,kind;uint64_t size;} NOVA_PHOTO_ENTRY;
typedef struct {
    uint32_t loaded,kind,sid,rev,catrev,total,offset,count,w,h,source_w,source_h,zoom,rotation,focus,depth;
    char id[33];uint8_t name[1025];uint32_t name_len;
    NOVA_PHOTO_ENTRY entries[6];char status[128];
} NOVA_PHOTO_STATE;
typedef struct {uint32_t valid,w,h,source_w,source_h;uint16_t pixels[16000];} NOVA_PHOTO_THUMB;
static struct {uint32_t before;uint8_t bytes[PHOTO_BYTES];uint32_t after;} photos_encoded_store={PHOTO_GUARD,{0},PHOTO_GUARD};
static struct {uint32_t before;uint16_t pixels[PHOTO_PIXELS];uint32_t after;} photos_decoded_store={PHOTO_GUARD,{0},PHOTO_GUARD};
#define photos_encoded photos_encoded_store.bytes
#define photos_decoded photos_decoded_store.pixels
static NOVA_PHOTO_STATE photos_state,photos_stage;
static NOVA_PHOTO_THUMB photos_thumbs[6];
static uint32_t photos_request_id;

/* Only a currently retained, accepted IMAGE can be resumed. A BACK to the
 * gallery deliberately exposes no older image or fabricated persistent ID. */
static inline int photos_has_image(void){return photos_state.loaded&&photos_state.kind==1;}
static inline const uint8_t *photos_title_u8(size_t *length){
    int available=photos_has_image();if(length)*length=available?photos_state.name_len:0;
    return available?photos_state.name:(const uint8_t *)"";
}
static inline int photos_resume(void){return photos_has_image();}

static int photos_equal(const char *a,const char *b){size_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
static size_t photos_length(const char *s){size_t n=0;while(s[n])n++;return n;}
static int photos_id(const char *s){if(photos_length(s)!=32u)return 0;for(unsigned i=0;i<32;i++)if(nova_wire_nibble((uint8_t)s[i])<0)return 0;return 1;}
static int photos_u64(const char *s,uint64_t *out){
    if(!s[0]||(s[0]=='0'&&s[1]))return 0;uint64_t n=0;
    for(size_t i=0;s[i];i++){if(s[i]<'0'||s[i]>'9')return 0;unsigned d=(unsigned)(s[i]-'0');if(n>(UINT64_MAX-d)/10u)return 0;n=n*10u+d;}*out=n;return 1;
}
static void photos_status(const char *message){copy_text(photos_state.status,sizeof(photos_state.status),message);}
static inline void photos_reset(void){
    memset(&photos_state,0,sizeof(photos_state));memset(&photos_stage,0,sizeof(photos_stage));
    for(unsigned i=0;i<6;i++)photos_thumbs[i].valid=0;
    photos_request_id=0;photos_state.zoom=100;
    photos_encoded_store.before=photos_encoded_store.after=PHOTO_GUARD;
    photos_decoded_store.before=photos_decoded_store.after=PHOTO_GUARD;
}
static uint32_t photos_crc_byte(uint32_t crc,uint8_t byte){crc^=byte;for(unsigned j=0;j<8;j++)crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);return crc;}
static int photos_rle_crc(size_t length,size_t expected,uint32_t *result){
    if(length&3u)return 0;size_t total=0;uint32_t crc=UINT32_MAX;
    for(size_t i=0;i<length;i+=4){
        size_t run=(size_t)photos_encoded[i]|((size_t)photos_encoded[i+1]<<8);
        if(!run||run>expected-total)return 0;total+=run;
        for(size_t j=0;j<run;j++){crc=photos_crc_byte(crc,photos_encoded[i+2]);crc=photos_crc_byte(crc,photos_encoded[i+3]);}
    }
    if(total!=expected)return 0;*result=crc^UINT32_MAX;return 1;
}
static int photos_crc_field(const char *text,uint32_t *result){
    if(photos_length(text)!=8)return 0;uint32_t n=0;
    for(unsigned i=0;i<8;i++){int v=nova_wire_nibble((uint8_t)text[i]);if(v<0)return 0;n=(n<<4)|(uint32_t)v;}*result=n;return 1;
}
static int photos_raster_copy(uint16_t *target,size_t capacity,size_t expected,size_t length,int rle){
    if(rle)return nova_wire_rle16(photos_encoded,length,target,capacity,expected);
    if(expected>capacity||length!=expected*2u)return 0;
    for(size_t i=0;i<expected;i++)target[i]=(uint16_t)((uint16_t)photos_encoded[i*2]|((uint16_t)photos_encoded[i*2+1]<<8));return 1;
}

/* All metadata and encoded bytes are staged. CRC of the fully expanded
 * little-endian RGB565 stream is validated before changing visible pixels. */
static int photos_request(const char *operation,const char *arguments,int thumb_index){
    if(photos_request_id==UINT32_MAX){photos_status("IDENTITES EPUISEES - RELANCEZ LA SESSION.");return 0;}
    if(!bridge_sync()){photos_status("PONT PHOTOS INDISPONIBLE - REESSAYEZ.");return 0;}
    uint32_t rid=++photos_request_id;char command[192];int p=5;
    copy_text(command,sizeof(command),"IMG1|");append_uint(command,&p,photos_state.sid);command[p++]='|';append_uint(command,&p,rid);
    command[p++]='|';append_uint(command,&p,photos_state.rev);command[p++]='|';
    for(size_t i=0;operation[i];i++){if(p>=150)goto malformed;command[p++]=operation[i];}
    if(arguments&&arguments[0]){command[p++]='|';for(size_t i=0;arguments[i];i++){if(p>=190)goto malformed;command[p++]=arguments[i];}}
    command[p]=0;
#if defined(NOVA_TRANSPORT_DEADLINE)
    nova_transport_begin(25000u);
#endif
    serial_send(command);
    char line[512],*part[22];uint32_t field[22]={0};
    if(serial_readline_exact(line,sizeof(line),80000000u)<=0)goto malformed;
    int count=nova_wire_split(line,sizeof(line),part,22);
    if(count==5&&photos_equal(part[0],"IMG1ERROR")){
        uint32_t sid,reply_rid,revision;
        if(!nova_wire_u32(part[1],&sid)||!nova_wire_u32(part[2],&reply_rid)||!nova_wire_u32(part[3],&revision)||
           reply_rid!=rid||(photos_state.sid&&sid!=photos_state.sid)||revision!=photos_state.rev)goto malformed;
        photos_status("PHOTO INDISPONIBLE - FICHIER OU PONT A VERIFIER.");return 0;
    }
    if(count!=22||!photos_equal(part[0],"IMG1BEGIN"))goto malformed;
    for(unsigned i=1;i<22;i++)if(i!=4&&i!=16&&i!=19&&i!=20&&!nova_wire_u32(part[i],&field[i]))goto malformed;
    if(!field[1]||field[2]!=rid||!field[3]||field[3]<=photos_state.rev||
       (photos_state.sid&&field[1]!=photos_state.sid)||!field[5]||field[6]>4096||!photos_id(part[20]))goto malformed;
    int kind=photos_equal(part[4],"DIR")?0:(photos_equal(part[4],"IMAGE")?1:(photos_equal(part[4],"THUMB")?2:-1));
    int rle=photos_equal(part[16],"RLE16");uint32_t want_crc;
    if(kind<0||!photos_crc_field(part[19],&want_crc))goto malformed;
    if(kind==0){
        if(field[7]>field[6]||field[7]%6u||field[8]!=(field[6]-field[7]>6u?6u:field[6]-field[7])||
           field[9]||field[10]||field[11]||field[12]||field[15]||field[17]||field[18]||want_crc||field[21]||!photos_equal(part[16],"NONE"))goto malformed;
    }else{
        if(!field[6]||field[7]>=field[6]||field[8]!=1||!field[9]||field[9]>512||!field[10]||field[10]>320||
           !field[11]||field[11]>4096||!field[12]||field[12]>4096||field[11]*field[12]>4000000u||
           (field[13]!=100&&field[13]!=200&&field[13]!=400)||field[14]>3||field[15]!=field[3]||field[21]!=1||
           (!rle&&!photos_equal(part[16],"RAW"))||!field[17]||field[17]>field[9]*field[10]*2u||
           field[18]!=(field[17]+191u)/192u||(!rle&&field[17]!=field[9]*field[10]*2u))goto malformed;
        if(kind==2&&(thumb_index<0||thumb_index>=6||photos_state.kind||field[9]>160||field[10]>100||
            !photos_equal(part[20],photos_state.entries[thumb_index].id)))goto malformed;
        if(kind==1&&thumb_index>=0)goto malformed;
    }
    memset(&photos_stage,0,sizeof(photos_stage));
    photos_stage.loaded=1;photos_stage.kind=(uint32_t)kind;photos_stage.sid=field[1];photos_stage.rev=field[3];photos_stage.catrev=field[5];
    photos_stage.total=field[6];photos_stage.offset=field[7];photos_stage.count=field[8];
    photos_stage.w=field[9];photos_stage.h=field[10];photos_stage.source_w=field[11];photos_stage.source_h=field[12];
    photos_stage.zoom=field[13];photos_stage.rotation=field[14];photos_stage.depth=photos_state.depth;
    copy_text(photos_stage.id,sizeof(photos_stage.id),part[20]);
    uint32_t entries=0,pixels=0,pixel_chunks=0,meta=0,name_part[7]={0},name_done[7]={0};
    for(unsigned guard=0;guard<2304;guard++){
        if(serial_readline_exact(line,sizeof(line),80000000u)<=0)goto malformed;
        count=nova_wire_split(line,sizeof(line),part,22);if(!count)goto malformed;
        uint32_t reply_rid;
        if(count<2||!nova_wire_u32(part[1],&reply_rid))goto malformed;
        if(photos_equal(part[0],"IMG1END")){
            uint32_t endrid,endrev;
            if(count!=4||reply_rid!=photos_stage.sid||!nova_wire_u32(part[2],&endrid)||endrid!=rid||
                !nova_wire_u32(part[3],&endrev)||endrev!=photos_stage.rev)goto malformed;
            if(kind==0){
                if(entries!=photos_stage.count||meta||pixels||pixel_chunks)goto malformed;
                for(uint32_t i=0;i<entries;i++)if(!name_done[i])goto malformed;
            }else{
                uint32_t crc;
                if(entries||meta!=1||pixels!=field[17]||pixel_chunks!=field[18]||!name_done[6])goto malformed;
                if(rle){if(!photos_rle_crc(pixels,(size_t)field[9]*field[10],&crc))goto malformed;}
                else crc=nova_wire_crc32(photos_encoded,pixels);
                if(crc!=want_crc)goto malformed;
            }
            if(kind==2){
                NOVA_PHOTO_THUMB *thumb=&photos_thumbs[thumb_index];
                if(!photos_raster_copy(thumb->pixels,16000,(size_t)field[9]*field[10],pixels,rle))goto malformed;
                thumb->w=field[9];thumb->h=field[10];thumb->source_w=field[11];thumb->source_h=field[12];thumb->valid=1;
                photos_state.rev=photos_stage.rev;
            }else{
                if(kind==1&&!photos_raster_copy(photos_decoded,PHOTO_PIXELS,(size_t)field[9]*field[10],pixels,rle))goto malformed;
                photos_state=photos_stage;
                if(kind==0)for(unsigned i=0;i<6;i++)photos_thumbs[i].valid=0;
                photos_status(kind?"PIXELS REELS - EXIF APPLIQUE - FOND CLAIR EAF2F8.":"GALERIE LOCALE - PNG / JPEG / BMP.");
            }
            p=9;copy_text(command,sizeof(command),"IMG1_ACK|");append_uint(command,&p,photos_state.sid);command[p++]='|';append_uint(command,&p,rid);
            command[p++]='|';append_uint(command,&p,photos_state.rev);command[p]=0;serial_send(command);return 1;
        }
        if(reply_rid!=rid)goto malformed;
        if(photos_equal(part[0],"IMG1ENTRY")){
            if(count!=5||kind||entries>=photos_stage.count||!photos_id(part[2]))goto malformed;
            for(uint32_t i=0;i<entries;i++)if(photos_equal(part[2],photos_stage.entries[i].id))goto malformed;
            NOVA_PHOTO_ENTRY *entry=&photos_stage.entries[entries++];copy_text(entry->id,sizeof(entry->id),part[2]);
            if(photos_equal(part[3],"DIR"))entry->kind=0;else if(photos_equal(part[3],"IMAGE"))entry->kind=1;else goto malformed;
            if(!photos_u64(part[4],&entry->size))goto malformed;
        }else if(photos_equal(part[0],"IMG1STR")){
            uint32_t index=6,sequence,last;size_t bytes;uint8_t *target;uint32_t *length;
            if(count!=7||!photos_equal(part[2],"NAME")||!photos_id(part[3])||!nova_wire_u32(part[4],&sequence)||
               !nova_wire_u32(part[5],&last)||last>1||photos_length(part[6])>192)goto malformed;
            if(!kind){for(index=0;index<entries;index++)if(photos_equal(part[3],photos_stage.entries[index].id))break;if(index==entries)goto malformed;}
            else if(!photos_equal(part[3],photos_stage.id))goto malformed;
            if(name_done[index]||sequence!=name_part[index]||sequence>10)goto malformed;
            if(index==6){target=photos_stage.name;length=&photos_stage.name_len;}
            else{target=photos_stage.entries[index].name;length=&photos_stage.entries[index].name_len;}
            if(!nova_wire_hex(part[6],photos_length(part[6]),target+*length,1024-*length,&bytes))goto malformed;
            if(!bytes||(!last&&bytes!=96u))goto malformed;
            *length+=(uint32_t)bytes;target[*length]=0;name_part[index]++;
            if(last){size_t columns;if(!*length||!nova_wire_utf8(target,*length,&columns))goto malformed;name_done[index]=1;}
        }else if(photos_equal(part[0],"IMG1META")){
            if(count!=4||!kind||meta++||(!photos_equal(part[2],"PNG")&&!photos_equal(part[2],"JPEG")&&!photos_equal(part[2],"BMP"))||!photos_equal(part[3],"EAF2F8"))goto malformed;
        }else if(photos_equal(part[0],"IMG1PIX")){
            uint32_t frame,sequence;size_t bytes;
            if(count!=5||!kind||!meta||!nova_wire_u32(part[2],&frame)||frame!=field[15]||!nova_wire_u32(part[3],&sequence)||
               sequence!=pixel_chunks||pixel_chunks>=field[18]||photos_length(part[4])>384||!photos_length(part[4])||
               !nova_wire_hex(part[4],photos_length(part[4]),photos_encoded+pixels,field[17]-pixels,&bytes))goto malformed;
            if(bytes!=(pixel_chunks+1u<field[18]?192u:field[17]-pixels))goto malformed;
            pixels+=(uint32_t)bytes;pixel_chunks++;
        }else goto malformed;
    }
malformed:
    photos_status("REPONSE PHOTOS INVALIDE - VUE CONSERVEE. REESSAYEZ.");return 0;
}

static void photos_load_thumbs(void){
    for(uint32_t i=0;i<photos_state.count;i++)if(photos_state.entries[i].kind){
        char args[80];int p=0;append_uint(args,&p,photos_state.catrev);args[p++]='|';
        for(unsigned j=0;j<32;j++)args[p++]=photos_state.entries[i].id[j];copy_text(args+p,(int)sizeof(args)-p,"|160|100");
        (void)photos_request("THUMB",args,(int)i);
    }
}
static void photos_start(void){if(!photos_state.loaded&&photos_request("ROOT",0,-1)){photos_state.depth=0;photos_load_thumbs();}}
static void photos_open_id(uint32_t catrev,const char *id){
    if(!photos_id(id)||!catrev){photos_status("IDENTITE PHOTO INVALIDE.");return;}
    photos_start();if(!photos_state.loaded)return;
    char args[80];int p=0;append_uint(args,&p,catrev);args[p++]='|';for(unsigned i=0;i<32;i++)args[p++]=id[i];copy_text(args+p,(int)sizeof(args)-p,"|512|320");
    if(photos_request("OPEN",args,-1))photos_state.depth=0;
}
static int photos_perform_action(int action){
    if(action==PHOTO_ACT_LEAVE)return 1;
    if(!photos_state.loaded){photos_start();return 0;}
    if(action>=PHOTO_ACT_ROW&&action<PHOTO_ACT_ROW+(int)photos_state.count&&!photos_state.kind){
        unsigned index=(unsigned)(action-PHOTO_ACT_ROW);uint32_t depth=photos_state.depth;int folder=!photos_state.entries[index].kind;
        char args[80];int p=0;append_uint(args,&p,photos_state.catrev);args[p++]='|';for(unsigned i=0;i<32;i++)args[p++]=photos_state.entries[index].id[i];copy_text(args+p,(int)sizeof(args)-p,"|512|320");
        if(photos_request("OPEN",args,-1)){photos_state.depth=depth+(folder?1u:0u);if(!photos_state.kind)photos_load_thumbs();}
    }else if(action==PHOTO_ACT_BACK){
        if(!photos_state.kind&&!photos_state.depth)return 1;
        uint32_t depth=photos_state.depth;int folder=!photos_state.kind;
        if(photos_request("BACK",0,-1)){photos_state.depth=depth-(folder&&depth?1u:0u);if(!photos_state.kind)photos_load_thumbs();}
    }else if(action==PHOTO_ACT_ROOT){if(photos_request("ROOT",0,-1)){photos_state.depth=0;photos_load_thumbs();}}
    else if(!photos_state.kind&&(action==PHOTO_ACT_PAGE_PREV||action==PHOTO_ACT_PAGE_NEXT)){
        uint32_t offset=photos_state.offset;
        if(action==PHOTO_ACT_PAGE_PREV){if(!offset)return 0;offset=offset>=6?offset-6:0;}
        else{if(offset+6>=photos_state.total)return 0;offset+=6;}
        char args[16];int p=0;append_uint(args,&p,offset);args[p]=0;if(photos_request("PAGE",args,-1))photos_load_thumbs();
    }else if(photos_state.kind&&(action==PHOTO_ACT_NEXT||action==PHOTO_ACT_PREV)){
        (void)photos_request(action==PHOTO_ACT_NEXT?"NEXT":"PREV",0,-1);
    }else if(photos_state.kind&&(action==PHOTO_ACT_FIT||action==PHOTO_ACT_ZOOM_PLUS||action==PHOTO_ACT_ZOOM_MINUS||action==PHOTO_ACT_ROTATE)){
        uint32_t zoom=photos_state.zoom,rotation=photos_state.rotation;
        if(action==PHOTO_ACT_ZOOM_PLUS)zoom=zoom<400?zoom*2:400;
        if(action==PHOTO_ACT_ZOOM_MINUS)zoom=zoom>100?zoom/2:100;
        if(action==PHOTO_ACT_FIT)zoom=100;
        if(action==PHOTO_ACT_ROTATE)rotation=(rotation+1)%4;
        char args[24];int p=0;append_uint(args,&p,zoom);args[p++]='|';append_uint(args,&p,rotation);args[p]=0;(void)photos_request("VIEW",args,-1);
    }
    return 0;
}
static int photos_key_action(int action,char input,int backspace,int tab){
    uint32_t options=photos_state.kind?7u:photos_state.count+4u;
    if(tab){photos_state.focus=(photos_state.focus+1u)%options;return PHOTO_ACT_NONE;}
    if(backspace)return PHOTO_ACT_BACK;
    if(input=='q'||input=='Q')return PHOTO_ACT_LEAVE;
    if(input=='r'||input=='R')return PHOTO_ACT_ROTATE;
    if(input=='f'||input=='F')return PHOTO_ACT_FIT;
    if(input=='+'||input=='=')return PHOTO_ACT_ZOOM_PLUS;
    if(input=='-')return PHOTO_ACT_ZOOM_MINUS;
    if(action==1||action==3){photos_state.focus=(photos_state.focus+options-1u)%options;return PHOTO_ACT_NONE;}
    if(action==2||action==4){photos_state.focus=(photos_state.focus+1u)%options;return PHOTO_ACT_NONE;}
    if(action==5){
        static const int image_actions[7]={PHOTO_ACT_PREV,PHOTO_ACT_NEXT,PHOTO_ACT_ZOOM_MINUS,PHOTO_ACT_ZOOM_PLUS,PHOTO_ACT_FIT,PHOTO_ACT_ROTATE,PHOTO_ACT_BACK};
        static const int dir_actions[4]={PHOTO_ACT_ROOT,PHOTO_ACT_PAGE_PREV,PHOTO_ACT_PAGE_NEXT,PHOTO_ACT_BACK};
        if(photos_state.kind)return image_actions[photos_state.focus%7];
        if(photos_state.focus<photos_state.count)return PHOTO_ACT_ROW+(int)photos_state.focus;
        return dir_actions[(photos_state.focus-photos_state.count)%4];
    }
    return PHOTO_ACT_NONE;
}

static void photos_card_rect(const NOVA_FRAMEBUFFER *f,int index,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);int gap=12;
    *w=(ww-40-2*gap)/3;*h=(wh-258-gap)/2;*x=wx+20+(index%3)*(*w+gap);*y=wy+126+(index/3)*(*h+gap);
}
static void photos_button_rect(const NOVA_FRAMEBUFFER *f,int index,int n,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);*w=(ww-40-(n-1)*8)/n;*h=48;*x=wx+20+index*(*w+8);*y=wy+wh-76;
}
static void photos_name_draw(const NOVA_FRAMEBUFFER *f,int x,int y,int width,const uint8_t *name,size_t length,int scale,uint32_t color){
    int whole=nova_text_width_u8(name,length,scale);if(whole<0)return;
    if(whole<=width){(void)nova_text_u8(f,x,y,width,name,length,scale,color);return;}
    size_t at=0,last=0;int reserve=18*scale;
    while(at<length){uint32_t code;size_t used;if(!nova_utf8_next(name+at,length-at,&code,&used))return;(void)code;at+=used;if(nova_text_width_u8(name,at,scale)>width-reserve)break;last=at;}
    (void)nova_text_u8(f,x,y,width,name,last,scale,color);int offset=nova_text_width_u8(name,last,scale);
    (void)nova_text_u8(f,x+offset,y,width-offset,(const uint8_t *)"...",3,scale,color);
}
static void photos_paint_pixels(const NOVA_FRAMEBUFFER *f,int x,int y,int area_w,int area_h,const uint16_t *pixels,uint32_t w,uint32_t h){
    if(area_w<=0||area_h<=0||!w||!h)return;
    int draw_w=(int)w,draw_h=(int)h;
    if(draw_w>area_w||draw_h>area_h){if((uint64_t)w*(uint32_t)area_h>(uint64_t)h*(uint32_t)area_w){draw_w=area_w;draw_h=(int)((uint64_t)h*(uint32_t)draw_w/w);}else{draw_h=area_h;draw_w=(int)((uint64_t)w*(uint32_t)draw_h/h);}}
    if(draw_w<1||draw_h<1)return;x+=(area_w-draw_w)/2;y+=(area_h-draw_h)/2;
    for(int row=0;row<draw_h;row++)for(int col=0;col<draw_w;col++)putp(f,x+col,y+row,nova_rgb565(pixels[(uint64_t)(uint32_t)row*h/(uint32_t)draw_h*w+(uint64_t)(uint32_t)col*w/(uint32_t)draw_w]));
}
static void photos_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);int scale=display_mode==DISPLAY_XL?3:(display_mode==DISPLAY_LARGE?2:1);
    fill(f,wx+4,wy+48,ww-8,wh-52,0x0d1d31);
    if(!photos_state.loaded){text(f,wx+22,wy+75,"PHOTOS LOCALES",2,0xeafaff);text(f,wx+22,wy+118,"OUVREZ UNE IMAGE PNG, JPEG OU BMP.",1,0x9abbd0);}
    else if(!photos_state.kind){
        text(f,wx+22,wy+63,"GALERIE",2,0xeafaff);
        char summary[64];int p=0;append_uint(summary,&p,photos_state.offset+(photos_state.count?1u:0u));summary[p++]='-';append_uint(summary,&p,photos_state.offset+photos_state.count);summary[p++]='/';append_uint(summary,&p,photos_state.total);copy_text(summary+p,(int)sizeof(summary)-p,"  |  PNG JPEG BMP");text(f,wx+22,wy+99,summary,1,0x9abbd0);
        for(uint32_t i=0;i<photos_state.count;i++){
            int x,y,w,h;photos_card_rect(f,(int)i,&x,&y,&w,&h);fill(f,x,y,w,h,0x102a40);border(f,x,y,w,h,photos_state.focus==i?0x8ffff8:0x315269,photos_state.focus==i?3:1);
            int name_h=11*scale+10,preview_h=h-name_h-22;
            if(!photos_state.entries[i].kind){icon_mark(f,x+w/2-16,y+10,APP_FILES,0x76d9ef);text(f,x+10,y+preview_h-8,"DOSSIER",1,0x9abbd0);}
            else if(photos_thumbs[i].valid){
                NOVA_PHOTO_THUMB *t=&photos_thumbs[i];photos_paint_pixels(f,x+8,y+6,w-16,preview_h-4,t->pixels,t->w,t->h);
                char dims[40];int p=0;append_uint(dims,&p,t->source_w);dims[p++]='x';append_uint(dims,&p,t->source_h);dims[p]=0;text(f,x+10,y+preview_h+1,dims,1,0x9abbd0);
            }else text(f,x+10,y+15,"APERCU INDISPONIBLE",1,0x9abbd0);
            photos_name_draw(f,x+10,y+h-name_h,w-20,photos_state.entries[i].name,photos_state.entries[i].name_len,scale,0xeafaff);
        }
    }else{
        photos_name_draw(f,wx+22,wy+61,ww-44,photos_state.name,photos_state.name_len,scale,0xeafaff);
        char info[100];int p=0;append_uint(info,&p,photos_state.source_w);info[p++]='x';append_uint(info,&p,photos_state.source_h);copy_text(info+p,(int)sizeof(info)-p,"  | ZOOM ");p=(int)photos_length(info);append_uint(info,&p,photos_state.zoom);info[p++]='%';copy_text(info+p,(int)sizeof(info)-p,"  | ROT ");p=(int)photos_length(info);append_uint(info,&p,photos_state.rotation*90u);info[p]=0;text(f,wx+22,wy+103,info,1,0x9abbd0);
        fill(f,wx+20,wy+126,ww-40,wh-258,0xeaf2f8);photos_paint_pixels(f,wx+20,wy+126,ww-40,wh-258,photos_decoded,photos_state.w,photos_state.h);
    }
    photos_name_draw(f,wx+22,wy+wh-116,ww-44,(const uint8_t *)photos_state.status,photos_length(photos_state.status),1,0x9abbd0);
    int n=photos_state.kind?7:4;
    static const char *image_labels[7]={"AVANT","APRES","ZOOM-","ZOOM+","AJUST.","ROT.","RETOUR"};
    static const char *dir_labels[4]={"RACINE","PAGE-","PAGE+","RETOUR"};
    for(int i=0;i<n;i++){
        int x,y,w,h;photos_button_rect(f,i,n,&x,&y,&w,&h);uint32_t focus=photos_state.kind?(uint32_t)i:photos_state.count+(uint32_t)i;
        fill(f,x,y,w,h,0x123247);border(f,x,y,w,h,photos_state.focus==focus?0x8ffff8:0x315269,photos_state.focus==focus?3:1);
        const char *label=photos_state.kind?image_labels[i]:dir_labels[i];int s=text_width(label,2)>w-8?1:2;text(f,x+(w-text_width(label,s))/2,y+(h-7*s)/2,label,s,0xeafaff);
    }
}
static int photos_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    if(!photos_state.kind)for(uint32_t i=0;i<photos_state.count;i++){int x,y,w,h;photos_card_rect(f,(int)i,&x,&y,&w,&h);if(mx>=x&&mx<x+w&&my>=y&&my<y+h){photos_state.focus=i;return PHOTO_ACT_ROW+(int)i;}}
    static const int image_actions[7]={PHOTO_ACT_PREV,PHOTO_ACT_NEXT,PHOTO_ACT_ZOOM_MINUS,PHOTO_ACT_ZOOM_PLUS,PHOTO_ACT_FIT,PHOTO_ACT_ROTATE,PHOTO_ACT_BACK};
    static const int dir_actions[4]={PHOTO_ACT_ROOT,PHOTO_ACT_PAGE_PREV,PHOTO_ACT_PAGE_NEXT,PHOTO_ACT_BACK};
    int n=photos_state.kind?7:4;
    for(int i=0;i<n;i++){int x,y,w,h;photos_button_rect(f,i,n,&x,&y,&w,&h);if(mx>=x&&mx<x+w&&my>=y&&my<y+h){photos_state.focus=photos_state.kind?(uint32_t)i:photos_state.count+(uint32_t)i;return photos_state.kind?image_actions[i]:dir_actions[i];}}
    return PHOTO_ACT_NONE;
}
#endif
