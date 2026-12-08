#ifndef NOVA_DESIGN_L16_H
#define NOVA_DESIGN_L16_H
/* L16 has only layout helpers and palette; no I/O and no global state.
 * This leaves the verified R8.18/L15 input, drivers and network untouched. */
typedef struct {int x,y,w,h;} NOVA_L16_RECT;
typedef struct {NOVA_L16_RECT panel,entry;} NOVA_L16_WEB_HOME;
static inline NOVA_L16_WEB_HOME nova_l16_web_home(int x,int y,int w,int h){
    NOVA_L16_WEB_HOME g={0};
    if(w<480||h<470)return g; /* narrow screen keeps the old safe layout */
    g.panel=(NOVA_L16_RECT){x+20,y+188,w-40,120};
    g.entry=(NOVA_L16_RECT){x+112,y+250,w-224,38};
    return g;
}
/* Read-only future-modules information card. It is not a button and never
 * requests camera, mic, EEG, biometric data or physical device access. */
static inline NOVA_L16_RECT nova_l16_access_future_card(int x,int y,int w,int h){
    NOVA_L16_RECT r={0};
    if(w<584||h<490)return r;
    r=(NOVA_L16_RECT){x+34,y+348,w-68,74};
    return r;
}
static inline int nova_l16_hit(NOVA_L16_RECT r,int mx,int my){
    return r.w>0&&r.h>0&&mx>=r.x&&my>=r.y&&mx<r.x+r.w&&my<r.y+r.h;
}
#endif
