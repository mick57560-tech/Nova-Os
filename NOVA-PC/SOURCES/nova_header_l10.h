#ifndef NOVA_HEADER_L10_H
#define NOVA_HEADER_L10_H
/* L10: bounded text layout for the shared 48px top bar.
 * Display modes affect glyph size; the physical GUI and mouse geometry stay
 * unchanged. The lower-priority diagnostic text is hidden before overlapping
 * the mode/version label. No I/O or dependencies on the Windows host. */
typedef struct {
    int glyph_scale, text_y, diagnostic_x, status_x, show_diagnostic;
} NOVA_L10_TOPBAR;
static inline int nova_l10_scale(int mode) {return mode==2?3:mode==1?2:1;}
static inline int nova_l10_text_y(int scale) {return (48-7*scale)/2;}
static inline int nova_l10_chars(const char *p) {int n=0;while(p&&p[n])n++;return n;}
static inline NOVA_L10_TOPBAR nova_l10_topbar(int width,int mode,
                                              const char *diagnostic,
                                              const char *status) {
    NOVA_L10_TOPBAR x;
    x.glyph_scale=nova_l10_scale(mode);
    x.text_y=nova_l10_text_y(x.glyph_scale);
    x.diagnostic_x=210;
    x.status_x=width-18-6*x.glyph_scale*nova_l10_chars(status);
    x.show_diagnostic=(width>=580 &&
        18+6*x.glyph_scale*nova_l10_chars("MJOS NOVA")+18<x.diagnostic_x &&
        x.diagnostic_x+6*x.glyph_scale*nova_l10_chars(diagnostic)+20<x.status_x);
    return x;
}
#endif
