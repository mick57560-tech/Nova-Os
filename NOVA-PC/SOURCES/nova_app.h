#ifndef NOVA_APP_H
#define NOVA_APP_H
#include "nova_ui.h"

/* Shared application chrome, using the existing native scene primitives.
 * Include after window_rect(), flow_cosmos(), topbar() and text primitives. */
static inline NOVA_UI_RECT nova_app_close_rect(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    NOVA_UI_RECT result={x+w-48,y+7,34,32};return result;
}
static inline int nova_app_close_hit(const NOVA_FRAMEBUFFER *f,int mx,int my){
    return nova_ui_contains(nova_app_close_rect(f),mx,my);
}
static inline void nova_app_chrome(const NOVA_FRAMEBUFFER *f,const char *title,int display_mode,int origin){
    flow_cosmos(f);topbar(f,display_mode,origin==ORIGIN_GAZE);
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    fill(f,x+8,y+8,w,h,0x030812);fill(f,x,y,w,h,0x0d1d31);border(f,x,y,w,h,0x4ee9de,2);
    fill(f,x,y,w,46,0x102b3f);fit_text(f,x+20,y+15,w-90,title,2,0xeafaff);
    NOVA_UI_RECT close=nova_app_close_rect(f);
    fill(f,close.x,close.y,close.w,close.h,0x2a1a2a);border(f,close.x,close.y,close.w,close.h,0x8c6fe8,1);
    text(f,close.x+9,close.y+7,"X",2,0xeafaff);
}
#endif
