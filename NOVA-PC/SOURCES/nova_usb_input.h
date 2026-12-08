#ifndef NOVA_USB_INPUT_H
#define NOVA_USB_INPUT_H
#include "nova_hid.h"

/* Events come only from an owned USB transfer, through the R5 HID decoder.
 * This adapter owns no controller and cannot establish enumeration by itself.
 * The sole layout consumed by the initial desktop is FR AZERTY. */
typedef struct {
    uint32_t kind,codepoint;
    uint8_t action,tab,backspace,escape,release,buttons;
    int16_t dx,dy;
} NOVA_USB_INPUT;
typedef struct {
    int32_t x,y;
    uint8_t buttons,left_pressed,right_pressed,reserved;
} NOVA_USB_POINTER;

static inline int nova_usb_input_from_hid(const NOVA_HID_EVENT *event,NOVA_USB_INPUT *out){
    if(!event||!out||event->transport!=NOVA_HID_TRANSPORT_USB_HID)return 0;
    for(unsigned i=0;i<3;i++)if(event->reserved[i])return 0;
    NOVA_USB_INPUT next={0};next.kind=event->type;
    if(event->type==NOVA_HID_KEY){
        if(event->down>1u||event->buttons||event->dx||event->dy||event->usage>255u)return 0;
        if(event->codepoint>0x10ffffu||(event->codepoint>=0xd800u&&event->codepoint<=0xdfffu))return 0;
        next.release=(uint8_t)!event->down;
        next.codepoint=event->down?event->codepoint:nova_hid_codepoint(NOVA_HID_FR_AZERTY,(uint8_t)event->usage,0);
        switch(event->usage){
            case 0x52:next.action=1;break;case 0x51:next.action=2;break;
            case 0x50:next.action=3;break;case 0x4f:next.action=4;break;
            case 0x28:case 0x58:next.action=5;break;
            case 0x29:next.action=6;next.escape=1;break;
            case 0x2a:next.action=6;next.backspace=1;break;
            case 0x2b:next.tab=1;break;
            default:if(next.codepoint=='i'||next.codepoint=='I')next.action=7;break;
        }
    }else if(event->type==NOVA_HID_POINTER){
        if(event->usage||event->down||event->modifiers||event->codepoint||event->buttons>7u)return 0;
        next.dx=event->dx;next.dy=event->dy;next.buttons=event->buttons;
    }else return 0;
    *out=next;return 1;
}

static inline int nova_usb_pointer_update(NOVA_USB_POINTER *pointer,const NOVA_USB_INPUT *event,int width,int height){
    if(!pointer||!event||event->kind!=NOVA_HID_POINTER||event->buttons>7u)return 0;
    if(width<1||height<1||width>16384||height>16384||pointer->reserved||pointer->buttons>7u||
       pointer->x<0||pointer->x>=width||pointer->y<0||pointer->y>=height)return 0;
    NOVA_USB_POINTER next=*pointer;
    int x=next.x+(int)event->dx,y=next.y+(int)event->dy;
    if(x<0)x=0;if(x>=width)x=width-1;if(y<0)y=0;if(y>=height)y=height-1;
    next.x=x;next.y=y;
    next.left_pressed=(uint8_t)((event->buttons&1u)&&!(next.buttons&1u));
    next.right_pressed=(uint8_t)((event->buttons&2u)&&!(next.buttons&2u));
    next.buttons=event->buttons;*pointer=next;return 1;
}
#endif
