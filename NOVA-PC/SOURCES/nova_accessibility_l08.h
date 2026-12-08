#ifndef NOVA_ACCESSIBILITY_L08_H
#define NOVA_ACCESSIBILITY_L08_H
/* True independent glyph scales. No host IO, no settings persistence.
 * The call site is within nova_kernel.c after DISPLAY_* enum is defined. */
static int nova_l08_text_scale(int mode){
    return mode==DISPLAY_XL?3:mode==DISPLAY_LARGE?2:1;
}
#endif
