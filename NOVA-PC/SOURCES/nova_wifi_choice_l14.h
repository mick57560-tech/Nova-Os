#ifndef NOVA_WIFI_CHOICE_L14_H
#define NOVA_WIFI_CHOICE_L14_H
/* Read-only selection of Windows-visible Wi-Fi networks. The selected index
 * is NOT a connection request, does NOT expose credentials and is NEVER logged
 * with the SSID. The physical Wi-Fi adapter stays owned by Windows. */
typedef struct { int index; } NOVA_WIFI_CHOICE;
static inline void nova_wifi_choice_reset(NOVA_WIFI_CHOICE *c){if(c)c->index=-1;}
static inline int nova_wifi_choice_pick(NOVA_WIFI_CHOICE *c,const NOVA_HOST_WIFI *w,int idx){
    if(!c||!w||w->state!=NOVA_HOST_WIFI_FOUND||idx<0||idx>=w->received)return 0;
    c->index=idx;return 1;
}
static inline int nova_wifi_choice_move(NOVA_WIFI_CHOICE *c,const NOVA_HOST_WIFI *w,int step){
    if(!c||!w||w->state!=NOVA_HOST_WIFI_FOUND||w->received<1)return 0;
    int idx=c->index;if(idx<0)idx=step<0?w->received-1:0;
    else{idx+=step;if(idx<0)idx=0;if(idx>=w->received)idx=w->received-1;}
    return nova_wifi_choice_pick(c,w,idx);
}
#endif
