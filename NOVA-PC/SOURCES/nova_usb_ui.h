#ifndef NOVA_USB_UI_H
#define NOVA_USB_UI_H
#define NOVA_USB_DESKTOP_ROUTING 1
#include "nova_usb_input.h"
/* Included after the existing native UI/actions. Shared consumers, no ports,
 * controller or firmware calls. Only the xHCI completion path calls this in
 * the live USB-only kernel; tests are explicitly synthetic report tests. */
typedef struct {
    const NOVA_FRAMEBUFFER *frame;NOVA_MOUSE *mouse;
    int *selected,*app,*gaze,*notice,*mode,*origin;
} NOVA_USB_UI;

static void nova_usb_ui_trace(const char *tag,uint32_t a,uint32_t b,uint32_t c){
    if(!nova_diag_enabled)return;
    char line[100];copy_text(line,sizeof(line),"NOVA6|");int p=6;
    for(int i=0;tag[i]&&i<28;i++){char v=tag[i];if((v<'A'||v>'Z')&&v!='_')return;line[p++]=v;}
    line[p++]='|';append_uint(line,&p,a);line[p++]='|';append_uint(line,&p,b);line[p++]='|';append_uint(line,&p,c);line[p]=0;nova_diag_emit(line);
}
static int nova_usb_demo_feed(uint32_t cp,int backspace){
    if(backspace){if(!nova_usb_demo_bytes)return 0;unsigned n=nova_usb_demo_bytes-1u;while(n&&((uint8_t)nova_usb_demo_text[n]&0xc0u)==0x80u)n--;nova_usb_demo_bytes=n;nova_usb_demo_text[n]=0;return 1;}
    if(cp<32u||cp==127u||cp>0x10ffffu||(cp>=0xd800u&&cp<=0xdfffu))return 0;
    unsigned count=0;for(unsigned i=0;i<nova_usb_demo_bytes;i++)if(((uint8_t)nova_usb_demo_text[i]&0xc0u)!=0x80u)count++;
    if(count>=24u)return 0;
    uint8_t b[4];unsigned n;
    if(cp<0x80u){b[0]=(uint8_t)cp;n=1;}
    else if(cp<0x800u){b[0]=(uint8_t)(0xc0u|(cp>>6));b[1]=(uint8_t)(0x80u|(cp&63u));n=2;}
    else if(cp<0x10000u){b[0]=(uint8_t)(0xe0u|(cp>>12));b[1]=(uint8_t)(0x80u|((cp>>6)&63u));b[2]=(uint8_t)(0x80u|(cp&63u));n=3;}
    else{b[0]=(uint8_t)(0xf0u|(cp>>18));b[1]=(uint8_t)(0x80u|((cp>>12)&63u));b[2]=(uint8_t)(0x80u|((cp>>6)&63u));b[3]=(uint8_t)(0x80u|(cp&63u));n=4;}
    if(nova_usb_demo_bytes+n>=sizeof(nova_usb_demo_text))return 0;
    for(unsigned i=0;i<n;i++)nova_usb_demo_text[nova_usb_demo_bytes++]=(char)b[i];nova_usb_demo_text[nova_usb_demo_bytes]=0;return 1;
}
static void nova_usb_ui_event(void *context,const NOVA_HID_EVENT *event){
    NOVA_USB_UI *u=context;NOVA_USB_INPUT input;
    if(!u||!u->frame||!u->mouse||!u->selected||!u->app||!u->gaze||!u->notice||!u->mode||!u->origin||!nova_usb_input_from_hid(event,&input))return;
    const NOVA_FRAMEBUFFER *f=u->frame;NOVA_MOUSE *m=u->mouse;
    int selected=*u->selected,app=*u->app,gaze=*u->gaze,notice=*u->notice,mode=*u->mode,origin=*u->origin;
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
    /* Virtual key coordinates can reveal text. Suppress pointer and key
     * diagnostics for the two research text targets, including transitions. */
    int trace_prior_app=app;
#endif
    int redraw=0;
    if(input.kind==NOVA_HID_POINTER){
        NOVA_USB_POINTER p={m->x,m->y,(uint8_t)m->buttons,0,0,0};
        if(!nova_usb_pointer_update(&p,&input,(int)f->width,(int)f->height))return;
        m->x=p.x;m->y=p.y;m->buttons=p.buttons;m->left_pressed=p.left_pressed;m->right_pressed=p.right_pressed;
        int old_selected=selected;redraw=m->left_pressed;
        int l34pw=app<0?nova_l34_power_mouse(f,m->x,m->y,m->left_pressed):0;
        if(l34pw){redraw=l34pw==1;}
        else if(app<0){
            if(flow_mode==FLOW_HOME){
                if(dock_keyboard_focus>=0){dock_keyboard_focus=-1;redraw=1;}
                if(flow_home_focus>=0){flow_home_focus=-1;redraw=1;}
                int hover=flow_mouse_choice(f,m->x,m->y);if(hover!=flow_home_hover){flow_home_hover=hover;redraw=1;}
                (void)dock_set_hover(f,m->x,m->y);
            }else if(dock_hover>=0){(void)dock_set_hover(f,-1,-1);redraw=1;}
            if(flow_mode==FLOW_HOME&&m->left_pressed&&dock_hit_at(f,m->x,m->y)>=0){
                int index=dock_hit_at(f,m->x,m->y);if(index==0)flow_mode=FLOW_TOOLS;else app=dock_apps[index];
                gaze=notice=0;origin=ORIGIN_MOUSE;redraw=1;if(app>=0)app=nova_app_open(app,origin,&mode);
            }else if((flow_mode==FLOW_HOME||flow_mode==FLOW_LIBRARY)&&m->left_pressed&&nova_approved_sidebar_action(f,m->x,m->y)!=SIDEBAR_NONE){
                int action=nova_approved_sidebar_action(f,m->x,m->y);
                if(action==SIDEBAR_TOOLS)flow_mode=FLOW_TOOLS;
                else if(action==SIDEBAR_HOME)(void)flow_perform(FLOW_ACTION_HOME);
                else if(action==SIDEBAR_CREATION){flow_selected=1;(void)flow_perform(FLOW_ACTION_CHOOSE);}
                else app=action;
                origin=ORIGIN_MOUSE;redraw=1;if(app>=0)app=nova_app_open(app,origin,&mode);
            }else if(flow_mode==FLOW_TOOLS){
                if(m->left_pressed&&flow_mouse_action(f,m->x,m->y)==FLOW_ACTION_HOME){(void)flow_perform(FLOW_ACTION_HOME);redraw=1;origin=ORIGIN_MOUSE;}
                else{int hit=tile_at(f,m->x,m->y);if(hit>=0)selected=hit;if(m->left_pressed&&hit>=0){gaze=notice=0;origin=ORIGIN_MOUSE;app=nova_app_open(hit,origin,&mode);}}
            }else{
                int choice=flow_mouse_choice(f,m->x,m->y);
                if(choice>=0&&flow_mode==FLOW_DETAIL&&flow_detail_selected!=choice){flow_detail_selected=choice;redraw=1;}
                if(m->left_pressed){int action=flow_mouse_action(f,m->x,m->y);if(action!=FLOW_ACTION_NONE){if(flow_mode==FLOW_HOME&&action==FLOW_ACTION_CHOOSE&&choice>=0)flow_selected=choice;int target=flow_perform(action);origin=ORIGIN_MOUSE;redraw=1;if(target>=0){gaze=notice=0;app=action==FLOW_ACTION_RESUME?nova_app_resume(origin,&mode):nova_app_open(target,origin,&mode);}}}
            }
        }else if(m->left_pressed){origin=ORIGIN_MOUSE;app=nova_app_mouse(f,app,m->x,m->y,origin,&mode);}
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
        if(trace_prior_app!=APP_WEB&&trace_prior_app!=APP_ABOUT&&app!=APP_WEB&&app!=APP_ABOUT)
#endif
            nova_usb_ui_trace("POINTER",(uint32_t)m->x,(uint32_t)m->y,(uint32_t)m->buttons);
        if(redraw||selected!=old_selected){if(app<0)desktop(f,selected,m,gaze,notice,mode,origin);else window(f,app,m,mode,origin);}else render_move_cursor(f,m);
    }else{
        int a=input.action;char typed=input.codepoint<128u?(char)input.codepoint:0;origin=ORIGIN_KEYBOARD;
        if(input.release){(void)nova_app_key(app,a,typed,input.backspace,input.tab,input.escape,1,origin,&mode);(void)nova_tools_key(&selected,a,typed,input.tab,1,origin,&mode);}
        else{
            if(app==APP_ABOUT&&(input.backspace||input.codepoint>=32u)){
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
                (void)nova_usb_demo_feed(input.codepoint,input.backspace);
#else
                if(nova_usb_demo_feed(input.codepoint,input.backspace))nova_usb_ui_trace("TEXT",nova_usb_demo_bytes,0,0);
#endif
            }else if(app>=0)app=nova_app_key(app,a,typed,input.backspace,input.tab,input.escape,0,origin,&mode);
            else if(nova_l34_power_open){if(a==6||input.escape)nova_l34_power_open=0;}
            else if(flow_mode==FLOW_TOOLS)app=nova_tools_key(&selected,a,typed,input.tab,0,origin,&mode);
            else{
                int action=FLOW_ACTION_NONE,target=-2;
                if(!(a==5&&nova_route_enter_held)){
                    if(flow_mode==FLOW_HOME&&home_dock_key(a,input.tab,&target)){
                        if(a==5)nova_route_enter_held=1;if(target==-1)flow_mode=FLOW_TOOLS;else if(target>=0){gaze=notice=0;app=nova_app_open(target,origin,&mode);}
                    }else if(flow_mode==FLOW_HOME){
                        if(a==1||a==3)flow_home_navigate(-1);else if(a==2||a==4)flow_home_navigate(1);
                        else if(a==5){nova_route_enter_held=1;flow_home_focus=flow_selected;action=flow_selected==4?FLOW_ACTION_LIBRARY:FLOW_ACTION_CHOOSE;}
                        else if(typed=='t'||typed=='T')action=FLOW_ACTION_TOOLS;
                        else if(typed=='d'||typed=='D')action=FLOW_ACTION_TOUR;
                        else if(typed=='r'||typed=='R')action=FLOW_ACTION_RESUME;
                        else if((typed=='m'||typed=='M')&&!motion_key_down){motion_key_down=1;(void)nova_preferences_set_from(CFG_FIELD_MOTION,!dock_motion_reduced,&mode,origin);}
                    }else if(flow_mode==FLOW_LIBRARY){
                        if(a==1||a==3)flow_library_navigate(-1);
                        else if(a==2||a==4)flow_library_navigate(1);
                        else if(a==6)action=FLOW_ACTION_HOME;
                        else if(a==5){nova_route_enter_held=1;action=flow_library_selected_action();}
                    }else{
                        if(a==1||a==3)flow_detail_navigate(-1);else if(a==2||a==4)flow_detail_navigate(1);
                        else if(a==6)action=FLOW_ACTION_BACK;
                        else if(a==5){nova_route_enter_held=1;action=flow_detail_selected==0?FLOW_ACTION_START:flow_detail_selected==1?(flow_mode==FLOW_TOUR?FLOW_ACTION_NEXT:FLOW_ACTION_BACK):(flow_mode==FLOW_TOUR?FLOW_ACTION_HOME:FLOW_ACTION_TOOLS);}
                    }
                    if(action!=FLOW_ACTION_NONE){target=flow_perform(action);if(target>=0){gaze=notice=0;app=action==FLOW_ACTION_RESUME?nova_app_resume(origin,&mode):nova_app_open(target,origin,&mode);}}
                }
            }
            /* Only action classes are logged; no usage, character or report bytes. */
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
            if(trace_prior_app!=APP_WEB&&trace_prior_app!=APP_ABOUT&&app!=APP_WEB&&app!=APP_ABOUT)
#endif
                nova_usb_ui_trace("KEY_ACTION",(uint32_t)a,(uint32_t)input.tab,(uint32_t)input.backspace);
            if(app<0)desktop(f,selected,m,gaze,notice,mode,origin);else window(f,app,m,mode,origin);
        }
    }
    *u->selected=selected;*u->app=app;*u->gaze=gaze;*u->notice=notice;*u->mode=mode;*u->origin=origin;
}
#endif
