#ifndef NOVA_UI_H
#define NOVA_UI_H
#include <stdint.h>

/* Geometry/state only: no allocator, renderer, host I/O or application policy.
 * Canvas drawing and inverse input share the approved 800x600 sample space.
 * Native application windows may use the same rectangles in screen space. */
#define NOVA_UI_CANVAS_W 800u
#define NOVA_UI_CANVAS_H 600u
typedef struct {int x,y,w,h;} NOVA_UI_RECT;
enum {NOVA_UI_VISIBLE=1u,NOVA_UI_ENABLED=2u};
typedef struct {int id;NOVA_UI_RECT rect;unsigned flags;} NOVA_UI_CONTROL;
enum {NOVA_UI_HIT_NONE=0,NOVA_UI_HIT_ACTIVE=1,NOVA_UI_HIT_DISABLED=2};

static inline int nova_ui_contains(NOVA_UI_RECT r,int x,int y){
    return r.w>0&&r.h>0&&x>=r.x&&y>=r.y&&
           (int64_t)x<(int64_t)r.x+r.w&&(int64_t)y<(int64_t)r.y+r.h;
}
static inline int nova_ui_canvas_point(uint32_t width,uint32_t height,int mx,int my,int *x,int *y){
    if(!width||!height||mx<0||my<0||(uint32_t)mx>=width||(uint32_t)my>=height)return 0;
    *x=(int)((uint64_t)(uint32_t)mx*NOVA_UI_CANVAS_W/width);
    *y=(int)((uint64_t)(uint32_t)my*NOVA_UI_CANVAS_H/height);return 1;
}
static inline NOVA_UI_RECT nova_ui_screen_rect(NOVA_UI_RECT r,uint32_t width,uint32_t height){
    NOVA_UI_RECT empty={0,0,0,0};
    if(!width||!height||width>2147483647u||height>2147483647u||r.x<0||r.y<0||r.w<=0||r.h<=0||
       r.x>800||r.y>600||r.w>800-r.x||r.h>600-r.y)return empty;
    int left=(int)(((uint64_t)(uint32_t)r.x*width+799u)/800u);
    int top=(int)(((uint64_t)(uint32_t)r.y*height+599u)/600u);
    int right=(int)(((uint64_t)(uint32_t)(r.x+r.w)*width+799u)/800u);
    int bottom=(int)(((uint64_t)(uint32_t)(r.y+r.h)*height+599u)/600u);
    NOVA_UI_RECT result={left,top,right-left,bottom-top};return result;
}
static inline int nova_ui_pick(const NOVA_UI_CONTROL *controls,int count,int x,int y,int *id){
    if(id)*id=-1;
    if(!controls)return NOVA_UI_HIT_NONE;
    /* Last drawn visible control takes priority in an overlap. */
    for(int i=count-1;i>=0;i--){
        if(!(controls[i].flags&NOVA_UI_VISIBLE)||!nova_ui_contains(controls[i].rect,x,y))continue;
        if(id)*id=controls[i].id;
        return controls[i].flags&NOVA_UI_ENABLED?NOVA_UI_HIT_ACTIVE:NOVA_UI_HIT_DISABLED;
    }
    return NOVA_UI_HIT_NONE;
}
static inline int nova_ui_focus_move(const NOVA_UI_CONTROL *controls,int count,int current,int direction){
    if(!controls||count<=0)return -1;
    int index=direction<0?0:count-1;
    for(int i=0;i<count;i++)if(controls[i].id==current){index=i;break;}
    for(int visited=0;visited<count;visited++){
        index=(index+(direction<0?count-1:1))%count;
        if((controls[index].flags&(NOVA_UI_VISIBLE|NOVA_UI_ENABLED))==(NOVA_UI_VISIBLE|NOVA_UI_ENABLED))return controls[index].id;
    }
    return -1;
}
#endif
