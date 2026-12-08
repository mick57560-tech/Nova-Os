#ifndef NOVA_WEB_FIND_H
#define NOVA_WEB_FIND_H
#include "nova_text.h"
#include "nova_ui.h"

/* Separate from the editable URL. No clipboard, DOM, JS or host path here. */
enum {WEB_FIND_OPEN=200,WEB_FIND_START,WEB_FIND_PREV,WEB_FIND_NEXT,WEB_FIND_CLOSE,WEB_FIND_PASTE_BLOCKED};
typedef struct {uint8_t query[193];size_t length;unsigned active,focus,started;uint32_t started_id;} NOVA_WEB_FIND_STATE;
static NOVA_WEB_FIND_STATE web_find_state;
static inline int web_find_active(void){return web_find_state.active!=0;}
static void web_find_reset(void){memset(&web_find_state,0,sizeof(web_find_state));}
static void web_find_message(const char *message){web_error(message);}
static int web_find_valid(void){size_t count=0;return web_find_state.length&&web_find_state.length<=192&&nova_wire_utf8(web_find_state.query,web_find_state.length,&count)&&count&&count<=96;}

static int web_find_action_enabled(int action){
    if(web_find_state.active&&action==WEB_ACT_PASTE)return 0;
    if(action<WEB_FIND_OPEN||action>WEB_FIND_PASTE_BLOCKED)return -1;
    if(action==WEB_FIND_OPEN)return web_state.loaded;
    if(action==WEB_FIND_CLOSE||action==WEB_FIND_PASTE_BLOCKED)return web_find_state.active;
    if(!web_find_state.active||!web_state.loaded||!web_find_valid())return 0;
    if(action==WEB_FIND_START)return 1;
    return web_find_state.started&&web_find_state.started_id==(uint32_t)web_state.page_id;
}
static void web_find_append(unsigned input){
    if(input<32u||(input>=127u&&input<160u))return;
    size_t count=0;if(!nova_wire_utf8(web_find_state.query,web_find_state.length,&count))return;
    size_t bytes=input<128u?1u:2u;
    if(count>=96u||web_find_state.length+bytes>192u){web_find_message("LIMITE RECHERCHE : 96 CARACTERES / 192 OCTETS.");return;}
    if(bytes==1u)web_find_state.query[web_find_state.length++]=(uint8_t)input;
    else{web_find_state.query[web_find_state.length++]=(uint8_t)(0xc0u|(input>>6));web_find_state.query[web_find_state.length++]=(uint8_t)(0x80u|(input&63u));}
    web_find_state.query[web_find_state.length]=0;web_find_state.started=0;
}
/* -1 passes to legacy Web input; zero consumes the event without an action. */
static int web_find_key_action(int action,char input,int backspace,int tab){
    if(!web_find_state.active)return !web_state.focus&&(input=='s'||input=='S')?WEB_FIND_OPEN:-1;
    if(tab){web_find_state.focus=(web_find_state.focus+1u)%5u;return 0;}
    if(backspace){
        web_find_state.focus=0;
        if(web_find_state.length){do{web_find_state.length--;}while(web_find_state.length&&(web_find_state.query[web_find_state.length]&0xc0u)==0x80u);web_find_state.query[web_find_state.length]=0;web_find_state.started=0;}
        return 0;
    }
    if(action==5){static const int targets[5]={WEB_FIND_START,WEB_FIND_START,WEB_FIND_PREV,WEB_FIND_NEXT,WEB_FIND_CLOSE};return targets[web_find_state.focus%5u];}
    if(action==1||action==3){web_find_state.focus=2;return WEB_FIND_PREV;}
    if(action==2||action==4){web_find_state.focus=3;return WEB_FIND_NEXT;}
    if((unsigned char)input>=32u){web_find_state.focus=0;web_find_append((unsigned char)input);}
    return 0;
}
static int web_find_perform_action(int action){
    if(web_find_state.active&&action==WEB_ACT_PASTE)action=WEB_FIND_PASTE_BLOCKED;
    if(web_find_state.active&&action==WEB_ACT_GO)action=WEB_FIND_START;
    if(action<WEB_FIND_OPEN||action>WEB_FIND_PASTE_BLOCKED){
        if(action==WEB_ACT_ADDRESS||action==WEB_ACT_NEW)web_find_state.active=0;
        return 0;
    }
    if(action==WEB_FIND_CLOSE){web_find_state.active=0;web_state.focus=1;return 1;}
    if(action==WEB_FIND_PASTE_BLOCKED){web_find_message("COLLAGE DISPONIBLE DANS ADRESSE, PAS DANS LA RECHERCHE.");return 1;}
    if(!web_state.loaded){web_find_message("CHARGEZ D ABORD UNE PAGE POUR CHERCHER SON TEXTE.");return 1;}
    if(action==WEB_FIND_OPEN){
        web_find_state.active=1;web_find_state.focus=0;web_state.focus=0;
        if(web_find_state.started_id!=(uint32_t)web_state.page_id)web_find_state.started=0;
        return 1;
    }
    if(!web_find_state.active||!web_find_valid()){web_find_message("SAISISSEZ UN TEXTE PUIS ENTREE POUR CHERCHER.");return 1;}
    if(action!=WEB_FIND_START&&(!web_find_state.started||web_find_state.started_id!=(uint32_t)web_state.page_id)){
        web_find_state.focus=0;
        web_find_message("TEXTE MODIFIE : ENTREE POUR COMMENCER LA RECHERCHE.");return 1;
    }
    char command[448];int p=10;copy_text(command,sizeof(command),"WEB2_FIND|");append_uint(command,&p,(uint32_t)web_state.page_id);command[p++]='|';
    static const char hex[]="0123456789ABCDEF";
    for(size_t i=0;i<web_find_state.length;i++){command[p++]=hex[web_find_state.query[i]>>4];command[p++]=hex[web_find_state.query[i]&15u];}
    command[p++]='|';const char *operation=action==WEB_FIND_START?"START":action==WEB_FIND_NEXT?"NEXT":"PREV";
    for(size_t i=0;operation[i];i++)command[p++]=operation[i];command[p++]='|';append_uint(command,&p,(uint32_t)web_page_capacity(0));command[p]=0;
    int before=web_state.page_id;
    /* Shared web_request supplies SYNC and its whole transaction deadline. */
    web_request(command,-2,0,0);
    if(web_state.loaded&&web_state.mode==0&&web_state.page_id>before){web_find_state.started=1;web_find_state.started_id=(uint32_t)web_state.page_id;}
    return 1;
}

static NOVA_UI_RECT web_find_rect(const NOVA_FRAMEBUFFER *f,int action){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;NOVA_UI_RECT r={0,0,0,0};
    if(action==WEB_FIND_OPEN){
        if(web_find_state.active)web_button_rect(f,WEB_ACT_ADDRESS,&r.x,&r.y,&r.w,&r.h);
        else{r.x=x+w-140;r.y=y+146;r.w=120;r.h=34;}return r;
    }
    if(action==WEB_FIND_START){web_button_rect(f,WEB_ACT_GO,&r.x,&r.y,&r.w,&r.h);return r;}
    if(action==WEB_FIND_PREV||action==WEB_FIND_NEXT||action==WEB_FIND_CLOSE){
        r.x=x+w-(action==WEB_FIND_PREV?380:action==WEB_FIND_NEXT?260:140);r.y=y+146;r.w=action==WEB_FIND_CLOSE?120:110;r.h=34;
    }
    return r;
}
static int web_find_mouse_action(const NOVA_FRAMEBUFFER *f,int x,int y){
    static const int actions[5]={WEB_FIND_OPEN,WEB_FIND_START,WEB_FIND_PREV,WEB_FIND_NEXT,WEB_FIND_CLOSE};
    for(unsigned i=0;i<(web_find_state.active?5u:1u);i++){
        NOVA_UI_RECT r=web_find_rect(f,actions[i]);
        if(nova_ui_contains(r,x,y)){
            if(!web_find_action_enabled(actions[i]))return 0;
            web_find_state.focus=i==0?0u:i==1?1u:i==2?2u:i==3?3u:4u;return actions[i];
        }
    }
    if(web_find_state.active){int wx,wy,w,h;window_rect(f,&wx,&wy,&w,&h);(void)h;if(x>=wx+20&&x<wx+w-20&&y>=wy+146&&y<wy+182)return 0;}
    return -1;
}
static void web_find_button(const NOVA_FRAMEBUFFER *f,int action,const char *label,unsigned focus){
    NOVA_UI_RECT r=web_find_rect(f,action);int enabled=web_find_action_enabled(action);
    fill(f,r.x,r.y,r.w,r.h,0x10283b);border(f,r.x,r.y,r.w,r.h,web_find_state.active&&web_find_state.focus==focus?0xffcf7a:0x367183,2);
    int scale=text_width(label,2)>r.w-14?1:2;text(f,r.x+(r.w-text_width(label,scale))/2,r.y+(r.h-7*scale)/2,label,scale,enabled?0xeafaff:0x718292);
}
static void web_find_draw(const NOVA_FRAMEBUFFER *f,int mode){
    if(!web_find_state.active){web_find_button(f,WEB_FIND_OPEN,"CHERCHER",0);NOVA_UI_RECT r=web_find_rect(f,WEB_FIND_OPEN);text(f,r.x+r.w-11,r.y+r.h-9,"S",1,0xffcf7a);return;}
    NOVA_UI_RECT r=web_find_rect(f,WEB_FIND_OPEN);fill(f,r.x,r.y,r.w,r.h,0x071524);border(f,r.x,r.y,r.w,r.h,web_find_state.focus==0?0xffcf7a:0x367183,2);
    int scale=mode==DISPLAY_XL?3:2;size_t start=0;
    while(start<web_find_state.length&&nova_text_width_u8(web_find_state.query+start,web_find_state.length-start,scale)>r.w-20-(start?18*scale:0)){
        uint32_t code;size_t used;if(!nova_utf8_next(web_find_state.query+start,web_find_state.length-start,&code,&used))break;(void)code;start+=used;
    }
    int tx=r.x+10;
    if(start){text(f,tx,r.y+5,"...",scale,0x9abbd0);tx+=18*scale;}
    if(web_find_state.length)(void)nova_text_u8(f,tx,r.y+4,r.x+r.w-10-tx,web_find_state.query+start,web_find_state.length-start,scale,0xeafaff);
    else fit_text(f,tx,r.y+12,r.w-20,"Rechercher dans cette page",2,0x9abbd0);
    web_find_button(f,WEB_FIND_START,"TROUVER",1);
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;fill(f,x+20,y+146,w-40,36,0x0d1d31);
    text(f,x+20,y+147,"RECHERCHE",2,0x8ffff8);fit_text(f,x+20,y+169,w-440,"TAB : CHAMP ET COMMANDES",1,0x9abbd0);
    web_find_button(f,WEB_FIND_PREV,"AVANT",2);web_find_button(f,WEB_FIND_NEXT,"APRES",3);web_find_button(f,WEB_FIND_CLOSE,"ADRESSE",4);
    fill(f,x+272,y+h-50,w-292,44,0x0d1d31);
    fit_text(f,x+272,y+h-46,w-292,"FLECHES : RESULTATS | ENTREE : ACTIVER",1,0x9abbd0);
    fit_text(f,x+272,y+h-28,w-292,"TAB : CHAMP / COMMANDES | ECHAP : FERMER WEB",1,0x9abbd0);
}
#endif
