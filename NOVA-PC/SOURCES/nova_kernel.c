#ifndef NOVA_NATIVE_R81
#define NOVA_NATIVE_R81 0
#endif
#ifndef NOVA_NATIVE_R82
#define NOVA_NATIVE_R82 0
#endif
#ifndef NOVA_NATIVE_R83
#define NOVA_NATIVE_R83 0
#endif
#ifndef NOVA_NATIVE_R84
#define NOVA_NATIVE_R84 0
#endif
#ifndef NOVA_NATIVE_R85
#define NOVA_NATIVE_R85 0
#endif
#ifndef NOVA_NATIVE_R86
#define NOVA_NATIVE_R86 0
#endif
#ifndef NOVA_NATIVE_R87
#define NOVA_NATIVE_R87 0
#endif
#ifndef NOVA_NATIVE_R89
#define NOVA_NATIVE_R89 0
#endif
#ifndef NOVA_NATIVE_R810
#define NOVA_NATIVE_R810 0
#endif
#ifndef NOVA_NATIVE_R811
#define NOVA_NATIVE_R811 0
#endif
#ifndef NOVA_VIRTUAL_AZERTY_R816
#define NOVA_VIRTUAL_AZERTY_R816 0
#endif
#ifndef NOVA_VKEY_ABOUT_RESEARCH
#define NOVA_VKEY_ABOUT_RESEARCH 0
#endif
#ifndef NOVA_NATIVE_R8
#define NOVA_NATIVE_R8 0
#endif
#include "nova_uefi.h"
#include "nova_boot.h"
#include "nova_local_files.h"
#include "nova_exceptions.h"
#include "nova_xhci.h"
/* L04 QEMU-only compatibility mode: use the existing PS/2 mouse and keyboard
 * path, without altering any xHCI/HID driver logic. OFF in normal builds. */
#ifndef NOVA_QEMU_PS2_INPUT_L04
#define NOVA_QEMU_PS2_INPUT_L04 0
#endif
#ifndef NOVA_NATIVE_R7
#define NOVA_NATIVE_R7 0
#endif
#if NOVA_VKEY_ABOUT_RESEARCH && (!NOVA_NATIVE_R7 || !NOVA_VIRTUAL_AZERTY_R816)
#error NOVA_VKEY_ABOUT_RESEARCH requires native R7 and the R816 keyboard
#endif
#if NOVA_NATIVE_R82 && (!NOVA_NATIVE_R7 || !NOVA_NATIVE_R8 || !NOVA_NATIVE_R81)
#error R82 requires R7, R8 and R81
#endif
#if NOVA_NATIVE_R83 && !NOVA_NATIVE_R82
#error R83 requires R82
#endif
#if NOVA_NATIVE_R84 && !NOVA_NATIVE_R83
#error R84 requires R83
#endif
#if NOVA_NATIVE_R85 && !NOVA_NATIVE_R84
#error R85 requires R84
#endif
#if NOVA_NATIVE_R86 && !NOVA_NATIVE_R85
#error R86 requires R85
#endif
#if NOVA_NATIVE_R87 && !NOVA_NATIVE_R86
#error R87 requires R86
#endif
#if NOVA_NATIVE_R89 && !NOVA_NATIVE_R87
#error R89 requires R87
#endif
#if NOVA_NATIVE_R810 && !NOVA_NATIVE_R89
#error R810 requires R89
#endif
#if NOVA_NATIVE_R811 && !NOVA_NATIVE_R810
#error R811 requires R810
#endif
#if NOVA_NATIVE_R7
#include "nova_e1000_r7.h"
/* L19 : pilote natif audio HD (sortie), independant du reseau. */
#include "nova_hda_l19.h"
static NOVA_HDA_L19 nova_l19_audio;
/* L20 : stockage natif AHCI + NVMe, lecture seule. */
#include "nova_storage_l20.h"
static NOVA_STORAGE_L20 nova_l20_ahci,nova_l20_nvme;
#include "nova_net_r7.h"
#if NOVA_NATIVE_R8
#include "nova_netdiag_r8.h"
#define NOVA_R8_DIAG_UI 1
#endif
#include "nova_browser_r7.h"
#include "nova_readers_r7.h"
#if NOVA_NATIVE_R811
#include "nova_photo_fit_r811.h"
#endif
#endif
#if NOVA_NATIVE_R81
#define NOVA_UPDATE_R81_HAS_E1000 1
#define NOVA_UPDATE_R81_HAS_XHCI 1
#define NOVA_UPDATE_R81_HAS_HDA 1
#define NOVA_UPDATE_R81_HAS_STORAGE 1
#if NOVA_R818_RECHERCHE
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.18"
#elif NOVA_NATIVE_R811
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.11"
#elif NOVA_NATIVE_R87
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.7"
#elif NOVA_NATIVE_R86
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.6"
#elif NOVA_NATIVE_R85
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.5"
#elif NOVA_NATIVE_R84
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.4"
#elif NOVA_NATIVE_R83
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.3"
#elif NOVA_NATIVE_R82
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.2"
#else
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.1"
#endif
#include "nova_update_r81.h"
#include "nova_driver_probe_l07.h"
#include "nova_net_auto_l09.h"
#endif
#define NOVA_DIAGNOSTICS_UART 1
#define NOVA_FAULT_DIAGNOSTIC 1
static int nova_diag_enabled;
static volatile int nova_fault_active;
static NOVA_EXCEPTIONS nova_exception_table;
#define NOVA_AUTONOMOUS_KERNEL 1
static int nova_is_autonomous,nova_local_ready;
#ifndef NOVA_WEB_FAKE_TEST
#define NOVA_WEB_FAKE_TEST 0
#endif
#ifndef NOVA_COM2_TEST
#define NOVA_COM2_TEST 0
#endif
#ifndef NOVA_COM2_X86_EXPERIMENTAL
#define NOVA_COM2_X86_EXPERIMENTAL 0
#endif
#ifndef NOVA_COM2_QEMU_SYNTHETIC
#define NOVA_COM2_QEMU_SYNTHETIC 0
#endif
#ifndef NOVA_COM2_DIAG_TEST
#define NOVA_COM2_DIAG_TEST 0
#endif
#ifndef NOVA_R814_RECHERCHE
#define NOVA_R814_RECHERCHE 0
#endif
#ifndef NOVA_R816_RECHERCHE
#define NOVA_R816_RECHERCHE 0
#endif
#ifndef NOVA_R818_RECHERCHE
#define NOVA_R818_RECHERCHE 0
#endif
#if NOVA_R818_RECHERCHE && (!NOVA_R816_RECHERCHE || !NOVA_VKEY_ABOUT_RESEARCH)
#error NOVA_R818_REQUIRES_R816_AND_TRANSVERSAL
#endif
#if NOVA_R816_RECHERCHE && (!NOVA_R814_RECHERCHE || !NOVA_VIRTUAL_AZERTY_R816)
#error NOVA_R816_REQUIRES_R814_AND_AZERTY
#endif
#if NOVA_R814_RECHERCHE && (!NOVA_NATIVE_R811 || !NOVA_WEB_FAKE_TEST || !NOVA_COM2_TEST || !NOVA_COM2_X86_EXPERIMENTAL || !NOVA_COM2_QEMU_SYNTHETIC)
#error NOVA_R814_REQUIRES_R811_COM2_QEMU_SYNTHETIC
#endif
#if NOVA_COM2_DIAG_TEST && !NOVA_COM2_QEMU_SYNTHETIC
#error Diagnostic COM2 markers require the synthetic-only profile
#endif
#if NOVA_COM2_QEMU_SYNTHETIC && !NOVA_COM2_X86_EXPERIMENTAL
#error Synthetic QEMU profile requires the isolated COM2 x86 profile
#endif
#if NOVA_COM2_X86_EXPERIMENTAL && (!NOVA_COM2_TEST || !NOVA_WEB_FAKE_TEST)
#error Experimental COM2 x86 requires both isolated test profiles
#endif
#if NOVA_COM2_TEST && !NOVA_WEB_FAKE_TEST
#error COM2 test requires the fake-only web profile
#endif
#if NOVA_WEB_FAKE_TEST
typedef int (*NOVA_FAKE_WEB_SEND)(uint32_t,const char *);
typedef int (*NOVA_FAKE_WEB_READ)(uint32_t *,char *,int);
static NOVA_FAKE_WEB_SEND nova_fake_web_send;
static NOVA_FAKE_WEB_READ nova_fake_web_read;
static int nova_l26_net_ready;
/* L26 : le vrai reseau (DHCP obtenu) passe avant le pont fictif COM2. */
static int nova_web_fake_active(void){return !nova_l26_net_ready&&nova_fake_web_send&&nova_fake_web_read;}
static struct {
    uint32_t next_id,id,polls;uint64_t now,start;
    int pending,publishing,count,cursor,required_id,required_mode,required_offset;
    char lines[24][512];
} nova_fake_web;
static int nova_fake_web_tick(uint64_t now);
static void nova_fake_web_clear(void){
    volatile char *p=&nova_fake_web.lines[0][0];
    for(unsigned i=0;i<sizeof(nova_fake_web.lines);i++)p[i]=0;
    nova_fake_web.pending=nova_fake_web.publishing=nova_fake_web.count=nova_fake_web.cursor=0;
}
#if NOVA_COM2_TEST
#include "nova_com2_uart.h"
#include "nova_serial_pump.h"
static NOVA_COM2_UART nova_com2_uart;
static NOVA_SERIAL_PUMP nova_com2_serial;
static int nova_com2_bound,nova_com2_line_ready;
static uint32_t nova_com2_line_id;
static char nova_com2_line[513];
static int nova_com2_test_bind(void *,NOVA_PORT_READ,NOVA_PORT_WRITE,const char *);
static int nova_com2_test_step(uint64_t);
#endif
#else
static int nova_web_fake_active(void){return 0;}
#endif
static int nova_input_usb_only;
static char nova_usb_demo_text[65];
static unsigned nova_usb_demo_bytes;
static NOVA_XHCI nova_usb_controller;
static NOVA_LOCAL_FILES *nova_local_session;
static NOVA_RAMFS nova_local_fs;
static NOVA_ARENA nova_system_arena;
static NOVA_BOOT_INFO nova_boot_context;
static char nova_local_fault[100]="ARCHIVE RAM NON DISPONIBLE.";
#include "nova_ui.h"
#include "nova_showcase_bg.h"
#include "nova_design_approuve.h"
#include "nova_clock.h"
#include "nova_events.h"
#define NOVA_UI_ROUTING 1

/* Supplied once by the loader before ExitBootServices. No firmware time call
 * is made from the running kernel. Missing time gets an honest overlay. */
static NOVA_WALL_CLOCK nova_wall;
typedef struct {
    int status,initialized,polled;NOVA_EFI_TIME time;
    uint64_t last_check,last_rate;
    char hhmm[6],date[11],zone[32],greeting[20];
} NOVA_CLOCK_UI;
static NOVA_CLOCK_UI nova_clock_ui;
static void nova_clock_overlay(const NOVA_FRAMEBUFFER *f);
void nova_kernel_set_wall_clock(const NOVA_EFI_TIME *time,uint64_t ticks){
    (void)nova_wall_start(&nova_wall,time,ticks);
    nova_clock_ui.initialized=nova_clock_ui.polled=0;
}

/* MJOS NOVA DESIGN APPROUVE - native EFI scene and timed NOVA PULSE dock.
 * Embedded cosmic artwork remains exact at rest. */

/* Freestanding compiler support for aggregate state copies. Volatile byte
 * accesses prevent lowering these implementations back into library calls. */
void *memcpy(void *dst,const void *src,size_t count){
    volatile uint8_t *d=(volatile uint8_t *)dst;const volatile uint8_t *s=(const volatile uint8_t *)src;
    for(size_t i=0;i<count;i++)d[i]=s[i];return dst;
}
void *memset(void *dst,int value,size_t count){
    volatile uint8_t *d=(volatile uint8_t *)dst;for(size_t i=0;i<count;i++)d[i]=(uint8_t)value;return dst;
}

typedef struct { int x,y,w,h,buttons,left_pressed,right_pressed,packet_index; uint8_t packet[3]; } NOVA_MOUSE;

enum { APP_SETTINGS=0, APP_FILES=1, APP_ACCESS=2, APP_NETWORK=3, APP_WEB=4, APP_ABOUT=5, APP_DOCUMENTS=6, APP_PHOTOS=7, NOVA_APP_COUNT=8 };
enum { DISPLAY_NORMAL=0, DISPLAY_LARGE=1, DISPLAY_XL=2 };
#if NOVA_NATIVE_R8
static int nova_r8_diag_request(uint64_t now);
static int nova_r8_diag_step(uint64_t now);
static int nova_r8_diag_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my);
static void nova_r8_diag_draw(const NOVA_FRAMEBUFFER *f);
#endif
enum { ORIGIN_NONE=0, ORIGIN_KEYBOARD=1, ORIGIN_MOUSE=2, ORIGIN_GAZE=3 };
static int nova_app_unavailable(int app){return !NOVA_NATIVE_R7&&nova_is_autonomous&&(app==APP_WEB||app==APP_NETWORK||app==APP_DOCUMENTS||app==APP_PHOTOS);}
static uint32_t nova_local_columns(int mode){return mode==DISPLAY_XL?36u:mode==DISPLAY_LARGE?54u:96u;}
enum {NOVA_FILE_NONE=0,NOVA_FILE_DOC=1,NOVA_FILE_IMG=2};
static int nova_route_app=-1,nova_route_parent=-1,nova_route_enter_held=0,nova_high_contrast=0;
static NOVA_EVENT_JOURNAL nova_event_journal;
static int nova_context_app=-1;
static uint8_t nova_context_title[1025];static size_t nova_context_title_len;
static char nova_context_id[33];static uint32_t nova_context_catrev;
static int nova_resume_target(void);
static const uint8_t *nova_resume_title(size_t *length);
static void nova_settings_draw(const NOVA_FRAMEBUFFER *f,int mode,int accessibility);
static void nova_window_contrast(const NOVA_FRAMEBUFFER *f,int app);
static void docs_draw(const NOVA_FRAMEBUFFER *f,int mode,int origin);
static void photos_draw(const NOVA_FRAMEBUFFER *f,int mode);
#if NOVA_NATIVE_R7 || NOVA_WEB_FAKE_TEST
static int nova_com2_local_active(void){
#if NOVA_COM2_TEST
    return nova_com2_bound;
#else
    return 0;
#endif
}
#endif
#if NOVA_NATIVE_R7
static void nova_r7_prepare(void);
static void nova_r7_start_app(int app,int mode);
static int nova_r7_compose(const NOVA_FRAMEBUFFER *f,int app,const NOVA_MOUSE *m,int mode,int origin);
static void nova_r7_web_start(void);
#if NOVA_L28_BROWSER
static int nova_l28_key(int action,char typed,int backspace,int tab);
static int nova_l28_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my);
static int nova_l28_action(int a);
#endif
static void nova_r7_web_draw(const NOVA_FRAMEBUFFER *f,int mode);
static int nova_r7_web_action(int action);
static int nova_r7_keyboard;
static int nova_r7_keyboard_input(unsigned index);
static void nova_r7_web_page(int mode,int offset);
static int nova_r7_web_mouse(const NOVA_FRAMEBUFFER *f,int x,int y);
static void nova_r7_web_extra(const NOVA_FRAMEBUFFER *f,int mode);
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
static void nova_vkey_about_draw(const NOVA_FRAMEBUFFER *f);
static int nova_vkey_about_mouse(const NOVA_FRAMEBUFFER *f,int x,int y);
static int nova_vkey_about_is_open(void);
static void nova_vkey_about_reset(void);
#endif
static void nova_r7_trace(const char *,uint32_t,uint32_t,uint32_t);
static void nova_r7_network_draw(const NOVA_FRAMEBUFFER *f,int display_mode);
static void nova_l49_network_draw(const NOVA_FRAMEBUFFER *f); /* L49 */
static int nova_r7_reader_command(int app,int action);
static int nova_r7_reader_mouse(const NOVA_FRAMEBUFFER *f,int app,int x,int y);
static int nova_r7_reader_key(int app,int action,char input,int backspace,int escape);
static void nova_r7_note_context(int app);
static int nova_r7_reader_resume(int app,int mode);
static int nova_r7_open_file(int action,int origin);
static int nova_r7_service_step(void);
#endif

#define NOVA_WIFI_PAGE_SIZE 4
#define NOVA_BACKSPACE_RELEASE_GUARD 1
typedef struct {int backspace_down;} NOVA_NAVIGATION_KEYS;
enum {
    NET_ACT_NONE=0, NET_ACT_CONNECT, NET_ACT_KEY, NET_ACT_BACK, NET_ACT_REFRESH,
    NET_ACT_PREVIOUS, NET_ACT_NEXT, NET_ACT_MASK, NET_ACT_LEAVE,
    NET_ACT_UP, NET_ACT_DOWN, NET_ACT_ROW=100
};
typedef struct {
    int loaded,online,count,selected,total,page_offset,password_mode,password_len,password_masked;
    char current[65];
    char adapter[97];
    char adapter_state[33];
    char scan_status[81];
    char ssids[NOVA_WIFI_PAGE_SIZE][65];
    char ssid_adapters[NOVA_WIFI_PAGE_SIZE][97];
    int known[NOVA_WIFI_PAGE_SIZE],ids[NOVA_WIFI_PAGE_SIZE],signals[NOVA_WIFI_PAGE_SIZE];
    char password[65];
    char message[241];
} NOVA_NET_STATE;

#define NOVA_FILES_PAGE_SIZE 6
enum {FILE_ACT_NONE=0,FILE_ACT_ROOT,FILE_ACT_UP,FILE_ACT_REFRESH,FILE_ACT_PREV,FILE_ACT_NEXT,FILE_ACT_LEAVE,FILE_ACT_SELECT,FILE_ACT_SELECT_UP,FILE_ACT_SELECT_DOWN,FILE_ACT_OPEN,FILE_ACT_PATH,FILE_ACT_ROW=100};
typedef struct {
    int ready,kind,generation,total,offset,count,has_parent,selected;
    char title[65],status[161],labels[NOVA_FILES_PAGE_SIZE][65];
    int is_dir[NOVA_FILES_PAGE_SIZE],sizes[NOVA_FILES_PAGE_SIZE];
    int routes[NOVA_FILES_PAGE_SIZE];
    char opaque_ids[NOVA_FILES_PAGE_SIZE][33];uint32_t catalog_revs[NOVA_FILES_PAGE_SIZE];
} NOVA_FILES_STATE;

#define NOVA_WEB2 1
#define NOVA_WEBPASTE 1
enum {WEB_ACT_NONE=0,WEB_ACT_ADDRESS,WEB_ACT_GO,WEB_ACT_NEW,WEB_ACT_TEXT,
      WEB_ACT_LINKS,WEB_ACT_BACK,WEB_ACT_PREV,WEB_ACT_NEXT,WEB_ACT_LEAVE,WEB_ACT_PASTE,WEB_ACT_DEMO,WEB_ACT_FORWARD,WEB_ACT_LINK=100};
typedef struct {
    int focus,loaded,loading,address_len;
    int page_id,http_status,text_total,links_total,can_back,mode,offset,count,selected,can_forward;
    char address[193],title[65],final_url[NOVA_NATIVE_R7?193:97],status[141];
    char lines[8][NOVA_NATIVE_R7?217:55],labels[4][NOVA_NATIVE_R7?97:65],domains[4][49];
    int link_ids[4];
} NOVA_WEB_STATE;

static NOVA_NET_STATE net_state;
static NOVA_WEB_STATE web_state;
/* R8 reserves full Unicode glyph height (33px in XL), including accents.
 * The legacy profile keeps its original six rows; R8 shows five safely. */
static int web_display_mode=DISPLAY_LARGE;
static int web_page_capacity(int mode){return mode?4:(web_display_mode==DISPLAY_XL?(NOVA_NATIVE_R8?5:6):(NOVA_NATIVE_R8?7:8));}

/* NOVA_WEB_J4_GLUE: independent Find hooks, body geometry unchanged. */
static void web_find_reset(void);
static void web_find_draw(const NOVA_FRAMEBUFFER *f,int mode);
static int web_find_mouse_action(const NOVA_FRAMEBUFFER *f,int x,int y);
static int web_find_key_action(int a,char input,int backspace,int tab);
static int web_find_perform_action(int action);
static int web_find_action_enabled(int action);

static int web_visible_count(void){int n=web_state.count,cap=web_page_capacity(web_state.mode);return n<cap?n:cap;}
static NOVA_FILES_STATE files_state;
#if NOVA_NATIVE_R85
static unsigned files_path_page,files_path_pages;
static char files_path_previous[96];
#endif
static void files_draw(const NOVA_FRAMEBUFFER *f,int display_mode);
static int files_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my);
static int files_perform_action(int action);
static void files_start(void);


static uint32_t px(const NOVA_FRAMEBUFFER *f,uint32_t rgb){
    uint32_t r=(rgb>>16)&255u,g=(rgb>>8)&255u,b=rgb&255u;
    return f->type==0u ? r|(g<<8)|(b<<16) : b|(g<<8)|(r<<16);
}
static void putp(const NOVA_FRAMEBUFFER *f,int x,int y,uint32_t rgb){
    if(x<0||y<0||x>=(int)f->width||y>=(int)f->height)return;
    volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)f->address;
    p[(uint64_t)y*f->stride+(uint32_t)x]=px(f,rgb);
}
static void fill(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,uint32_t rgb){
    if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
    if(x+w>(int)f->width)w=(int)f->width-x;
    if(y+h>(int)f->height)h=(int)f->height-y;
    if(w<=0||h<=0)return;
    volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)f->address; uint32_t c=px(f,rgb);
    for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)p[(uint64_t)(y+yy)*f->stride+(uint32_t)(x+xx)]=c;
}
static void border(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,uint32_t c,int t){
    fill(f,x,y,w,t,c);fill(f,x,y+h-t,w,t,c);fill(f,x,y,t,h,c);fill(f,x+w-t,y,t,h,c);
}
static void disk(const NOVA_FRAMEBUFFER *f,int cx,int cy,int r,uint32_t c){
    if(r<=0)return;
    for(int dy=-r;dy<=r;dy++){
        int yy=cy+dy; int rr=r*r-dy*dy; int span=0;
        while((span+1)*(span+1)<=rr)span++;
        fill(f,cx-span,yy,span*2+1,1,c);
    }
}
static void ring(const NOVA_FRAMEBUFFER *f,int cx,int cy,int r,int t,uint32_t c){
    if(t<1)t=1; disk(f,cx,cy,r,c); if(r>t)disk(f,cx,cy,r-t,0x0b1729);
}
static void round_box(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,int r,uint32_t c){
    if(w<=0||h<=0)return; if(r<1){fill(f,x,y,w,h,c);return;}
    if(r*2>h)r=h/2;if(r*2>w)r=w/2;
    fill(f,x+r,y,w-2*r,h,c);fill(f,x,y+r,r,h-2*r,c);fill(f,x+w-r,y+r,r,h-2*r,c);
    for(int dy=0;dy<r;dy++){
        int rr=r*r-(r-1-dy)*(r-1-dy); int span=0;while((span+1)*(span+1)<=rr)span++;
        fill(f,x+r-span,y+dy,w-2*r+2*span,1,c);
        fill(f,x+r-span,y+h-1-dy,w-2*r+2*span,1,c);
    }
}
static void round_frame(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,int r,int t,uint32_t c,uint32_t inner){
    round_box(f,x,y,w,h,r,c); if(w>2*t&&h>2*t)round_box(f,x+t,y+t,w-2*t,h-2*t,r>t?r-t:1,inner);
}

/* A real rounded Design 2 shell: fixed hitboxes and interior content sizes.
 * Disabled for earlier stages; no change to official cosmic wallpaper/dock. */
#if NOVA_DESIGN_L16
static void nova_l16_shell(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h){
    round_box(f,x+8,y+8,w,h,16,0x030812);
    round_frame(f,x,y,w,h,16,3,0x54dcf4,0x0c1e35);
    round_box(f,x+3,y+3,w-6,46,13,0x15375a);
    fill(f,x+3,y+19,w-6,27,0x15375a);
    fill(f,x+24,y+45,w-48,1,0x3378a1);
}
static void nova_l16_card(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,int r,uint32_t border_color,uint32_t surface){
    round_frame(f,x,y,w,h,r,1,border_color,surface);
}
#endif
static const uint8_t *glyph(char c){
    static const uint8_t sp[7]={0,0,0,0,0,0,0};
    static const uint8_t A[7]={14,17,17,31,17,17,17},B[7]={30,17,17,30,17,17,30};
    static const uint8_t C[7]={14,17,16,16,16,17,14},D[7]={30,17,17,17,17,17,30};
    static const uint8_t E[7]={31,16,16,30,16,16,31},F[7]={31,16,16,30,16,16,16};
    static const uint8_t G[7]={14,17,16,23,17,17,15},H[7]={17,17,17,31,17,17,17};
    static const uint8_t I[7]={31,4,4,4,4,4,31},J[7]={7,2,2,2,2,18,12};
    static const uint8_t K[7]={17,18,20,24,20,18,17},L[7]={16,16,16,16,16,16,31};
    static const uint8_t M[7]={17,27,21,21,17,17,17},N[7]={17,25,21,19,17,17,17};
    static const uint8_t O[7]={14,17,17,17,17,17,14},P[7]={30,17,17,30,16,16,16};
    static const uint8_t Q[7]={14,17,17,17,21,18,13},R[7]={30,17,17,30,20,18,17};
    static const uint8_t S[7]={15,16,16,14,1,1,30},T[7]={31,4,4,4,4,4,4};
    static const uint8_t U[7]={17,17,17,17,17,17,14},V[7]={17,17,17,17,17,10,4};
    static const uint8_t W[7]={17,17,17,21,21,21,10},X[7]={17,17,10,4,10,17,17};
    static const uint8_t Y[7]={17,17,10,4,4,4,4},Z[7]={31,1,2,4,8,16,31};
    static const uint8_t n0[7]={14,17,19,21,25,17,14},n1[7]={4,12,4,4,4,4,14};
    static const uint8_t n2[7]={14,17,1,2,4,8,31},n3[7]={30,1,1,14,1,1,30};
    static const uint8_t n4[7]={2,6,10,18,31,2,2},n5[7]={31,16,16,30,1,1,30};
    static const uint8_t n6[7]={14,16,16,30,17,17,14},n7[7]={31,1,2,4,8,8,8};
    static const uint8_t n8[7]={14,17,17,14,17,17,14},n9[7]={14,17,17,15,1,1,14};
    static const uint8_t dash[7]={0,0,0,31,0,0,0},dot[7]={0,0,0,0,0,12,12};
    static const uint8_t colon[7]={0,12,12,0,12,12,0},slash[7]={1,2,4,8,16,0,0};
    static const uint8_t plus[7]={0,4,4,31,4,4,0},bar[7]={4,4,4,4,4,4,4};
    static const uint8_t gt[7]={16,8,4,2,4,8,16},lt[7]={1,2,4,8,4,2,1};
    static const uint8_t lower[26][7]={
        {0,0,14,1,15,17,15},{16,16,30,17,17,17,30},
        {0,0,14,16,16,17,14},{1,1,15,17,17,17,15},
        {0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
        {0,14,17,17,15,1,14},{16,16,30,17,17,17,17},
        {4,0,12,4,4,4,14},{2,0,6,2,2,18,12},
        {16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
        {0,0,26,21,21,17,17},{0,0,30,17,17,17,17},
        {0,0,14,17,17,17,14},{0,30,17,17,30,16,16},
        {0,15,17,17,15,1,1},{0,0,22,25,16,16,16},
        {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},
        {0,0,17,17,17,19,13},{0,0,17,17,17,10,4},
        {0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
        {0,17,17,17,15,1,14},{0,0,31,2,4,8,31}
    };
    static const uint8_t exclaim[7]={4,4,4,4,4,0,4},quote[7]={10,10,10,0,0,0,0};
    static const uint8_t hash[7]={10,31,10,10,31,10,0},dollar[7]={4,15,20,14,5,30,4};
    static const uint8_t percent[7]={25,25,2,4,8,19,19},amp[7]={12,18,20,8,21,18,13};
    static const uint8_t apostrophe[7]={4,4,8,0,0,0,0},leftpar[7]={2,4,8,8,8,4,2};
    static const uint8_t rightpar[7]={8,4,2,2,2,4,8},star[7]={0,21,14,31,14,21,0};
    static const uint8_t comma[7]={0,0,0,0,0,4,8},semicolon[7]={0,4,0,0,4,4,8};
    static const uint8_t equal[7]={0,0,31,0,31,0,0},question[7]={14,17,1,2,4,0,4};
    static const uint8_t at[7]={14,17,23,21,23,16,14},leftsquare[7]={14,8,8,8,8,8,14};
    static const uint8_t backslash[7]={16,8,4,2,1,0,0},rightsquare[7]={14,2,2,2,2,2,14};
    static const uint8_t caret[7]={4,10,17,0,0,0,0},underscore[7]={0,0,0,0,0,0,31};
    static const uint8_t grave[7]={8,4,2,0,0,0,0},leftbrace[7]={2,4,4,8,4,4,2};
    static const uint8_t rightbrace[7]={8,4,4,2,4,4,8},tilde[7]={0,0,9,22,0,0,0};
    if(c>='a'&&c<='z')return lower[c-'a'];
    switch(c){
        case 'A':return A;case 'B':return B;case 'C':return C;case 'D':return D;case 'E':return E;case 'F':return F;
        case 'G':return G;case 'H':return H;case 'I':return I;case 'J':return J;case 'K':return K;case 'L':return L;
        case 'M':return M;case 'N':return N;case 'O':return O;case 'P':return P;case 'Q':return Q;case 'R':return R;
        case 'S':return S;case 'T':return T;case 'U':return U;case 'V':return V;case 'W':return W;case 'X':return X;
        case 'Y':return Y;case 'Z':return Z;case '0':return n0;case '1':return n1;case '2':return n2;case '3':return n3;
        case '4':return n4;case '5':return n5;case '6':return n6;case '7':return n7;case '8':return n8;case '9':return n9;
        case '-':return dash;case '.':return dot;case ':':return colon;case '/':return slash;case '+':return plus;case '|':return bar;
        case '>':return gt;case '<':return lt;default:return sp;
        case '!':return exclaim;case '"':return quote;case '#':return hash;case '$':return dollar;
        case '%':return percent;case '&':return amp;case '\'':return apostrophe;
        case '(':return leftpar;case ')':return rightpar;case '*':return star;case ',':return comma;
        case ';':return semicolon;case '=':return equal;case '?':return question;case '@':return at;
        case '[':return leftsquare;case '\\':return backslash;case ']':return rightsquare;
        case '^':return caret;case '_':return underscore;case '`':return grave;
        case '{':return leftbrace;case '}':return rightbrace;case '~':return tilde;
    }
}
static void ch(const NOVA_FRAMEBUFFER *f,int x,int y,char c,int s,uint32_t color){
    const uint8_t *g=glyph(c); for(int r=0;r<7;r++)for(int col=0;col<5;col++)if(g[r]&(1u<<(4-col)))fill(f,x+col*s,y+r*s,s,s,color);
}
/* L36 : toute l'ecriture de NOVA passe par la police lisse (meme largeur
 * maximale que l'ancienne police pixel, donc les mises en page restent). */
static int nova_l36_text(const NOVA_FRAMEBUFFER *f,int x,int y,const char *s,int scale,uint32_t color);
static void text(const NOVA_FRAMEBUFFER *f,int x,int y,const char *s,int scale,uint32_t color){
    if(nova_l36_text(f,x,y,s,scale,color))return;
    for(int i=0;s[i];i++){ch(f,x,y,s[i],scale,color);x+=6*scale;}
}
static int text_width(const char *s,int scale){int n=0;while(s[n])n++;return n*6*scale;}
static void fit_text(const NOVA_FRAMEBUFFER *f,int x,int y,int maxw,const char *s,int preferred,uint32_t color){
    int scale=preferred; while(scale>1 && text_width(s,scale)>maxw)scale--; text(f,x,y,s,scale,color);
}
static void center_text(const NOVA_FRAMEBUFFER *f,int y,const char *s,int scale,uint32_t color){text(f,((int)f->width-text_width(s,scale))/2,y,s,scale,color);}
#include "nova_text.h"

static const char *display_name(int mode){static const char *names[3]={"NORMAL","GRAND","TRES GRAND"};return (mode>=0&&mode<3)?names[mode]:"GRAND";}
static const char *origin_name(int origin){static const char *names[4]={"AUCUNE","CLAVIER","SOURIS","GAZE 900 MS"};return (origin>=0&&origin<4)?names[origin]:"AUCUNE";}
static const char *app_name(int i){
    static const char *n[NOVA_APP_COUNT]={"PARAMETRES","FICHIERS","ACCESSIBILITE","RESEAU","NOVA WEB","A PROPOS","DOCUMENTS","PHOTOS"};
    return (i>=0&&i<NOVA_APP_COUNT)?n[i]:"NOVA";
}
static const char *nova_usb_status_text(void){
    if(nova_usb_controller.status==NOVA_XHCI_NO_CONTROLLER)return "USB : CONTROLEUR XHCI ABSENT";
    if(nova_usb_controller.status==NOVA_XHCI_UNSUPPORTED)return "USB : CONTROLEUR NON PRIS EN CHARGE";
    if(nova_usb_controller.status==NOVA_XHCI_CLOCK)return "USB : HORLOGE INDISPONIBLE";
    if(nova_usb_controller.status)return "USB : ERREUR CONTROLEUR - VOIR LE RAPPORT";
    if(!nova_usb_controller.keyboard_count&&!nova_usb_controller.mouse_count)return "USB : CLAVIER ET SOURIS ABSENTS OU NON PRIS EN CHARGE";
    if(!nova_usb_controller.keyboard_count)return "SOURIS USB DETECTEE | CLAVIER ABSENT";
    if(!nova_usb_controller.mouse_count)return "CLAVIER USB DETECTE | SOURIS ABSENTE";
    return "CLAVIER ET SOURIS USB HID BOOT DETECTES";
}
/* L08: separate the three TEXT sizes, not the approved wallpaper/dock. */
#include "nova_accessibility_l08.h"
#include "nova_wifi_host_state_l11.h"
#include "nova_wifi_dock_l15.h"
#ifndef NOVA_DESIGN_L16
#define NOVA_DESIGN_L16 0
#endif
#include "nova_design_l16.h"
#include "nova_wifi_choice_l14.h"
#include "nova_wifi_form_l14.h"
static NOVA_WIFI_FORM nova_wifi_form_l14={NOVA_WIFI_FORM_LIST,0u};
static NOVA_HOST_WIFI nova_wifi_host;
static NOVA_WIFI_CHOICE nova_wifi_choice_l14={-1};
static int nova_wifi_page_l13; /* Three SSIDs per page, maximum six, no disk write. */
static int nova_wifi_io_active;
static int ui_body_scale(int mode){return nova_l08_text_scale(mode);}
#include "nova_header_l10.h"
static void append_uint(char *dst,int *pos,uint32_t value){
    char temp[12];int n=0;if(value==0u){dst[(*pos)++]='0';return;}while(value>0u&&n<11){temp[n++]=(char)('0'+(value%10u));value/=10u;}while(n>0)dst[(*pos)++]=temp[--n];
}
static void resolution_text(const NOVA_FRAMEBUFFER *f,char *buf){
    int p=0;const char *a="ECRAN ";for(int i=0;a[i];i++)buf[p++]=a[i];append_uint(buf,&p,f->width);buf[p++]=' ';buf[p++]='X';buf[p++]=' ';append_uint(buf,&p,f->height);buf[p]=0;
}

static void background(const NOVA_FRAMEBUFFER *f){
    fill(f,0,0,(int)f->width,(int)f->height,0x07111f);
    int w=(int)f->width,h=(int)f->height;
    fill(f,w*58/100,0,w*42/100,h,0x09182a);
    fill(f,w*78/100,0,w*22/100,h,0x0b1e32);
    for(int i=0;i<4;i++)border(f,w*(62+i*5)/100,h*(18+i*7)/100,w*27/100,h*34/100,0x12324a,1);
}
static const char *nova_version_topbar_label(void){
#if NOVA_R818_RECHERCHE
    if(nova_is_autonomous)return "R8.18 RECHERCHE | ";
#elif NOVA_R816_RECHERCHE
    if(nova_is_autonomous)return "R8.16 RECHERCHE | ";
#elif NOVA_R814_RECHERCHE
    if(nova_is_autonomous)return "R8.15 RECHERCHE | ";
#endif
    return nova_is_autonomous?(NOVA_NATIVE_R811?"R8.11 AUTONOME | ":NOVA_NATIVE_R810?"R8.10 AUTONOME | ":NOVA_NATIVE_R89?"R8.9 AUTONOME | ":NOVA_NATIVE_R87?"R8.7 AUTONOME | ":NOVA_NATIVE_R86?"R8.6 AUTONOME | ":NOVA_NATIVE_R85?"R8.5 AUTONOME | ":NOVA_NATIVE_R84?"R8.4 AUTONOME | ":NOVA_NATIVE_R83?"R8.3 AUTONOME | ":NOVA_NATIVE_R82?"R8.2 AUTONOME | ":NOVA_NATIVE_R81?"R8.1 AUTONOME | ":NOVA_NATIVE_R8?"R8 AUTONOME | ":NOVA_NATIVE_R7?"R7 AUTONOME | ":nova_input_usb_only?"R6 AUTONOME | ":"R5 AUTONOME | "):"V0912 DOCK | ";
}
static const char *nova_version_about_label(void){
#if NOVA_R818_RECHERCHE
    return "NOVA R8.18 - RECHERCHE";
#elif NOVA_R816_RECHERCHE
    return "NOVA R8.16 - RECHERCHE";
#elif NOVA_R814_RECHERCHE
    return "NOVA R8.14 - RECHERCHE";
#else
    return NOVA_NATIVE_R811?"NOVA R8.11 - NOYAU AUTONOME":NOVA_NATIVE_R810?"NOVA R8.10 - NOYAU AUTONOME":NOVA_NATIVE_R89?"NOVA R8.9 - NOYAU AUTONOME":NOVA_NATIVE_R87?"NOVA R8.7 - NOYAU AUTONOME":NOVA_NATIVE_R86?"NOVA R8.6 - NOYAU AUTONOME":NOVA_NATIVE_R85?"NOVA R8.5 - NOYAU AUTONOME":NOVA_NATIVE_R84?"NOVA R8.4 - NOYAU AUTONOME":NOVA_NATIVE_R83?"NOVA R8.3 - NOYAU AUTONOME":NOVA_NATIVE_R82?"NOVA R8.2 - NOYAU AUTONOME":NOVA_NATIVE_R81?"NOVA R8.1 - NOYAU AUTONOME":NOVA_NATIVE_R8?"NOVA R8 - NOYAU AUTONOME":NOVA_NATIVE_R7?"NOVA R7 - NOYAU AUTONOME":nova_input_usb_only?"NOVA R6 - NOYAU AUTONOME":"NOVA R5 - NOYAU AUTONOME";
#endif
}
static void topbar(const NOVA_FRAMEBUFFER *f,int display_mode,int gaze_notice){
    int w=(int)f->width;fill(f,0,0,w,48,0x0b1728);fill(f,0,46,w,2,0x244b67);
    /* L10: the upper bar formerly used constant glyph sizes 2 / 1 / 1.
     * Compact labels let the three user sizes remain visibly distinct. */
    const char *v=nova_version_topbar_label();
    const char *dn=display_name(display_mode);
    char status[48];int p=0;
    if(display_mode==DISPLAY_NORMAL){for(int i=0;v[i]&&p<31;i++)status[p++]=v[i];}
    else{for(int i=0;v[i]&&v[i]!=' '&&p<20;i++)status[p++]=v[i];status[p++]=' ';status[p++]='|';status[p++]=' ';}
    for(int i=0;dn[i]&&p<(int)sizeof(status)-1;i++)status[p++]=dn[i];status[p]=0;
    const char *diagnostic=nova_input_usb_only?
        (display_mode==DISPLAY_XL?"USB":display_mode==DISPLAY_LARGE?"USB NATIF":"USB NATIF QEMU | PS/2 OFF"):
        (display_mode==DISPLAY_XL?"PS/2":display_mode==DISPLAY_LARGE?"PS/2 ACTIF":"PS/2 | USB NON IMPLEMENTE");
    NOVA_L10_TOPBAR layout=nova_l10_topbar(w,display_mode,diagnostic,status);
    text(f,18,layout.text_y,"MJOS NOVA",layout.glyph_scale,0xeafaff);
    if(nova_is_autonomous&&layout.show_diagnostic)
        text(f,layout.diagnostic_x,layout.text_y,diagnostic,layout.glyph_scale,0xffcf7a);
    if(layout.status_x>18+text_width("MJOS NOVA",layout.glyph_scale)+8)
        text(f,layout.status_x,layout.text_y,status,layout.glyph_scale,gaze_notice?0xffcf7a:0x4ee9de);
}
static void icon_mark(const NOVA_FRAMEBUFFER *f,int x,int y,int kind,uint32_t c){
    if(kind==APP_SETTINGS){border(f,x+11,y+11,34,34,c,3);fill(f,x+24,y+4,8,48,c);fill(f,x+4,y+24,48,8,c);fill(f,x+21,y+21,14,14,0x07111f);}
    else if(kind==APP_FILES){fill(f,x+5,y+16,48,32,c);fill(f,x+9,y+8,21,11,c);border(f,x+5,y+16,48,32,0x07111f,2);}
    else if(kind==APP_ACCESS){fill(f,x+25,y+5,7,43,c);fill(f,x+8,y+22,42,7,c);fill(f,x+13,y+42,10,9,c);fill(f,x+37,y+42,10,9,c);}
    else if(kind==APP_NETWORK){
        border(f,x+7,y+10,44,38,c,2);fill(f,x+14,y+38,30,4,c);fill(f,x+20,y+31,18,4,c);fill(f,x+26,y+24,6,4,c);
    }else if(kind==APP_WEB){
        border(f,x+6,y+6,46,46,c,2);border(f,x+15,y+15,28,28,c,2);fill(f,x+27,y+8,3,42,c);fill(f,x+8,y+27,42,3,c);
    }else if(kind==APP_DOCUMENTS){border(f,x+10,y+5,36,46,c,3);for(int i=0;i<4;i++)fill(f,x+17,y+15+i*8,22-i*3,3,c);}
    else if(kind==APP_PHOTOS){border(f,x+5,y+8,48,42,c,3);disk(f,x+39,y+19,5,c);for(int i=0;i<20;i++)fill(f,x+11+i,y+40-i/2,22,3,c);}
    else{border(f,x+10,y+5,36,46,c,3);fill(f,x+25,y+15,6,6,c);fill(f,x+25,y+27,6,17,c);}
}

static void desktop_tile_rect(const NOVA_FRAMEBUFFER *f,int index,int *x,int *y,int *w,int *h){
    int fw=(int)f->width,fh=(int)f->height;int margin=28,gap=10,y0=128,bottom=54;
    if(fw<760)margin=20;if(fh<560){y0=116;bottom=48;gap=8;}
    *w=(fw-2*margin-gap)/2;*h=(fh-y0-bottom-3*gap)/4;
    if(*h<62)*h=62;
    *x=margin+(index%2)*(*w+gap);*y=y0+(index/2)*(*h+gap);
}
static const char *nova_tile_label(int selected,int unavailable,int archive_unavailable,uint32_t archive_status){
    if(unavailable)return selected?"VOIR LES LIMITES":"INDISPONIBLE";
    if(archive_unavailable)return archive_status==NOVA_INITRD_MISSING?"ARCHIVE ABSENTE":"ARCHIVE ERREUR";
    return selected?"ENTREE : OUVRIR":"PRET";
}
static void tile(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,int kind,int selected,int gaze,int display_mode){
    uint32_t bg=selected?0x102b3f:0x0d1d31;uint32_t edge=selected?0x4ee9de:0x244b67;
    fill(f,x,y,w,h,bg);border(f,x,y,w,h,edge,selected?3:2);if(gaze&&selected)border(f,x+6,y+6,w-12,h-12,0xffcf7a,2);
    int iconY=y+(h-58)/2;icon_mark(f,x+16,iconY,kind,selected?0x8ffff8:0x9abbd0);
    int preferred=(display_mode==DISPLAY_NORMAL)?1:((display_mode==DISPLAY_XL)?3:2);int tx=x+84;int maxw=w-96;
    fit_text(f,tx,y+h/2-28,maxw,app_name(kind),preferred,selected?0xeafaff:0xc7d9e6);
    const char *label=nova_tile_label(selected,nova_app_unavailable(kind),nova_is_autonomous&&kind==APP_FILES&&!nova_local_ready,nova_boot_context.initrd_status);
    fit_text(f,tx,y+h/2+18,maxw,label,ui_body_scale(display_mode),selected?0xffcf7a:0x6e8da2);
}
/* L33 : interrupteurs d'accessibilite (session, rien sur le disque). */
static int nova_l33_big_cursor=0,nova_l33_vkey_always=0,nova_l33_loupe=0;
/* L42 : pointeur blanc par defaut (demande de Michel pour les clients) ; le pointeur
 * rose reste disponible par un interrupteur d'Accessibilite (problemes de vue). */
static int nova_l42_color_cursor=0;
#define NOVA_CURSOR_K (nova_l33_big_cursor?4:2)
#define NOVA_CURSOR_WIDTH (10*NOVA_CURSOR_K)
#define NOVA_CURSOR_HEIGHT (16*NOVA_CURSOR_K)
static int cursor_shape(int x,int y){
    static const uint16_t rows[16]={0x001,0x003,0x007,0x00f,0x01f,0x03f,0x07f,0x0ff,
                                    0x1ff,0x3ff,0x07f,0x0f7,0x0f3,0x1e1,0x1e0,0x0c0};
    int k=NOVA_CURSOR_K;
    return x>=0&&y>=0&&x<NOVA_CURSOR_WIDTH&&y<NOVA_CURSOR_HEIGHT&&
           (rows[y/k]&(1u<<(x/k)))!=0;
}
static void cursor(const NOVA_FRAMEBUFFER *f,const NOVA_MOUSE *m){
    for(int y=0;y<NOVA_CURSOR_HEIGHT;y++)for(int x=0;x<NOVA_CURSOR_WIDTH;x++){
        if(!cursor_shape(x,y))continue;
        int edge=!cursor_shape(x-1,y)||!cursor_shape(x+1,y)||!cursor_shape(x,y-1)||!cursor_shape(x,y+1);
        /* Bright exact hotspot remains visible even at the last screen pixel. */
        putp(f,m->x+x,m->y+y,nova_l42_color_cursor?((edge&&(x||y))?0x180217:0xff66cc):((edge&&(x||y))?0x000000:0xffffff));
    }
}
/* The private surface stores only the complete scene; cursor pixels never enter it.
 * No GOP write occurs until render_present. This is composition, not VSync. */
#define NOVA_COMPOSITED_RENDER 1
static uint32_t render_pixels[NOVA_MAX_WIDTH*NOVA_MAX_HEIGHT];
static NOVA_FRAMEBUFFER render_surface;
static int render_cursor_x=-100,render_cursor_y=-100;
static int render_begin(const NOVA_FRAMEBUFFER *f){
    if(!nova_framebuffer_valid(f))return 0;
    render_surface=*f;render_surface.stride=f->width;
    render_surface.address=(uint64_t)(uintptr_t)render_pixels;
    render_surface.size=(uint64_t)f->width*f->height*4u;
    return 1;
}
static void render_restore(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h){
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(x+w>(int)f->width)w=(int)f->width-x;
    if(y+h>(int)f->height)h=(int)f->height-y;
    volatile uint32_t *dst=(volatile uint32_t *)(uintptr_t)f->address;
    for(int row=0;row<h;row++)for(int col=0;col<w;col++)
        dst[(uint64_t)(y+row)*f->stride+x+col]=render_pixels[(uint64_t)(y+row)*f->width+x+col];
}
/* L33 : loupe x2 a cote du pointeur. Lit la scene composee (sans curseur)
 * et dessine directement a l'ecran ; la zone est restauree au mouvement. */
static int nova_l33_lx,nova_l33_ly,nova_l33_lw,nova_l33_lh;
static void nova_l33_loupe_restore(const NOVA_FRAMEBUFFER *f){
    if(nova_l33_lw>0)render_restore(f,nova_l33_lx,nova_l33_ly,nova_l33_lw,nova_l33_lh);nova_l33_lw=0;
}
static void nova_l33_loupe_draw(const NOVA_FRAMEBUFFER *f,const NOVA_MOUSE *m){
    if(!nova_l33_loupe||m->x<0||m->y<0)return;
    int W=(int)f->width,H=(int)f->height,bw=W/3,bh=W/5;if(bw>320)bw=320;if(bh>190)bh=190;
    int bx=m->x+NOVA_CURSOR_WIDTH+6,by=m->y+NOVA_CURSOR_HEIGHT/2;
    if(bx+bw>W)bx=m->x-bw-12;if(by+bh>H)by=m->y-bh-12;if(bx<0)bx=0;if(by<0)by=0;
    volatile uint32_t *dst=(volatile uint32_t *)(uintptr_t)f->address;
    int sx0=m->x-bw/4,sy0=m->y-bh/4;
    for(int r=0;r<bh;r++){int sy=sy0+r/2;if(sy<0)sy=0;if(sy>=H)sy=H-1;int yy=by+r;if(yy>=H)break;
        for(int c=0;c<bw;c++){int sx=sx0+c/2;if(sx<0)sx=0;if(sx>=W)sx=W-1;int xx=bx+c;if(xx>=W)break;
            dst[(uint64_t)yy*f->stride+(uint32_t)xx]=render_pixels[(uint64_t)sy*W+sx];}}
    for(int k=0;k<3;k++){for(int c=0;c<bw;c++){putp(f,bx+c,by+k,0x1a73e8);putp(f,bx+c,by+bh-1-k,0x1a73e8);}
        for(int r=0;r<bh;r++){putp(f,bx+k,by+r,0x1a73e8);putp(f,bx+bw-1-k,by+r,0x1a73e8);}}
    for(int k=-6;k<=6;k++){putp(f,bx+bw/2+k,by+bh/2,0xff3b30);putp(f,bx+bw/2,by+bh/2+k,0xff3b30);}
    nova_l33_lx=bx;nova_l33_ly=by;nova_l33_lw=bw;nova_l33_lh=bh;
}
static void render_present(const NOVA_FRAMEBUFFER *f,const NOVA_MOUSE *m){
    render_restore(f,0,0,(int)f->width,(int)f->height);nova_l33_lw=0;
    nova_l33_loupe_draw(f,m);cursor(f,m);render_cursor_x=m->x;render_cursor_y=m->y;
}
static void render_move_cursor(const NOVA_FRAMEBUFFER *f,const NOVA_MOUSE *m){
    nova_l33_loupe_restore(f);
    render_restore(f,render_cursor_x,render_cursor_y,NOVA_CURSOR_WIDTH,NOVA_CURSOR_HEIGHT);
    nova_l33_loupe_draw(f,m);cursor(f,m);render_cursor_x=m->x;render_cursor_y=m->y;
}
static void flow_legacy_rect(const NOVA_FRAMEBUFFER *f,int *x,int *y,int *w,int *h);
#if NOVA_NATIVE_R81
/* L41 : ecran << Applications >> au style clair (dessin plus bas, apres la police lisse). */
static void nova_l41_apps_draw(const NOVA_FRAMEBUFFER *f,int selected,int gaze,int display_mode);
#endif
/* L47 : << Mes fichiers >> au style du bureau (verre legerement transparent). */
static void nova_l47_library_entry_draw(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h);
static void nova_l47_library_draw(const NOVA_FRAMEBUFFER *f,int selected,int display_mode);
static void compose_desktop(const NOVA_FRAMEBUFFER *f,int selected,const NOVA_MOUSE *m,int gaze,int gaze_notice,int display_mode,int last_origin){
#if NOVA_NATIVE_R81
    (void)last_origin;
    background(f);topbar(f,display_mode,gaze_notice);
    nova_l41_apps_draw(f,selected,gaze,display_mode);cursor(f,m);
#else
    background(f);topbar(f,display_mode,gaze_notice);int w=(int)f->width,h=(int)f->height;
    int titleScale=(display_mode==DISPLAY_NORMAL)?3:4;if(w<760&&titleScale>3)titleScale=3;
    text(f,32,70,"BUREAU NOVA",titleScale,0xeafaff);
    fit_text(f,32,104,w<760?w-240:w-64,gaze?"GAZE ACTIF - ENTREE : FIXATION 900 MS":"CHOISIR UNE APPLICATION | TAB, FLECHES, ENTREE",1,gaze?0xffcf7a:0x4ee9de);
    for(int i=0;i<NOVA_APP_COUNT;i++){int x,y,tw,th;desktop_tile_rect(f,i,&x,&y,&tw,&th);tile(f,x,y,tw,th,i,i==selected,gaze,display_mode);}
    int fx,fy,fw,fh;flow_legacy_rect(f,&fx,&fy,&fw,&fh);
    fill(f,fx,fy,fw,fh,0x102b3f);border(f,fx,fy,fw,fh,0xff6bcf,2);
    fit_text(f,fx+12,fy+14,fw-24,"NOVA FLOW",2,0xf9d8ed);
    center_text(f,h-46,gaze?"CANAL REGARD NON ACTIF":"FLECHES + ENTREE | I : ACCESSIBILITE",1,gaze?0xffcf7a:0x9abbd0);
    char res[32];resolution_text(f,res);fit_text(f,24,h-24,w/2-24,res,1,0x6e8da2);
    const char *orig=origin_name(last_origin);char line[48];int p=0;const char *a="ACTION : ";for(int i=0;a[i];i++)line[p++]=a[i];for(int i=0;orig[i];i++)line[p++]=orig[i];line[p]=0;
    int lw=text_width(line,1);text(f,w-lw-24,h-24,line,1,last_origin==ORIGIN_GAZE?0xffcf7a:0x6e8da2);cursor(f,m);
#endif
}
/* NOVA FLOW V0.9.12: a real EFI scene, not a Windows mockup or an AI claim.
 * Goal selection -> contextual explanation -> existing production action.
 * The legacy six-tool desktop is always reachable without Escape. */
enum { FLOW_TOOLS=0, FLOW_HOME=1, FLOW_DETAIL=2, FLOW_TOUR=3, FLOW_LIBRARY=4 };
enum { FLOW_ACTION_NONE=0, FLOW_ACTION_CHOOSE=1, FLOW_ACTION_TOOLS=11,
       FLOW_ACTION_START=12, FLOW_ACTION_BACK=13, FLOW_ACTION_HOME=14,
       FLOW_ACTION_TOUR=15, FLOW_ACTION_NEXT=16, FLOW_ACTION_RESUME=17,
       FLOW_ACTION_LIBRARY=18, FLOW_ACTION_LIBRARY_FILES=19,
       FLOW_ACTION_LIBRARY_DOCS=20, FLOW_ACTION_LIBRARY_PHOTOS=21 };
#ifndef NOVA_TEST_OUVRIR_MES_FICHIERS /* L49 : essai QEMU seulement (capture de l'ecran) */
#define NOVA_TEST_OUVRIR_MES_FICHIERS 0
#endif
static int flow_mode=NOVA_TEST_OUVRIR_MES_FICHIERS?FLOW_LIBRARY:FLOW_HOME,flow_selected=0,flow_goal=0,flow_detail_selected=0,flow_last_goal=-1;
static int flow_tour_index=0;
static int flow_home_focus=-1,flow_home_hover=-1;
static NOVA_UI_RECT flow_library_entry(void){return (NOVA_UI_RECT){425,274,190,62};}
static NOVA_UI_RECT flow_library_card(int i){return (NOVA_UI_RECT){120+i*190,225,184,145};}
static NOVA_UI_RECT flow_library_back(void){return (NOVA_UI_RECT){110,450,240,52};}
static void flow_library_navigate(int step){flow_detail_selected=(flow_detail_selected+step+4)%4;}
static int flow_library_selected_action(void){return flow_detail_selected==3?FLOW_ACTION_HOME:FLOW_ACTION_LIBRARY_FILES+flow_detail_selected;}
static const char *flow_return_label(void){return flow_mode==FLOW_LIBRARY?"RETOUR MES FICHIERS":"ACCUEIL COSMIQUE";}
enum {SIDEBAR_NONE=-5,SIDEBAR_CREATION=-6,SIDEBAR_HOME=-7,SIDEBAR_TOOLS=-4};
/* A context comes from a committed FILE2 document, never from a demo timer. */
static int flow_resume_available(void){return nova_resume_target()>=0;}
static NOVA_UI_CONTROL flow_resume_control(void){
    NOVA_UI_CONTROL control={FLOW_ACTION_RESUME,{168,214,216,42},0};
    if(flow_resume_available())control.flags=NOVA_UI_VISIBLE|NOVA_UI_ENABLED;
    return control;
}
static const char *flow_titles[4]={
    "EXPLORER LE WEB", "CREATION NON DISPONIBLE", "LIRE UN DOCUMENT", "PARTAGE NON DISPONIBLE"
};

static const char *flow_steps[4][3]={
    {"OUVRIR NOVA WEB", "CHOISIR EXEMPLE PYTHON", "UTILISER TEXTE, LIENS ET RETOUR"},
    {"CREATION : NON DISPONIBLE", "AUCUN EDITEUR NI FAUX DOCUMENT", "RETOUR OU OUTILS DISPONIBLES"},
    {"OUVRIR DOCUMENTS", "CHOISIR UN TXT, DOCX OU PDF", "LIRE, CHERCHER ET POSER UN REPERE"},
    {"PARTAGE EXTERNE : NON DISPONIBLE", "AUCUN ENVOI NI COMPTE CONNECTE", "RETOUR OU OUTILS DISPONIBLES"}
};
static int flow_goal_app(int goal){
    static const int apps[4]={APP_WEB,-1,APP_DOCUMENTS,-1};
    return goal>=0&&goal<4?apps[goal]:-1;
}


static void flow_cosmos_art(const NOVA_FRAMEBUFFER *f){
    /* The exact artwork approved by the user, not a programmatic redrawing.
     * The palette keeps the freestanding EFI self-contained and readable. */
    int w=(int)f->width,h=(int)f->height;
    for(int y=0;y<h;y++){
        int sy=(int)((uint64_t)y*NOVA_APPROVED_H/(uint64_t)h);
        for(int x=0;x<w;x++){
            int sx=(int)((uint64_t)x*NOVA_APPROVED_W/(uint64_t)w);
            uint8_t p=nova_approved_pixels[sy*NOVA_APPROVED_W+sx];
            putp(f,x,y,nova_approved_palette[p]);
        }
    }
}
static void flow_cosmos(const NOVA_FRAMEBUFFER *f){flow_cosmos_art(f);nova_clock_overlay(f);}
static void flow_option_rect(int i,int *x,int *y,int *w,int *h){
    *w=126;*h=111;*x=154+(i%2)*131;*y=273+(i/2)*119;
}
static NOVA_UI_CONTROL flow_card_control(int index){
    NOVA_UI_CONTROL control={index,{0,0,0,0},NOVA_UI_VISIBLE|NOVA_UI_ENABLED};
    flow_option_rect(index,&control.rect.x,&control.rect.y,&control.rect.w,&control.rect.h);return control;
}
static void flow_home_navigate(int direction){
    NOVA_UI_CONTROL controls[5];for(int i=0;i<4;i++)controls[i]=flow_card_control(i);
    controls[4]=(NOVA_UI_CONTROL){4,flow_library_entry(),NOVA_UI_VISIBLE|NOVA_UI_ENABLED};
    flow_selected=nova_ui_focus_move(controls,NOVA_NATIVE_R89?5:4,flow_selected,direction);
    flow_home_focus=flow_selected;flow_home_hover=-1;
}
static void flow_legacy_rect(const NOVA_FRAMEBUFFER *f,int *x,int *y,int *w,int *h){
    *w=178;*h=44;*x=(int)f->width-*w-22;*y=68;
}
static void flow_tour_rect(int *x,int *y,int *w,int *h){
    *x=547;*y=369;*w=240;*h=159;
}
static void flow_detail_rect(int i,int *x,int *y,int *w,int *h){
    *x=48;*y=353+i*55;*w=450;*h=48;
}
static NOVA_UI_CONTROL flow_detail_control(int index){
    NOVA_UI_CONTROL control={index,{0,0,0,0},NOVA_UI_VISIBLE|NOVA_UI_ENABLED};
    flow_detail_rect(index,&control.rect.x,&control.rect.y,&control.rect.w,&control.rect.h);
    if(index==0&&flow_goal_app(flow_goal)<0)control.flags&=~NOVA_UI_ENABLED;
    return control;
}
static void flow_detail_navigate(int direction){
    NOVA_UI_CONTROL controls[3];for(int i=0;i<3;i++)controls[i]=flow_detail_control(i);
    flow_detail_selected=nova_ui_focus_move(controls,3,flow_detail_selected,direction);
}
static int flow_contains(int mx,int my,int x,int y,int w,int h){
    NOVA_UI_RECT rect={x,y,w,h};return nova_ui_contains(rect,mx,my);
}
static int flow_choice_at(int x,int y){
    NOVA_UI_CONTROL controls[4];int count=0,id=-1;
    if(flow_mode==FLOW_HOME){
        count=4;for(int i=0;i<count;i++)controls[i]=flow_card_control(i);
    }else if(flow_mode==FLOW_DETAIL||flow_mode==FLOW_TOUR){
        count=3;for(int i=0;i<count;i++)controls[i]=flow_detail_control(i);
    }
    return nova_ui_pick(controls,count,x,y,&id)==NOVA_UI_HIT_ACTIVE?id:-1;
}
static int flow_mouse_choice(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y;if(!f||!nova_ui_canvas_point(f->width,f->height,mx,my,&x,&y))return -1;
    return flow_choice_at(x,y);
}
static int sidebar_action_at(int x,int y){
    static const NOVA_UI_CONTROL controls[]={
        {SIDEBAR_HOME,{12,97,131,41},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {SIDEBAR_TOOLS,{12,147,131,42},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {APP_FILES,{12,197,131,39},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {SIDEBAR_CREATION,{12,244,131,39},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {APP_WEB,{12,286,131,43},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {APP_NETWORK,{12,330,131,43},NOVA_UI_VISIBLE|NOVA_UI_ENABLED},
        {APP_SETTINGS,{12,376,131,44},NOVA_UI_VISIBLE|NOVA_UI_ENABLED}};
    int id=SIDEBAR_NONE;
    return nova_ui_pick(controls,(int)(sizeof(controls)/sizeof(controls[0])),x,y,&id)==NOVA_UI_HIT_ACTIVE?id:SIDEBAR_NONE;
}
static int nova_approved_sidebar_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y;if(!f||!nova_ui_canvas_point(f->width,f->height,mx,my,&x,&y))return SIDEBAR_NONE;
    /* The library panel covers the right side of the old sidebar. */
    if(flow_mode==FLOW_LIBRARY&&x>=96)return SIDEBAR_NONE;
    return sidebar_action_at(x,y);
}
static int dock_hit_at(const NOVA_FRAMEBUFFER *f,int mx,int my);
static int flow_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    if(flow_mode==FLOW_TOOLS){int x,y,w,h;flow_legacy_rect(f,&x,&y,&w,&h);
        return flow_contains(mx,my,x,y,w,h)?FLOW_ACTION_HOME:FLOW_ACTION_NONE;}
    int x,y,w,h,cx,cy;if(!nova_ui_canvas_point(f->width,f->height,mx,my,&cx,&cy))return FLOW_ACTION_NONE;
    if(flow_mode==FLOW_HOME){
        NOVA_UI_CONTROL resume=flow_resume_control();int id;
        if(nova_ui_pick(&resume,1,cx,cy,&id)==NOVA_UI_HIT_ACTIVE)return id;
        if(NOVA_NATIVE_R87&&nova_ui_contains(flow_library_entry(),cx,cy))return FLOW_ACTION_LIBRARY;
        flow_tour_rect(&x,&y,&w,&h);
        if(flow_contains(cx,cy,x,y,w,h))return FLOW_ACTION_TOUR;
        if(flow_choice_at(cx,cy)>=0)return FLOW_ACTION_CHOOSE;
        return sidebar_action_at(cx,cy)==SIDEBAR_TOOLS?FLOW_ACTION_TOOLS:FLOW_ACTION_NONE;
    }
    if(flow_mode==FLOW_LIBRARY){
        for(int i=0;i<3;i++)if(nova_ui_contains(flow_library_card(i),cx,cy))return FLOW_ACTION_LIBRARY_FILES+i;
        return nova_ui_contains(flow_library_back(),cx,cy)?FLOW_ACTION_HOME:FLOW_ACTION_NONE;
    }
    int choice=flow_choice_at(cx,cy);
    if(flow_mode==FLOW_TOUR)return choice==0?FLOW_ACTION_START:choice==1?FLOW_ACTION_NEXT:choice==2?FLOW_ACTION_HOME:FLOW_ACTION_NONE;
    return choice==0?FLOW_ACTION_START:choice==1?FLOW_ACTION_BACK:choice==2?FLOW_ACTION_TOOLS:FLOW_ACTION_NONE;
}
/* Return an actual module to open, or -1 to stay in the new FLOW UI. */
static int flow_perform(int action){
    if(action==FLOW_ACTION_LIBRARY){flow_mode=FLOW_LIBRARY;flow_detail_selected=0;return -1;}
    if(flow_mode==FLOW_LIBRARY&&action>=FLOW_ACTION_LIBRARY_FILES&&action<=FLOW_ACTION_LIBRARY_PHOTOS){
        static const int apps[3]={APP_FILES,APP_DOCUMENTS,APP_PHOTOS};return apps[action-FLOW_ACTION_LIBRARY_FILES];
    }
    if(action==FLOW_ACTION_RESUME)return nova_resume_target();
    if(action==FLOW_ACTION_TOUR){flow_mode=FLOW_TOUR;flow_tour_index=0;flow_goal=0;flow_detail_selected=0;return -1;}
    if(action==FLOW_ACTION_NEXT){
        if(flow_mode==FLOW_TOUR){flow_tour_index=(flow_tour_index+1)%4;flow_goal=flow_tour_index;flow_detail_selected=flow_goal_app(flow_goal)>=0?0:1;}
        return -1;
    }
    if(action==FLOW_ACTION_HOME){flow_mode=FLOW_HOME;return -1;}
    if(action==FLOW_ACTION_TOOLS){flow_mode=FLOW_TOOLS;return -1;}
    if(action==FLOW_ACTION_BACK){flow_mode=FLOW_HOME;return -1;}
    if(action==FLOW_ACTION_CHOOSE){
        if(flow_selected<0||flow_selected>3)return -1;
        /* L45 (demande de Michel) : une carte disponible ouvre DIRECTEMENT son
         * application (Explorer -> NOVA WEB), sans l'ancien ecran intermediaire. */
        if(flow_goal_app(flow_selected)>=0){flow_goal=flow_last_goal=flow_selected;flow_mode=FLOW_HOME;return flow_goal_app(flow_selected);}
        flow_goal=flow_selected;flow_detail_selected=flow_goal_app(flow_goal)>=0?0:1;flow_mode=FLOW_DETAIL;
        return -1;
    }
    if(action==FLOW_ACTION_START&&flow_goal>=0&&flow_goal<4){
        if(flow_goal_app(flow_goal)<0)return -1;
        flow_last_goal=flow_goal;flow_selected=flow_goal;
        if(flow_mode!=FLOW_TOUR)flow_mode=FLOW_HOME;
        return flow_goal_app(flow_goal);
    }
    return -1;
}
static void flow_option_draw(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h,
                             const char *label,const char *hint,int selected,int mode,int enabled){
    (void)hint;(void)mode;
    if(!enabled)selected=0;
    uint32_t body=enabled?(selected?0x173d63:0x0a1830):0x101c2c;
    uint32_t edge=enabled?(selected?0x9af9ff:0x5d8fb0):0x3a4554;
    round_box(f,x+3,y+4,w,h,h/2,0x020713);
    round_frame(f,x,y,w,h,h/2,selected?2:1,edge,body);
    disk(f,x+19,y+h/2,8,selected?0xff70dc:0x36a8d0);
    if(selected)ring(f,x+19,y+h/2,12,1,0x9f74ff);
    fit_text(f,x+37,y+12,w-48,label,1,enabled?0xf7fdff:0x718494);
}
/* V0.9.12 - true EFI-native living rounded dock. All hitboxes use the same fixed centres as
 * the render. This is not a Windows overlay or a video: hit dispatch opens
 * the six pre-existing kernel modules. No new host read/write permissions. */
#define NOVA_DOCK_ITEMS 6
#define NOVA_DOCK_SPACING 53
#define NOVA_PULSE_TIMED 1
#define NOVA_DOCK_FRAME_MS 16u
#define NOVA_DOCK_TRANSITION_MS 192u
static const int dock_apps[NOVA_DOCK_ITEMS]={-1,APP_WEB,APP_FILES,APP_NETWORK,APP_ACCESS,APP_SETTINGS};
static int dock_hover=-1;
static int dock_growth[NOVA_DOCK_ITEMS]={0};
static int dock_motion_reduced=0;
static int motion_key_down=0;
static int dock_keyboard_focus=-1;
static uint64_t nova_clock_ticks_per_ms=0;
static uint64_t dock_last_tick=0;
static uint32_t dock_transition_ms=0,dock_pulse_ms=0;
static int dock_tick_ready=0,dock_retarget=0,dock_dirty=0;
static int dock_start_growth[NOVA_DOCK_ITEMS]={0};
void nova_kernel_set_clock_rate(uint64_t ticks_per_ms){
    nova_clock_ticks_per_ms=ticks_per_ms>=1000u&&ticks_per_ms<=100000000u?ticks_per_ms:0;
}
static uint64_t nova_clock_at(uint64_t cycles){return nova_clock_ticks_per_ms?cycles/nova_clock_ticks_per_ms:0;}
static void nova_clock_copy(char *out,size_t cap,const char *text_value){
    size_t i=0;while(text_value[i]&&i+1u<cap){out[i]=text_value[i];i++;}out[i]=0;
}
static int nova_clock_equal(const char *a,const char *b){size_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
/* The returned fields are firmware-local. EFI defines Local=UTC-TimeZone,
 * so the conventional UTC offset label has the OPPOSITE sign. No region,
 * daylight transition or host-clock adjustment is inferred or performed. */
static void nova_clock_zone(const NOVA_EFI_TIME *time,char out[32]){
    if(time->TimeZone==2047){nova_clock_copy(out,32,"FIRMWARE (ZONE ?)");return;}
    if(!time->TimeZone){nova_clock_copy(out,32,"FIRMWARE UTC");return;}
    int offset=-(int)time->TimeZone;unsigned absolute=(unsigned)(offset<0?-offset:offset);
    nova_clock_copy(out,32,"FIRMWARE UTC");out[12]=offset<0?'-':'+';
    nova_wall_two(absolute/60u,out+13);out[15]=':';nova_wall_two(absolute%60u,out+16);out[18]=0;
}
static int nova_clock_update_at(uint64_t now,uint64_t rate){
    NOVA_EFI_TIME current={0};int status=0;
    if(nova_wall.valid){if(rate<1000u||rate>100000000u)status=1;else status=nova_wall_read(&nova_wall,now,rate,&current)?3:2;}
    char hhmm[6]="--:--",date[11]="--/--/----",zone[32],greeting[20];
    if(status==3){
        nova_wall_format(&current,hhmm,date);nova_clock_zone(&current,zone);
        static const char *const greetings[]={"BONJOUR","BON APRES-MIDI","BONSOIR"};
        nova_clock_copy(greeting,sizeof(greeting),greetings[nova_wall_greeting(&current)]);
    }else{
        nova_clock_copy(zone,sizeof(zone),status==0?"HORLOGE INDISPO.":status==1?"FIRMWARE SANS TSC":"FIRMWARE / TSC ?");
        nova_clock_copy(greeting,sizeof(greeting),"BIENVENUE");
    }
    int changed=!nova_clock_ui.initialized||nova_clock_ui.status!=status||
        !nova_clock_equal(nova_clock_ui.hhmm,hhmm)||!nova_clock_equal(nova_clock_ui.date,date)||
        !nova_clock_equal(nova_clock_ui.zone,zone)||!nova_clock_equal(nova_clock_ui.greeting,greeting);
    nova_clock_ui.status=status;nova_clock_ui.time=current;nova_clock_ui.initialized=1;
    nova_clock_copy(nova_clock_ui.hhmm,sizeof(nova_clock_ui.hhmm),hhmm);nova_clock_copy(nova_clock_ui.date,sizeof(nova_clock_ui.date),date);
    nova_clock_copy(nova_clock_ui.zone,sizeof(nova_clock_ui.zone),zone);nova_clock_copy(nova_clock_ui.greeting,sizeof(nova_clock_ui.greeting),greeting);
    return changed;
}
/* Independent of PULSE and reduced motion. Polling checks at most four times
 * per second; explicit scene redraws may refresh the same cached minute. */
static int nova_clock_poll_at(uint64_t now,uint64_t rate){
    if(nova_clock_ui.initialized&&nova_clock_ui.polled&&nova_clock_ui.last_rate==rate){
        if(rate>=1000u&&rate<=100000000u&&now>=nova_clock_ui.last_check&&now-nova_clock_ui.last_check<rate*250u)return 0;
        if((rate<1000u||rate>100000000u)&&nova_clock_ui.status==(nova_wall.valid?1:0))return 0;
    }
    nova_clock_ui.polled=1;nova_clock_ui.last_check=now;nova_clock_ui.last_rate=rate;
    return nova_clock_update_at(now,rate);
}
static NOVA_UI_RECT nova_clock_rect(const NOVA_FRAMEBUFFER *f,int part){
    static const NOVA_UI_RECT fields[3]={{650,104,142,90},{716,39,45,21},{168,146,216,49}};
    NOVA_UI_RECT empty={0,0,0,0};return f&&part>=0&&part<3?nova_ui_screen_rect(fields[part],f->width,f->height):empty;
}
static int nova_clock_scale(const NOVA_FRAMEBUFFER *f,int preferred){
    uint64_t sx=((uint64_t)f->width*(unsigned)preferred+400u)/800u,sy=((uint64_t)f->height*(unsigned)preferred+300u)/600u;
    int scale=(int)(sx<sy?sx:sy);return scale<1?1:scale>8?8:scale;
}
static void nova_clock_field(const NOVA_FRAMEBUFFER *f,NOVA_UI_RECT canvas,const char *value,int preferred,int right,uint32_t color){
    NOVA_UI_RECT r=nova_ui_screen_rect(canvas,f->width,f->height);if(r.w<=0||r.h<=0)return;
    int scale=nova_clock_scale(f,preferred);while(scale>1&&(text_width(value,scale)>r.w||7*scale>r.h))scale--;
    int width=text_width(value,scale);if(width>r.w||7*scale>r.h)return;
    text(f,right?r.x+r.w-width:r.x,r.y+(r.h-7*scale)/2,value,scale,color);
}
static void nova_clock_overlay(const NOVA_FRAMEBUFFER *f){
    (void)nova_clock_update_at(nova_read_tsc(),nova_clock_ticks_per_ms);
    NOVA_UI_RECT big=nova_clock_rect(f,0),small=nova_clock_rect(f,1),welcome=nova_clock_rect(f,2);
    int radius=nova_clock_scale(f,1)*5;
    round_box(f,big.x,big.y,big.w,big.h,radius,0x08172f);
    nova_clock_field(f,(NOVA_UI_RECT){654,107,134,38},nova_clock_ui.hhmm,4,1,0xe7f5ff);
    nova_clock_field(f,(NOVA_UI_RECT){654,151,134,19},nova_clock_ui.date,2,1,0xcfe7ff);
    nova_clock_field(f,(NOVA_UI_RECT){652,174,138,13},nova_clock_ui.zone,1,1,0x92e2ed);
    NOVA_UI_RECT underline=nova_ui_screen_rect((NOVA_UI_RECT){684,190,34,2},f->width,f->height);fill(f,underline.x,underline.y,underline.w,underline.h,0x75dfee);
    round_box(f,small.x,small.y,small.w,small.h,nova_clock_scale(f,1)*2,0x08172f);
    int scale=nova_clock_scale(f,1);while(scale>1&&(text_width(nova_clock_ui.hhmm,scale)>small.w-4||7*scale>small.h))scale--;
    int y=small.y+(small.h-7*scale)/2;
    if(y<50&&small.y+small.h>=50+7*scale)y=50;
    text(f,small.x+(small.w-text_width(nova_clock_ui.hhmm,scale))/2,y,nova_clock_ui.hhmm,scale,0xf0f8ff);
    round_box(f,welcome.x,welcome.y,welcome.w,welcome.h,radius,0x0a1830);
    nova_clock_field(f,(NOVA_UI_RECT){175,150,202,19},nova_clock_ui.greeting,2,0,0xeaf6ff);
    nova_clock_field(f,(NOVA_UI_RECT){175,174,202,17},nova_clock_ui.status==3?"BIENVENUE":"DANS NOVA",2,0,0xd7e6ff);
}
static int dock_abs(int v){return v<0?-v:v;}
static int dock_center_x(const NOVA_FRAMEBUFFER *f,int i){
    int source=NOVA_APPROVED_W/2-127+i*NOVA_DOCK_SPACING;
    return (int)(((uint64_t)source*f->width+NOVA_APPROVED_W-1u)/NOVA_APPROVED_W);
}
static int dock_hit_at(const NOVA_FRAMEBUFFER *f,int mx,int my){
    if(mx<0||my<0||mx>=(int)f->width||my>=(int)f->height)return -1;
    /* Match flow_cosmos sampling: input and artwork share one 800x600 space. */
    int x=(int)((uint64_t)mx*NOVA_APPROVED_W/f->width);
    int y=(int)((uint64_t)my*NOVA_APPROVED_H/f->height);
    if(y<NOVA_APPROVED_H-77||y>NOVA_APPROVED_H-5)return -1;
    for(int i=0;i<NOVA_DOCK_ITEMS;i++)if(dock_abs(x-(NOVA_APPROVED_W/2-127+i*NOVA_DOCK_SPACING))<=25)return i;
    return -1;
}
static int dock_target_size(int i){
    if(dock_hover<0)return 0;
    int distance=dock_abs(i-dock_hover);
    return distance==0?30:(distance==1?13:(distance==2?4:0));
}
static int dock_set_hover(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int old=dock_hover;dock_hover=dock_hit_at(f,mx,my);
    if(old!=dock_hover)dock_retarget=1;
    return old!=dock_hover;
}
static void dock_reset_animation(void){
    dock_last_tick=0;dock_transition_ms=0;dock_pulse_ms=0;
    dock_tick_ready=0;dock_retarget=0;dock_dirty=0;
    for(int i=0;i<NOVA_DOCK_ITEMS;i++)dock_start_growth[i]=dock_growth[i];
}
static int dock_snap_untimed(void){
    int changed=dock_dirty||dock_retarget||dock_pulse_ms!=0;
    for(int i=0;i<NOVA_DOCK_ITEMS;i++){
        int target=dock_target_size(i);
        if(dock_growth[i]!=target)changed=1;
        dock_growth[i]=target;dock_start_growth[i]=target;
    }
    dock_transition_ms=NOVA_DOCK_TRANSITION_MS;dock_pulse_ms=0;dock_retarget=0;dock_dirty=0;
    return changed;
}
/* Used by the actual Settings/Accessibility screens. Static feedback remains
 * available even if the loader could not calibrate an animation clock. */
static void dock_set_reduced_motion(int reduced){
    reduced=!!reduced;if(dock_motion_reduced==reduced)return;
    dock_motion_reduced=reduced;
    if(reduced)(void)dock_snap_untimed();
    dock_dirty=1;dock_tick_ready=0;
}
static void motion_key_event(int release){
    if(release){motion_key_down=0;return;}
    if(!motion_key_down)dock_set_reduced_motion(!dock_motion_reduced);
    motion_key_down=1;
}
/* Tab enters the real dock. Arrows move its focus; Enter dispatches the
 * same application IDs as the mouse. target=-2 means focus only. */
static int home_dock_key(int action,int tab,int *target){
    *target=-2;int old=dock_keyboard_focus;
    if(tab)dock_keyboard_focus=(dock_keyboard_focus+1)%NOVA_DOCK_ITEMS;
    else if(dock_keyboard_focus<0)return 0;
    else if(action==1||action==3)dock_keyboard_focus=(dock_keyboard_focus+NOVA_DOCK_ITEMS-1)%NOVA_DOCK_ITEMS;
    else if(action==2||action==4)dock_keyboard_focus=(dock_keyboard_focus+1)%NOVA_DOCK_ITEMS;
    else if(action==5)*target=dock_apps[dock_keyboard_focus];
    else if(action==6)dock_keyboard_focus=-1;
    else return 0;
    if(old!=dock_keyboard_focus){dock_hover=dock_keyboard_focus;dock_retarget=1;}
    return 1;
}
/* Absolute elapsed time, not packet count or polling iterations. One frame at
 * most per 16ms; a delayed frame catches up without a burst of stale frames.
 * Unsigned subtraction also handles wrapping timestamps. */
static int dock_tick(uint64_t now_ms){
    if(!dock_tick_ready){dock_last_tick=now_ms;dock_tick_ready=1;}
    if(dock_retarget){
        for(int i=0;i<NOVA_DOCK_ITEMS;i++)dock_start_growth[i]=dock_growth[i];
        dock_transition_ms=0;dock_pulse_ms=0;dock_last_tick=now_ms;dock_retarget=0;dock_dirty=1;
    }
    if(dock_motion_reduced)return dock_snap_untimed();
    int changed=dock_dirty;dock_dirty=0;
    uint64_t delta=now_ms-dock_last_tick;
    if(delta<NOVA_DOCK_FRAME_MS)return changed;
    dock_last_tick=now_ms;
    uint32_t remaining=NOVA_DOCK_TRANSITION_MS-dock_transition_ms;
    dock_transition_ms+=delta>=remaining?remaining:(uint32_t)delta;
    /* Integer smoothstep has zero endpoint velocity and bounded intermediates. */
    uint64_t t=dock_transition_ms,d=NOVA_DOCK_TRANSITION_MS;
    uint64_t ease=t*t*(3u*d-2u*t),denom=d*d*d;
    for(int i=0;i<NOVA_DOCK_ITEMS;i++){
        int old=dock_growth[i],start=dock_start_growth[i],target=dock_target_size(i);
        int distance=dock_abs(target-start);
        int progress=(int)(((uint64_t)distance*ease+denom/2u)/denom);
        dock_growth[i]=start+(target>=start?progress:-progress);
        if(dock_growth[i]!=old)changed=1;
    }
    if(dock_hover>=0){dock_pulse_ms=(dock_pulse_ms+(uint32_t)(delta%1200u))%1200u;changed=1;}
    else dock_pulse_ms=0;
    return changed;
}
static int dock_pulse_strength(void){
    if(dock_motion_reduced||dock_hover<0)return 0;
    uint32_t phase=dock_pulse_ms<=600u?dock_pulse_ms:1200u-dock_pulse_ms;
    return (int)(phase*255u/600u);
}
static uint32_t dock_light_mix(uint32_t a,uint32_t b,int amount){
    uint32_t out=0;
    for(int shift=0;shift<=16;shift+=8){
        int av=(int)((a>>shift)&255u),bv=(int)((b>>shift)&255u);
        out|=(uint32_t)(av+(bv-av)*amount/255)<<shift;
    }
    return out;
}
/* NOVA PULSE on the artwork's own six circular symbols. At rest, the approved
 * image is untouched. On hover, the native EFI scales/moves the ACTUAL pixels
 * of the approved icon, adds non-modal light rings, and uses native hitboxes. */
static void nova_pulse_outline(const NOVA_FRAMEBUFFER *f,int cx,int cy,int radius,int thickness,uint32_t c){
    int inner=radius-thickness;
    for(int y=-radius;y<=radius;y++)for(int x=-radius;x<=radius;x++){
        int d=x*x+y*y;
        if(d<=radius*radius && d>=inner*inner)putp(f,cx+x,cy+y,c);
    }
}
static void nova_sprite_from_approved(const NOVA_FRAMEBUFFER *f,int index,int cx,int cy,int r){
    static const int centers[NOVA_DOCK_ITEMS]={273,326,379,432,485,538};
    const int source_cx=centers[index],source_cy=567;
    for(int yy=-r;yy<=r;yy++)for(int xx=-r;xx<=r;xx++){
        if(xx*xx+yy*yy>r*r)continue;
        int sx=source_cx+(xx*20)/(r?r:1);
        int sy=source_cy+(yy*20)/(r?r:1);
        if(sx<0||sx>=NOVA_APPROVED_W||sy<0||sy>=NOVA_APPROVED_H)continue;
        uint8_t p=nova_approved_pixels[sy*NOVA_APPROVED_W+sx];
        putp(f,cx+xx,cy+yy,nova_approved_palette[p]);
    }
}
static void dock_draw(const NOVA_FRAMEBUFFER *f){
    /* No additional block or bar: the agreed dock capsule is in the wallpaper. */
    for(int i=0;i<NOVA_DOCK_ITEMS;i++){
        int growth=dock_growth[i];
        if(growth<=0)continue;
        int cx=dock_center_x(f,i),base=(int)f->height-33;
        int pulse=dock_hover==i?dock_pulse_strength():0;
        int lift=growth/2+(pulse*2+127)/255;
        int cy=base-lift;
        int rad=21+growth/3;
        /* Hide the original static icon before painting the moving real artwork. */
        disk(f,cx,base,22,0x07132b);
        nova_pulse_outline(f,cx,cy,rad+3,2,0x3b9be4);
        if(dock_hover==i){
            int expansion=(pulse*3+127)/255;
            nova_pulse_outline(f,cx,cy,rad+8+expansion,2,dock_light_mix(0x31e4f9,0xb7faff,pulse));
            nova_pulse_outline(f,cx,cy,rad+13+expansion,2,dock_light_mix(0x9981ff,0xe1b5ff,pulse));
            nova_pulse_outline(f,cx,cy,rad+18+expansion,1,dock_light_mix(0x62c9ff,0xbaf5ff,pulse));
            disk(f,cx,cy-rad-13,3,0xe8faff);
        }
        nova_sprite_from_approved(f,i,cx,cy,rad);
        if(dock_hover==i){
            if(i==3){
                /* L15: same approved dock icon and hitbox, only its tooltip
                 * grows to show the Windows HOST connection. Always y>=460
                 * so the incremental dock compositor repaints it intact. */
                int bw=248,bh=51,bx=cx-bw/2,by=(int)f->height-128;
                if(bx<8)bx=8;if(bx+bw>(int)f->width-8)bx=(int)f->width-8-bw;
                round_frame(f,bx,by,bw,bh,12,2,0x6de8ff,0x0b2445);
                text(f,bx+14,by+8,"RESEAU WI-FI WINDOWS",1,0x9ceaff);
                fit_text(f,bx+14,by+27,bw-28,nova_l15_dock_wifi_line(&nova_wifi_host),1,
                         nova_l15_windows_connected(&nova_wifi_host)?0xe9fcff:0xffcf7a);
            }else{
                const char *name=i==0?"APPLICATIONS":app_name(dock_apps[i]);
                int bw=text_width(name,1)+26;if(bw<100)bw=100;
                int bx=cx-bw/2;if(bx<145)bx=145;if(bx+bw>(int)f->width-8)bx=(int)f->width-8-bw;
                int by=(int)f->height-128;
                round_frame(f,bx,by,bw,26,13,1,0x6de8ff,0x091c3c);
                text(f,bx+(bw-text_width(name,1))/2,by+10,name,1,0xf4fcff);
            }
        }
    }
    if(dock_keyboard_focus>=0){
        nova_pulse_outline(f,dock_center_x(f,dock_keyboard_focus),(int)f->height-33,25,2,0xd8f6ff); /* L42 : plus de jaune */
    }
}
/* L42 : repere de survol / de selection de l'accueil. Michel ne veut plus du
 * cadre rectangulaire jaune : a la place, un lisere arrondi et doux qui suit
 * le bord de la carte entiere (clair a la souris, plus net au clavier).
 * Fondu sur l'image existante, aucune couleur de fond supposee. */
static inline float nova_l42_sqrt(float v){float r;__asm__("sqrtss %1,%0":"=x"(r):"x"(v));return r;}
static void nova_l42_soft_outline(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,int rad,float thick,uint32_t color,unsigned strength){
    uint32_t c=px(fb,color);volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)fb->address;
    int W=(int)fb->width,H=(int)fb->height;float hw=(float)w*0.5f,hh=(float)h*0.5f,cx=(float)x+hw,cy=(float)y+hh,r=(float)rad;
    for(int yy=y-2;yy<y+h+2;yy++){if(yy<0||yy>=H)continue;
        for(int xx=x-2;xx<x+w+2;xx++){if(xx<0||xx>=W)continue;
            float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
            float qx=dx-(hw-r),qy=dy-(hh-r),d;
            if(qx>0&&qy>0)d=nova_l42_sqrt(qx*qx+qy*qy)-r;else d=(qx>qy?qx:qy)-r; /* distance signee au bord */
            float inside=-d;                       /* >0 a l'interieur */
            float a=inside<0?1.0f+inside:(inside>thick?1.0f-(inside-thick):1.0f);
            if(a<=0)continue;if(a>1.0f)a=1.0f;
            unsigned al=(unsigned)(a*(float)strength);if(!al)continue;if(al>255u)al=255u;
            volatile uint32_t *q=&p[(uint64_t)yy*fb->stride+(uint32_t)xx];uint32_t o=*q,v=0;
            for(int sh=0;sh<24;sh+=8){uint32_t ob=(o>>sh)&255u,nb=(c>>sh)&255u;v|=((ob*(255u-al)+nb*al)/255u)<<sh;}
            *q=v;}}
}
static void flow_home_marker(const NOVA_FRAMEBUFFER *original){
    /* Decision de Michel (11/11) : RIEN au passage de la souris. Le lisere ne
     * sert qu'a la navigation au clavier (fleches / Tab), pour savoir ou l'on est. */
    int mark=flow_home_focus;
    if(dock_keyboard_focus>=0||mark<0||mark>=(NOVA_NATIVE_R89?5:4))return;
    NOVA_UI_RECT r=mark==4?flow_library_entry():flow_card_control(mark).rect;
    if(mark==4)nova_l42_soft_outline(original,r.x,r.y,r.w,r.h,9,2.0f,0xd8f6ff,200u);
    else nova_l42_soft_outline(original,r.x,r.y+1,r.w-1,r.h-1,12,2.0f,0xd8f6ff,200u);
}
static void compose_flow(const NOVA_FRAMEBUFFER *f,int selected,int phase,int last_goal,int display_mode,int origin){
    (void)last_goal; /* SHOWCASE hides diagnostics from the home screen. VOIX : NON ACTIVE / MICRO NON REQUIS remain truthful capability states. */
    /* Every FLOW page uses one canvas. TOOLS and application windows have
     * their own explicit screen-space layout and are composed elsewhere. */
    NOVA_FRAMEBUFFER target=*f,canvas=*f;
    canvas.width=NOVA_UI_CANVAS_W;canvas.height=NOVA_UI_CANVAS_H;f=&canvas;
    int w=(int)f->width,h=(int)f->height;
    if(phase==FLOW_HOME){
        /* Compose the approved pixels and every dock detail at their original
         * size, then scale together. The 800x600 rendering is unchanged. */
        NOVA_FRAMEBUFFER original=*f;
        original.width=NOVA_APPROVED_W;original.height=NOVA_APPROVED_H;
        flow_cosmos(&original);dock_draw(&original);
        NOVA_UI_CONTROL resume=flow_resume_control();
        if(resume.flags&NOVA_UI_VISIBLE){
            /* Reuse the caption of the existing welcome card. The artwork,
             * card geometry and cosmic palette remain unchanged. */
            NOVA_UI_RECT r=resume.rect;
            round_box(&original,r.x,r.y,r.w,r.h,7,0x0a1830);
            fit_text(&original,r.x+7,r.y+7,r.w-44,"REPRENDRE (R)",2,0x8ffff8);
            size_t title_len=0;const uint8_t *title=nova_resume_title(&title_len);
            nova_text_u8(&original,r.x+7,r.y+23,r.w-44,title,title_len,1,0xeafaff);
            text(&original,r.x+r.w-23,r.y+11,">",2,0x8ffff8);
        }
        if(NOVA_NATIVE_R87){
            NOVA_UI_RECT library=flow_library_entry();
            nova_l47_library_entry_draw(&original,library.x,library.y,library.w,library.h);
        }
        flow_home_marker(&original);
    }else if(phase==FLOW_LIBRARY){
        flow_cosmos(f);topbar(f,display_mode,origin==ORIGIN_GAZE);
        nova_l47_library_draw(f,selected,display_mode);
    }else{
        flow_cosmos(f);
        topbar(f,display_mode,origin==ORIGIN_GAZE);
        /* Contextual detail remains calm and readable. */
        fill(f,24,86,w*63/100,h-150,0x091526);border(f,24,86,w*63/100,h-150,0x31566f,1);
        fit_text(f,48,112,w*58/100,"NOVA",3,0xf8fdff);
        if(phase==FLOW_TOUR){
            fit_text(f,48,166,w*56/100,"VISITE GUIDEE",2,0xffb1df);
            int left=w*70/100,py=184;for(int d=0;d<4;d++)fill(f,left+d*52,py,39,7,d==flow_tour_index?0xff75d1:0x244c68);
        }else fit_text(f,48,166,w*56/100,"VOTRE CHOIX",2,0xffb1df);
        fit_text(f,48,204,w*55/100,flow_titles[flow_goal],2,0xf4ffff);
        fit_text(f,48,249,w*55/100,"NOVA VOUS ACCOMPAGNE",1,0x8feee3);
        for(int i=0;i<3;i++)fit_text(f,58,273+18*i,w*54/100,flow_steps[flow_goal][i],1,0xd8e8ff);
        const char *actions[3]={"COMMENCER","CHANGER","OUTILS AVANCES"};
        const char *tour_actions[3]={"ESSAYER","SUIVANT","TERMINER"};
        if(phase==FLOW_TOUR)actions[0]=tour_actions[0],actions[1]=tour_actions[1],actions[2]=tour_actions[2];
        for(int i=0;i<3;i++){
            NOVA_UI_CONTROL control=flow_detail_control(i);NOVA_UI_RECT r=control.rect;
            int enabled=(control.flags&NOVA_UI_ENABLED)!=0;
            flow_option_draw(f,r.x,r.y,r.w,r.h,enabled?actions[i]:"INDISPONIBLE","",i==selected,display_mode,enabled);
        }
        if(phase==FLOW_TOUR){
            const char *labels[4]={"01 / 04","02 / 04","03 / 04","04 / 04"};
            fit_text(f,w*70/100,218,w*28/100,labels[flow_tour_index],3,0x9aece9);
            fit_text(f,w*70/100,257,w*28/100,"A VOTRE RYTHME",1,0xc3f9ed);
        }
    }
    if(phase!=FLOW_HOME&&phase!=FLOW_LIBRARY)fit_text(f,25,h-39,w-50,"SOURIS OU FLECHES + ENTREE  |  RETOUR SANS ECHAP",1,0x9fcbd5);
    if(target.width!=NOVA_UI_CANVAS_W||target.height!=NOVA_UI_CANVAS_H){
        volatile uint32_t *pixels=(volatile uint32_t *)(uintptr_t)target.address;
        /* Same backwards nearest-neighbor expansion as the approved HOME. */
        for(int y=(int)target.height-1;y>=0;y--){
            int sy=(int)((uint64_t)y*NOVA_UI_CANVAS_H/target.height);
            for(int x=(int)target.width-1;x>=0;x--){
                int sx=(int)((uint64_t)x*NOVA_UI_CANVAS_W/target.width);
                pixels[(uint64_t)y*target.stride+x]=pixels[(uint64_t)sy*target.stride+sx];
            }
        }
    }
}

/* All animated pixels, including the y472 label, lie in source y460..599.
 * Keep this source separate from the scaled private scene: in-place scaling
 * would otherwise destroy source pixels needed by the next animation frame. */
#define NOVA_DOCK_DIRTY_Y 460u
static uint32_t dock_source_pixels[NOVA_APPROVED_W*NOVA_APPROVED_H];
static void dock_redraw_region(const NOVA_FRAMEBUFFER *f,const NOVA_MOUSE *m){
    if(!nova_framebuffer_valid(f)||render_surface.width!=f->width||render_surface.height!=f->height||render_surface.type!=f->type)return;
    NOVA_FRAMEBUFFER source={f->type,NOVA_APPROVED_W,NOVA_APPROVED_H,NOVA_APPROVED_W,
        (uint64_t)(uintptr_t)dock_source_pixels,sizeof(dock_source_pixels)};
    for(uint32_t y=NOVA_DOCK_DIRTY_Y;y<NOVA_APPROVED_H;y++)for(uint32_t x=0;x<NOVA_APPROVED_W;x++){
        uint8_t p=nova_approved_pixels[y*NOVA_APPROVED_W+x];
        dock_source_pixels[y*NOVA_APPROVED_W+x]=px(&source,nova_approved_palette[p]);
    }
    dock_draw(&source);
    if(flow_mode==FLOW_HOME)flow_home_marker(&source); /* L42 : le bas des cartes du bas est dans la bande */
    uint32_t first=(NOVA_DOCK_DIRTY_Y*f->height+NOVA_APPROVED_H-1u)/NOVA_APPROVED_H;
    for(uint32_t y=first;y<f->height;y++){
        uint32_t sy=(uint32_t)((uint64_t)y*NOVA_APPROVED_H/f->height);
        for(uint32_t x=0;x<f->width;x++){
            uint32_t sx=(uint32_t)((uint64_t)x*NOVA_APPROVED_W/f->width);
            render_pixels[(uint64_t)y*f->width+x]=dock_source_pixels[sy*NOVA_APPROVED_W+sx];
        }
    }
    nova_l33_loupe_restore(f);
    render_restore(f,render_cursor_x,render_cursor_y,NOVA_CURSOR_WIDTH,NOVA_CURSOR_HEIGHT);
    render_restore(f,0,(int)first,(int)f->width,(int)(f->height-first));
    nova_l33_loupe_draw(f,m);cursor(f,m);render_cursor_x=m->x;render_cursor_y=m->y;
}

static void window_rect(const NOVA_FRAMEBUFFER *f,int *x,int *y,int *w,int *h){*x=28;*y=64;*w=(int)f->width-56;*h=(int)f->height-96;if(*w<584){*x=18;*w=(int)f->width-36;}if(*h<390){*y=54;*h=(int)f->height-72;}}
static void return_button_rect(const NOVA_FRAMEBUFFER *f,int *x,int *y,int *w,int *h){int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);*w=300;if(*w>ww-70)*w=ww-70;*h=52;*x=wx+(ww-*w)/2;*y=wy+wh-70;}
/* L14 modal bounds: never overlap the existing return-to-desktop button. */
static void nova_l14_form_rect(const NOVA_FRAMEBUFFER *f,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    *x=wx+30;*y=wy+92;*w=ww-60;*h=wh-178;
}
static int nova_l14_form_button(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y,w,h;nova_l14_form_rect(f,&x,&y,&w,&h);
    int bw=(w-48)/2,by=y+h-54;
    if(mx>=x+12 && mx<x+12+bw && my>=by && my<by+38)return 1;
    if(mx>=x+24+bw && mx<x+24+bw+bw && my>=by && my<by+38)return 2;
    return 0;
}
#include "nova_app.h"
static void settings_buttons(const NOVA_FRAMEBUFFER *f,int index,int *x,int *y,int *w,int *h){int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);(void)wh;int gap=12,margin=34;*w=(ww-2*margin-2*gap)/3;*h=52;*x=wx+margin+index*(*w+gap);*y=wy+142;}
static void mode_button(const NOVA_FRAMEBUFFER *f,int index,int active,int display_mode){int x,y,w,h;settings_buttons(f,index,&x,&y,&w,&h);
#if NOVA_DESIGN_L16
    round_frame(f,x,y,w,h,10,active?3:2,active?0x8ffff8:0x244b67,active?0x143a4d:0x0a1829);
#else
    fill(f,x,y,w,h,active?0x143a4d:0x0a1829);border(f,x,y,w,h,active?0x8ffff8:0x244b67,active?3:2);
#endif
int pref=ui_body_scale(display_mode);while(pref>1&&text_width(display_name(index),pref)>w-20)pref--;int tw=text_width(display_name(index),pref);text(f,x+(w-tw)/2,y+(h-7*pref)/2,display_name(index),pref,active?0xeafaff:0x9abbd0);}
static void copy_text(char *dst,int cap,const char *src){int i=0;if(cap<=0)return;while(src&&src[i]&&i<cap-1){dst[i]=src[i];i++;}dst[i]=0;}
#if NOVA_NATIVE_R81
#include "nova_font_l29.h" /* L32 : police lisse aussi pour les parametres */

/* ---- L36 : police lisse pour tout le texte de NOVA ---- */
static int nova_l36_smooth=1;
/* Dessin fondu sur les pixels deja presents (fond inconnu). */
static void nova_nf_draw_over(const NOVA_FRAMEBUFFER *fb,const NOVA_NF_FACE *f,int x,int y,int maxw,const uint8_t *s,size_t n,uint32_t color){
    uint32_t c=px(fb,color);volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)fb->address;
    int W=(int)fb->width,H=(int)fb->height,pen64=0;size_t o=0;
    while(o<n){
        uint32_t cp;size_t used;if(!nova_utf8_next(s+o,n-o,&cp,&used)){o++;continue;}o+=used;
        const NOVA_NF_GLYPH *g=nova_nf_glyph(f,cp);if(!g)g=nova_nf_glyph(f,'?');
        if(((pen64+g->adv64)>>6)>maxw)break;
        int gx=x+(pen64>>6)+g->xo;const uint8_t *d=nova_nf_data+g->off;
        for(int r=0;r<g->h;r++){int yy=y+g->yo+r;if(yy<0||yy>=H)continue;
            for(int col=0;col<g->w;col++){int i=r*g->w+col;unsigned a=(i&1)?(d[i>>1]&15u):(d[i>>1]>>4);if(!a)continue;
                int xx=gx+col;if(xx<0||xx>=W)continue;volatile uint32_t *q=&p[(uint64_t)yy*fb->stride+(uint32_t)xx];
                if(a==15u){*q=c;continue;}uint32_t o2=*q,v=0;
                for(int sh=0;sh<24;sh+=8){uint32_t ob=(o2>>sh)&255u,nb=(c>>sh)&255u;v|=((ob*(15u-a)+nb*a)/15u)<<sh;}
                *q=v;}}
        pen64+=g->adv64;
    }
}
static int nova_l36_text(const NOVA_FRAMEBUFFER *f,int x,int y,const char *s,int scale,uint32_t color){
    if(!nova_l36_smooth||scale<1||!s)return 0;
    size_t n=0;while(s[n])n++;if(!n)return 1;
    int budget=(int)n*6*scale,bold=scale>=2;
    static const int target[6]={0,12,18,25,30,38};int px0=scale<6?target[scale]:scale*8;
    const NOVA_NF_FACE *best=0;
    for(int pxs=px0;pxs>=10;pxs--){const NOVA_NF_FACE *ff=nova_nf_face(pxs,bold);
        if((int)ff->px>pxs)continue;best=ff;
        if(((nova_nf_width64(ff,(const uint8_t *)s,n)+63)>>6)<=budget+budget/8)break;}
    if(!best)best=nova_nf_face(10,bold);
    int capH=((int)best->px*727)/1000;
    int Y=y+(7*scale)/2-(int)best->ascent+capH/2;
    nova_nf_draw_over(f,best,x,Y,budget+budget/4+8,(const uint8_t *)s,n,color);
    return 1;
}
static int nova_l49_audio_is(const NOVA_UPDATE_R81_DEVICE *d); /* L49 */
#include "nova_update_ui_r81.h"
#endif
static int starts_with(const char *s,const char *p){int i=0;while(p[i]){if(s[i]!=p[i])return 0;i++;}return 1;}
static const char *after_pipe(const char *s,int n){int p=0;for(int i=0;s[i];i++){if(s[i]=='|'){p++;if(p==n)return s+i+1;}}return "";}
static void field_copy(char *dst,int cap,const char *s){int i=0;while(s[i]&&s[i]!='|'&&i<cap-1){dst[i]=s[i];i++;}dst[i]=0;}


static int network_has_selection(void){return net_state.count>0&&net_state.selected>=0&&net_state.selected<net_state.count;}
static int inside(int mx,int my,int x,int y,int w,int h){NOVA_UI_RECT r={x,y,w,h};return nova_ui_contains(r,mx,my);}
static void text_lines(const NOVA_FRAMEBUFFER *f,int x,int y,int maxw,const char *s,int scale,int maxlines){
    int columns=maxw/(6*scale),pos=0;
    if(columns<1)return;
    for(int line=0;line<maxlines&&s[pos];line++){
        int col=0;
        while(col<columns&&s[pos]){ch(f,x+col*6*scale,y+line*(7*scale+6),s[pos++],scale,0xeafaff);col++;}
    }
}
static void network_row_rect(const NOVA_FRAMEBUFFER *f,int row,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    *h=(wh-342)/NOVA_WIFI_PAGE_SIZE;if(*h<16)*h=16;if(*h>72)*h=72;
    *x=wx+20;*y=wy+146+row*(*h);*w=ww-40;
}
static int network_button_rect(const NOVA_FRAMEBUFFER *f,int action,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    *h=34;*y=wy+wh-144;*w=(ww-52)/2;*x=wx+20;
    if(action==NET_ACT_CONNECT)return 1;
    if((action==NET_ACT_KEY&&!net_state.password_mode)||(action==NET_ACT_BACK&&net_state.password_mode)){*x=wx+32+*w;return 1;}
    if(action==NET_ACT_LEAVE){*y=wy+wh-42;*w=220;*h=30;return 1;}
    if(action==NET_ACT_MASK&&net_state.password_mode){*y=wy+(wh<460?234:278);*w=184;*h=30;return 1;}
    if(!net_state.password_mode){
        *y=wy+108;*h=30;
        if(action==NET_ACT_REFRESH){*w=144;return 1;}
        if(action==NET_ACT_PREVIOUS){*x=wx+180;*w=148;return 1;}
        if(action==NET_ACT_NEXT){*x=wx+ww-168;*w=148;return 1;}
    }
    return 0;
}
static void network_button(const NOVA_FRAMEBUFFER *f,int action,const char *label,int enabled,int accent){
    int x,y,w,h;if(!network_button_rect(f,action,&x,&y,&w,&h))return;
    fill(f,x,y,w,h,enabled?(accent?0x124047:0x132b42):0x101c2c);
    border(f,x,y,w,h,enabled?(accent?0x67f1df:0x486581):0x29384a,1);
    int scale=text_width(label,2)<=w-16?2:1;
    text(f,x+(w-text_width(label,scale))/2,y+(h-7*scale)/2,label,scale,enabled?0xeafaff:0x526779);
}
static int network_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);(void)wh;
    if(inside(mx,my,wx+ww-48,wy+7,34,32))return NET_ACT_LEAVE;
    if(!net_state.password_mode){
        for(int i=0;i<net_state.count;i++){int x,y,w,h;network_row_rect(f,i,&x,&y,&w,&h);if(inside(mx,my,x,y,w,h))return NET_ACT_ROW+i;}
    }
    const int actions[]={NET_ACT_CONNECT,NET_ACT_KEY,NET_ACT_BACK,NET_ACT_REFRESH,NET_ACT_PREVIOUS,NET_ACT_NEXT,NET_ACT_MASK,NET_ACT_LEAVE};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);i++){
        int action=actions[i],x,y,w,h;
        if(!network_button_rect(f,action,&x,&y,&w,&h)||!inside(mx,my,x,y,w,h))continue;
        if((action==NET_ACT_CONNECT||action==NET_ACT_KEY)&&!network_has_selection())return NET_ACT_NONE;
        if(action==NET_ACT_PREVIOUS&&net_state.page_offset==0)return NET_ACT_NONE;
        if(action==NET_ACT_NEXT&&net_state.page_offset+net_state.count>=net_state.total)return NET_ACT_NONE;
        return action;
    }
    return NET_ACT_NONE;
}
static void network_status_text(char *buffer,int capacity){
    const char *parts[]={"ETAT WIFI : ",net_state.adapter_state[0]?net_state.adapter_state:"INCONNU"," | ",net_state.current[0]?net_state.current:"NON CONNECTE"};
    int p=0;
    for(int part=0;part<4;part++)for(int i=0;parts[part][i]&&p<capacity-1;i++)buffer[p++]=parts[part][i];
    if(capacity>0)buffer[p]=0;
}
static void network_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){nova_r7_network_draw(f,display_mode);return;}
#endif
    int x,y,ww,hh;window_rect(f,&x,&y,&ww,&hh);
    int valid=network_has_selection();
    text(f,x+20,y+60,net_state.password_mode?"CONNEXION WI-FI":"RESEAUX WI-FI",ww>=700?3:2,0x8ffff8);
    if(net_state.password_mode){
        text(f,x+20,y+94,"RESEAU SELECTIONNE",1,0x9abbd0);
        fit_text(f,x+20,y+109,ww-40,valid?net_state.ssids[net_state.selected]:"AUCUN",3,0xffcf7a);
        text(f,x+20,y+134,"VIA :",1,0x9abbd0);
        if(valid)fit_text(f,x+62,y+134,ww-82,net_state.ssid_adapters[net_state.selected],1,0xc7d9e6);
        int field_y=y+(hh<460?168:194),field_h=hh<460?58:76;
        text(f,x+20,field_y-22,net_state.password_masked?"CLE MASQUEE":"VOTRE CLE WI-FI",2,0xeafaff);
        char length[24];int p=0;append_uint(length,&p,(uint32_t)net_state.password_len);copy_text(length+p,24-p," / 64 CAR.");
        text(f,x+ww-text_width(length,1)-20,field_y-16,length,1,0x9abbd0);
        fill(f,x+20,field_y,ww-40,field_h,0x102b3f);border(f,x+20,field_y,ww-40,field_h,0x67f1df,2);
        if(net_state.password_len){
            char visible[65];for(int i=0;i<net_state.password_len;i++)visible[i]=net_state.password_masked?'*':net_state.password[i];visible[net_state.password_len]=0;
            text_lines(f,x+32,field_y+12,ww-64,visible,2,2);
        }else text(f,x+32,field_y+16,"SAISISSEZ LA CLE DE CE RESEAU",1,0x8ca8ba);
        network_button(f,NET_ACT_MASK,net_state.password_masked?"AFFICHER LA CLE":"MASQUER LA CLE",1,0);
        if(hh>=460)text(f,x+20,y+320,"AZERTY FR | MAJ / ALTGR | RETOUR ARRIERE : EFFACER",1,0x9abbd0);
        network_button(f,NET_ACT_CONNECT,"CONNECTER",valid,1);
        network_button(f,NET_ACT_BACK,"RETOUR LISTE",1,0);
    }else{
        char current[160];network_status_text(current,(int)sizeof(current));
        text_lines(f,x+20,y+90,ww-40,current,1,1);
        network_button(f,NET_ACT_REFRESH,"ACTUALISER",1,0);
        network_button(f,NET_ACT_PREVIOUS,"< PRECEDENT",net_state.page_offset>0,0);
        network_button(f,NET_ACT_NEXT,"SUIVANT >",net_state.page_offset+net_state.count<net_state.total,0);
        char pages[48];int p=0;copy_text(pages,48,"PAGE ");p=5;append_uint(pages,&p,(uint32_t)(net_state.total?net_state.page_offset/NOVA_WIFI_PAGE_SIZE+1:0));pages[p++]='/';append_uint(pages,&p,(uint32_t)((net_state.total+NOVA_WIFI_PAGE_SIZE-1)/NOVA_WIFI_PAGE_SIZE));pages[p++]=' ';pages[p++]='(';append_uint(pages,&p,(uint32_t)net_state.total);pages[p++]=')';pages[p]=0;
        text(f,x+340,y+120,pages,1,0xc7d9e6);
        for(int i=0;i<net_state.count;i++){
            int rx,ry,rw,rh;network_row_rect(f,i,&rx,&ry,&rw,&rh);
            fill(f,rx,ry,rw,rh-3,i==net_state.selected?0x16384b:0x0a1a2c);
            border(f,rx,ry,rw,rh-3,i==net_state.selected?0x67f1df:0x263e55,i==net_state.selected?2:1);
            int scale=rh>=30?2:1;
            fit_text(f,rx+10,ry+5,rw-110,net_state.ssids[i],scale,i==net_state.selected?0xffcf7a:0xeafaff);
            char signal[12];int p=0;append_uint(signal,&p,(uint32_t)net_state.signals[i]);signal[p++]='%';signal[p]=0;
            text(f,rx+rw-40,ry+6,signal,1,0x9abbd0);
            if(rh>=30)text(f,rx+10,ry+rh-15,net_state.known[i]?"PROFIL WINDOWS ENREGISTRE":"CLE A SAISIR SI NECESSAIRE",1,0x9abbd0);
        }
        if(!net_state.count)text(f,x+30,y+158,"AUCUN RESEAU A AFFICHER - ACTUALISER",1,0xffcf7a);
        int rx,ry,rw,rh;network_row_rect(f,3,&rx,&ry,&rw,&rh);
        int detail_y=ry+rh+8;
        if(valid){
            char detail[128];copy_text(detail,128,"VIA : ");copy_text(detail+6,122,net_state.ssid_adapters[net_state.selected]);
            text_lines(f,x+20,detail_y,ww-40,detail,1,2);
        }
        network_button(f,NET_ACT_CONNECT,"CONNECTER",valid,1);
        network_button(f,NET_ACT_KEY,"SAISIR LA CLE",valid,0);
    }
    if(net_state.message[0])text_lines(f,x+20,y+hh-100,ww-40,net_state.message,2,3);
    network_button(f,NET_ACT_LEAVE,"RETOUR AU BUREAU",1,0);
    fit_text(f,x+256,y+hh-30,ww-276,net_state.password_mode?"RET. ARRIERE A VIDE : LISTE | ENTREE : CONNECTER":"HAUT/BAS : CHOISIR | S : CLE | R : ACTUALISER",1,0x8ca8ba);
}

static int web_button_rect(const NOVA_FRAMEBUFFER *f,int action,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    *x=wx+20;*y=wy+56;*w=ww-172;*h=40;
    if(action==WEB_ACT_ADDRESS)return 1;
    if(action==WEB_ACT_GO){*x=wx+ww-140;*w=120;return 1;}
    *y=wy+104;*h=34;
    if(action==WEB_ACT_NEW){*w=140;return 1;}
    if(action==WEB_ACT_PASTE){*x+=150;*w=110;return 1;}
    if(action==WEB_ACT_TEXT){*x+=270;*w=90;return 1;}
    if(action==WEB_ACT_LINKS){*x+=370;*w=90;return 1;}
    if(action==WEB_ACT_BACK){*x+=470;*w=(ww-520)/2;return 1;}
    if(action==WEB_ACT_FORWARD){*x+=480+(ww-520)/2;*w=(ww-520)/2;return 1;}
    if(action==WEB_ACT_DEMO){*x=wx+20;*y=wy+318;*w=220;*h=32;return 1;}
    *y=wy+wh-142;*w=120;
    if(action==WEB_ACT_PREV)return 1;
    if(action==WEB_ACT_NEXT){*x=wx+ww-140;return 1;}
    if(action==WEB_ACT_LEAVE){*y=wy+wh-48;*w=240;*h=32;return 1;}
    if(action>=WEB_ACT_LINK&&action<WEB_ACT_LINK+4){*y=wy+192+(action-WEB_ACT_LINK)*40;*w=ww-40;*h=38;return 1;}
    return 0;
}
static int web_action_enabled(int action){
    int find=(NOVA_NATIVE_R7&&nova_is_autonomous)?-1:web_find_action_enabled(action);if(find>=0)return find;
    if(action==WEB_ACT_ADDRESS||action==WEB_ACT_GO||action==WEB_ACT_NEW||action==WEB_ACT_PASTE||action==WEB_ACT_LEAVE)return 1;
    if(action==WEB_ACT_DEMO)return !web_state.loaded;
    if(!web_state.loaded)return 0;
    if(action==WEB_ACT_TEXT||action==WEB_ACT_LINKS)return 1;
    if(action==WEB_ACT_BACK)return web_state.can_back;
    if(action==WEB_ACT_FORWARD)return web_state.can_forward;
    if(action==WEB_ACT_PREV)return web_state.offset>0;
    if(action==WEB_ACT_NEXT)return web_state.offset+web_visible_count()<(web_state.mode?web_state.links_total:web_state.text_total);
    return web_state.mode&&action>=WEB_ACT_LINK&&action<WEB_ACT_LINK+web_state.count;
}
static void web_button(const NOVA_FRAMEBUFFER *f,int action,const char *label,int enabled,int active){
    int x,y,w,h;if(!web_button_rect(f,action,&x,&y,&w,&h))return;
    enabled=web_action_enabled(action);
#if NOVA_DESIGN_L16
    round_frame(f,x,y,w,h,8,active?2:1,active?0xffcf7a:0x367183,active?0x173f51:0x10283b);
#else
    fill(f,x,y,w,h,active?0x173f51:0x10283b);border(f,x,y,w,h,active?0xffcf7a:0x367183,active?2:1);
#endif
    fit_text(f,x+10,y+(h-14)/2,w-20,label,2,enabled?0xeafaff:0x718292);
}
/* Web prose only: password/SSID drawing retains exact character positions. */
static void web_wrap_line(const char **input,char *line,int cap,int columns){
    const char *s=*input;int n=0,last_space=-1;
    while(s[n]&&n<columns&&n<cap-1){if(s[n]==' ')last_space=n;n++;}
    if(s[n]&&last_space>0&&s[n]!=' ')n=last_space;
    for(int i=0;i<n;i++)line[i]=s[i];line[n]=0;s+=n;
    while(*s==' ')s++;*input=s;
}
static void web_prose(const NOVA_FRAMEBUFFER *f,int x,int y,int maxw,const char *message,int maxlines){
    int columns=maxw/12;const char *remaining=message;char line[161];
    if(columns<1)return;
    for(int row=0;row<maxlines&&*remaining;row++){
        web_wrap_line(&remaining,line,sizeof(line),columns);
        if(row==maxlines-1&&*remaining){int n=0;while(line[n])n++;if(n>=3){line[n-3]='.';line[n-2]='.';line[n-1]='.';}}
        text(f,x,y+row*20,line,2,0xeafaff);
    }
}
/* Graphical home screen: addresses still use the existing native experimental
 * HTTP reader. The search-like card is a labeled visual mockup; clicking it
 * only opens the already-existing address keyboard. */
#if NOVA_DESIGN_L16
static void nova_l16_web_home_draw(const NOVA_FRAMEBUFFER *f,int wx,int wy,int ww,int wh){
    NOVA_L16_WEB_HOME g=nova_l16_web_home(wx,wy,ww,wh);
    if(!g.panel.w)return;
    nova_l16_card(f,g.panel.x,g.panel.y,g.panel.w,g.panel.h,16,0x3c99c8,0x0a284c);
    int mid=g.panel.x+g.panel.w/2;
    /* Lightweight stars: deliberately drawn inside the panel only. */
    for(int i=0;i<19;i++){
        int sx=g.panel.x+14+(i*107)%(g.panel.w-28);
        int sy=g.panel.y+10+(i*37)%19;
        fill(f,sx,sy,2,2,i%3?0x477eae:0x9ecfff);
    }
    fit_text(f,mid-111,g.panel.y+14,222,"NOVA WEB",4,0xeafaff);
    fit_text(f,mid-170,g.panel.y+49,340,"NAVIGATEUR COSMIQUE - DESIGN 2",1,0x8ffff8);
    nova_l16_card(f,g.entry.x,g.entry.y,g.entry.w,g.entry.h,16,0x67dcee,0x122f4f);
    fit_text(f,g.entry.x+17,g.entry.y+11,g.entry.w-34,"SAISIR UNE ADRESSE",2,0xeafaff);
    fit_text(f,g.panel.x+16,g.panel.y+108,g.panel.w-32,"RECHERCHE CENTRALE : MAQUETTE | INTERNET NON VALIDE",1,0xffcf7a);
}
#endif
static void web_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){nova_r7_web_draw(f,display_mode);return;}
#endif
    web_display_mode=display_mode;
    int x,y,w,h,wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    web_button_rect(f,WEB_ACT_ADDRESS,&x,&y,&w,&h);
    fill(f,x,y,w,h,0x071524);border(f,x,y,w,h,web_state.focus?0xffcf7a:0x367183,2);
    int columns=(w-20)/12,start=web_state.address_len>columns?web_state.address_len-columns:0;
    fit_text(f,x+10,y+13,w-20,web_state.address_len?web_state.address+start:"Adresse ou recherche",2,0xeafaff);
    web_button(f,WEB_ACT_GO,"ALLER",1,0);web_button(f,WEB_ACT_NEW,"ADRESSE",1,0);
    web_button(f,WEB_ACT_PASTE,"COLLER",1,0);
    web_button(f,WEB_ACT_TEXT,"TEXTE",web_state.loaded,web_state.loaded&&!web_state.mode);
    web_button(f,WEB_ACT_LINKS,"LIENS",web_state.loaded,web_state.loaded&&web_state.mode);
    web_button(f,WEB_ACT_BACK,"RETOUR",web_state.can_back,0);
    web_button(f,WEB_ACT_FORWARD,"SUIVANT",web_state.can_forward,0);
    fit_text(f,wx+20,wy+148,ww-172,web_state.loaded?web_state.title:"LECTEUR WEB TEXTE 0.9.12",2,0x8ffff8);
    fit_text(f,wx+20,wy+170,ww-172,web_state.loaded?web_state.final_url:"HTTP / HTTPS | Recherche DuckDuckGo sans JavaScript",1,0x9abbd0);
    if(web_state.loaded){
        if(web_state.mode){
            for(int i=0;i<web_state.count;i++){
                web_button_rect(f,WEB_ACT_LINK+i,&x,&y,&w,&h);
                fill(f,x,y,w,h,i==web_state.selected?0x1b3e51:0x102337);
                border(f,x,y,w,h,i==web_state.selected?0xffcf7a:0x285067,1);
                fit_text(f,x+8,y+3,w-16,web_state.labels[i],display_mode==DISPLAY_XL?3:2,0xeafaff);
                fit_text(f,x+8,y+24,w-16,web_state.domains[i],1,0x8ffff8);
            }
        }else for(int i=0;i<web_visible_count();i++){
            /* All Web lines are reflowed to 38 ASCII columns by the host.
             * XL = six 21px glyph rows 27px apart; smaller modes = 8 rows.
             * fit_text is defensive if the server returns an older page. */
            int scale=display_mode==DISPLAY_XL?3:2;
            fit_text(f,wx+20,wy+192+i*(display_mode==DISPLAY_XL?27:20),ww-40,
                     web_state.lines[i],scale,0xeafaff);
        }
    }else{
        web_prose(f,wx+20,wy+190,ww-40,"Adresse ou recherche, puis ALLER. Si COLLER ne fonctionne pas, utilisez EXEMPLE PYTHON.",3);
        web_prose(f,wx+20,wy+250,ww-40,"Le Web montre seulement le texte et les liens. JavaScript et video restent indisponibles.",3);
        web_button(f,WEB_ACT_DEMO,"EXEMPLE PYTHON",1,0);
    }
    web_button(f,WEB_ACT_PREV,"< AVANT",web_state.offset>0,0);
    int total=web_state.mode?web_state.links_total:web_state.text_total;
    web_button(f,WEB_ACT_NEXT,"APRES >",web_state.offset+web_visible_count()<total,0);
    char page[80];int p=0;copy_text(page,80,web_state.mode?"LIENS ":"TEXTE ");p=6;
    append_uint(page,&p,(uint32_t)(web_state.count?web_state.offset+1:0));page[p++]='-';
    append_uint(page,&p,(uint32_t)(web_state.offset+web_visible_count()));page[p++]='/';append_uint(page,&p,(uint32_t)total);page[p]=0;
    fit_text(f,wx+154,wy+wh-132,ww-308,page,2,0x8ffff8);
    web_prose(f,wx+20,wy+wh-100,ww-40,web_state.loading?"CHARGEMENT... PATIENTEZ":web_state.status,2);
    web_button(f,WEB_ACT_LEAVE,"RETOUR AU BUREAU",1,0);
    fit_text(f,wx+272,wy+wh-46,ww-292,web_state.focus?"ENTREE : ALLER | TAB : LECTURE":(web_state.mode?"HAUT/BAS : LIEN | ENTREE : OUVRIR":"GAUCHE/DROITE : PAGES | L : LIENS"),1,0x9abbd0);
    fit_text(f,wx+272,wy+wh-28,ww-292,web_state.focus?"CTRL+V : COLLER | TAB : LECTURE":"N : ADRESSE | CTRL+V : COLLER | TAB : CHAMP",1,0x9abbd0);
    web_find_draw(f,display_mode);
}
static int web_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int find=-1;
#if NOVA_L28_BROWSER
    if(nova_is_autonomous&&!nova_web_fake_active()){
        int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);(void)wh;
        if(inside(mx,my,wx+ww-48,wy+7,34,32))return WEB_ACT_LEAVE;
        return nova_l28_mouse(f,mx,my);
    }
#endif
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){find=nova_r7_web_mouse(f,mx,my);if(find>=0&&(!nova_web_fake_active()||find>=300))return find;}
    if(!nova_is_autonomous)
#endif
    {find=web_find_mouse_action(f,mx,my);if(find>=0)return find;}
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);(void)wh;
    if(inside(mx,my,wx+ww-48,wy+7,34,32))return WEB_ACT_LEAVE;
#if NOVA_DESIGN_L16
    /* Clicking the center visual search mockup reuses the REAL address field
     * and existing on-screen keyboard. It does not submit web searches. */
    if(nova_is_autonomous&&!web_state.loaded&&!nova_r7_keyboard){
        NOVA_L16_WEB_HOME l16=nova_l16_web_home(wx,wy,ww,wh);
        if(nova_l16_hit(l16.entry,mx,my))return WEB_ACT_NEW;
    }
#endif
    for(int a=WEB_ACT_ADDRESS;a<=WEB_ACT_FORWARD;a++){
        if(a==WEB_ACT_DEMO&&(web_state.loaded||nova_web_fake_active()))continue;
        int x,y,w,h;if(web_button_rect(f,a,&x,&y,&w,&h)&&inside(mx,my,x,y,w,h))return web_action_enabled(a)?a:WEB_ACT_NONE;
    }
    if(web_state.loaded&&web_state.mode)for(int i=0;i<web_state.count;i++){int x,y,w,h;web_button_rect(f,WEB_ACT_LINK+i,&x,&y,&w,&h);if(inside(mx,my,x,y,w,h))return WEB_ACT_LINK+i;}
    return WEB_ACT_NONE;
}

static void compose_window(const NOVA_FRAMEBUFFER *f,int app,const NOVA_MOUSE *m,int display_mode,int origin){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&nova_r7_compose(f,app,m,display_mode,origin))return;
#endif
    if(app==APP_DOCUMENTS&&!nova_app_unavailable(app)){docs_draw(f,display_mode,origin);nova_window_contrast(f,app);cursor(f,m);return;}
    /* The approved cosmic wallpaper remains underneath native app windows. */
    flow_cosmos(f);topbar(f,display_mode,origin==ORIGIN_GAZE);int x,y,ww,hh;window_rect(f,&x,&y,&ww,&hh);
#if NOVA_DESIGN_L16
    nova_l16_shell(f,x,y,ww,hh);
#else
    fill(f,x+8,y+8,ww,hh,0x030812);fill(f,x,y,ww,hh,0x0d1d31);border(f,x,y,ww,hh,0x4ee9de,2);
#endif
    int header_scale=ui_body_scale(display_mode);
#if !NOVA_DESIGN_L16
    fill(f,x,y,ww,46,0x102b3f);
#endif
    fit_text(f,x+20,y+(46-7*header_scale)/2,ww-90,app_name(app),header_scale,0xeafaff);
    fill(f,x+ww-48,y+7,34,32,0x2a1a2a);border(f,x+ww-48,y+7,34,32,0x8c6fe8,1);text(f,x+ww-39,y+14,"X",2,0xeafaff);
    if(nova_app_unavailable(app)){
        fit_text(f,x+34,y+90,ww-68,"MODE AUTONOME - SANS PONT WINDOWS",2,0x8ffff8);
        fit_text(f,x+34,y+150,ww-68,"FONCTION NON IMPLEMENTEE DANS CE MODE",2,0xffcf7a);
        fit_text(f,x+34,y+208,ww-68,"LECTURE TXT LOCALE : APPLICATION FICHIERS",1,0xeafaff);
        fit_text(f,x+34,y+242,ww-68,"AUCUN SUCCES RESEAU OU SERVICE HOTE SIMULE",1,0x9abbd0);
    }else if(app==APP_SETTINGS){
        nova_settings_draw(f,display_mode,0);
    }else if(app==APP_FILES){
        files_draw(f,display_mode);nova_window_contrast(f,app);cursor(f,m);return;
    }else if(app==APP_ACCESS){
        nova_settings_draw(f,display_mode,1);
    }else if(app==APP_NETWORK){
        network_draw(f,display_mode);nova_window_contrast(f,app);
        if(nova_is_autonomous)nova_l49_network_draw(f); /* L49 : ecran clair, etat reel */
        cursor(f,m);return;
    }else if(app==APP_WEB){
        web_draw(f,display_mode);nova_window_contrast(f,app);cursor(f,m);return;
    }else if(app==APP_PHOTOS){
        photos_draw(f,display_mode);nova_window_contrast(f,app);cursor(f,m);return;
    }else if(nova_is_autonomous&&app==APP_ABOUT){
        fit_text(f,x+34,y+78,ww-68,nova_version_about_label(),2,0x8ffff8);
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
        if(nova_input_usb_only&&nova_vkey_about_is_open()){
            fit_text(f,x+34,y+132,ww-68,"TEST CLAVIER : SAISIE SOURIS OU USB",1,0x8ffff8);
            nova_text_u8(f,x+34,y+160,ww-68,(const uint8_t *)nova_usb_demo_text,nova_usb_demo_bytes,ui_body_scale(display_mode),0xeafaff);
            nova_vkey_about_draw(f);
        }else{
#endif
        fit_text(f,x+34,y+132,ww-68,"FICHIERS : ARCHIVE PRECHARGEE EN RAM",1,0xeafaff);
        fit_text(f,x+34,y+164,ww-68,nova_local_ready?"ARCHIVE VALIDEE - LECTURE SEULE":nova_local_fault,1,0xffcf7a);
        fit_text(f,x+34,y+206,ww-68,nova_input_usb_only?"ENTREES : USB XHCI POLLING | PS/2 OFF":"ENTREES : PS/2 POLLING",2,0xeafaff);
        fit_text(f,x+34,y+246,ww-68,nova_input_usb_only?nova_usb_status_text():"USB HID / XHCI : NON IMPLEMENTE",1,0xffcf7a);
        fit_text(f,x+34,y+280,ww-68,"AUCUNE LECTURE USB A CHAUD / AUCUNE ECRITURE DISQUE",1,0x9abbd0);
        if(nova_input_usb_only){
            fit_text(f,x+34,y+308,ww-68,"TEST CLAVIER USB : TAPEZ | RETOUR ARRIERE : EFFACER",1,0x8ffff8);
            nova_text_u8(f,x+34,y+330,ww-68,(const uint8_t *)nova_usb_demo_text,nova_usb_demo_bytes,ui_body_scale(display_mode),0xeafaff);
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
            nova_vkey_about_draw(f);
#endif
        }
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
        }
#endif
    }else{
        fit_text(f,x+34,y+78,ww-68,"MJOS NOVA",display_mode==DISPLAY_XL?4:3,0x8ffff8);
        fit_text(f,x+34,y+146,ww-68,"VERSION 0.9.12 - NOVA DESIGN APPROUVE",2,0xeafaff);
        fit_text(f,x+34,y+198,ww-68,"NOVA WEB EST FOURNI MAIS RESTE REMPLACABLE",1,0x4ee9de);
        fit_text(f,x+34,y+226,ww-68,"L UTILISATEUR RESTE MAITRE DE SON ORDINATEUR",1,0x4ee9de);
        fit_text(f,x+34,y+262,ww-68,"CAMPAGNE : FILMEZ ET COMMENTEZ LES TESTS",2,0xffcf7a);
        fit_text(f,x+34,y+302,ww-68,"RAPPORT GLOBAL A LA FERMETURE",2,0x8ffff8);
    }
    if(app!=APP_SETTINGS&&app!=APP_ACCESS){char action[48];int p=0;const char *a="OUVERTURE : ";for(int i=0;a[i];i++)action[p++]=a[i];const char *o=origin_name(origin);for(int i=0;o[i];i++)action[p++]=o[i];action[p]=0;fit_text(f,x+34,y+hh-122,ww-68,action,ui_body_scale(display_mode),origin==ORIGIN_GAZE?0xffcf7a:0x6e8da2);}
    const char *return_label=flow_mode==FLOW_LIBRARY?flow_return_label():"RETOUR AU BUREAU";
#if NOVA_NATIVE_R81
    if(app==APP_SETTINGS&&nova_r81_update_ui.visible)return_label="RETOUR AUX PARAMETRES";
#endif
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);int returnHot=0;fill(f,bx,by,bw,bh,returnHot?0x17354a:0x102b3f);border(f,bx,by,bw,bh,returnHot?0xffcf7a:0x4ee9de,returnHot?3:2);
#if NOVA_NATIVE_R81
    if(display_mode==DISPLAY_XL)return_label=app==APP_SETTINGS&&nova_r81_update_ui.visible?"RETOUR REGLAGES":"RETOUR";
#else
    if(display_mode==DISPLAY_XL)return_label="RETOUR";
#endif
    int rb=ui_body_scale(display_mode);while(rb>1&&text_width(return_label,rb)>bw-20)rb--;int tw=text_width(return_label,rb);text(f,bx+(bw-tw)/2,by+(bh-7*rb)/2,return_label,rb,returnHot?0xffcf7a:0xeafaff);
    /* The bottom hint used to overlap the 52px return button. The large
     * labelled button already makes returning possible without Escape. */
#if NOVA_NATIVE_R81 && NOVA_L32_DM
    if(app==APP_SETTINGS&&nova_r81_update_ui.visible)nova_l32_dm_chrome(f);
    else if(app==APP_SETTINGS)nova_l32_chrome(f,"Paramètres","Retour au bureau");
    else if(app==APP_ACCESS)nova_l32_chrome(f,"Accessibilité","Retour au bureau");
    if(app==APP_SETTINGS||app==APP_ACCESS){cursor(f,m);return;} /* L32 : contraste gere dans le dessin */
#endif
    nova_window_contrast(f,app);cursor(f,m);
}

/* L34 : marche/arret. Icone d'alimentation du bureau (en bas a gauche) ->
 * fenetre Eteindre / Redemarrer / Annuler. Utilise ResetSystem de l'UEFI
 * (services d'execution, toujours disponibles apres la sortie du firmware).
 * Rien n'est ecrit sur les disques. */
static const uint8_t *nova_l34_runtime;
void nova_kernel_set_runtime(void *rt){nova_l34_runtime=(const uint8_t *)rt;}
static int nova_l34_power_open,nova_l34_power_msg;
typedef EFI_STATUS (*NOVA_L34_RESET)(uint32_t,EFI_STATUS,EFI_UINTN,void *);
static NOVA_UI_RECT nova_l34_card(const NOVA_FRAMEBUFFER *f){int w=460,h=250;NOVA_UI_RECT r={((int)f->width-w)/2,((int)f->height-h)/2,w,h};return r;}
static NOVA_UI_RECT nova_l34_btn(const NOVA_FRAMEBUFFER *f,int i){
    NOVA_UI_RECT c=nova_l34_card(f);int bw=(c.w-48-24)/3;NOVA_UI_RECT r={c.x+24+i*(bw+12),c.y+c.h-24-46,bw,46};return r;
}
static int nova_l34_power_icon_hit(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y;if(!nova_ui_canvas_point(f->width,f->height,mx,my,&x,&y))return 0;
    return flow_mode==FLOW_HOME&&x>=102&&x<=144&&y>=490&&y<=534;
}
static void nova_l34_power_glyph(const NOVA_FRAMEBUFFER *f,int cx,int cy,uint32_t c,uint32_t bg){
    nova_aa_ring(f,(float)cx,(float)cy,15,3.2f,c,bg);
    fill(f,cx-6,cy-19,13,12,bg);
    nova_aa_line(f,(float)cx,(float)cy-19,(float)cx,(float)cy-3,3.2f,c,bg);
}
static void nova_l34_power_draw(const NOVA_FRAMEBUFFER *f){
    if(!nova_l34_power_open)return;
    volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)f->address;
    for(uint32_t y=0;y<f->height;y++)for(uint32_t x=0;x<f->width;x++){uint64_t i=(uint64_t)y*f->stride+x;p[i]=(p[i]>>1)&0x7f7f7f7fu;}
    NOVA_UI_RECT c=nova_l34_card(f);uint32_t bg=0x0b1220;
    nova_aa_round(f,c.x,c.y,c.w,c.h,18,0xffffff,bg);
    nova_aa_disk(f,(float)(c.x+c.w/2),(float)(c.y+46),26,0xfce8e6,0xffffff);
    nova_l34_power_glyph(f,c.x+c.w/2,c.y+48,0xd93025,0xfce8e6);
    nova_nf_center(f,c.x,c.y+82,c.w,30,"Éteindre l'ordinateur ?",21,1,0x202124,0xffffff);
    const char *msg=nova_l34_power_msg==2?"L'arrêt automatique n'a pas marché : appuyez sur le bouton du PC.":
        nova_l34_power_msg==3?"Le redémarrage n'a pas marché : appuyez sur le bouton du PC.":
        "Rien n'est enregistré sur le disque : vous pouvez éteindre sans crainte.";
    nova_nf_center(f,c.x+16,c.y+116,c.w-32,24,msg,13,0,nova_l34_power_msg?0xd93025:0x5f6368,0xffffff);
    static const char *lab[3]={"Éteindre","Redémarrer","Annuler"};
    for(int i=0;i<3;i++){NOVA_UI_RECT r=nova_l34_btn(f,i);
        if(i==0){nova_aa_round(f,r.x,r.y,r.w,r.h,r.h/2,0xd93025,0xffffff);nova_nf_center(f,r.x,r.y,r.w,r.h,lab[i],15,1,0xffffff,0xd93025);}
        else{nova_aa_frame(f,r.x,r.y,r.w,r.h,r.h/2,1,0xdadce0,0xffffff,0xffffff);nova_nf_center(f,r.x,r.y,r.w,r.h,lab[i],15,1,i==1?0x1a73e8:0x3c4043,0xffffff);}
    }
}
static uint32_t nova_l34_pci_read(uint32_t bus,uint32_t dev,uint32_t fn,uint32_t off){
    uint32_t addr=0x80000000u|(bus<<16)|(dev<<11)|(fn<<8)|(off&0xfcu),v;
    __asm__ __volatile__("outl %0,%1"::"a"(addr),"Nd"((uint16_t)0xcf8));
    __asm__ __volatile__("inl %1,%0":"=a"(v):"Nd"((uint16_t)0xcfc));return v;
}
static void (*nova_rap_hook)(void); /* ecriture du rapport avant l'arret, si disponible */
static void nova_l34_power_do(const NOVA_FRAMEBUFFER *f,int restart){
    fill(f,0,0,(int)f->width,(int)f->height,0x0b1220);
    nova_nf_center(f,0,(int)f->height/2-30,(int)f->width,60,restart?"Redémarrage de NOVA...":"Arrêt de NOVA...",25,1,0xffffff,0x0b1220);
    if(nova_rap_hook)nova_rap_hook(); /* L42 : rapport a jour sur la cle avant de couper */
    for(volatile uint32_t d=0;d<60000000u;d++){}
    /* L36 : le materiel d'abord. Sur le portable Dell, l'appel UEFI ResetSystem
     * plantait (saut a l'adresse FFFF...) : il ne sert plus qu'en dernier recours. */
    if(restart){ /* registre de remise a zero du chipset, puis controleur clavier */
        __asm__ __volatile__("outb %0,%1"::"a"((uint8_t)0x02),"Nd"((uint16_t)0xcf9));
        for(volatile uint32_t d=0;d<1000000u;d++){}
        __asm__ __volatile__("outb %0,%1"::"a"((uint8_t)0x06),"Nd"((uint16_t)0xcf9));
        for(volatile uint32_t d=0;d<30000000u;d++){}
        __asm__ __volatile__("outb %0,%1"::"a"((uint8_t)0x0e),"Nd"((uint16_t)0xcf9));
        for(volatile uint32_t d=0;d<30000000u;d++){}
        __asm__ __volatile__("outb %0,%1"::"a"((uint8_t)0xfe),"Nd"((uint16_t)0x64));
        for(volatile uint32_t d=0;d<30000000u;d++){}
    }else{ /* arret ACPI S5 par le chipset Intel (PCH/ICH, LPC en 0:31.0) */
        uint32_t id=nova_l34_pci_read(0,31,0,0);
        if((id&0xffffu)==0x8086u){
            uint16_t pmb=(uint16_t)(nova_l34_pci_read(0,31,0,0x40)&0xff80u);
            if(pmb){uint16_t port=(uint16_t)(pmb+4u);uint32_t v;
                __asm__ __volatile__("inl %1,%0":"=a"(v):"Nd"(port));
                v=(v&~(7u<<10))|(7u<<10);
                __asm__ __volatile__("outl %0,%1"::"a"(v),"Nd"(port));
                v|=1u<<13;
                __asm__ __volatile__("outl %0,%1"::"a"(v),"Nd"(port));
                for(volatile uint32_t d=0;d<60000000u;d++){}
            }
        }
    }
    /* Dernier recours : service UEFI (en-tete "RUNTSERV" et adresse verifies). */
    if(nova_l34_runtime&&*(const uint64_t *)nova_l34_runtime==0x56524553544e5552ULL){
        NOVA_L34_RESET fn=*(NOVA_L34_RESET const *)(nova_l34_runtime+104);
        uint64_t a=(uint64_t)(uintptr_t)fn;
        if(fn&&a<0x0000800000000000ULL&&a>=0x1000u)fn(restart?0u:2u,0,0,0);
    }
    nova_l34_power_msg=restart?3:2;
}
/* 0 = pas pour nous ; 1 = consomme, redessiner ; 2 = consomme sans redessin. */
static int nova_l34_power_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my,int pressed){
    if(!nova_l34_power_open){
        if(pressed&&nova_l34_power_icon_hit(f,mx,my)){nova_l34_power_open=1;nova_l34_power_msg=0;return 1;}
        return 0;
    }
    if(!pressed)return 2;
    for(int i=0;i<3;i++)if(nova_ui_contains(nova_l34_btn(f,i),mx,my)){
        if(i==2)nova_l34_power_open=0;else nova_l34_power_do(f,i==1);return 1;}
    if(!nova_ui_contains(nova_l34_card(f),mx,my))nova_l34_power_open=0;
    return 1;
}
static void desktop(const NOVA_FRAMEBUFFER *f,int selected,const NOVA_MOUSE *m,int gaze,int notice,int mode,int origin){
    if(!render_begin(f))return;
    /* Returning from an app must use the pointer's current position even if
     * it stops moving after close. Explicit keyboard focus remains primary. */
    if(flow_mode==FLOW_HOME&&dock_keyboard_focus<0)(void)dock_set_hover(f,m->x,m->y);
    if(flow_mode==FLOW_HOME&&flow_home_focus<0)flow_home_hover=flow_mouse_choice(f,m->x,m->y);
    NOVA_MOUSE hidden=*m;hidden.x=-100;hidden.y=-100;
    if(flow_mode==FLOW_TOOLS)compose_desktop(&render_surface,selected,&hidden,gaze,notice,mode,origin);
    else compose_flow(&render_surface,flow_mode==FLOW_HOME?flow_selected:flow_detail_selected,flow_mode,flow_last_goal,mode,origin);
    if(nova_input_usb_only&&(nova_usb_controller.status||!nova_usb_controller.keyboard_count||!nova_usb_controller.mouse_count)){
        fill(&render_surface,152,50,(int)f->width-168,24,0x301629);
        fit_text(&render_surface,160,57,(int)f->width-184,nova_usb_status_text(),1,0xffcf7a);
    }
    nova_l34_power_draw(&render_surface);
    render_present(f,m);
}
static void window(const NOVA_FRAMEBUFFER *f,int app,const NOVA_MOUSE *m,int mode,int origin){
    if(!render_begin(f))return;NOVA_MOUSE hidden=*m;hidden.x=-100;hidden.y=-100;
    compose_window(&render_surface,app,&hidden,mode,origin);render_present(f,m);
}
static int nova_clock_render_tick(const NOVA_FRAMEBUFFER *f,int app,int selected,const NOVA_MOUSE *mouse,int gaze,int notice,int mode,int origin,uint64_t now){
    if(!nova_clock_poll_at(now,nova_clock_ticks_per_ms))return 0;
    if(app<0)desktop(f,selected,mouse,gaze,notice,mode,origin);else window(f,app,mouse,mode,origin);
    return 1;
}

static uint8_t in8(uint16_t port){uint8_t v;__asm__ __volatile__("inb %1,%0":"=a"(v):"Nd"(port));return v;}
static void out8(uint16_t port,uint8_t v){__asm__ __volatile__("outb %0,%1"::"a"(v),"Nd"(port));}
static int wait_write(void){for(uint32_t i=0;i<1000000u;i++){if(!(in8(0x64)&2u))return 1;__asm__ __volatile__("pause");}return 0;}
static int wait_read(void){for(uint32_t i=0;i<1000000u;i++){if(in8(0x64)&1u)return 1;__asm__ __volatile__("pause");}return 0;}
static int cmd(uint8_t v){if(!wait_write())return 0;out8(0x64,v);return 1;}
static int data(uint8_t v){if(!wait_write())return 0;out8(0x60,v);return 1;}
#include "nova_wifi_host_io_l11.h"
static void clear_pending(void){for(int i=0;i<64;i++){if(in8(0x64)&1u)(void)in8(0x60);else break;}}
static int mouse_send(uint8_t v){for(int attempt=0;attempt<3;attempt++){if(!cmd(0xD4)||!data(v))return 0;for(int i=0;i<16;i++){if(!wait_read())break;uint8_t st=in8(0x64),r=in8(0x60);if(!(st&0x20u))continue;if(r==0xFA)return 1;if(r==0xFE)break;}}return 0;}
static int init_ps2(void){if(!cmd(0xAD))return 1;clear_pending();if(!cmd(0x20)||!wait_read())return 2;uint8_t cfg=in8(0x60);cfg=(uint8_t)((cfg|0x40u)&~0x13u);if(!cmd(0x60)||!data(cfg))return 3;if(!cmd(0xAE))return 4;return 0;}
static int init_mouse(void){if(!cmd(0xA8))return 1;if(!mouse_send(0xF6))return 2;if(!mouse_send(0xF4))return 3;return 0;}
static void mouse_reset(NOVA_MOUSE *m,int w,int h){m->x=w/2;m->y=h/2;m->w=w;m->h=h;m->buttons=0;m->left_pressed=0;m->right_pressed=0;m->packet_index=0;m->packet[0]=m->packet[1]=m->packet[2]=0;}
static int mouse_feed(NOVA_MOUSE *m,uint8_t v){
    m->left_pressed=0;m->right_pressed=0;if(m->packet_index==0 && !(v&8u))return 0;m->packet[m->packet_index++]=v;if(m->packet_index<3)return 0;m->packet_index=0;
    uint8_t b0=m->packet[0];if(b0&0xC0u)return 1;int dx=(b0&0x10u)?(int)m->packet[1]-256:(int)m->packet[1];int dy=(b0&0x20u)?(int)m->packet[2]-256:(int)m->packet[2];
    int old=m->buttons,now=b0&7u;m->buttons=now;m->left_pressed=(!(old&1)&&(now&1));m->right_pressed=(!(old&2)&&(now&2));m->x+=dx;m->y-=dy;
    if(m->x<0)m->x=0;if(m->y<0)m->y=0;if(m->x>=m->w)m->x=m->w-1;if(m->y>=m->h)m->y=m->h-1;return 1;
}
static int tile_at(const NOVA_FRAMEBUFFER *f,int mx,int my){for(int i=0;i<NOVA_APP_COUNT;i++){int x,y,w,h;desktop_tile_rect(f,i,&x,&y,&w,&h);if(mx>=x&&mx<x+w&&my>=y&&my<y+h)return i;}return -1;}
static int close_at(const NOVA_FRAMEBUFFER *f,int mx,int my){int x,y,w,h;window_rect(f,&x,&y,&w,&h);int top=mx>=x+w-48&&mx<x+w-14&&my>=y+7&&my<y+39;int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);int button=mx>=bx&&mx<bx+bw&&my>=by&&my<by+bh;return top||button;}
static int settings_mode_at(const NOVA_FRAMEBUFFER *f,int mx,int my){for(int i=0;i<3;i++){int x,y,w,h;settings_buttons(f,i,&x,&y,&w,&h);if(mx>=x&&mx<x+w&&my>=y&&my<y+h)return i;}return -1;}


#define COM1 0x3F8u
#include "nova_io.h"
static int serial_ready=0;
static void serial_init(void){
    out8(COM1+1u,0x00u);out8(COM1+3u,0x80u);out8(COM1+0u,0x01u);out8(COM1+1u,0x00u);
    out8(COM1+3u,0x03u);out8(COM1+2u,0xC7u);out8(COM1+4u,0x0Bu);serial_ready=1;
}
/* Closed, transmit-only guest diagnostics, never a host service protocol.
 * Enabled only by the real boot entry. Absence of COM1 drops a record after
 * a fixed bound; filenames, contents, URLs and credentials are never passed. */
/* L22 : copie des derniers messages de diagnostic pour l'ecran photographiable. */
#ifndef NOVA_MATERIEL_DIAG_L22
#define NOVA_MATERIEL_DIAG_L22 0
#endif
/* L23 : en mode PS/2, demarre AUSSI le pilote USB xHCI (souris et clavier USB
 * sur vrai PC). PS/2 reste actif : clavier et pave tactile internes des portables. */
#ifndef NOVA_USB_HYBRIDE_L23
#define NOVA_USB_HYBRIDE_L23 1
#endif
static int nova_l23_usb_hybrid,nova_l23_usb_seen;
/* L30 : ENTREES SUR VRAI PC. Si un controleur PS/2 repond (vrai port PS/2 OU
 * emulation USB->PS/2 du BIOS), NOVA ne prend PAS le controleur USB tout de
 * suite : prendre l'USB couperait l'emulation du BIOS (clavier et souris USB
 * morts si notre pilote USB ne reconnait pas encore ce PC). Le pilote USB
 * natif ne demarre que si AUCUNE activite PS/2 n'arrive en 20 s. */
#ifndef NOVA_L30_INPUT_AUTO
#define NOVA_L30_INPUT_AUTO 1
#endif
static int nova_l30_usb_deferred,nova_l30_ps2_activity;static uint64_t nova_l30_t0;
/* L37 : sur la tour, l'emulation PS/2 du BIOS renvoie quelques octets
 * "techniques" (accuses 0xFA, 0xAA...) sans jamais transmettre les vraies
 * touches apres le demarrage de NOVA. L30 prenait ces octets pour un clavier
 * actif et ne lancait jamais le pilote USB. Desormais seules de vraies donnees
 * (au moins 4 octets utiles) comptent comme clavier/souris PS/2 actif. */
static unsigned nova_l37_ps2_real;
static void nova_l37_ps2_seen(uint8_t b){
    if(b==0xfau||b==0xaau||b==0xfeu||b==0xeeu||b==0x00u||b==0xffu||b==0xfcu||b==0xfdu)return;
    if(++nova_l37_ps2_real>=4u&&!nova_l30_ps2_activity){nova_l30_ps2_activity=1;nova_l30_usb_deferred=0;}
}
static char nova_l22_log[24][64];
static unsigned nova_l22_log_count;
/* L42 : journal long (pour le rapport ecrit sur la cle), en plus des 24 lignes de l'ecran. */
#define NOVA_RAP_LOG_LINES 400u
static char nova_rap_log[NOVA_RAP_LOG_LINES][72];
static unsigned nova_rap_log_count;
static void nova_diag_emit(const char *line){
    if(!nova_diag_enabled)return;
    {char *d=nova_rap_log[nova_rap_log_count%NOVA_RAP_LOG_LINES];unsigned i=0;
     while(line[i]&&i<71u){d[i]=line[i];i++;}d[i]=0;nova_rap_log_count++;}
    {char *d=nova_l22_log[nova_l22_log_count%24u];unsigned i=0;
     while(line[i]&&i<63u){char c=line[i];d[i]=(c>='a'&&c<='z')?(char)(c-32):c;i++;}
     d[i]=0;nova_l22_log_count++;}
    for(size_t i=0;i<96u;i++){
        char c=line[i]?line[i]:'\n';unsigned spin=0;
        while(spin<10000u&&!(in8(0x3fdu)&0x20u))spin++;
        if(spin==10000u)return;out8(0x3f8u,(uint8_t)c);if(!line[i])return;
    }
}
static void nova_diag_files(void){
    if(!nova_is_autonomous||!nova_diag_enabled)return;
    char line[96];copy_text(line,sizeof(line),"NOVA5|FILES|");int p=12;
    append_uint(line,&p,(uint32_t)files_state.kind);line[p++]='|';
    append_uint(line,&p,(uint32_t)files_state.offset);line[p++]='|';
    append_uint(line,&p,(uint32_t)files_state.total);line[p]=0;nova_diag_emit(line);
}

static int serial_tx_dirty,serial_tx_failed;
static void serial_putc(char c){
    if(!serial_ready){serial_tx_failed=serial_tx_dirty=1;nova_transport_fail();return;}
    if(!nova_transport_state.active)nova_transport_open(12000u,nova_clock_ticks_per_ms);
    while(nova_transport_poll((NOVA_TRANSPORT_LINE *)0)){
        if(in8(COM1+5u)&0x20u){out8(COM1,(uint8_t)c);return;}
        __asm__ __volatile__("pause");
    }
    serial_tx_failed=serial_tx_dirty=1;
}
static void serial_send(const char *s){
    if(nova_is_autonomous){
#if NOVA_WEB_FAKE_TEST
        if(nova_web_fake_active()&&nova_fake_web.publishing&&s&&starts_with(s,"WEB2_ACK|"))
            if(!nova_fake_web_send(nova_fake_web.id,s))serial_tx_failed=1;
#endif
        return;
    }
    int sync=starts_with(s?s:"","SYNC|");
    int ack=starts_with(s?s:"","DOC1_ACK|")||starts_with(s?s:"","IMG1_ACK|")||starts_with(s?s:"","WEB2_ACK|");
    /* Barrier and write-only ACK have their own small fixed budgets. */
    if(sync)nova_transport_begin(3000u);else if(ack)nova_transport_begin(1000u);
    nova_transport_open(12000u,nova_clock_ticks_per_ms);serial_tx_failed=0;
    if(serial_tx_dirty){
        if(!sync){serial_tx_failed=1;nova_transport_fail();return;}
        /* A timed-out prefix must never be completed as a valid host command.
         * The bridge rejects NUL/control bytes before decoding/dispatch. */
        serial_putc('\0');if(serial_tx_failed)return;
        serial_putc('\n');if(serial_tx_failed)return;
        serial_tx_dirty=0;
    }
    for(int i=0;s&&s[i];i++){serial_putc(s[i]);if(serial_tx_failed)return;}
    serial_putc('\n');
}
static int serial_readline(char *buf,int cap,uint32_t spins){
    if(nova_is_autonomous)return 0;
    int p=0;if(cap<=1)return 0;
    if(!nova_transport_state.active)nova_transport_open(12000u,nova_clock_ticks_per_ms);
    NOVA_TRANSPORT_LINE line=nova_transport_line_begin(spins);
    while(nova_transport_poll(&line)){
        if(in8(COM1+5u)&1u){char c=(char)in8(COM1);if(c=='\r')continue;
            if(c=='\n'){buf[p]=0;return p>0;}
            if(p<cap-1&&c>=32&&c<127)buf[p++]=c;
        }else __asm__ __volatile__("pause");
    }
    buf[p]=0;return 0;
}
/* Exact frames reject controls and overlong lines, draining their tails only
 * within the same transaction deadline. The next valid line stays aligned. */
static int serial_readline_exact(char *buf,int cap,uint32_t spins){
    if(nova_is_autonomous){
#if NOVA_WEB_FAKE_TEST
        if(nova_web_fake_active()&&nova_fake_web.publishing&&nova_fake_web.cursor<nova_fake_web.count){
            const char *line=nova_fake_web.lines[nova_fake_web.cursor++];int n=0;
            while(line[n])n++;if(n>=cap)return -1;copy_text(buf,cap,line);return n>0;
        }
#endif
        return 0;
    }
    int p=0,invalid=0,cr=0;if(cap<=1)return -1;
    if(!nova_transport_state.active)nova_transport_open(12000u,nova_clock_ticks_per_ms);
    NOVA_TRANSPORT_LINE line=nova_transport_line_begin(spins);
    while(nova_transport_poll(&line)){
        if(in8(COM1+5u)&1u){
            uint8_t c=in8(COM1);
            if(c=='\n'){buf[p]=0;return invalid?-1:(p>0);}
            if(c=='\r'){if(cr)invalid=1;cr=1;continue;}
            if(cr){invalid=1;cr=0;}
            if(c<32||c>126){invalid=1;continue;}
            if(p<cap-1)buf[p++]=(char)c;else invalid=1;
        }else __asm__ __volatile__("pause");
    }
    buf[p]=0;return 0;
}
/* Shared across Web and Network and never reset with UI state. Each barrier
 * has a fresh identity: late ACKs from timed-out barriers cannot satisfy it. */
static uint32_t bridge_sync_nonce;
static int bridge_sync(void){
#if NOVA_WEB_FAKE_TEST
    if(nova_is_autonomous&&nova_web_fake_active()&&nova_fake_web.publishing)return 1;
#endif
    if(nova_is_autonomous&&!nova_web_fake_active())return 0;
    char command[32],expected[32],line[512];int p=5;
    /* Never reuse an identity in this boot, even after uint32 exhaustion. */
    if(bridge_sync_nonce==UINT32_MAX)return 0;
    uint32_t nonce=++bridge_sync_nonce;
    copy_text(command,sizeof(command),"SYNC|");append_uint(command,&p,nonce);command[p]=0;
    copy_text(expected,sizeof(expected),"SYNCED|");p=7;append_uint(expected,&p,nonce);expected[p]=0;
    nova_transport_begin(3000u);serial_send(command);
    for(int guard=0;guard<4096;guard++){
        int result=serial_readline_exact(line,sizeof(line),60000000u);
        if(!result)return 0;if(result<0)continue;
        int i=0;while(line[i]&&line[i]==expected[i])i++;
        if(!line[i]&&!expected[i])return 1;
    }
    return 0;
}
#include "nova_documents.h"
#include "nova_photos.h"
#include "nova_config.h"
static int bridge_ping(void){
    char line[96];if(!bridge_sync())return 0;
    serial_send("PING");return serial_readline(line,(int)sizeof(line),12000000u)&&starts_with(line,"OK|NOVA-BRIDGE|");
}

static int decimal_field(const char *s){
    uint32_t value=0;int digits=0;
    while(*s>='0'&&*s<='9'){
        if(value>214748364u||(value==214748364u&&*s>'7'))return -1;
        value=value*10u+(uint32_t)(*s-'0');s++;digits++;
    }
    return digits&&(s[0]==0||s[0]=='|')?(int)value:-1;
}
static void network_password_clear(void){for(int i=0;i<65;i++)net_state.password[i]=0;net_state.password_len=0;}
static void clear_net(void){
    net_state.loaded=0;net_state.online=0;net_state.count=0;net_state.selected=0;net_state.total=0;net_state.page_offset=0;
    net_state.current[0]=0;net_state.adapter[0]=0;net_state.adapter_state[0]=0;net_state.scan_status[0]=0;net_state.message[0]=0;
    net_state.password_mode=0;net_state.password_masked=1;network_password_clear();
    for(int i=0;i<NOVA_WIFI_PAGE_SIZE;i++){net_state.ssids[i][0]=0;net_state.ssid_adapters[i][0]=0;net_state.known[i]=0;net_state.ids[i]=-1;net_state.signals[i]=0;}
}
static int network_fetch_page(int offset,int refresh){
    char command[80],line[384];int pos=0;
    copy_text(command,80,"WIFI_LIST|");pos=10;append_uint(command,&pos,(uint32_t)offset);command[pos++]='|';append_uint(command,&pos,NOVA_WIFI_PAGE_SIZE);
    if(refresh){copy_text(command+pos,80-pos,"|REFRESH");}else command[pos]=0;
    serial_send(command);
    net_state.loaded=0;net_state.count=0;net_state.selected=0;
    if(!serial_readline(line,(int)sizeof(line),120000000u)||!starts_with(line,"WIFIBEGIN|")){
        net_state.total=0;copy_text(net_state.message,241,"LISTE WIFI INDISPONIBLE - ACTUALISEZ POUR REESSAYER");return 0;
    }
    int total=decimal_field(after_pipe(line,1)),page=decimal_field(after_pipe(line,2)),expected=decimal_field(after_pipe(line,3));
    if(total<0||page<0||page>total||expected<0||expected>NOVA_WIFI_PAGE_SIZE||expected>total-page){
        net_state.total=0;copy_text(net_state.message,241,"REPONSE LISTE WIFI INVALIDE - ACTUALISEZ");return 0;
    }
    int ended=0;
    for(int guard=0;guard<256;guard++){
        if(!serial_readline(line,(int)sizeof(line),60000000u))break;
        if(starts_with(line,"WIFIEND")){ended=1;break;}
        if(starts_with(line,"WIFISTATUS|")){field_copy(net_state.scan_status,81,after_pipe(line,1));continue;}
        if(starts_with(line,"ADAPTER|"))continue;
        if(starts_with(line,"SSID|")){
            int i=net_state.count,id=decimal_field(after_pipe(line,1));
            if(i>=expected||id!=page+i)break;
            field_copy(net_state.ssids[i],65,after_pipe(line,2));
            field_copy(net_state.ssid_adapters[i],97,after_pipe(line,5));
            net_state.known[i]=starts_with(after_pipe(line,4),"CONNU");net_state.ids[i]=id;
            int signal=decimal_field(after_pipe(line,3));net_state.signals[i]=signal>=0&&signal<=100?signal:0;
            net_state.count++;
        }
    }
    if(!ended||net_state.count!=expected){
        net_state.count=0;net_state.total=0;copy_text(net_state.message,241,"LISTE WIFI INCOMPLETE - ACTUALISEZ POUR REESSAYER");return 0;
    }
    net_state.total=total;net_state.page_offset=page;net_state.loaded=1;
    if(total==0){
        if(starts_with(net_state.scan_status,"LOCALISATION_WINDOWS_REQUISE"))copy_text(net_state.message,241,"WINDOWS : AUTORISER LA LOCALISATION POUR LISTER LES RESEAUX");
        else copy_text(net_state.message,241,"AUCUN RESEAU DETECTE. VERIFIEZ LE WIFI WINDOWS, PUIS ACTUALISEZ.");
    }else copy_text(net_state.message,241,"UN CLIC SELECTIONNE LE RESEAU. CONNECTER UTILISE SON PROFIL ; SAISIR LA CLE OUVRE LA SAISIE.");
    return 1;
}
static void network_refresh(void){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){nova_wifi_host_request();return;}
#endif
    clear_net();char line[384];
    if(!bridge_ping()){copy_text(net_state.message,241,"PONT HOTE INDISPONIBLE - REESSAYEZ ACTUALISER");return;}
    serial_send("NET_STATUS");
    if(serial_readline(line,(int)sizeof(line),50000000u)&&starts_with(line,"NET|")){
        net_state.online=starts_with(after_pipe(line,1),"ONLINE|");
        field_copy(net_state.current,65,after_pipe(line,2));field_copy(net_state.adapter,97,after_pipe(line,3));
        field_copy(net_state.adapter_state,33,after_pipe(line,4));field_copy(net_state.scan_status,81,after_pipe(line,5));
    }
    (void)network_fetch_page(0,1);
}
static void network_begin_password(void){
    if(!network_has_selection())return;
    network_password_clear();net_state.password_mode=1;net_state.password_masked=1;
    copy_text(net_state.message,241,"CLE MASQUEE. AFFICHER RESTE VOLONTAIRE. CAPTURES AUTOMATIQUES DESACTIVEES DANS R3.");
}
static void network_leave_password(void){network_password_clear();net_state.password_mode=0;net_state.password_masked=1;}
static int network_connection_result(const char *reply){
    int ok=starts_with(after_pipe(reply,1),"OK|");
    field_copy(net_state.message,241,after_pipe(reply,2));
    if(ok){
        network_leave_password();net_state.known[net_state.selected]=1;
        copy_text(net_state.current,65,net_state.ssids[net_state.selected]);copy_text(net_state.adapter,97,net_state.ssid_adapters[net_state.selected]);
        copy_text(net_state.adapter_state,33,"CONNECTE");
    }
    return ok;
}
static void network_connect_selected(void){
    if(!network_has_selection()){copy_text(net_state.message,241,"SELECTIONNEZ UN RESEAU");return;}
    char command[64],reply[384];copy_text(command,64,"WIFI_CONNECT_ID|");int pos=16;append_uint(command,&pos,(uint32_t)net_state.ids[net_state.selected]);command[pos]=0;
    serial_send(command);
    if(serial_readline(reply,(int)sizeof(reply),260000000u)&&starts_with(reply,"WIFICONNECT|")){
        if(!network_connection_result(reply)&&starts_with(after_pipe(reply,2),"MOT_DE_PASSE_REQUIS"))network_begin_password();
    }else copy_text(net_state.message,241,"REPONSE CONNEXION ABSENTE. LE RESEAU RESTE SELECTIONNE ; REESSAYEZ CONNECTER.");
}
static char hex_digit(uint8_t value){return (char)(value<10u?(uint8_t)'0'+value:(uint8_t)'A'+value-10u);}
static void network_connect_password(void){
    if(!network_has_selection()){copy_text(net_state.message,241,"SELECTIONNEZ UN RESEAU");return;}
    if(net_state.password_len<8){copy_text(net_state.message,241,"CLE TROP COURTE : 8 CARACTERES MINIMUM. VOTRE SAISIE EST CONSERVEE.");return;}
    char command[192],reply[384];copy_text(command,192,"WIFI_CONNECT_NEW_ID|");int pos=20;
    append_uint(command,&pos,(uint32_t)net_state.ids[net_state.selected]);command[pos++]='|';
    for(int i=0;i<net_state.password_len&&i<64;i++){uint8_t c=(uint8_t)net_state.password[i];command[pos++]=hex_digit(c>>4);command[pos++]=hex_digit(c&15u);}command[pos]=0;
    serial_send(command);
    if(serial_readline(reply,(int)sizeof(reply),260000000u)&&starts_with(reply,"WIFICONNECT|"))(void)network_connection_result(reply);
    else copy_text(net_state.message,241,"REPONSE CONNEXION ABSENTE. VOTRE CLE EST CONSERVEE ; REESSAYEZ CONNECTER.");
}
static int network_key_action(int action,char typed,int backspace,int escape){
    if(escape)return net_state.password_mode?NET_ACT_BACK:NET_ACT_LEAVE;
    if(net_state.password_mode){
        if(backspace){if(net_state.password_len){net_state.password[--net_state.password_len]=0;net_state.message[0]=0;return NET_ACT_NONE;}return NET_ACT_BACK;}
        if(action==5)return NET_ACT_CONNECT;
        if(typed>=32&&typed<=126){
            if(net_state.password_len<64){net_state.password[net_state.password_len++]=typed;net_state.password[net_state.password_len]=0;net_state.message[0]=0;}
            else copy_text(net_state.message,241,"LIMITE : 63 CARACTERES ASCII, OU 64 CHIFFRES HEXADECIMAUX POUR UNE CLE WPA/WPA2.");
        }
        return NET_ACT_NONE;
    }
    if(action==1)return NET_ACT_UP;if(action==2)return NET_ACT_DOWN;
    if(action==3)return NET_ACT_PREVIOUS;if(action==4)return NET_ACT_NEXT;
    if(action==5)return NET_ACT_CONNECT;
    if(backspace)return NET_ACT_LEAVE;
    if(typed=='s'||typed=='S')return NET_ACT_KEY;
    if(typed=='r'||typed=='R')return NET_ACT_REFRESH;
    return NET_ACT_NONE;
}
static int network_key_event(NOVA_NAVIGATION_KEYS *keys,int action,char typed,int backspace,int escape,int release){
    if(release){if(backspace)keys->backspace_down=0;return NET_ACT_NONE;}
    if(backspace){
        int first_press=!keys->backspace_down;keys->backspace_down=1;
        /* Repeated deletion may empty the field, but leaving a screen requires
           a fresh key press. One held key cannot also leave the list. */
        if(!first_press&&(!net_state.password_mode||net_state.password_len==0))return NET_ACT_NONE;
    }
    return network_key_action(action,typed,backspace,escape);
}
static int network_perform_action(int action){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous)return action==NET_ACT_LEAVE;
#endif
    if(action>=NET_ACT_ROW&&action<NET_ACT_ROW+net_state.count){net_state.selected=action-NET_ACT_ROW;net_state.message[0]=0;return 0;}
    if(action==NET_ACT_LEAVE){network_leave_password();return 1;}
    if(action==NET_ACT_BACK){network_leave_password();copy_text(net_state.message,241,"CHOISISSEZ UN RESEAU AVEC HAUT/BAS OU UN CLIC, PUIS CONNECTER OU SAISIR LA CLE.");return 0;}
    if(action==NET_ACT_MASK){net_state.password_masked=!net_state.password_masked;return 0;}
    if(action==NET_ACT_KEY){network_begin_password();return 0;}
    if(action==NET_ACT_CONNECT){if(net_state.password_mode)network_connect_password();else network_connect_selected();return 0;}
    if(action==NET_ACT_REFRESH){network_refresh();return 0;}
    if(action==NET_ACT_PREVIOUS&&net_state.page_offset>0){(void)network_fetch_page(net_state.page_offset-NOVA_WIFI_PAGE_SIZE,0);return 0;}
    if(action==NET_ACT_NEXT&&net_state.page_offset+net_state.count<net_state.total){(void)network_fetch_page(net_state.page_offset+NOVA_WIFI_PAGE_SIZE,0);return 0;}
    if(action==NET_ACT_UP){
        if(net_state.selected>0){net_state.selected--;net_state.message[0]=0;}
        else if(net_state.page_offset>0&&network_fetch_page(net_state.page_offset-NOVA_WIFI_PAGE_SIZE,0))net_state.selected=net_state.count-1;
    }
    if(action==NET_ACT_DOWN){
        if(net_state.selected+1<net_state.count){net_state.selected++;net_state.message[0]=0;}
        else if(net_state.page_offset+net_state.count<net_state.total)(void)network_fetch_page(net_state.page_offset+NOVA_WIFI_PAGE_SIZE,0);
    }
    return 0;
}
static int network_action_waits(int action){
    if(action==NET_ACT_CONNECT)return network_has_selection()&&(!net_state.password_mode||net_state.password_len>=8);
    if(action==NET_ACT_REFRESH)return 1;
    if(action==NET_ACT_PREVIOUS)return net_state.page_offset>0;
    if(action==NET_ACT_NEXT)return net_state.page_offset+net_state.count<net_state.total;
    if(action==NET_ACT_UP)return net_state.selected==0&&net_state.page_offset>0;
    if(action==NET_ACT_DOWN)return net_state.selected+1>=net_state.count&&net_state.page_offset+net_state.count<net_state.total;
    return 0;
}

static int web_equal(const char *a,const char *b){int i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
static int web_number(const char *s,int *value){
    uint32_t n=0;int i=0;if(s[0]<'0'||s[0]>'9')return 0;
    while(s[i]>='0'&&s[i]<='9'){uint32_t d=(uint32_t)(s[i++]-'0');if(n>(2147483647u-d)/10u)return 0;n=n*10u+d;}
    if(s[i]&&s[i]!='|')return 0;*value=(int)n;return 1;
}
static int web_field_count(const char *s){int n=1;for(int i=0;s[i];i++)if(s[i]=='|')n++;return n;}
static int web_string(char *dst,int cap,const char *s){
    int i=0;while(s[i]&&s[i]!='|'){if(i>=cap-1||s[i]<32||s[i]>126)return 0;i++;}
    field_copy(dst,cap,s);return 1;
}
static void web_reset(void){
    NOVA_WEB_STATE empty={0};web_state=empty;web_state.focus=1;
    copy_text(web_state.status,141,"Adresse ou recherche : saisie active.");
    web_find_reset();
}
static void web_start(void){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&!nova_web_fake_active()){nova_r7_web_start();return;}
#endif
    if(!web_state.loaded)web_reset();else web_state.focus=0;
    if(nova_web_fake_active())copy_text(web_state.status,141,"PONT WINDOWS : TEST FICTIF, AUCUN RESEAU. LECTEUR TEXTE LIMITE.");
}
static void web_error(const char *message){web_state.loading=0;copy_text(web_state.status,141,message);}
static int web_hex_value(char c);
static void web_request(const char *command,int required_id,int required_mode,int required_offset){
#if NOVA_WEB_FAKE_TEST
    if(nova_is_autonomous&&nova_web_fake_active()&&!nova_fake_web.publishing){
        if(nova_fake_web.pending){web_error("PONT FICTIF OCCUPE. ATTENDEZ LA REPONSE.");return;}
        if(nova_fake_web.next_id==UINT32_MAX){web_error("PONT FICTIF INDISPONIBLE.");return;}
        uint32_t id=++nova_fake_web.next_id;
        if(!nova_fake_web_send(id,command)){web_error("PONT FICTIF INDISPONIBLE. Page conservee.");return;}
        nova_fake_web.id=id;nova_fake_web.start=nova_fake_web.now;nova_fake_web.polls=0;
        nova_fake_web.required_id=required_id;nova_fake_web.required_mode=required_mode;nova_fake_web.required_offset=required_offset;
        nova_fake_web.pending=1;nova_fake_web.count=nova_fake_web.cursor=0;web_state.loading=1;
        copy_text(web_state.status,141,nova_com2_local_active()?"PONT LOCAL FICTIF : CHARGEMENT NON BLOQUANT.":"PONT WINDOWS FICTIF : CHARGEMENT NON BLOQUANT.");return;
    }
#endif
    char line[512];
    if(!bridge_sync()){web_error("PONT WEB INDISPONIBLE : synchronisation impossible. Reessayez ALLER.");return;}
    web_state.loading=1;serial_send(command);
    if(serial_readline_exact(line,sizeof(line),260000000u)<=0){web_error("AUCUNE REPONSE WEB. Page conservee. Verifiez le pont puis reessayez.");return;}
    if(starts_with(line,"WEB2ERROR|")){
        char message[97];field_copy(message,sizeof(message),after_pipe(line,2));web_error(message[0]?message:"ERREUR WEB DU PONT");return;
    }
    NOVA_WEB_STATE next=web_state;int valid=1,expected=0,seen=0,ended=0,metadata=0,uneditable=0;char mode[8];
    int fields=web_field_count(line);next.can_forward=0;
    if(!starts_with(line,"WEB2BEGIN|")||(fields!=9&&fields!=10))valid=0;
    if(valid){
        valid=web_number(after_pipe(line,1),&next.page_id)&&web_number(after_pipe(line,2),&next.http_status)&&
              web_number(after_pipe(line,3),&next.text_total)&&web_number(after_pipe(line,4),&next.links_total)&&
              web_number(after_pipe(line,5),&next.can_back)&&web_number(after_pipe(line,7),&next.offset)&&web_number(after_pipe(line,8),&expected);
        if(fields==10)valid=valid&&web_number(after_pipe(line,9),&next.can_forward);
    }
    field_copy(mode,sizeof(mode),after_pipe(line,6));next.mode=web_equal(mode,"LINKS")?1:0;
    if(!web_equal(mode,"TEXT")&&!web_equal(mode,"LINKS"))valid=0;
    int total=next.mode?next.links_total:next.text_total,limit=next.mode?4:8;
    if(next.page_id<1||next.http_status<100||next.http_status>599||next.can_back>1||next.can_forward>1||expected>limit||next.offset>total||expected>total-next.offset)valid=0;
    if(required_id>0&&(next.page_id!=required_id||next.mode!=required_mode||next.offset!=required_offset))valid=0;
    if(required_id==0&&next.mode)valid=0;
    if(required_id==-2&&(fields!=10||next.mode||next.page_id<=web_state.page_id))valid=0;
    next.count=0;
    for(int guard=0;guard<64;guard++){
        if(serial_readline_exact(line,sizeof(line),60000000u)<=0)break;
        if(web_equal(line,"WEB2END")){ended=1;break;}
        if(starts_with(line,"WEB2TITLE|")){
            if((metadata&1)||!web_string(next.title,sizeof(next.title),after_pipe(line,1))||web_field_count(line)!=2)valid=0;metadata|=1;
        }else if(starts_with(line,"WEB2URL|")){
            if((metadata&2)||!web_string(next.final_url,sizeof(next.final_url),after_pipe(line,1))||web_field_count(line)!=2)valid=0;metadata|=2;
        }else if(starts_with(line,"WEB2INFO|")){
            if((metadata&4)||!web_string(next.status,97,after_pipe(line,1))||web_field_count(line)!=2)valid=0;metadata|=4;
        }else if(starts_with(line,"WEB2ADDRESS|")){
            if((metadata&8)||web_field_count(line)!=2)valid=0;metadata|=8;
            const char *encoded=after_pipe(line,1);next.address_len=0;next.address[0]=0;
            if(web_equal(encoded,"-"))uneditable=1;
            else{
                for(int i=0;encoded[i];i+=2){
                    if(!encoded[i+1]||next.address_len>=192){valid=0;break;}
                    int hi=web_hex_value(encoded[i]),lo=web_hex_value(encoded[i+1]),c=hi*16+lo;
                    if(hi<0||lo<0||c<33||c>126){valid=0;break;}
                    next.address[next.address_len++]=(char)c;
                }
                next.address[next.address_len]=0;if(!next.address_len)valid=0;
            }
        }else if(starts_with(line,"WEB2TEXT|")){
            if(next.mode||seen>=8||web_field_count(line)!=2)valid=0;
            else if(!web_string(next.lines[seen],55,after_pipe(line,1)))valid=0;
            seen++;
        }else if(starts_with(line,"WEB2LINK|")){
            if(!next.mode||seen>=4||web_field_count(line)!=4)valid=0;
            else{
                if(!web_number(after_pipe(line,1),&next.link_ids[seen])||!web_string(next.labels[seen],65,after_pipe(line,2))||!web_string(next.domains[seen],49,after_pipe(line,3)))valid=0;
                for(int j=0;j<seen;j++)if(next.link_ids[j]==next.link_ids[seen])valid=0;
            }seen++;
        }else valid=0;
    }
    if(!ended){web_error("REPONSE WEB INCOMPLETE. Page conservee ; reessayez apres la fin du pont.");return;}
    if(!valid||seen!=expected||metadata!=(fields==10?15:7)){web_error("REPONSE WEB INVALIDE. La page precedente reste disponible.");return;}
    next.count=seen;next.loaded=1;next.loading=0;next.focus=0;next.selected=0;
    if(!next.status[0])copy_text(next.status,141,"Page chargee. TEXTE / LIENS pour lire et naviguer.");
    if(uneditable&&!starts_with(next.status,"RECHERCHE : "))copy_text(next.status,141,"URL NON EDITABLE (LONGUE OU NON ASCII). Lecture et liens disponibles ; saisissez une autre adresse pour ALLER.");
    web_state=next;
    /* Only a completely validated, locally committed page accepts navigation.
     * Write-only ACK: no response or read can consume the next UART frame. */
    char ack[32];int p=9;copy_text(ack,sizeof(ack),"WEB2_ACK|");
    append_uint(ack,&p,(uint32_t)web_state.page_id);ack[p]=0;serial_send(ack);
}
#if NOVA_WEB_FAKE_TEST
static int nova_fake_web_tick(uint64_t now){
    uint64_t old=nova_fake_web.now;nova_fake_web.now=now;
    if(!nova_web_fake_active()||!nova_fake_web.pending)return 0;
    if(now==old)nova_fake_web.polls++;else nova_fake_web.polls=0;
    if(now<old||now<nova_fake_web.start||now-nova_fake_web.start>=15000u||nova_fake_web.polls>1000000u){
        nova_fake_web_clear();web_error("PONT FICTIF : DELAI DEPASSE. Page conservee.");return 1;
    }
    char line[512]={0};uint32_t id=0;
    int result=nova_fake_web_read(&id,line,sizeof(line));
    if(result<0){nova_fake_web_clear();web_error("PONT FICTIF : LECTURE IMPOSSIBLE. Page conservee.");return 1;}
    if(!result||id!=nova_fake_web.id)return 0;
    int length=0;while(length<512&&line[length]){if(line[length]<32||line[length]>126)break;length++;}
    if(!length||length>=512||line[length]||nova_fake_web.count>=24){nova_fake_web_clear();web_error("PONT FICTIF : REPONSE INVALIDE. Page conservee.");return 1;}
    if(!nova_fake_web.count&&!starts_with(line,"WEB2BEGIN|")&&!starts_with(line,"WEB2ERROR|")){
        nova_fake_web_clear();web_error("PONT FICTIF : REPONSE INVALIDE. Page conservee.");return 1;
    }
    copy_text(nova_fake_web.lines[nova_fake_web.count++],512,line);
    if(!web_equal(line,"WEB2END")&&!starts_with(line,"WEB2ERROR|"))return 0;
    NOVA_WEB_STATE previous=web_state;
    int required=nova_fake_web.required_id,mode=nova_fake_web.required_mode,offset=nova_fake_web.required_offset;
    nova_fake_web.pending=0;nova_fake_web.publishing=1;nova_fake_web.cursor=0;serial_tx_failed=0;
    web_request("PUBLISH",required,mode,offset);
    if(serial_tx_failed){web_state=previous;web_error("PONT FICTIF : ACK IMPOSSIBLE. Page conservee.");}
    nova_fake_web_clear();return 1;
}
#if NOVA_COM2_TEST
/* Test-only in-memory adapter: only an explicit local fixture can be opened.
 * No hardware port implementation, real peer or public URL is included. */
static int nova_com2_web_send(uint32_t id,const char *command){
    if(!nova_com2_bound||!command)return 0;
    if(web_equal(command,"WEB2_GET|6E6F76612D6C6F63616C")){
        int queued=nova_serial_queue(&nova_com2_serial,id,"OPEN");
#if NOVA_COM2_DIAG_TEST
        if(queued)nova_diag_emit("NOVA6|COM2_OPEN_QUEUED");
#endif
        return queued;
    }
    /* Research-only fixture navigation: the host independently validates
     * numeric fields and serves only its fixed in-memory pages. */
    if(starts_with(command,"WEB2_PAGE|")||starts_with(command,"WEB2_OPEN|")||
       starts_with(command,"WEB2_BACK|")||starts_with(command,"WEB2_FORWARD|")){
        int n=0;const char *p=command+5;
        while(p[n]&&n<96){char c=p[n];if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||c=='|'))return 0;n++;}
        if(!n||n>=96||p[n])return 0;
        return nova_serial_queue(&nova_com2_serial,id,p);
    }
    if(starts_with(command,"WEB2_ACK|")){
        char line[32];copy_text(line,sizeof(line),"ACK|");int p=4,i=9;
        while(command[i]&&p<31)line[p++]=command[i++];line[p]=0;
        if(command[i])return 0;int queued=nova_serial_queue(&nova_com2_serial,id,line);
#if NOVA_COM2_DIAG_TEST
        if(queued)nova_diag_emit("NOVA6|COM2_ACK_QUEUED");
#endif
        return queued;
    }
    return 0;
}
static int nova_com2_web_read(uint32_t *id,char *out,int cap){
    if(!nova_com2_bound||!id||!out||cap<2)return -1;
    if(!nova_com2_line_ready)return 0;
    int n=0;while(n<513&&nova_com2_line[n])n++;
    if(n>=cap||n>=513)return -1;
    copy_text(out,cap,nova_com2_line);*id=nova_com2_line_id;
    volatile char *p=nova_com2_line;for(unsigned i=0;i<sizeof(nova_com2_line);i++)p[i]=0;
    nova_com2_line_ready=0;return 1;
}
static int nova_com2_test_bind(void *ctx,NOVA_PORT_READ read,NOVA_PORT_WRITE write,const char *session){
    nova_com2_bound=nova_com2_line_ready=0;nova_fake_web_clear();nova_fake_web_send=0;nova_fake_web_read=0;
    if(!nova_serial_init(&nova_com2_serial,session)||!nova_com2_uart_init(&nova_com2_uart,ctx,read,write))return 0;
    nova_com2_bound=1;nova_fake_web_send=nova_com2_web_send;nova_fake_web_read=nova_com2_web_read;return 1;
}
#if NOVA_COM2_X86_EXPERIMENTAL
/* Never called at boot: a future consented VM-only entry point must be reviewed.
 * COM2 ownership and the confidentiality of session data are not established. */
#ifndef NOVA_X86_IN
#define NOVA_X86_IN in8
#endif
#ifndef NOVA_X86_OUT
#define NOVA_X86_OUT out8
#endif
#include "nova_com2_x86.h"
static int __attribute__((used)) nova_com2_bind_x86(const char *session){
    return nova_com2_test_bind(0,nova_com2_x86_read,nova_com2_x86_write,session);
}
#if NOVA_COM2_QEMU_SYNTHETIC
/* Deliberately public marker, not a credential or peer authentication. */
#include "nova_qemu_guard.h"
#ifndef NOVA_SYNTHETIC_ALLOWED
#define NOVA_SYNTHETIC_ALLOWED() nova_is_qemu_tcg()
#endif
static int nova_com2_synthetic_start(void){
 if(!NOVA_SYNTHETIC_ALLOWED()){
#if NOVA_COM2_DIAG_TEST
  nova_diag_emit("NOVA6|COM2_GUARD_FAIL");
#endif
  nova_com2_bound=nova_com2_line_ready=0;nova_fake_web_clear();nova_fake_web_send=0;nova_fake_web_read=0;return 0;
 }
#if NOVA_COM2_DIAG_TEST
 nova_diag_emit("NOVA6|COM2_GUARD_OK");
#endif
 int bound=nova_com2_bind_x86("0123456789abcdef0123456789abcdef");
#if NOVA_COM2_DIAG_TEST
 nova_diag_emit(bound?"NOVA6|COM2_BIND_OK":"NOVA6|COM2_BIND_FAIL");
#endif
 return bound;
}
#endif
#endif
static int nova_com2_test_step(uint64_t now){
    if(!nova_com2_bound)return -1;
    if(!nova_com2_line_ready){
        int flags=nova_serial_step(&nova_com2_serial,&nova_com2_uart,nova_com2_uart_read,nova_com2_uart_write);
        if(flags<0){nova_com2_bound=0;nova_fake_web_clear();nova_fake_web_send=0;nova_fake_web_read=0;web_error("COM2 FICTIF INDISPONIBLE.");return -1;}
        if(flags&2){
            if(nova_com2_serial.wire.kind!='R'){nova_com2_bound=0;nova_fake_web_clear();nova_fake_web_send=0;nova_fake_web_read=0;web_error("COM2 FICTIF INVALIDE.");return -1;}
#if NOVA_COM2_DIAG_TEST
            nova_diag_emit("NOVA6|COM2_RX_FRAME");
#endif
            nova_com2_line_id=nova_com2_serial.wire.id;copy_text(nova_com2_line,sizeof(nova_com2_line),nova_com2_serial.wire.payload);
            nova_com2_line_ready=1;
        }
    }
    return nova_fake_web_tick(now);
}
#endif
#endif
static int web_hex_value(char c){
    if(c>='0'&&c<='9')return c-'0';if(c>='A'&&c<='F')return c-'A'+10;
    if(c>='a'&&c<='f')return c-'a'+10;return -1;
}
static int web_paste_error_code(const char *code){
    return web_equal(code,"EMPTY")||web_equal(code,"BUSY")||web_equal(code,"NO_TEXT")||
           web_equal(code,"TOO_LONG")||web_equal(code,"INVALID_TEXT")||
           web_equal(code,"READ_ERROR")||web_equal(code,"UNSUPPORTED");
}
static void web_paste(void){
    char command[32],prefix[40],line[512],candidate[193];int p=9;
    if(!bridge_sync()){web_error("COLLAGE IMPOSSIBLE : pont indisponible. Texte conserve ; reessayez COLLER.");return;}
    copy_text(command,sizeof(command),"WEBPASTE|");append_uint(command,&p,bridge_sync_nonce);command[p]=0;
    copy_text(prefix,sizeof(prefix),command);prefix[p++]='|';prefix[p]=0;
    serial_send(command);
    int result=serial_readline_exact(line,sizeof(line),60000000u);
    if(!result){web_error("COLLAGE SANS REPONSE. Texte conserve ; reessayez COLLER.");return;}
    if(result<0||!starts_with(line,prefix)){
        web_error("REPONSE DE COLLAGE INVALIDE. Texte conserve ; reessayez COLLER.");return;
    }
    const char *reply=line+p;
    if(starts_with(reply,"ERROR|")){
        char code[24],message[97];
        if(web_field_count(line)==5&&web_string(code,sizeof(code),after_pipe(line,3))&&
           web_paste_error_code(code)&&web_string(message,sizeof(message),after_pipe(line,4))&&message[0]){
            if((web_equal(code,"EMPTY")||web_equal(code,"NO_TEXT"))&&!web_state.loaded)
                web_error("PRESSE-PAPIERS VIDE. CLIQUEZ EXEMPLE PYTHON, PUIS ALLER.");
            else web_error(message);
        }
        else web_error("ERREUR DE COLLAGE INVALIDE. Texte conserve ; reessayez COLLER.");
        return;
    }
    if(!starts_with(reply,"OK|")||web_field_count(line)!=4){
        web_error("REPONSE DE COLLAGE INVALIDE. Texte conserve ; reessayez COLLER.");return;
    }
    const char *hex=reply+3;int count=0,valid=1;
    for(int i=0;hex[i];i+=2){
        int hi=web_hex_value(hex[i]);if(!hex[i+1]){valid=0;break;}
        int lo=web_hex_value(hex[i+1]);int value=hi*16+lo;
        if(hi<0||lo<0||value<32||value>126||count>=192){valid=0;break;}
        candidate[count++]=(char)value;
    }
    if(!valid||!count){web_error("TEXTE COLLE INVALIDE : 1 A 192 CARACTERES ASCII. Champ conserve.");return;}
    candidate[count]=0;
    /* Stage and validate the entire frame before modifying editable input.
     * No WebSession navigation, network request or page ACK accompanies paste. */
    for(int i=0;i<(int)sizeof(web_state.address);i++)web_state.address[i]=0;
    copy_text(web_state.address,sizeof(web_state.address),candidate);web_state.address_len=count;
    web_state.focus=1;web_state.loading=0;
    copy_text(web_state.status,sizeof(web_state.status),"Texte colle. Verifiez l'adresse, puis cliquez sur ALLER.");
}
static void web_load(void){
    char command[400];static const char digits[]="0123456789ABCDEF";
    copy_text(command,sizeof(command),"WEB2_GET|");int p=9;
    for(int i=0;i<web_state.address_len&&i<192;i++){unsigned char c=(unsigned char)web_state.address[i];command[p++]=digits[c>>4];command[p++]=digits[c&15];}
    command[p]=0;web_request(command,0,0,0);
}
static void web_page(int mode,int offset){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&!nova_web_fake_active()){nova_r7_web_page(mode,offset);return;}
#endif
    if(!web_state.loaded)return;char command[96];int p=10;
    copy_text(command,sizeof(command),"WEB2_PAGE|");append_uint(command,&p,(uint32_t)web_state.page_id);command[p++]='|';
    const char *name=mode?"LINKS|":"TEXT|";for(int i=0;name[i];i++)command[p++]=name[i];
    append_uint(command,&p,(uint32_t)offset);command[p++]='|';append_uint(command,&p,web_page_capacity(mode));command[p]=0;
    web_request(command,web_state.page_id,mode,offset);
}
static int web_action_waits(int action){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&!nova_web_fake_active())return 0;
#endif
    if(action==WEB_ACT_GO||action==WEB_ACT_PASTE)return 1;
    if(!web_state.loaded)return 0;
    if(action==WEB_ACT_BACK)return web_state.can_back;
    if(action==WEB_ACT_FORWARD)return web_state.can_forward;
    if(action==WEB_ACT_TEXT||action==WEB_ACT_LINKS)return 1;
    if(action==WEB_ACT_PREV)return web_state.offset>0;
    if(action==WEB_ACT_NEXT)return web_state.offset+web_visible_count()<(web_state.mode?web_state.links_total:web_state.text_total);
    return web_state.mode&&action>=WEB_ACT_LINK&&action<WEB_ACT_LINK+web_state.count;
}
static int web_perform_action(int action){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&!nova_web_fake_active())return nova_r7_web_action(action);
#if NOVA_WEB_FAKE_TEST
    if(nova_web_fake_active()&&nova_fake_web.pending){
        if(action==WEB_ACT_LEAVE){nova_fake_web_clear();web_state.loading=0;return 1;}
        return 0;
    }
#endif
    if(nova_web_fake_active()){
        if(action>=300&&action<348){(void)nova_r7_keyboard_input((unsigned)(action-300));return 0;}
        if(action==WEB_ACT_PASTE){nova_r7_keyboard=!nova_r7_keyboard;web_state.focus=1;return 0;}
        if(action==WEB_ACT_NEW){web_state.focus=1;web_state.address_len=0;web_state.address[0]=0;nova_r7_keyboard=1;return 0;}
        if(action==WEB_ACT_GO)nova_r7_keyboard=0;
    }
#endif
    if(web_find_perform_action(action))return 0;
    if(action==WEB_ACT_LEAVE)return 1;
    if(action==WEB_ACT_ADDRESS){web_state.focus=1;return 0;}
    if(action==WEB_ACT_NEW){web_state.focus=1;web_state.address_len=0;web_state.address[0]=0;copy_text(web_state.status,141,"Nouvelle adresse ou recherche : saisie active.");return 0;}
    if(action==WEB_ACT_DEMO&&!web_state.loaded){
        copy_text(web_state.address,sizeof(web_state.address),"www.python.org");
        web_state.address_len=14;web_state.focus=1;
        copy_text(web_state.status,sizeof(web_state.status),"EXEMPLE INSERE. CLIQUEZ ALLER POUR CHARGER LA PAGE.");
        return 0;
    }
    if(action==WEB_ACT_GO){web_load();return 0;}
    if(action==WEB_ACT_PASTE){web_paste();return 0;}
    if(!web_state.loaded)return 0;
    if(action==WEB_ACT_TEXT||action==WEB_ACT_LINKS){web_page(action==WEB_ACT_LINKS,0);return 0;}
    int size=web_page_capacity(web_state.mode),total=web_state.mode?web_state.links_total:web_state.text_total;
    if(action==WEB_ACT_PREV&&web_state.offset>0){web_page(web_state.mode,web_state.offset>=size?web_state.offset-size:0);return 0;}
    if(action==WEB_ACT_NEXT&&web_state.offset+web_visible_count()<total){web_page(web_state.mode,web_state.offset+web_visible_count());return 0;}
    char command[80];int p;
    if(action==WEB_ACT_BACK&&web_state.can_back){copy_text(command,80,"WEB2_BACK|");p=10;append_uint(command,&p,(uint32_t)web_state.page_id);command[p]=0;web_request(command,-1,0,0);}
    else if(action==WEB_ACT_FORWARD&&web_state.can_forward){copy_text(command,80,"WEB2_FORWARD|");p=13;append_uint(command,&p,(uint32_t)web_state.page_id);command[p]=0;web_request(command,-1,0,0);}
    else if(web_state.mode&&action>=WEB_ACT_LINK&&action<WEB_ACT_LINK+web_state.count){
        int index=action-WEB_ACT_LINK;web_state.selected=index;
        copy_text(command,80,"WEB2_OPEN|");p=10;append_uint(command,&p,(uint32_t)web_state.page_id);command[p++]='|';append_uint(command,&p,(uint32_t)web_state.link_ids[index]);command[p]=0;web_request(command,0,0,0);
    }return 0;
}
static int web_key_action(int action,char typed,int backspace,int tab){
#if NOVA_L28_BROWSER
    if(nova_is_autonomous&&!nova_web_fake_active())return nova_l28_key(action,typed,backspace,tab);
#endif
    if(tab){web_state.focus=!web_state.focus;return WEB_ACT_NONE;}
    if(web_state.focus){
        if(backspace){if(web_state.address_len>0)web_state.address[--web_state.address_len]=0;return WEB_ACT_NONE;}
        if(action==5)return WEB_ACT_GO;
        if(typed>=32&&typed<=126&&web_state.address_len<192){web_state.address[web_state.address_len++]=typed;web_state.address[web_state.address_len]=0;}
        return WEB_ACT_NONE;
    }
    if(typed=='a'||typed=='A')return WEB_ACT_ADDRESS;
    if(typed=='n'||typed=='N')return WEB_ACT_NEW;
    if(typed=='t'||typed=='T')return WEB_ACT_TEXT;
    if(typed=='l'||typed=='L')return WEB_ACT_LINKS;
    if(typed=='b'||typed=='B')return WEB_ACT_BACK;
    if(typed=='f'||typed=='F')return WEB_ACT_FORWARD;
    if(typed=='q'||typed=='Q')return WEB_ACT_LEAVE;
    if(action==3)return WEB_ACT_PREV;if(action==4)return WEB_ACT_NEXT;
    if(web_state.mode&&web_state.count){
        if(action==1&&web_state.selected>0)web_state.selected--;
        if(action==2&&web_state.selected+1<web_state.count)web_state.selected++;
        if(action==5)return WEB_ACT_LINK+web_state.selected;
    }
    return WEB_ACT_NONE;
}
#include "nova_web_find.h"

/* One policy for physical PS/2 input and the shared native route. Escape
 * closes Web even while the editable address has focus; Ctrl+V keeps its
 * explicit clipboard action and does not type an accidental 'v'. */
static int nova_web_input_action(int action,char input,int backspace,int tab,int escape,int paste){
    if(escape)return WEB_ACT_LEAVE;
    if(paste)return web_find_active()?WEB_FIND_PASTE_BLOCKED:WEB_ACT_PASTE;
    int find=web_find_key_action(action,input,backspace,tab);if(find>=0)return find;
    return web_key_action(action,input,backspace,tab);
}

/* NOVA FICHIERS -- read-only entries and text preview over the existing
 * localhost serial bridge. Responses are staged and validated before commit. */
static int files_equal(const char *a,const char *b){int i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
#if NOVA_NATIVE_R85
#define NOVA_FILES_PATH_FORMAT 1
/* Group each combining mark with its previous base, matching nova_text_u8.
 * Output is staged locally; invalid UTF8, width, page or capacity leaves the
 * caller's output and page count unchanged. Page 0 is a beginning/end summary;
 * pages 1..N display consecutive complete groups so every character is visible. */
static int files_path_format(char *out,unsigned cap,const char *title,int width,int scale,unsigned page,unsigned *pages){
    if(!out||!title||!pages||!cap||width<0||scale<1||scale>8)return -1;
    size_t len=0;while(len<96u&&title[len])len++;if(len>=96u)return -1;
    if(nova_text_width_u8((const uint8_t *)title,len,scale)<0)return -1;
    unsigned limit=(unsigned)width/(6u*(unsigned)scale);if(limit<7u)return -1;
    size_t starts[96],ends[96],pos=0;unsigned count=0;
    while(pos<len){
        uint32_t cp;size_t used=0;if(!nova_utf8_next((const uint8_t *)title+pos,len-pos,&cp,&used))return -1;
        if(nova_combining_mark(cp)&&count)ends[count-1u]=pos+used;
        else{if(count>=96u)return -1;starts[count]=pos;ends[count]=pos+used;count++;}
        pos+=used;
    }
    char tmp[102];unsigned n=0,total_pages=0;int truncated=count>limit;
    if(!truncated){
        if(page)return -1;
        for(size_t i=0;i<len;i++)tmp[n++]=title[i];
    }else{
        unsigned payload=
#if NOVA_NATIVE_R86
            limit;
#else
            limit-6u;
#endif
        total_pages=(count+payload-1u)/payload;
        if(page>total_pages)return -1;
        unsigned first=0,last=0,second=0;
        if(!page){
            first=1u;last=limit-3u-first;second=count-last;
            for(unsigned i=0;i<first;i++)for(size_t j=starts[i];j<ends[i];j++)tmp[n++]=title[j];
            tmp[n++]='.';tmp[n++]='.';tmp[n++]='.';
            for(unsigned i=second;i<count;i++)for(size_t j=starts[i];j<ends[i];j++)tmp[n++]=title[j];
        }else{
            first=(page-1u)*payload;last=first+payload;if(last>count)last=count;
#if !NOVA_NATIVE_R86
            if(first){tmp[n++]='.';tmp[n++]='.';tmp[n++]='.';}
#endif
            for(unsigned i=first;i<last;i++)for(size_t j=starts[i];j<ends[i];j++)tmp[n++]=title[j];
#if !NOVA_NATIVE_R86
            if(last<count){tmp[n++]='.';tmp[n++]='.';tmp[n++]='.';}
#endif
        }
    }
    if(n>=sizeof(tmp)||n>=cap)return -1;
    tmp[n]=0;for(unsigned i=0;i<=n;i++)out[i]=tmp[i];*pages=total_pages;return truncated?1:0;
}
static void files_path_sync(const char *title){
    if(!files_equal(files_path_previous,title)){copy_text(files_path_previous,sizeof(files_path_previous),title);files_path_page=0;}
}
#if NOVA_NATIVE_R86
#define NOVA_FILES_PATH_INDICATOR 1
static void files_path_indicator(char *out,int cap){
    if(!out||cap<=0)return;
    if(cap<24){out[0]=0;return;}
    if(!files_path_page){copy_text(out,cap,"RESUME");return;}
    copy_text(out,cap,"PAGE ");int p=5;append_uint(out,&p,files_path_page);out[p++]='/';
    append_uint(out,&p,files_path_pages);out[p]=0;
}
#endif
#endif
static int files_uint(const char *s,uint32_t *out){
    uint32_t n=0;int digits=0;
    for(int i=0;s[i];i++){
        if(s[i]<'0'||s[i]>'9')return 0;
        uint32_t d=(uint32_t)(s[i]-'0');if(n>(UINT32_MAX-d)/10u)return 0;
        n=n*10u+d;digits++;
    }
    if(!digits)return 0;*out=n;return 1;
}
static int files_parts(char *line,char *fields[],int cap){
    int count=1;fields[0]=line;
    for(int i=0;line[i];i++)if(line[i]=='|'){
        if(count>=cap)return -1;
        line[i]=0;fields[count++]=line+i+1;
    }
    return count;
}
static int files_hex(char *dst,int cap,const char *encoded){
    int count=0;if(cap<2)return 0;
    for(int i=0;encoded[i];i+=2){
        int a=-1,b=-1;char x=encoded[i],y=encoded[i+1];if(!y)return 0;
        if(x>='0'&&x<='9')a=x-'0';else if(x>='A'&&x<='F')a=x-'A'+10;
        if(y>='0'&&y<='9')b=y-'0';else if(y>='A'&&y<='F')b=y-'A'+10;
        if(a<0||b<0||count>=cap-1)return 0;
        int value=a*16+b;if(value<32||value>126)return 0;
        dst[count++]=(char)value;
    }
    dst[count]=0;return 1;
}
static void files_error(const char *message){copy_text(files_state.status,sizeof(files_state.status),message);}
static void files_reset(void){memset(&files_state,0,sizeof(files_state));files_error("FICHIERS : INITIALISATION...");
#if NOVA_NATIVE_R85
    files_path_page=files_path_pages=0;files_path_previous[0]=0;
#endif
}
static int nova_files_local_request(int action,int number){
    if(!nova_local_ready||!nova_local_session){files_error(nova_local_fault);return 0;}
    uint32_t columns=nova_local_columns(cfg_text_size());
    NOVA_LOCAL_RESULT result=NOVA_LOCAL_OK;
    if(nova_local_session->columns!=columns)result=nova_local_files_set_columns(nova_local_session,columns);
    if(result==NOVA_LOCAL_OK){
        if(files_state.ready&&!files_state.kind&&files_state.selected>=0&&files_state.selected<files_state.count)
            nova_local_session->stack[nova_local_session->depth].selected=(uint32_t)(files_state.offset+files_state.selected);
        NOVA_LOCAL_ACTION operation=action==FILE_ACT_ROOT?NOVA_LOCAL_ROOT:action==FILE_ACT_UP?NOVA_LOCAL_BACK:
            action==FILE_ACT_OPEN?NOVA_LOCAL_OPEN:(action==FILE_ACT_PREV||action==FILE_ACT_NEXT)?NOVA_LOCAL_PAGE:NOVA_LOCAL_REFRESH;
        result=number<0?NOVA_LOCAL_BOUNDS:nova_local_files_request(nova_local_session,operation,(uint32_t)number);
    }
    if(result!=NOVA_LOCAL_OK){
        static const char *const errors[]={"OK","FICHIER ABSENT","FORMAT TEXTE NON PRIS EN CHARGE","TEXTE UTF8 INVALIDE","DONNEES RAM CORROMPUES","LIMITE DE LECTURE"};
        files_error(result<=NOVA_LOCAL_BOUNDS?errors[result]:"ERREUR FICHIERS RAM");return 0;
    }
    const NOVA_LOCAL_VIEW *v=nova_local_files_view(nova_local_session);NOVA_FILES_STATE next={0};
    next.ready=1;next.kind=v->kind;next.generation=files_state.generation<2147483647?files_state.generation+1:1;
    next.total=(int)v->total;next.offset=(int)v->offset;next.count=(int)v->count;next.has_parent=v->has_parent;
    next.selected=v->selected>=v->offset&&v->selected<v->offset+v->count?(int)(v->selected-v->offset):0;
    copy_text(next.title,sizeof(next.title),v->title);copy_text(next.status,sizeof(next.status),v->status);
    for(int i=0;i<next.count;i++){copy_text(next.labels[i],sizeof(next.labels[i]),v->rows[i]);next.is_dir[i]=v->row_is_dir[i];}
    files_state=next;nova_diag_files();return 1;
}

static int files_request(int action,int number){
    if(nova_is_autonomous)return nova_files_local_request(action,number);
    if(!bridge_sync()){files_error("PONT FICHIERS INDISPONIBLE - REESSAYEZ.");return 0;}
    uint32_t nonce=bridge_sync_nonce;char command[96],reply[384],scratch[384],*parts[10];int p=0;
    copy_text(command,sizeof(command),"FILE2_");p=6;
    const char *verb=action==FILE_ACT_ROOT?"ROOT":action==FILE_ACT_REFRESH?"REFRESH":
                     action==FILE_ACT_UP?"BACK":action==FILE_ACT_OPEN?"OPEN":"PAGE";
    for(int i=0;verb[i];i++)command[p++]=verb[i];command[p++]='|';append_uint(command,&p,nonce);
    if(action!=FILE_ACT_ROOT){command[p++]='|';append_uint(command,&p,(uint32_t)files_state.generation);}
    if(action==FILE_ACT_OPEN||action==FILE_ACT_PREV||action==FILE_ACT_NEXT){
        command[p++]='|';append_uint(command,&p,(uint32_t)number);
    }
    command[p]=0;serial_send(command);
    int n=serial_readline_exact(reply,sizeof(reply),80000000u);
    if(n<=0){files_error("FICHIERS : AUCUNE REPONSE COMPLETE.");return 0;}
    copy_text(scratch,sizeof(scratch),reply);int count=files_parts(scratch,parts,10);
    if(count==3&&files_equal(parts[0],"FILE2ERROR")){
        uint32_t actual;if(!files_uint(parts[1],&actual)||actual!=nonce)return 0;
        char err[150];copy_text(err,sizeof(err),"FICHIERS : ");int len=11;
        for(int i=0;parts[2][i]&&len<(int)sizeof(err)-1;i++){
            char c=parts[2][i];if(c<32||c>126)return 0;err[len++]=c;
        }
        err[len]=0;files_error(err);return 0;
    }
    if(count!=9||!files_equal(parts[0],"FILE2BEGIN"))goto malformed;
    uint32_t values[6];int indices[]={1,3,4,5,6,7};
    for(int i=0;i<6;i++)if(!files_uint(parts[indices[i]],&values[i]))goto malformed;
    if(values[0]!=nonce||values[1]==0||values[1]>2147483647u||values[2]>4096u||
       values[3]>values[2]||values[4]>NOVA_FILES_PAGE_SIZE||values[3]+values[4]>values[2]||
       (values[3]&&values[3]%NOVA_FILES_PAGE_SIZE)||values[5]>1u)goto malformed;
    NOVA_FILES_STATE next={0};
    if(files_equal(parts[2],"DIR"))next.kind=0;
    else if(files_equal(parts[2],"TEXT"))next.kind=1;
    else goto malformed;
    next.generation=(int)values[1];next.total=(int)values[2];next.offset=(int)values[3];
    next.count=(int)values[4];next.has_parent=(int)values[5];next.ready=1;
    if(!files_hex(next.title,sizeof(next.title),parts[8]))goto malformed;
    for(int i=0;i<next.count;i++){
        if(serial_readline_exact(reply,sizeof(reply),80000000u)<=0)goto malformed;
        copy_text(scratch,sizeof(scratch),reply);count=files_parts(scratch,parts,10);
        uint32_t got;
        if(next.kind==0){
            uint32_t entry,sz;
            if((count!=6&&count!=9)||!files_equal(parts[0],"FILE2ITEM")||
               !files_uint(parts[1],&got)||got!=nonce||!files_uint(parts[2],&entry)||
               entry!=(uint32_t)(next.offset+i)||!files_uint(parts[4],&sz)||
               (!files_equal(parts[3],"D")&&!files_equal(parts[3],"F"))||
               !files_hex(next.labels[i],sizeof(next.labels[i]),parts[5]))goto malformed;
            next.is_dir[i]=files_equal(parts[3],"D");next.sizes[i]=(int)(sz>2147483647u?2147483647u:sz);
            if(count==9){
                uint32_t revision;if(!nova_wire_u32(parts[8],&revision))goto malformed;
                if(files_equal(parts[6],"NONE")){if(!files_equal(parts[7],"-")||revision)goto malformed;}
                else{
                    if(next.is_dir[i]||!docs_id(parts[7])||!revision)goto malformed;
                    if(files_equal(parts[6],"DOC"))next.routes[i]=NOVA_FILE_DOC;
                    else if(files_equal(parts[6],"IMG"))next.routes[i]=NOVA_FILE_IMG;
                    else goto malformed;
                    copy_text(next.opaque_ids[i],33,parts[7]);next.catalog_revs[i]=revision;
                }
            }
        }else{
            if(count!=3||!files_equal(parts[0],"FILE2LINE")||
               !files_uint(parts[1],&got)||got!=nonce||
               !files_hex(next.labels[i],sizeof(next.labels[i]),parts[2]))goto malformed;
        }
    }
    if(serial_readline_exact(reply,sizeof(reply),80000000u)<=0)goto malformed;
    copy_text(scratch,sizeof(scratch),reply);count=files_parts(scratch,parts,10);
    uint32_t got=0;
    if(count!=2||!files_equal(parts[0],"FILE2END")||!files_uint(parts[1],&got)||got!=nonce)goto malformed;
    next.selected=0;copy_text(next.status,sizeof(next.status),
        next.kind?"LECTURE TEXTE - AUCUNE MODIFICATION POSSIBLE":
        "FICHIERS REELS - CONSULTATION SEULEMENT");
    files_state=next;return 1;
malformed:
    files_error("REPONSE FICHIERS INVALIDE - ETAT PRECEDENT CONSERVE.");return 0;
}
static void files_start(void){
    /* Reopening the app preserves the host directory/document and its page.
     * The explicit RACINE action remains available to reset navigation. */
    if(files_state.ready)(void)files_request(FILE_ACT_REFRESH,0);
    else{files_reset();(void)files_request(FILE_ACT_ROOT,0);}
}
static void files_rect(const NOVA_FRAMEBUFFER *f,int action,int *x,int *y,int *w,int *h){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);(void)wh;
#if NOVA_NATIVE_R83
    if(action==FILE_ACT_ROOT){*x=wx+ww-160;*y=wy+wh-70;*w=140;*h=52;return;}
#endif
#if NOVA_NATIVE_R85
    if(action==FILE_ACT_PATH){*x=wx+20;*y=wy+wh-70;*w=140;*h=52;return;}
#endif
    int toolWidth=(ww-70)/4;
    *x=wx+20;*y=wy+104;*w=toolWidth;*h=36;
    if(action==FILE_ACT_UP)return;
    if(action==FILE_ACT_REFRESH){*x+=toolWidth+10;return;}
    if(action==FILE_ACT_PREV){*x+=2*(toolWidth+10);return;}
    if(action==FILE_ACT_NEXT){*x+=3*(toolWidth+10);return;}
    if(action>=FILE_ACT_ROW&&action<FILE_ACT_ROW+NOVA_FILES_PAGE_SIZE){
        *x=wx+20;*y=wy+154+(action-FILE_ACT_ROW)*40;*w=ww-40;*h=37;
    }
}
static int files_action_enabled(int action){
    if(action==FILE_ACT_ROOT||action==FILE_ACT_REFRESH||action==FILE_ACT_LEAVE)return 1;
#if NOVA_NATIVE_R85
    if(action==FILE_ACT_PATH)return files_state.ready&&files_path_pages>0;
#endif
    if(!files_state.ready)return 0;
    if(action==FILE_ACT_UP)return files_state.has_parent;
    if(action==FILE_ACT_PREV)return files_state.offset>0;
    if(action==FILE_ACT_NEXT)return files_state.offset+files_state.count<files_state.total;
    return files_state.kind==0&&action>=FILE_ACT_ROW&&action<FILE_ACT_ROW+files_state.count;
}
static void files_button(const NOVA_FRAMEBUFFER *f,int action,const char *label,int enabled,int mode){
    enabled=files_action_enabled(action);
    int x,y,w,h;files_rect(f,action,&x,&y,&w,&h);
#if NOVA_DESIGN_L16
    nova_l16_card(f,x,y,w,h,9,enabled?0x69e6db:0x3a4554,enabled?0x17344a:0x101e2d);
#else
    fill(f,x,y,w,h,enabled?0x17344a:0x101e2d);border(f,x,y,w,h,enabled?0x69e6db:0x3a4554,2);
#endif
    int scale=mode==DISPLAY_XL?3:2;
    while(scale>1&&text_width(label,scale)>w-16)scale--;
    fit_text(f,x+8,y+(h-7*scale)/2,w-16,label,scale,enabled?0xeafaff:0x718494);
}
static void files_draw(const NOVA_FRAMEBUFFER *f,int display_mode){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    const NOVA_LOCAL_VIEW *local=nova_is_autonomous&&nova_local_ready&&nova_local_session?nova_local_files_view(nova_local_session):0;
    const char *title=local?local->title:files_state.ready?files_state.title:"FICHIERS EN ATTENTE";
    int title_width=ww-40,title_scale=display_mode==DISPLAY_XL?3:2;
#if NOVA_NATIVE_R85
    char path_view[102];unsigned page_count=0;files_path_sync(title);
    int formatted=files_path_format(path_view,sizeof(path_view),title,title_width,title_scale,files_path_page,&page_count);
    if(formatted<0&&files_path_page){files_path_page=0;formatted=files_path_format(path_view,sizeof(path_view),title,title_width,title_scale,0,&page_count);}
    files_path_pages=formatted<0?0:page_count;
    if(formatted>=0)title=path_view;
#if NOVA_NATIVE_R86
    if(files_path_pages){char label[32];files_path_indicator(label,sizeof(label));
        fit_text(f,wx+ww-180,wy+15,130,label,2,0x8ffff8);}
#endif
#endif
#if NOVA_DESIGN_L16
    fill(f,wx+24,wy+94,ww-48,1,0x2b628e);
#endif
    if(local)nova_text_u8(f,wx+20,wy+62,title_width,(const uint8_t *)title,docs_len(title),title_scale,0x8ffff8);
    else fit_text(f,wx+20,wy+62,title_width,title,title_scale,0x8ffff8);
#if NOVA_NATIVE_R83
    files_button(f,FILE_ACT_ROOT,"RACINE",1,display_mode);
#endif
#if NOVA_NATIVE_R85
    if(files_path_pages)files_button(f,FILE_ACT_PATH,"CHEMIN >",1,display_mode);
#endif
    files_button(f,FILE_ACT_UP,files_state.kind?"RETOUR LISTE":"MONTER",files_state.has_parent,display_mode);
    files_button(f,FILE_ACT_REFRESH,"ACTUALISER",1,display_mode);
    files_button(f,FILE_ACT_PREV,"< AVANT",files_state.offset>0,display_mode);
    files_button(f,FILE_ACT_NEXT,"APRES >",files_state.offset+files_state.count<files_state.total,display_mode);
    if(files_state.ready){
        for(int i=0;i<files_state.count;i++){
            int x,y,w,h;files_rect(f,FILE_ACT_ROW+i,&x,&y,&w,&h);
            uint32_t edge=i==files_state.selected?0xffcf7a:0x2d5066;
#if NOVA_DESIGN_L16
            nova_l16_card(f,x,y,w,h,10,edge,i==files_state.selected?0x1d3e51:0x102639);
#else
            fill(f,x,y,w,h,i==files_state.selected?0x1d3e51:0x102639);border(f,x,y,w,h,edge,1);
#endif
            if(files_state.kind==0){
                text(f,x+10,y+12,files_state.is_dir[i]?"D":"F",2,files_state.is_dir[i]?0xffcf7a:0x65e5d7);
                if(local)nova_text_u8(f,x+42,y+(NOVA_NATIVE_R8&&display_mode==DISPLAY_XL?2:11),w-54,(const uint8_t *)local->rows[i],docs_len(local->rows[i]),display_mode+1,0xeafaff);
                else fit_text(f,x+42,y+11,w-54,files_state.labels[i],display_mode==DISPLAY_XL?3:2,0xeafaff);
            }else{
                if(local)nova_text_u8(f,x+10,y+(NOVA_NATIVE_R8&&display_mode==DISPLAY_XL?2:11),w-20,(const uint8_t *)local->rows[i],docs_len(local->rows[i]),display_mode+1,0xeafaff);
                else fit_text(f,x+10,y+11,w-20,files_state.labels[i],display_mode==DISPLAY_XL?3:2,0xeafaff);
            }
        }
    }
    if(files_state.ready&&!files_state.total)fit_text(f,wx+22,wy+184,ww-44,files_state.kind?"FICHIER VIDE":"DOSSIER VIDE",3,0xffcf7a);
    fit_text(f,wx+20,wy+wh-105,ww-40,files_state.status,2,0x9abbd0);
    char summary[70];int p=0;copy_text(summary,sizeof(summary),files_state.kind?"TEXTE : ":"ELEMENTS : ");p=files_state.kind?8:11;
    append_uint(summary,&p,(uint32_t)(files_state.count?files_state.offset+1:0));summary[p++]='-';
    append_uint(summary,&p,(uint32_t)(files_state.offset+files_state.count));summary[p++]='/';
    append_uint(summary,&p,(uint32_t)files_state.total);summary[p]=0;
    fit_text(f,wx+20,wy+wh-88,ww-40,summary,2,0x8ffff8);
    /* A large visible exit action: the user may not have an Escape key. */
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);
#if NOVA_DESIGN_L16
    round_frame(f,bx,by,bw,bh,9,2,0x69e6db,0x17344a);
#else
    fill(f,bx,by,bw,bh,0x17344a);border(f,bx,by,bw,bh,0x69e6db,2);
#endif
    int scale=display_mode==DISPLAY_XL?3:2;
    const char *leave=NOVA_NATIVE_R8?flow_return_label():"RETOUR AU BUREAU";
    if(text_width(leave,scale)>bw-24)scale=2;
    text(f,bx+(bw-text_width(leave,scale))/2,by+(bh-7*scale)/2,
         leave,scale,0xeafaff);
}
static int files_mouse_action(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int wx,wy,ww,wh;window_rect(f,&wx,&wy,&ww,&wh);
    if(close_at(f,mx,my))return FILE_ACT_LEAVE;
#if NOVA_NATIVE_R83
    {int x,y,w,h;files_rect(f,FILE_ACT_ROOT,&x,&y,&w,&h);
        if(inside(mx,my,x,y,w,h))return FILE_ACT_ROOT;}
#endif
#if NOVA_NATIVE_R85
    {int x,y,w,h;files_rect(f,FILE_ACT_PATH,&x,&y,&w,&h);
        if(inside(mx,my,x,y,w,h))return files_action_enabled(FILE_ACT_PATH)?FILE_ACT_PATH:FILE_ACT_NONE;}
#endif
    if(files_state.ready&&files_state.kind==0)for(int i=0;i<files_state.count;i++){
        int x,y,w,h;files_rect(f,FILE_ACT_ROW+i,&x,&y,&w,&h);
        if(inside(mx,my,x,y,w,h))return FILE_ACT_ROW+i;
    }
    for(int action=FILE_ACT_UP;action<=FILE_ACT_NEXT;action++){
        int x,y,w,h;files_rect(f,action,&x,&y,&w,&h);
        if(inside(mx,my,x,y,w,h))return files_action_enabled(action)?action:FILE_ACT_NONE;
    }
    return FILE_ACT_NONE;
}
static int files_perform_action(int action){
    if(action==FILE_ACT_LEAVE)return 1;
    if(action==FILE_ACT_ROOT||(!files_state.ready&&action==FILE_ACT_REFRESH)){
        (void)files_request(FILE_ACT_ROOT,0);return 0;
    }
    if(!files_state.ready)return 0;
#if NOVA_NATIVE_R85
    if(action==FILE_ACT_PATH&&files_path_pages){files_path_page=(files_path_page+1u)%(files_path_pages+1u);return 0;}
#endif
    if(action==FILE_ACT_REFRESH){(void)files_request(FILE_ACT_REFRESH,0);return 0;}
    if(action==FILE_ACT_UP){if(files_state.has_parent)(void)files_request(FILE_ACT_UP,0);return 0;}
    if(action==FILE_ACT_PREV&&files_state.offset>0){(void)files_request(FILE_ACT_PREV,files_state.offset>NOVA_FILES_PAGE_SIZE?files_state.offset-NOVA_FILES_PAGE_SIZE:0);return 0;}
    if(action==FILE_ACT_NEXT&&files_state.offset+files_state.count<files_state.total){(void)files_request(FILE_ACT_NEXT,files_state.offset+NOVA_FILES_PAGE_SIZE);return 0;}
    if(action>=FILE_ACT_ROW&&action<FILE_ACT_ROW+files_state.count&&files_state.kind==0){
        (void)files_request(FILE_ACT_OPEN,files_state.offset+action-FILE_ACT_ROW);return 0;
    }
    if(action==FILE_ACT_SELECT&&files_state.kind==0&&files_state.count){
        (void)files_request(FILE_ACT_OPEN,files_state.offset+files_state.selected);return 0;
    }
    if(action==FILE_ACT_SELECT_DOWN&&files_state.selected+1<files_state.count)files_state.selected++;
    if(action==FILE_ACT_SELECT_UP&&files_state.selected>0)files_state.selected--;
    return 0;
}

/* Shared application policy. Input decoding and protocol parsers remain in
 * their modules; mouse and keyboard converge on this bounded route. Only
 * Fichiers can be a parent, so closing a routed reader never refreshes or
 * replaces its accepted page and selection. */
static int nova_contrast_key_down;
static NOVA_NAVIGATION_KEYS nova_route_navigation;
/* Session-local diagnostics contain only closed numeric categories. Sources
 * outside SYSTEM/KEYBOARD/MOUSE are inactive and rejected by the journal.
 * A diagnostic failure never changes whether an application action runs. */
static void nova_route_event(int action,int app,int origin,int result){
    if(app==-1)app=NOVA_EVENT_APP_DESKTOP;
    (void)nova_events_record(&nova_event_journal,action,app,origin,result);
}
static void nova_route_reset(void){
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
    nova_vkey_about_reset();
#endif
#if NOVA_COM2_TEST
    nova_com2_bound=nova_com2_line_ready=0;
#endif
#if NOVA_WEB_FAKE_TEST
    nova_fake_web_clear();nova_fake_web.now=0;
    nova_fake_web_send=0;nova_fake_web_read=0;
#endif
#if NOVA_NATIVE_R81
    nova_r81_update_reset();
#endif
    nova_events_init(&nova_event_journal);
    nova_route_app=nova_route_parent=nova_context_app=-1;nova_route_enter_held=nova_high_contrast=nova_contrast_key_down=0;
    nova_context_title_len=0;nova_context_title[0]=0;nova_context_id[0]=0;nova_context_catrev=0;
    nova_route_navigation.backspace_down=0;docs_reset();photos_reset();cfg_reset();files_reset();web_reset();clear_net();
}
static void nova_preferences_apply(int *mode){
    *mode=cfg_text_size();nova_high_contrast=cfg_contrast();dock_set_reduced_motion(cfg_motion());
    uint32_t columns=(uint32_t)(*mode==2?27:*mode==1?36:54);
    if(!docs_state.ready||docs_get_mode()!=*mode||docs_state.columns!=columns)docs_set_mode(*mode);
}
static int nova_preferences_load(int *mode){if(!mode)return 0;if(!nova_is_autonomous&&!cfg_load())return 0;nova_preferences_apply(mode);return 1;}
static int nova_preferences_set_from(int field,int value,int *mode,int origin){
    int valid=mode&&field>=CFG_FIELD_SIZE&&field<=CFG_FIELD_CONTRAST&&value>=0&&value<=(field==CFG_FIELD_SIZE?2:1);
    int accepted=0;
    if(nova_is_autonomous){if(valid){if(field==CFG_FIELD_SIZE)cfg_state.size=value;else if(field==CFG_FIELD_MOTION)cfg_state.motion=value;else cfg_state.contrast=value;accepted=1;}}
    else accepted=mode&&cfg_set(field,value);
    if(accepted){
        nova_preferences_apply(mode);
#if NOVA_NATIVE_R7
        /* RUNTIME diagnostic only: the actual visual result requires the
         * user's QEMU observation; this records the selected text mode. */
        if(nova_is_autonomous&&field==CFG_FIELD_SIZE)
            nova_r7_trace("TEXT_MODE",(uint32_t)*mode,(uint32_t)nova_l10_scale(*mode),0u);
#endif
        if(nova_is_autonomous&&files_state.ready)(void)nova_files_local_request(FILE_ACT_REFRESH,0);
    }
    nova_route_event(NOVA_EVENT_PREFERENCE,nova_route_app,origin,accepted?NOVA_EVENT_OK:valid?NOVA_EVENT_FAILED:NOVA_EVENT_REJECTED);
    return accepted;
}
/* Explicit SYSTEM compatibility API; input paths use the source-bearing API. */
int nova_preferences_set(int field,int value,int *mode){return nova_preferences_set_from(field,value,mode,ORIGIN_NONE);}
static NOVA_UI_RECT nova_preference_rect(const NOVA_FRAMEBUFFER *f,int field){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;NOVA_UI_RECT r={x+34,y+208,w-68,32};
    if(field==CFG_FIELD_MOTION)return r;if(field==CFG_FIELD_CONTRAST){r.y=y+246;return r;}
    if(field==3||field==4){r.y=y+286;r.h=28;r.w=(w-80)/2;if(field==4)r.x+=r.w+12;return r;}
    r.w=r.h=0;return r;
}
/* L13: same Network app reached from Settings, not only the Dock or N key.
 * At 800x600 this button fits between Update and the standard Return button. */
static NOVA_UI_RECT nova_l13_network_entry_rect(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);
#if NOVA_NATIVE_R81 && NOVA_L32_DM
    NOVA_UI_RECT r={x+24,y+346,w-48,44};
#else
    NOVA_UI_RECT r={x+34,y+402,w-68,28};
#endif
    if(r.y+r.h>=by)r.w=r.h=0;
    return r;
}
#if NOVA_NATIVE_R81 && NOVA_L32_DM
/* L32 : page Parametres au style NOVA WEB. Memes zones de clic qu'avant
 * (memes fonctions de rectangles), le gestionnaire de peripheriques en haut. */
static void nova_l32_switch(const NOVA_FRAMEBUFFER *f,int x,int y,int on,uint32_t bg){
    nova_aa_round(f,x,y,44,24,12,on?DM_BLUE:0xbdc1c6,bg);
    nova_aa_disk(f,(float)(on?x+32:x+12),(float)y+12,9,0xffffff,on?DM_BLUE:0xbdc1c6);
}
static void nova_l32_settings_draw(const NOVA_FRAMEBUFFER *f,int mode){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    fill(f,x+3,y+46,w-6,h-49,DM_BG);
    /* 1. Gestionnaire de peripheriques : grande carte en haut */
    NOVA_UI_RECT e=nova_r81_update_entry_rect(f);
    nova_aa_frame(f,e.x,e.y,e.w,e.h,14,2,DM_BLUE,DM_CARD,DM_BG);
    nova_aa_disk(f,(float)e.x+38,(float)e.y+e.h/2,22,DM_BLUE,DM_CARD);
    nova_nf_center(f,e.x+16,e.y+e.h/2-22,44,44,"P",20,1,0xffffff,DM_BLUE);
    nova_nf_text(f,e.x+74,e.y+14,e.w-140,"Gestionnaire de périphériques",18,1,DM_TEXT,DM_CARD);
    nova_nf_text(f,e.x+74,e.y+42,e.w-140,"Voir les composants de ce PC et leurs pilotes  (touche U)",13,0,DM_GREY,DM_CARD);
    nova_aa_line(f,(float)(e.x+e.w-34),(float)(e.y+e.h/2-8),(float)(e.x+e.w-26),(float)(e.y+e.h/2),2.4f,DM_BLUE,DM_CARD);
    nova_aa_line(f,(float)(e.x+e.w-26),(float)(e.y+e.h/2),(float)(e.x+e.w-34),(float)(e.y+e.h/2+8),2.4f,DM_BLUE,DM_CARD);
    /* 2. Taille du texte */
    static const char *sizes[3]={"Normal","Grand","Très grand"};
    for(int i=0;i<3;i++){
        int bx,by,bw,bh;settings_buttons(f,i,&bx,&by,&bw,&bh);int on=i==mode;
        if(on)nova_aa_round(f,bx,by+12,bw,bh-14,(bh-14)/2,DM_BLUE,DM_BG);
        else nova_aa_frame(f,bx,by+12,bw,bh-14,(bh-14)/2,1,DM_LINE,DM_CARD,DM_BG);
        nova_nf_center(f,bx,by+12,bw,bh-14,sizes[i],15,1,on?0xffffff:DM_TEXT,on?DM_BLUE:DM_CARD);
    }
    nova_nf_text(f,x+34,y+136,200,"Taille du texte",12,1,DM_GREY,DM_BG);
    /* 3. Animations et contraste : interrupteurs */
    for(int field=1;field<=2;field++){
        NOVA_UI_RECT r=nova_preference_rect(f,field);
        nova_aa_frame(f,r.x,r.y,r.w,r.h,10,1,DM_ROWLINE,DM_CARD,DM_BG);
        nova_nf_text(f,r.x+16,r.y+(r.h-20)/2,r.w-100,field==1?"Animations fluides  (M)":"Contraste élevé  (C)",15,0,DM_TEXT,DM_CARD);
        nova_l32_switch(f,r.x+r.w-60,r.y+(r.h-24)/2,field==1?!dock_motion_reduced:nova_high_contrast,DM_CARD);
    }
    for(int field=3;field<=4;field++){
        NOVA_UI_RECT r=nova_preference_rect(f,field);int en=!nova_is_autonomous||field!=4;
        if(en)nova_aa_frame(f,r.x,r.y,r.w,r.h,r.h/2,1,DM_LINE,DM_CARD,DM_BG);else nova_aa_round(f,r.x,r.y,r.w,r.h,r.h/2,0xeceff1,DM_BG);
        nova_nf_center(f,r.x,r.y,r.w,r.h,field==3?"Relire les réglages  (L)":nova_is_autonomous?"Pas de sauvegarde sur disque":"Restaurer (H)",14,1,en?DM_BLUE:DM_LIGHT,en?DM_CARD:0xeceff1);
    }
    nova_nf_text(f,x+24,y+322,w-48,nova_is_autonomous?"Réglages valables pour cette session : rien n'est écrit sur le disque.":"Réglages du laboratoire.",12,0,DM_GREY,DM_BG);
    /* 4. Reseau */
    NOVA_UI_RECT n=nova_l13_network_entry_rect(f);
    if(n.w>0){
        nova_aa_frame(f,n.x,n.y,n.w,n.h,10,1,DM_ROWLINE,DM_CARD,DM_BG);
        nova_aa_disk(f,(float)n.x+24,(float)n.y+n.h/2,13,0x188038,DM_CARD);nova_nf_center(f,n.x+11,n.y+n.h/2-13,26,26,"R",13,1,0xffffff,0x188038);
        nova_nf_text(f,n.x+48,n.y+(n.h-20)/2,n.w-90,"Réseau et Wi-Fi  (N)",15,1,DM_TEXT,DM_CARD);
        nova_aa_line(f,(float)(n.x+n.w-26),(float)(n.y+n.h/2-6),(float)(n.x+n.w-20),(float)(n.y+n.h/2),2.0f,DM_GREY,DM_CARD);
        nova_aa_line(f,(float)(n.x+n.w-20),(float)(n.y+n.h/2),(float)(n.x+n.w-26),(float)(n.y+n.h/2+6),2.0f,DM_GREY,DM_CARD);
    }
}
/* L33 : page Accessibilite en 3 onglets (Vue, Son et voix, Commande).
 * Interrupteurs reels = fonctions qui marchent. Les fonctions prevues par
 * Michel (MJ Technology) sont affichees grisees "Bientot" : jamais presentees
 * comme actives. */
enum { L33_SOON=-1, L33_MOTION=0, L33_CONTRAST=1, L33_BIGPTR=2, L33_VKEY=3, L33_LOUPE=4, L33_EASY=5, L33_COLORPTR=6 };
typedef struct { int id; const char *title,*sub; } NOVA_L33_ITEM;
static const NOVA_L33_ITEM nova_l33_vue[6]={
    {L33_MOTION,"Animations fluides  (M)","Mouvements doux du bureau"},
    {L33_CONTRAST,"Contraste élevé  (C)","Textes et bords plus marqués"},
    {L33_BIGPTR,"Grand pointeur  (P)","Flèche de souris deux fois plus grande"},
    {L33_LOUPE,"Loupe  (Z)","Agrandit 2 fois ce qui est sous la souris"},
    {L33_COLORPTR,"Pointeur coloré","Flèche rose, plus facile à repérer"},
    {L33_EASY,"Grande lisibilité  (G)","Très grand texte, contraste, grand pointeur"}};
static const NOVA_L33_ITEM nova_l33_son[8]={
    {L33_SOON,"Lecture vocale des textes et menus","Bientôt"},
    {L33_SOON,"Annonces vocales des actions","Bientôt"},
    {L33_SOON,"Synthèse vocale française","Bientôt"},
    {L33_SOON,"Commandes vocales (sans clavier)","Bientôt"},
    {L33_SOON,"Réveil par le nom « Nova »","Bientôt"},
    {L33_SOON,"Dialogue vocal en français","Bientôt"},
    {L33_SOON,"Reconnaissance de ma voix","Bientôt - MJ Voice Identity"},
    {L33_SOON,"Personnalisation de la voix","Bientôt"}};
static const NOVA_L33_ITEM nova_l33_cmd[9]={
    {L33_VKEY,"Clavier à l'écran  (K)","Pour écrire à la souris dans NOVA WEB"},
    {L33_SOON,"Commande mains libres","Bientôt"},
    {L33_SOON,"Contrôle vocal de l'ordinateur","Bientôt"},
    {L33_SOON,"NOVA GAZE - commande par le regard","Bientôt"},
    {L33_SOON,"NOVA HAPTIC - retours haptiques","Bientôt"},
    {L33_SOON,"NOVA NEURO ACCESS - capteurs","Bientôt"},
    {L33_SOON,"NOVA SWITCH - profils d'utilisation","Bientôt"},
    {L33_SOON,"NOVA FLOW - assistance intelligente","Bientôt"},
    {L33_SOON,"Robot NOVA - aide et explications","Bientôt"}};
static int nova_l33_tab=0;
static int nova_l33_count(int tab){return tab==0?6:tab==1?8:9;}
static const NOVA_L33_ITEM *nova_l33_items(int tab){return tab==0?nova_l33_vue:tab==1?nova_l33_son:nova_l33_cmd;}
static NOVA_UI_RECT nova_l33_tab_rect(const NOVA_FRAMEBUFFER *f,int i){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    static const int tw[3]={84,128,118};int right=x+w-24,cx=right-(tw[0]+tw[1]+tw[2]+16);
    for(int k=0;k<i;k++)cx+=tw[k]+8;NOVA_UI_RECT r={cx,y+56,tw[i],32};return r;
}
static NOVA_UI_RECT nova_l33_item_rect(const NOVA_FRAMEBUFFER *f,int tab,int i){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    int cw=(w-48-12)/2;NOVA_UI_RECT r;
    if(tab==0){r.x=x+24+(i&1)*(cw+12);r.y=y+206+(i>>1)*54;r.w=cw;r.h=46;return r;}
    int step=tab==1?52:48,hh=tab==1?44:42;
    r.x=x+24+(i&1)*(cw+12);r.y=y+124+(i>>1)*step;r.w=cw;r.h=hh;return r;
}
static int nova_l33_easy_on(int mode){return mode==DISPLAY_XL&&nova_high_contrast&&nova_l33_big_cursor;}
static int nova_l33_access_on(int id,int mode){
    return id==L33_MOTION?!dock_motion_reduced:id==L33_CONTRAST?nova_high_contrast:id==L33_BIGPTR?nova_l33_big_cursor:
           id==L33_VKEY?nova_l33_vkey_always:id==L33_LOUPE?nova_l33_loupe:id==L33_COLORPTR?nova_l42_color_cursor:id==L33_EASY?nova_l33_easy_on(mode):0;
}
static void nova_l33_access_toggle(int id,int *mode,int origin){
    if(id==L33_MOTION)(void)nova_preferences_set_from(CFG_FIELD_MOTION,!dock_motion_reduced,mode,origin);
    else if(id==L33_CONTRAST)(void)nova_preferences_set_from(CFG_FIELD_CONTRAST,!nova_high_contrast,mode,origin);
    else if(id==L33_BIGPTR)nova_l33_big_cursor=!nova_l33_big_cursor;
    else if(id==L33_VKEY)nova_l33_vkey_always=!nova_l33_vkey_always;
    else if(id==L33_LOUPE)nova_l33_loupe=!nova_l33_loupe;
    else if(id==L33_COLORPTR)nova_l42_color_cursor=!nova_l42_color_cursor;
    else if(id==L33_EASY){int on=!nova_l33_easy_on(mode?*mode:0);
        (void)nova_preferences_set_from(CFG_FIELD_SIZE,on?DISPLAY_XL:DISPLAY_LARGE,mode,origin);
        if((nova_high_contrast!=0)!=on)(void)nova_preferences_set_from(CFG_FIELD_CONTRAST,on,mode,origin);
        nova_l33_big_cursor=on;}
}
static void nova_l33_access_draw(const NOVA_FRAMEBUFFER *f,int mode){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fill(f,x+3,y+46,w-6,h-49,DM_BG);
    nova_nf_text(f,x+24,y+58,260,"Accessibilité",21,1,DM_TEXT,DM_BG);
    static const char *tabs[3]={"Vue","Son et voix","Commande"};
    for(int i=0;i<3;i++){NOVA_UI_RECT r=nova_l33_tab_rect(f,i);int on=i==nova_l33_tab;
        if(on)nova_aa_round(f,r.x,r.y,r.w,r.h,16,DM_BLUE,DM_BG);else nova_aa_frame(f,r.x,r.y,r.w,r.h,16,1,DM_LINE,DM_CARD,DM_BG);
        nova_nf_center(f,r.x,r.y,r.w,r.h,tabs[i],14,1,on?0xffffff:DM_TEXT,on?DM_BLUE:DM_CARD);}
    int tab=nova_l33_tab;
    nova_nf_text(f,x+24,y+94,w-48,tab==0?"Rendre l'écran plus facile à lire. Touchez un interrupteur pour choisir.":
        tab==1?"Voix et son : prévus dans NOVA, pas encore disponibles.":"Utiliser NOVA autrement qu'avec le clavier et la souris.",14,0,DM_GREY,DM_BG);
    if(tab==0){
        static const char *sizes[3]={"Normal","Grand","Très grand"};
        nova_nf_text(f,x+34,y+128,200,"Taille du texte",12,1,DM_GREY,DM_BG);
        for(int i=0;i<3;i++){
            int bx,by,bw,bh;settings_buttons(f,i,&bx,&by,&bw,&bh);int on=i==mode;
            if(on)nova_aa_round(f,bx,by+12,bw,bh-14,(bh-14)/2,DM_BLUE,DM_BG);
            else nova_aa_frame(f,bx,by+12,bw,bh-14,(bh-14)/2,1,DM_LINE,DM_CARD,DM_BG);
            nova_nf_center(f,bx,by+12,bw,bh-14,sizes[i],15,1,on?0xffffff:DM_TEXT,on?DM_BLUE:DM_CARD);
        }
    }
    const NOVA_L33_ITEM *it=nova_l33_items(tab);
    for(int i=0;i<nova_l33_count(tab);i++){
        NOVA_UI_RECT r=nova_l33_item_rect(f,tab,i);
        if(it[i].id==L33_SOON){
            nova_aa_round(f,r.x,r.y,r.w,r.h,10,DM_SOON,DM_BG);
            nova_nf_text(f,r.x+14,r.y+5,r.w-80,it[i].title,13,1,DM_LIGHT,DM_SOON);
            nova_nf_text(f,r.x+14,r.y+23,r.w-80,it[i].sub,12,0,DM_LIGHT,DM_SOON);
            nova_aa_round(f,r.x+r.w-54,r.y+(r.h-24)/2,44,24,12,DM_SOONSW,DM_SOON);
            nova_aa_disk(f,(float)(r.x+r.w-42),(float)(r.y+r.h/2),9,DM_SOON,DM_SOONSW);
            continue;
        }
        int on=nova_l33_access_on(it[i].id,mode);
        nova_aa_frame(f,r.x,r.y,r.w,r.h,12,on?2:1,on?DM_BLUE:DM_ROWLINE,DM_CARD,DM_BG);
        nova_nf_text(f,r.x+16,r.y+5,r.w-84,it[i].title,15,1,DM_TEXT,DM_CARD);
        nova_nf_text(f,r.x+16,r.y+26,r.w-84,it[i].sub,12,0,DM_GREY,DM_CARD);
        nova_l32_switch(f,r.x+r.w-60,r.y+(r.h-24)/2,on,DM_CARD);
    }
    if(tab==1)nova_nf_text(f,x+24,y+342,w-48,"Chaîne prévue : MJ Audio > MJ Speech > MJ Intent > MJ Action > MJ Feedback",12,0,DM_GREY,DM_BG);
    nova_nf_text(f,x+24,y+400,w-48,nova_is_autonomous?"Réglages valables pour cette session : rien n'est écrit sur le disque.  Touche Tab : onglet suivant.":"Réglages du laboratoire.",12,0,DM_GREY,DM_BG);
}
/* Clic : onglets puis interrupteurs reels (les "Bientot" ne font rien). */
static int nova_l33_access_mouse(const NOVA_FRAMEBUFFER *f,int x,int y,int *mode,int origin){
    for(int i=0;i<3;i++)if(nova_ui_contains(nova_l33_tab_rect(f,i),x,y)){nova_l33_tab=i;return 1;}
    if(nova_l33_tab==0){int size=settings_mode_at(f,x,y);if(size>=0){(void)nova_preferences_set_from(CFG_FIELD_SIZE,size,mode,origin);return 1;}}
    const NOVA_L33_ITEM *it=nova_l33_items(nova_l33_tab);
    for(int i=0;i<nova_l33_count(nova_l33_tab);i++)if(nova_ui_contains(nova_l33_item_rect(f,nova_l33_tab,i),x,y)){
        if(it[i].id!=L33_SOON)nova_l33_access_toggle(it[i].id,mode,origin);return 1;}
    return 0;
}
#endif
static void nova_settings_draw(const NOVA_FRAMEBUFFER *f,int mode,int accessibility){
#if NOVA_NATIVE_R81
    if(!accessibility&&nova_r81_update_ui.visible){nova_r81_update_draw(f,mode);return;}
#endif
#if NOVA_NATIVE_R81 && NOVA_L32_DM
    if(!accessibility){nova_l32_settings_draw(f,mode);return;}
    nova_l33_access_draw(f,mode);return;
#endif
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fit_text(f,x+34,y+66,w-68,accessibility?"ACCESSIBILITE":"PARAMETRES SYSTEME",ui_body_scale(mode),0x8ffff8);
    const char *hint=mode==DISPLAY_XL?"TAILLE DU TEXTE : CHOISIR UN MODE":
        accessibility?"TAILLE / MOUVEMENT / CONTRASTE | VOIX ET REGARD NON ACTIFS":
        (nova_is_autonomous?"TAILLE TEXTE : FLECHES OU CLIC | SESSION RAM":"TAILLE TEXTE : FLECHES OU CLIC | MEMOIRE LAB");
    fit_text(f,x+34,y+104,w-68,hint,mode==DISPLAY_XL?2:1,0x9abbd0);
    for(int i=0;i<3;i++)mode_button(f,i,i==mode,mode);
    for(int field=1;field<=4;field++){
        NOVA_UI_RECT r=nova_preference_rect(f,field);int enabled=!nova_is_autonomous||field!=4;
#if NOVA_DESIGN_L16
        nova_l16_card(f,r.x,r.y,r.w,r.h,9,enabled?0x4ee9de:0x3a4554,enabled?0x123247:0x101e2d);
#else
        fill(f,r.x,r.y,r.w,r.h,enabled?0x123247:0x101e2d);border(f,r.x,r.y,r.w,r.h,enabled?0x4ee9de:0x3a4554,1);
#endif
        const char *label=field==1?(dock_motion_reduced?"ANIMATIONS REDUITES | M":"ANIMATIONS FLUIDES | M"):
            field==2?(nova_high_contrast?"CONTRASTE ELEVE ACTIF | C":"CONTRASTE STANDARD | C"):
            field==3?"RELIRE REGLAGES | L":nova_is_autonomous?"PAS DE SAUVEGARDE DISQUE":"RESTAURER LAB | H";
        if(mode==DISPLAY_XL)label=field==1?(dock_motion_reduced?"ANIMATIONS REDUITES":"ANIMATIONS FLUIDES"):
            field==2?(nova_high_contrast?"CONTRASTE ELEVE":"CONTRASTE NORMAL"):
            field==3?"RELIRE | L":nova_is_autonomous?"SESSION RAM":"REST. LAB | H";
        int label_scale=ui_body_scale(mode);
        while(label_scale>1&&text_width(label,label_scale)>r.w-18)label_scale--;
        fit_text(f,r.x+9,r.y+(r.h-7*label_scale)/2,r.w-18,label,label_scale,enabled?0xeafaff:0x718494);
    }
    const char *status=nova_is_autonomous?"REGLAGES DE SESSION - AUCUNE ECRITURE DISQUE":cfg_status()==CFG_STATUS_OK?"REGLAGES LAB ENREGISTRES":cfg_status()==CFG_STATUS_EMPTY?"LAB PRET - VALEURS PAR DEFAUT":
        cfg_status()==CFG_STATUS_RECOVERED?"SAUVEGARDE LAB RESTAUREE":"REGLAGES NON ENREGISTRES : ";
    char message[96];copy_text(message,sizeof(message),status);
    if(!nova_is_autonomous&&cfg_status()!=CFG_STATUS_OK&&cfg_status()!=CFG_STATUS_EMPTY&&cfg_status()!=CFG_STATUS_RECOVERED){int p=(int)docs_len(message);copy_text(message+p,(int)sizeof(message)-p,cfg_status_text());}
    fit_text(f,x+34,y+324,w-68,mode==DISPLAY_XL?(nova_is_autonomous?"SESSION RAM - SANS ECRITURE DISQUE":"ETAT DES REGLAGES LAB"):message,
             mode==DISPLAY_XL?2:1,cfg_status()==CFG_STATUS_OK?0x9abbd0:0xffcf7a);
#if NOVA_DESIGN_L16
    if(accessibility){
        NOVA_L16_RECT future=nova_l16_access_future_card(x,y,w,h);
        if(future.w){
            nova_l16_card(f,future.x,future.y,future.w,future.h,12,0x4b91b4,0x102944);
            fit_text(f,future.x+14,future.y+8,future.w-28,"NOVA ACCESS - FUTURES MISES A JOUR",2,0x8ffff8);
            fit_text(f,future.x+14,future.y+33,future.w-28,"LOUPE / VOIX / REGARD / HAPTIQUE / EEG : EN PROJET",2,0xffcf7a);
            fit_text(f,future.x+14,future.y+58,future.w-28,"MODULES FACULTATIFS - AUCUN DISPOSITIF ACTIVE",1,0x9abbd0);
        }
    }
#endif
#if NOVA_NATIVE_R81
    if(!accessibility){NOVA_UI_RECT r=nova_r81_update_entry_rect(f);fill(f,r.x,r.y,r.w,r.h,0x123247);border(f,r.x,r.y,r.w,r.h,0x4ee9de,2);
        fit_text(f,r.x+12,r.y+9,r.w-24,mode==DISPLAY_XL?"NOVA UPDATE | PILOTES | U":"MISES A JOUR ET PILOTES | NOVA UPDATE | U",mode==DISPLAY_XL?3:2,0xeafaff);
        fit_text(f,r.x+12,r.y+31,r.w-24,mode==DISPLAY_XL?"INVENTAIRE PCI | TEST DES PILOTES":"INVENTAIRE PCI ET PILOTES COMPILES | DEPOT SIGNE NON DISPONIBLE",mode==DISPLAY_XL?2:1,0x9abbd0);}
#endif
    if(!accessibility){
        NOVA_UI_RECT r=nova_l13_network_entry_rect(f);
        if(r.w>0){
#if NOVA_DESIGN_L16
            nova_l16_card(f,r.x,r.y,r.w,r.h,9,0x4ee9de,0x174468);
#else
            fill(f,r.x,r.y,r.w,r.h,0x174468);border(f,r.x,r.y,r.w,r.h,0x4ee9de,1);
#endif
            fit_text(f,r.x+11,r.y+5,r.w-22,mode==DISPLAY_XL?"RESEAU - WI-FI WINDOWS | N":"OUVRIR RESEAU - WI-FI WINDOWS (PONT) | N",mode==DISPLAY_XL?3:2,0xeafaff);
        }
    }
}
/* Contrast changes native window UI only. The approved wallpaper/dock remain
 * byte exact, and Photos' image/thumbnail content retains its actual colors. */
/* ---- L47 : << Mes fichiers >> au style du bureau ----
 * Demande de Michel : meme effet << legerement transparent >> que les cartes du
 * bureau. Un panneau de verre = teinte bleu nuit fondue sur le fond cosmique
 * (on voit le decor a travers), angles arrondis, fin lisere clair. */
static void nova_l47_glass(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,int rad,uint32_t tint,unsigned strength,uint32_t edge,unsigned edge_strength){
    uint32_t ct=px(fb,tint),ce=px(fb,edge);volatile uint32_t *p=(volatile uint32_t *)(uintptr_t)fb->address;
    int W=(int)fb->width,H=(int)fb->height;float hw=(float)w*0.5f,hh=(float)h*0.5f,cx=(float)x+hw,cy=(float)y+hh,r=(float)rad;
    for(int yy=y-1;yy<y+h+1;yy++){if(yy<0||yy>=H)continue;
        for(int xx=x-1;xx<x+w+1;xx++){if(xx<0||xx>=W)continue;
            float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
            float qx=dx-(hw-r),qy=dy-(hh-r),d;
            if(qx>0&&qy>0)d=nova_l42_sqrt(qx*qx+qy*qy)-r;else d=(qx>qy?qx:qy)-r;
            float in=-d;if(in<=-1.0f)continue;
            float cov=in>=0.0f?1.0f:1.0f+in;                       /* bord adouci */
            float e=in<0.0f?cov:(in<1.4f?1.0f:(in<2.4f?2.4f-in:0.0f)); /* lisere de 1,4 px */
            unsigned at=(unsigned)(cov*(float)strength),ae=(unsigned)(e*(float)edge_strength);
            volatile uint32_t *q=&p[(uint64_t)yy*fb->stride+(uint32_t)xx];uint32_t o=*q,v=0;
            for(int sh=0;sh<24;sh+=8){uint32_t ob=(o>>sh)&255u,tb=(ct>>sh)&255u,eb=(ce>>sh)&255u;
                uint32_t m=(ob*(255u-at)+tb*at)/255u;m=(m*(255u-ae)+eb*ae)/255u;v|=m<<sh;}
            *q=v;}}
}
#define NOVA_L47_TINT 0x0a1a38u
#define NOVA_L47_CARD 0x143463u
#define NOVA_L47_EDGE 0x7cc4ffu
/* L'entree << Mes fichiers >> posee sur le bureau. */
static void nova_l47_library_entry_draw(const NOVA_FRAMEBUFFER *f,int x,int y,int w,int h){
    nova_l47_glass(f,x,y,w,h,14,NOVA_L47_TINT,150u,NOVA_L47_EDGE,120u);
    nova_nf_text(f,x+14,y+9,w-28,"Mes fichiers",17,1,0xffffff,0x0e2140);
    nova_nf_text(f,x+14,y+36,w-28,"Fichiers, documents, photos",12,0,0x9fdcff,0x0e2140);
}
/* ---- L49 : icones cosmiques de << Mes fichiers >> (demande de Michel, 12/11) ----
 * Ne pas ressembler a Windows : pas de dossier jaune. Fichiers = cartes de verre
 * empilees + petite planete ; Documents = feuille legere avec quelques lignes ;
 * Photos = une vraie petite photo (extrait du fond cosmique approuve), facon
 * tirage, posee sur une seconde photo. Dessin lisse (bords adoucis). */
static uint32_t nova_l49_mix(uint32_t a,uint32_t b,float t){
    uint32_t v=0;for(int sh=0;sh<24;sh+=8){float x=(float)((a>>sh)&255u),y=(float)((b>>sh)&255u);v|=((uint32_t)(x+(y-x)*t+0.5f)&255u)<<sh;}return v;
}
static void nova_l49_blend(const NOVA_FRAMEBUFFER *fb,int x,int y,uint32_t rgb,float a){
    if(a<=0.0f||x<0||y<0||x>=(int)fb->width||y>=(int)fb->height)return;
    if(a>1.0f)a=1.0f;
    unsigned al=(unsigned)(a*255.0f+0.5f);uint32_t c=px(fb,rgb);
    volatile uint32_t *q=&((volatile uint32_t *)(uintptr_t)fb->address)[(uint64_t)y*fb->stride+(uint32_t)x];
    uint32_t o=*q,v=0;for(int sh=0;sh<24;sh+=8){uint32_t ob=(o>>sh)&255u,nb=(c>>sh)&255u;v|=((ob*(255u-al)+nb*al)/255u)<<sh;}*q=v;
}
static float nova_l49_rrect_d(float x,float y,float cx,float cy,float hw,float hh,float r){
    float dx=x-cx,dy=y-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
    float qx=dx-(hw-r),qy=dy-(hh-r);
    if(qx>0&&qy>0)return nova_l42_sqrt(qx*qx+qy*qy)-r;
    return (qx>qy?qx:qy)-r;
}
/* Rectangle arrondi : degrade vertical (haut -> bas), transparence, lisere clair. */
static void nova_l49_rrect(const NOVA_FRAMEBUFFER *fb,float x,float y,float w,float h,float r,uint32_t top,uint32_t bottom,float alpha,uint32_t edge,float edge_alpha){
    float hw=w*0.5f,hh=h*0.5f,cx=x+hw,cy=y+hh;
    for(int yy=(int)y-1;yy<=(int)(y+h)+1;yy++)for(int xx=(int)x-1;xx<=(int)(x+w)+1;xx++){
        float d=nova_l49_rrect_d((float)xx+0.5f,(float)yy+0.5f,cx,cy,hw,hh,r);
        float cov=0.5f-d;if(cov<=0.0f)continue;if(cov>1.0f)cov=1.0f;
        float t=((float)yy+0.5f-y)/h;if(t<0)t=0;if(t>1)t=1;
        nova_l49_blend(fb,xx,yy,nova_l49_mix(top,bottom,t),cov*alpha);
        if(edge_alpha>0.0f){float in=-d;float e=in<0.0f?cov:(in<1.0f?1.0f:(in<2.0f?2.0f-in:0.0f));
            if(e>0.0f)nova_l49_blend(fb,xx,yy,edge,e*edge_alpha);}
    }
}
/* Halo rond (lumiere douce) et disque plein lisse. */
static void nova_l49_glow(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float r,uint32_t c,float alpha){
    for(int yy=(int)(cy-r)-1;yy<=(int)(cy+r)+1;yy++)for(int xx=(int)(cx-r)-1;xx<=(int)(cx+r)+1;xx++){
        float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy,d=nova_l42_sqrt(dx*dx+dy*dy)/r;
        if(d<1.0f)nova_l49_blend(fb,xx,yy,c,(1.0f-d)*(1.0f-d)*alpha);}
}
static void nova_l49_disk(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float r,uint32_t c1,uint32_t c2,float alpha){
    for(int yy=(int)(cy-r)-1;yy<=(int)(cy+r)+1;yy++)for(int xx=(int)(cx-r)-1;xx<=(int)(cx+r)+1;xx++){
        float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy,d=nova_l42_sqrt(dx*dx+dy*dy);
        float cov=r+0.5f-d;if(cov<=0.0f)continue;if(cov>1.0f)cov=1.0f;
        float t=(dx+dy)/(2.0f*r)+0.5f;if(t<0)t=0;if(t>1)t=1;
        nova_l49_blend(fb,xx,yy,nova_l49_mix(c1,c2,t),cov*alpha);}
}
/* Anneau elliptique fin (orbite), incline par le rapport b/a. */
static void nova_l49_ring(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float a,float b,float thick,uint32_t c,float alpha,int front){
    for(int yy=front?(int)cy:(int)(cy-b)-2;yy<=(int)(cy+b)+2;yy++)for(int xx=(int)(cx-a)-2;xx<=(int)(cx+a)+2;xx++){
        float u=((float)xx+0.5f-cx)/a,v=((float)yy+0.5f-cy)/b,k=nova_l42_sqrt(u*u+v*v);
        float d=(k-1.0f)*b;if(d<0)d=-d;float cov=thick*0.5f+0.5f-d;if(cov<=0.0f)continue;if(cov>1.0f)cov=1.0f;
        nova_l49_blend(fb,xx,yy,c,cov*alpha);}
}
/* Petite etoile a quatre branches, comme celles du fond cosmique. */
static void nova_l49_star(const NOVA_FRAMEBUFFER *fb,float cx,float cy,float len,uint32_t c,float alpha){
    nova_l49_glow(fb,cx,cy,len*0.7f,c,alpha*0.6f);
    for(int yy=(int)(cy-len)-1;yy<=(int)(cy+len)+1;yy++)for(int xx=(int)(cx-len)-1;xx<=(int)(cx+len)+1;xx++){
        float dx=(float)xx+0.5f-cx,dy=(float)yy+0.5f-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
        float ax=1.0f-dx/len,ay=1.0f-dy/len,bx=1.0f-dx/0.9f,by=1.0f-dy/0.9f;if(ax<0)ax=0;if(ay<0)ay=0;if(bx<0)bx=0;if(by<0)by=0;float h=ax*by,v=ay*bx,a=h>v?h:v;
        if(a>0.0f)nova_l49_blend(fb,xx,yy,c,a*alpha);}
}
/* Une vraie petite photo : extrait du fond cosmique approuve (planete, aurore,
 * montagnes, lac), reduit par moyenne de blocs, coins arrondis. */
#define NOVA_L49_PHOTO_X0 405
#define NOVA_L49_PHOTO_Y0 128
#define NOVA_L49_PHOTO_SW 272
static void nova_l49_photo(const NOVA_FRAMEBUFFER *fb,int x,int y,int w,int h,float r){
    float sw=(float)NOVA_L49_PHOTO_SW,sh=sw*(float)h/(float)w;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int sx0=NOVA_L49_PHOTO_X0+(int)((float)i*sw/(float)w),sx1=NOVA_L49_PHOTO_X0+(int)((float)(i+1)*sw/(float)w);
        int sy0=NOVA_L49_PHOTO_Y0+(int)((float)j*sh/(float)h),sy1=NOVA_L49_PHOTO_Y0+(int)((float)(j+1)*sh/(float)h);
        if(sx1<=sx0)sx1=sx0+1;if(sy1<=sy0)sy1=sy0+1;
        uint32_t sr=0,sg=0,sb=0,n=0;
        for(int sy=sy0;sy<sy1&&sy<NOVA_APPROVED_H;sy++)for(int sx=sx0;sx<sx1&&sx<NOVA_APPROVED_W;sx++){
            uint32_t c=nova_approved_palette[nova_approved_pixels[sy*NOVA_APPROVED_W+sx]];sr+=(c>>16)&255u;sg+=(c>>8)&255u;sb+=c&255u;n++;}
        if(!n)continue;
        float d=nova_l49_rrect_d((float)i+0.5f,(float)j+0.5f,(float)w*0.5f,(float)h*0.5f,(float)w*0.5f,(float)h*0.5f,r);
        float cov=0.5f-d;if(cov<=0.0f)continue;
        nova_l49_blend(fb,x+i,y+j,((sr/n)<<16)|((sg/n)<<8)|(sb/n),cov);}
}
/* Les trois icones, dans une case de 80 x 64 pixels. */
static void nova_l49_library_icon(const NOVA_FRAMEBUFFER *f,int x,int y,int kind){
    float X=(float)x,Y=(float)y;
    if(kind==0){ /* Fichiers : trois cartes de verre empilees + planete a anneau */
        nova_l49_glow(f,X+40.0f,Y+34.0f,40.0f,0x3f7dff,0.30f);
        nova_l49_rrect(f,X+26.0f,Y+2.0f,44.0f,50.0f,8.0f,0x7a5cf0,0x3d2a96,0.55f,0xc8b8ff,0.55f);
        nova_l49_rrect(f,X+18.0f,Y+8.0f,44.0f,50.0f,8.0f,0x3d7fe6,0x1e3f94,0.70f,0x9fd6ff,0.65f);
        nova_l49_rrect(f,X+10.0f,Y+14.0f,44.0f,50.0f,8.0f,0x5fd6ff,0x2b6fd0,0.88f,0xe6f8ff,0.90f);
        nova_l49_ring(f,X+32.0f,Y+40.0f,15.0f,5.0f,1.6f,0xe9f7ff,0.85f,0); /* anneau derriere */
        nova_l49_disk(f,X+32.0f,Y+40.0f,8.0f,0xffffff,0x8a7dff,0.95f);
        nova_l49_ring(f,X+32.0f,Y+40.0f,15.0f,5.0f,1.6f,0xe9f7ff,0.85f,1); /* moitie devant la planete */
        nova_l49_star(f,X+72.0f,Y+6.0f,6.0f,0xdff6ff,0.95f);
    }else if(kind==1){ /* Documents : feuille legere, coin plie, quelques lignes d'ecriture */
        nova_l49_glow(f,X+40.0f,Y+32.0f,38.0f,0x6fd0ff,0.25f);
        nova_l49_rrect(f,X+20.0f,Y+2.0f,42.0f,60.0f,7.0f,0xf4fbff,0xc4defc,0.86f,0xffffff,0.85f);
        for(int k=0;k<12;k++)for(int i=0;i<=k;i++)nova_l49_blend(f,x+62-12+i,y+2+k,0x8fbef0,0.85f); /* coin plie */
        nova_l49_rrect(f,X+27.0f,Y+12.0f,20.0f,3.6f,1.8f,0x7b5cff,0x7b5cff,0.90f,0,0.0f);
        static const float len[4]={28.0f,24.0f,28.0f,17.0f};
        for(int k=0;k<4;k++)nova_l49_rrect(f,X+27.0f,Y+22.0f+(float)k*8.0f,len[k],2.6f,1.3f,0x3d7fd6,0x3d7fd6,0.80f,0,0.0f);
        nova_l49_star(f,X+12.0f,Y+12.0f,6.0f,0xdff6ff,0.95f);
    }else{ /* Photos : un vrai petit tirage pose sur un second */
        nova_l49_glow(f,X+40.0f,Y+32.0f,40.0f,0x8a6cff,0.25f);
        nova_l49_rrect(f,X+3.0f,Y+2.0f,62.0f,48.0f,6.0f,0x6c58d8,0x2e2a7a,0.60f,0xc8b8ff,0.60f);
        nova_l49_rrect(f,X+13.0f,Y+12.0f,64.0f,52.0f,5.0f,0xf6fbff,0xdde9fb,0.97f,0xffffff,0.6f);
        nova_l49_photo(f,x+16,y+15,58,38,3.0f);
        nova_l49_star(f,X+70.0f,Y+18.0f,4.0f,0xffffff,0.9f);
    }
}
/* L'ecran ouvert par cette entree : trois cartes + retour. Memes zones cliquables qu'avant. */
static void nova_l47_library_draw(const NOVA_FRAMEBUFFER *f,int selected,int display_mode){
    static const char *const labels[3]={"Fichiers","Documents","Photos"};
    static const char *const hints[3]={"Vos dossiers","Lire vos textes","Voir vos images"};
    static const int apps[3]={APP_FILES,APP_DOCUMENTS,APP_PHOTOS};
    nova_l47_glass(f,96,96,608,418,24,NOVA_L47_TINT,234u,NOVA_L47_EDGE,150u); /* assez dense pour ne pas laisser lire le bureau derriere */
    nova_nf_text(f,130,122,540,"Mes fichiers",26,1,0xffffff,0x0c1d3c);
    nova_nf_text(f,130,162,540,"Choisissez ce que vous voulez ouvrir.",14,0,0x9fdcff,0x0c1d3c);
    int name=display_mode==DISPLAY_XL?20:17;
    for(int i=0;i<3;i++){
        NOVA_UI_RECT r=flow_library_card(i);
        nova_l47_glass(f,r.x,r.y,r.w-6,r.h,16,NOVA_L47_CARD,selected==i?200u:150u,NOVA_L47_EDGE,selected==i?235u:110u);
        if(selected==i)nova_l42_soft_outline(f,r.x,r.y,r.w-6,r.h,16,2.0f,0xd8f6ff,150u);
        (void)apps;nova_l49_library_icon(f,r.x+(r.w-6-80)/2,r.y+14,i); /* L49 : icones cosmiques */
        nova_nf_center(f,r.x,r.y+88,r.w-6,26,labels[i],name,1,0xffffff,0x12305a);
        nova_nf_center(f,r.x,r.y+114,r.w-6,20,hints[i],12,0,0x9fdcff,0x12305a);
    }
    NOVA_UI_RECT back=flow_library_back();
    nova_l47_glass(f,back.x,back.y,back.w,back.h,back.h/2,NOVA_L47_CARD,selected==3?200u:150u,NOVA_L47_EDGE,selected==3?235u:110u);
    if(selected==3)nova_l42_soft_outline(f,back.x,back.y,back.w,back.h,back.h/2,2.0f,0xd8f6ff,150u);
    nova_nf_center(f,back.x,back.y,back.w,back.h,"Retour à l'accueil",15,1,0xffffff,0x12305a);
}
/* ---- L41 : ecran << Applications >> au style clair ----
 * Cartes blanches arrondies, pastille de couleur + lettre, nom + description,
 * bouton << Ouvrir >> sur la carte choisie, bouton violet << Accueil >>.
 * Memes zones cliquables qu'avant : desktop_tile_rect() et flow_legacy_rect(). */
static void nova_l41_apps_draw(const NOVA_FRAMEBUFFER *f,int selected,int gaze,int display_mode){
    static const char *const names[NOVA_APP_COUNT]={"Paramètres","Fichiers","Accessibilité","Réseau","NOVA WEB","À propos","Documents","Photos"};
    static const char *const descs[NOVA_APP_COUNT]={"Texte, contraste, matériel du PC","Vos dossiers et fichiers","Loupe, grand pointeur, clavier à l'écran","Connexion filaire et Wi-Fi","Naviguer sur Internet","Version et informations","Lire vos documents","Voir vos images"};
    static const char letters[NOVA_APP_COUNT]={'P','F','A','R','W','i','D','I'};
    static const uint32_t colors[NOVA_APP_COUNT]={0x1a73e8,0xe37400,0x8430ce,0x188038,0x1967d2,0x5f6368,0x12a4af,0xd01884};
    int W=(int)f->width,H=(int)f->height;
    uint32_t bg=DM_BG,card=DM_CARD;
    fill(f,0,48,W,H-48,bg);
    int fx,fy,fw,fh;flow_legacy_rect(f,&fx,&fy,&fw,&fh);
    nova_nf_text(f,32,60,fx-48,"Applications",26,1,DM_TEXT,bg);
    nova_nf_text(f,32,96,fx-48,gaze?"Regard actif : fixez une application 900 ms.":"Cliquez sur une application, ou Tab / flèches puis Entrée.",14,0,DM_GREY,bg);
    nova_aa_round(f,fx,fy,fw,fh,fh/2,0x7b2fd0,bg);
    nova_nf_center(f,fx,fy,fw,fh,"Accueil",15,1,0xffffff,0x7b2fd0);
    int nameSize=display_mode==DISPLAY_NORMAL?17:(display_mode==DISPLAY_XL?21:19);
    int descSize=display_mode==DISPLAY_NORMAL?13:(display_mode==DISPLAY_XL?15:14);
    for(int i=0;i<NOVA_APP_COUNT;i++){
        int x,y,w,h;desktop_tile_rect(f,i,&x,&y,&w,&h);int sel=i==selected;
        if(sel)nova_aa_frame(f,x,y,w,h,14,2,DM_BLUE,card,bg);
        else nova_aa_frame(f,x,y,w,h,14,1,DM_ROWLINE,card,bg);
        if(gaze&&sel)nova_aa_frame(f,x+5,y+5,w-10,h-10,10,2,0xf9ab00,card,card);
        int cy=y+h/2,cx=x+40;
        nova_aa_disk(f,(float)cx,(float)cy,24,colors[i],card);
        char l[2]={letters[i],0};nova_nf_center(f,cx-24,cy-24,48,48,l,20,1,0xffffff,colors[i]);
        int unavailable=nova_app_unavailable(i);
        int archive=nova_is_autonomous&&i==APP_FILES&&!nova_local_ready;
        const char *d=descs[i];uint32_t dc=DM_GREY;
        if(unavailable){d="Pas encore disponible";dc=0xb06000;}
        else if(archive){d=nova_boot_context.initrd_status==NOVA_INITRD_MISSING?"Archive de fichiers absente":"Archive de fichiers illisible";dc=0xb06000;}
        int tx=x+78,maxw=w-78-14;
        int bw=78,bh=24,bx=x+w-bw-14,by=cy+2;
        nova_nf_text(f,tx,cy-nameSize-4,maxw,names[i],nameSize,1,DM_TEXT,card);
        if(sel&&!unavailable){
            nova_nf_text(f,tx,cy+5,bx-tx-8,d,descSize,0,dc,card);
            nova_aa_round(f,bx,by,bw,bh,bh/2,DM_BLUE,card);
            nova_nf_center(f,bx,by,bw,bh,"Ouvrir",13,1,0xffffff,DM_BLUE);
        }else nova_nf_text(f,tx,cy+5,maxw,d,descSize,0,dc,card);
    }
    nova_nf_text(f,32,H-30,W-64,gaze?"Canal regard non actif":"Bouton Accueil (en haut à droite) : retour au bureau   ·   Touche I : Accessibilité",12,0,DM_GREY,bg);
}
/* L36 : meme apparence pour toutes les fenetres. Les anciennes fenetres
 * (fond nuit, texte clair) sont converties au theme clair des Parametres :
 * fond clair, texte fonce, couleurs gardees mais assombries pour etre lisibles.
 * La zone d'image des Photos n'est pas touchee. */
static void nova_l36_title(const NOVA_FRAMEBUFFER *f,int app){
    static const char *names[NOVA_APP_COUNT]={"Paramètres","Fichiers","Accessibilité","Réseau","NOVA WEB","À propos","Documents","Photos"};
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fill(f,x+12,y+8,w-70,34,DM_TITLE);
    nova_nf_text(f,x+18,y+15,w-90,(app>=0&&app<NOVA_APP_COUNT)?names[app]:"NOVA",16,1,0xeafaff,DM_TITLE);
    fill(f,x+w-50,y+5,38,36,DM_TITLE);nova_aa_round(f,x+w-46,y+8,32,30,8,0x24527c,DM_TITLE);
    float qx=(float)(x+w-30),qy=(float)(y+23);
    nova_aa_line(f,qx-6,qy-6,qx+6,qy+6,2.2f,0xeafaff,0x24527c);nova_aa_line(f,qx+6,qy-6,qx-6,qy+6,2.2f,0xeafaff,0x24527c);
}
static void nova_l36_lightify(const NOVA_FRAMEBUFFER *f,int app){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    volatile uint32_t *pixels=(volatile uint32_t *)(uintptr_t)f->address;
    uint32_t bgr=nova_high_contrast?255u:248u,bgg=nova_high_contrast?255u:249u,bgb=nova_high_contrast?255u:250u;
    for(int yy=y+44;yy<y+h-2;yy++)for(int xx=x+3;xx<x+w-3;xx++){
        if(xx<0||yy<0||(uint32_t)xx>=f->width||(uint32_t)yy>=f->height)continue;
        if(app==APP_PHOTOS&&xx>=x+20&&xx<x+w-20&&yy>=y+126&&yy<y+h-132)continue;
        uint64_t i=(uint64_t)(uint32_t)yy*f->stride+(uint32_t)xx;uint32_t v=pixels[i];
        int r=f->type==0u?(int)(v&255u):(int)((v>>16)&255u),g=(int)((v>>8)&255u),b=f->type==0u?(int)((v>>16)&255u):(int)(v&255u);
        int Y=(r*77+g*150+b*29)>>8,t=(Y-28)*256/182;if(t<0)t=0;if(t>256)t=256;
        int mx=r>g?(r>b?r:b):(g>b?g:b),mn=r<g?(r<b?r:b):(g<b?g:b),sat=mx?(mx-mn)*256/mx:0;
        int k=nova_high_contrast?60:105;
        int dr=mx?r*k/mx:0,dg=mx?g*k/mx:0,db=mx?b*k/mx:0;int nr=nova_high_contrast?0:32,ng=nova_high_contrast?0:33,nb=nova_high_contrast?0:36;
        dr=(nr*(256-sat)+dr*sat)>>8;dg=(ng*(256-sat)+dg*sat)>>8;db=(nb*(256-sat)+db*sat)>>8;
        uint32_t R=(uint32_t)(((int)bgr*(256-t)+dr*t)>>8),G=(uint32_t)(((int)bgg*(256-t)+dg*t)>>8),B=(uint32_t)(((int)bgb*(256-t)+db*t)>>8);
        pixels[i]=px(f,(R<<16)|(G<<8)|B);
    }
    nova_l36_title(f,app);
}
static void nova_window_contrast(const NOVA_FRAMEBUFFER *f,int app){
    if(app==APP_FILES||app==APP_NETWORK||app==APP_ABOUT||app==APP_DOCUMENTS||app==APP_PHOTOS){nova_l36_lightify(f,app);return;}
    if(!nova_high_contrast)return;int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    volatile uint32_t *pixels=(volatile uint32_t *)(uintptr_t)f->address;
    for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++){
        if(xx<0||yy<0||(uint32_t)xx>=f->width||(uint32_t)yy>=f->height)continue;
        if(app==APP_PHOTOS&&xx>=x+20&&xx<x+w-20&&yy>=y+126&&yy<y+h-132)continue;
        uint32_t value=pixels[(uint64_t)(uint32_t)yy*f->stride+(uint32_t)xx];
        uint32_t r=f->type==0u?value&255u:(value>>16)&255u,g=(value>>8)&255u,b=f->type==0u?(value>>16)&255u:value&255u;
        uint32_t light=(r*77u+g*150u+b*29u)>>8;
        pixels[(uint64_t)(uint32_t)yy*f->stride+(uint32_t)xx]=px(f,light>=128u?0xffffffu:light>=64u?0x76889au:0x000000u);
    }
}
static void nova_note_context(int app){
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){nova_r7_note_context(app);return;}
#endif
    size_t length=0;const uint8_t *title=0;
    if(app==APP_DOCUMENTS&&docs_has_document()){title=docs_title_u8(&length);copy_text(nova_context_id,33,docs_state.docid);nova_context_catrev=docs_state.catrev;}
    else if(app==APP_PHOTOS&&photos_has_image()){title=photos_title_u8(&length);copy_text(nova_context_id,33,photos_state.id);nova_context_catrev=photos_state.catrev;}
    if(!title||!length||length>1024u)return;
    for(size_t i=0;i<length;i++)nova_context_title[i]=title[i];nova_context_title[length]=0;nova_context_title_len=length;nova_context_app=app;
}
static int nova_resume_target(void){
    if(nova_context_title_len&&(nova_context_app==APP_DOCUMENTS||nova_context_app==APP_PHOTOS))return nova_context_app;
    return files_state.ready&&files_state.kind==1?APP_FILES:-1;
}
static const uint8_t *nova_resume_title(size_t *length){
    if(nova_context_title_len){if(length)*length=nova_context_title_len;return nova_context_title;}
    if(length)*length=files_state.ready&&files_state.kind==1?docs_len(files_state.title):0;return (const uint8_t *)files_state.title;
}
/* Activation is shared with resume without producing an extra OPEN record. */
static int nova_app_activate(int target,int *mode){
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
    nova_vkey_about_reset();
#endif
    nova_route_app=target;nova_route_parent=-1;
#if NOVA_NATIVE_R81
    if(target==APP_SETTINGS)nova_r81_update_ui.visible=0;
#endif
    if(nova_app_unavailable(target))return nova_route_app;
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&(target==APP_DOCUMENTS||target==APP_PHOTOS)){nova_r7_start_app(target,*mode);nova_note_context(target);return nova_route_app;}
#endif
    if(target==APP_FILES)files_start();else if(target==APP_WEB)web_start();else if(target==APP_NETWORK)network_refresh();
    else if(target==APP_DOCUMENTS)docs_start(*mode);else if(target==APP_PHOTOS)photos_start();
    nova_note_context(target);return nova_route_app;
}
#if NOVA_NATIVE_R7
static void nova_l33_web_opened(void);
#else
static void nova_l33_web_opened(void){}
#endif
static int nova_app_open(int target,int origin,int *mode){
    if(!mode||target<0||target>=NOVA_APP_COUNT){nova_route_event(NOVA_EVENT_OPEN,nova_route_app,origin,NOVA_EVENT_REJECTED);return nova_route_app;}
    (void)nova_app_activate(target,mode);
    if(target==APP_WEB)nova_l33_web_opened();
    /* OPEN means application activation, not successful document/network I/O. */
    nova_route_event(NOVA_EVENT_OPEN,target,origin,NOVA_EVENT_OK);return nova_route_app;
}
static int nova_app_open_item(int route,const char *id,uint32_t catrev,int origin,int *mode){
    if(!mode||nova_route_app!=APP_FILES||!id||!docs_id(id)||!catrev||(route!=NOVA_FILE_DOC&&route!=NOVA_FILE_IMG)){
        nova_route_event(NOVA_EVENT_OPEN,route==NOVA_FILE_DOC?APP_DOCUMENTS:route==NOVA_FILE_IMG?APP_PHOTOS:nova_route_app,origin,NOVA_EVENT_REJECTED);return nova_route_app;
    }
    int accepted=0,target=route==NOVA_FILE_DOC?APP_DOCUMENTS:APP_PHOTOS;
    if(route==NOVA_FILE_DOC){
        docs_set_mode(*mode);if(!docs_state.ready)docs_start(*mode);
        if(docs_state.ready){uint32_t before=docs_state.rev;docs_open_id(id);accepted=docs_state.rev>before&&docs_has_document()&&docs_eq(docs_state.docid,id);}
    }else{
        photos_start();if(photos_state.loaded){uint32_t before=photos_state.rev;photos_open_id(catrev,id);accepted=photos_state.rev>before&&photos_has_image()&&photos_equal(photos_state.id,id);}
    }
    if(!accepted){files_error(route==NOVA_FILE_DOC?(docs_status[0]?docs_status:"DOCUMENT NON OUVERT."):(photos_state.status[0]?photos_state.status:"PHOTO NON OUVERTE."));nova_route_parent=-1;nova_route_event(NOVA_EVENT_OPEN,target,origin,NOVA_EVENT_FAILED);return APP_FILES;}
    nova_route_parent=APP_FILES;nova_route_app=target;nova_note_context(target);
    nova_route_event(NOVA_EVENT_OPEN,target,origin,NOVA_EVENT_OK);
    return nova_route_app;
}
static int nova_app_close_from(int origin){
    int previous=nova_route_app;
    if(previous==APP_NETWORK)nova_wifi_form_reset(&nova_wifi_form_l14);
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
    if(previous==APP_ABOUT)nova_vkey_about_reset();
#endif
#if NOVA_NATIVE_R81
    if(previous==APP_SETTINGS&&nova_r81_update_ui.visible){nova_r81_update_ui.visible=0;return APP_SETTINGS;}
#endif
    nova_route_app=nova_route_parent==APP_FILES&&files_state.ready?APP_FILES:-1;nova_route_parent=-1;
#if NOVA_NATIVE_R8
    /* The explicit desktop return always rejoins the approved cosmic home.
     * A reader opened by Files keeps its real parent and reading selection. */
    if(nova_route_app<0){
        if(previous==APP_NETWORK||flow_mode!=FLOW_LIBRARY)flow_mode=FLOW_HOME;flow_home_focus=flow_home_hover=-1;dock_keyboard_focus=-1;
        if(dock_hover>=0){dock_hover=-1;dock_retarget=1;}
    }
#endif
    if(previous>=0&&previous!=nova_route_app){nova_route_event(NOVA_EVENT_BACK,previous,origin,NOVA_EVENT_OK);
        if(nova_is_autonomous&&nova_diag_enabled){char line[40];copy_text(line,sizeof(line),"NOVA5|CLOSE|");int p=12;append_uint(line,&p,(uint32_t)previous);line[p]=0;nova_diag_emit(line);}}
    return nova_route_app;
}
int nova_app_close(void){return nova_app_close_from(ORIGIN_NONE);}
static int nova_app_resume(int origin,int *mode){
    int target=nova_resume_target();if(target<0||!mode){nova_route_event(NOVA_EVENT_RESUME,nova_route_app,origin,NOVA_EVENT_REJECTED);return nova_route_app;}
    if(target==APP_FILES){(void)nova_app_activate(target,mode);nova_route_event(NOVA_EVENT_RESUME,target,origin,files_state.ready&&files_state.kind==1?NOVA_EVENT_OK:NOVA_EVENT_FAILED);return nova_route_app;}
    nova_route_app=target;nova_route_parent=-1;
    int accepted=0;
#if NOVA_NATIVE_R7
    if(nova_is_autonomous){accepted=nova_r7_reader_resume(target,*mode);nova_route_event(NOVA_EVENT_RESUME,target,origin,accepted?NOVA_EVENT_OK:NOVA_EVENT_FAILED);return nova_route_app;}
#endif
    if(target==APP_DOCUMENTS){docs_set_mode(*mode);if(docs_resume_available()){uint32_t before=docs_state.rev;docs_resume();accepted=docs_state.rev>before&&docs_has_document()&&docs_eq(docs_state.docid,nova_context_id);}else docs_start(*mode);}
    else if(!photos_has_image()||!photos_equal(photos_state.id,nova_context_id))photos_open_id(nova_context_catrev,nova_context_id);
    else (void)photos_resume();
    if(target==APP_PHOTOS)accepted=photos_has_image()&&photos_equal(photos_state.id,nova_context_id);
    nova_note_context(target);nova_route_event(NOVA_EVENT_RESUME,target,origin,accepted?NOVA_EVENT_OK:NOVA_EVENT_FAILED);return nova_route_app;
}
static int nova_app_action(int app,int action,int origin,int *mode){
    if(!mode||app<0||app>=NOVA_APP_COUNT)return nova_route_app;nova_route_app=app;
    if(nova_app_unavailable(app))return nova_route_app;
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&(app==APP_DOCUMENTS||app==APP_PHOTOS)){
        if(nova_r7_reader_command(app,action))return nova_app_close_from(origin);return nova_route_app;
    }
#endif
    if(app==APP_FILES){
#if NOVA_NATIVE_R7
        if(nova_is_autonomous){int routed=nova_r7_open_file(action,origin);if(routed>=-1)return routed;}
#endif
        int index=action==FILE_ACT_SELECT?files_state.selected:action>=FILE_ACT_ROW&&action<FILE_ACT_ROW+files_state.count?action-FILE_ACT_ROW:-1;
        if(index>=0&&index<files_state.count&&!files_state.kind){files_state.selected=index;if(files_state.routes[index])return nova_app_open_item(files_state.routes[index],files_state.opaque_ids[index],files_state.catalog_revs[index],origin,mode);}
        if(files_perform_action(action))return nova_app_close_from(origin);
    }else if(app==APP_DOCUMENTS){uint32_t before=docs_state.rev;if(docs_perform_action(action))return nova_app_close_from(origin);if(docs_state.rev>before)nova_note_context(app);}
    else if(app==APP_PHOTOS){uint32_t before=photos_state.rev;if(photos_perform_action(action))return nova_app_close_from(origin);if(photos_state.rev>before)nova_note_context(app);}
    else if(app==APP_WEB){if(web_perform_action(action))return nova_app_close_from(origin);}
    else if(app==APP_NETWORK){if(network_perform_action(action))return nova_app_close_from(origin);}
    return nova_route_app;
}
static int nova_app_mouse(const NOVA_FRAMEBUFFER *f,int app,int x,int y,int origin,int *mode){
    if(!mode||app<0||app>=NOVA_APP_COUNT)return nova_route_app;nova_route_app=app;
#if NOVA_VKEY_ABOUT_RESEARCH && NOVA_VIRTUAL_AZERTY_R816
    if(app==APP_ABOUT&&nova_is_autonomous&&nova_input_usb_only&&nova_vkey_about_mouse(f,x,y))return app;
#endif
#if NOVA_NATIVE_R81
    if(app==APP_SETTINGS){
        if(nova_r81_update_ui.visible){
            if(close_at(f,x,y)){
                if(nova_r81_update_ui.detail_open){nova_r81_update_ui.detail_open=0;return app;}
                return nova_app_close_from(origin);
            }
            nova_r81_update_mouse(f,x,y);return app;
        }
        if(nova_ui_contains(nova_r81_update_entry_rect(f),x,y)){nova_r81_update_open();return app;}
        if(nova_ui_contains(nova_l13_network_entry_rect(f),x,y))
            return nova_app_open(APP_NETWORK,origin,mode);
    }
#endif
    if(nova_app_unavailable(app))return close_at(f,x,y)?nova_app_close_from(origin):app;
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&(app==APP_DOCUMENTS||app==APP_PHOTOS)){if(nova_r7_reader_mouse(f,app,x,y))return nova_app_close_from(origin);return app;}
    if(nova_is_autonomous&&app==APP_NETWORK){
        if(close_at(f,x,y))return nova_app_close_from(origin);
        return app; /* L49 : ecran d'etat reel ; l'ancien pont Wi-Fi Windows (simulateur) n'est plus affiche */
        if(nova_wifi_form_l14.phase!=NOVA_WIFI_FORM_LIST){
            int cmd=nova_l14_form_button(f,x,y);
            if(cmd==2){nova_wifi_form_reset(&nova_wifi_form_l14);return app;}
            if(cmd==1){
                if(nova_wifi_form_l14.phase==NOVA_WIFI_FORM_MOCK)nova_wifi_form_reset(&nova_wifi_form_l14);
                else if(nova_wifi_form_confirm(&nova_wifi_form_l14))nova_r7_trace("WIFI_MOCK",1u,0u,0u);
                return app;
            }
            return app;
        }
        int nx,ny,nw,nh;window_rect(f,&nx,&ny,&nw,&nh);
        if(inside(x,y,nx+nw-176,ny+214,152,28)){nova_wifi_host_request();return app;}
        if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND){
            int item_width=nova_wifi_host.advertised>3?nw-226:nw-48;
            for(int i=0;i<3;i++){
                int idx=i+3*nova_wifi_page_l13;
                if(idx<nova_wifi_host.received&&inside(x,y,nx+24,ny+244+i*22,item_width,22)){
                    if(nova_wifi_choice_pick(&nova_wifi_choice_l14,&nova_wifi_host,idx)){
                        nova_wifi_form_start(&nova_wifi_form_l14);
                        nova_r7_trace("WIFI_CHOICE",(uint32_t)(idx+1),(uint32_t)nova_wifi_host.received,0u);
                    }
                    return app;
                }
            }
        }
        if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND&&nova_wifi_host.advertised>3&&
           inside(x,y,nx+nw-176,ny+279,152,28)){nova_wifi_page_l13=!nova_wifi_page_l13;return app;}
#if NOVA_NATIVE_R8
        (void)nova_r8_diag_mouse(f,x,y);
#endif
        return app;
    }
#endif
    if(app==APP_FILES)return nova_app_action(app,files_mouse_action(f,x,y),origin,mode);
    if(app==APP_DOCUMENTS)return nova_app_action(app,docs_mouse_action(f,x,y),origin,mode);
    if(app==APP_PHOTOS){if(nova_app_close_hit(f,x,y))return nova_app_close_from(origin);return nova_app_action(app,photos_mouse_action(f,x,y),origin,mode);}
    if(app==APP_WEB)return nova_app_action(app,web_mouse_action(f,x,y),origin,mode);
    if(app==APP_NETWORK)return nova_app_action(app,network_mouse_action(f,x,y),origin,mode);
#if NOVA_NATIVE_R81 && NOVA_L32_DM
    if(app==APP_ACCESS){
        if(nova_l33_access_mouse(f,x,y,mode,origin))return app;
        if(close_at(f,x,y))return nova_app_close_from(origin);return app;
    }
#endif
    if(app==APP_SETTINGS||app==APP_ACCESS){
        int size=settings_mode_at(f,x,y);if(size>=0){(void)nova_preferences_set_from(CFG_FIELD_SIZE,size,mode,origin);return app;}
        for(int field=1;field<=4;field++)if(nova_ui_contains(nova_preference_rect(f,field),x,y)){
            if(field==1)(void)nova_preferences_set_from(CFG_FIELD_MOTION,!dock_motion_reduced,mode,origin);
            else if(field==2)(void)nova_preferences_set_from(CFG_FIELD_CONTRAST,!nova_high_contrast,mode,origin);
            else if(field==3)(void)nova_preferences_load(mode);else if(!nova_is_autonomous&&cfg_recover())nova_preferences_apply(mode);return app;
        }
    }
    if(close_at(f,x,y))return nova_app_close_from(origin);return app;
}
static int nova_app_key(int app,int action,char input,int backspace,int tab,int escape,int release,int origin,int *mode){
    if(release){if(action==5)nova_route_enter_held=0;if(input=='m'||input=='M')motion_key_event(1);if(input=='c'||input=='C')nova_contrast_key_down=0;return nova_route_app;}
    if(action==5&&nova_route_enter_held)return nova_route_app;if(action==5)nova_route_enter_held=1;
    if(!mode||app<0||app>=NOVA_APP_COUNT)return nova_route_app;nova_route_app=app;
#if NOVA_NATIVE_R81
    if(app==APP_SETTINGS){
        if(nova_r81_update_ui.visible){
            if(escape||backspace||input=='q'||input=='Q'){
                if(nova_r81_update_ui.detail_open){nova_r81_update_ui.detail_open=0;return app;}
                return nova_app_close_from(origin);
            }
            if((input=='e'||input=='E')&&!nova_r81_update_ui.detail_open){
                (void)nova_l07_open_ethernet();return app;
            }
            if(input=='d'||input=='D'||(action==5&&!nova_r81_update_ui.detail_open)){
                if(!nova_r81_update_ui.detail_open && !nova_r81_update_ui.usb_mode &&
                   nova_r81_update_ui.scan.record_count){
                    unsigned idx=nova_r81_update_ui.selected_index;
                    if(idx>=nova_r81_update_ui.scan.record_count)idx=0;
                    nova_r81_update_ui.detail_index=idx;nova_r81_update_ui.detail_open=1;
                }
                return app;
            }
            if(nova_r81_update_ui.detail_open && (input=='t'||input=='T'||action==5)){
                nova_r81_update_command(NOVA_R81_UPDATE_CHECK);return app;
            }
            if(!nova_r81_update_ui.detail_open && (action==1||action==2)){
                nova_l07_select(action==2?1:-1);return app;
            }
            if(input=='r'||input=='R')nova_r81_update_command(NOVA_R81_UPDATE_REFRESH);
            else if(action==3)nova_r81_update_command(NOVA_R81_UPDATE_PREV);
            else if(action==4)nova_r81_update_command(NOVA_R81_UPDATE_NEXT);
            return app;
        }
        if(input=='u'||input=='U'){nova_r81_update_open();return app;}
        if(input=='n'||input=='N')return nova_app_open(APP_NETWORK,origin,mode);
    }
#endif
    if(nova_app_unavailable(app)){if(escape||input=='q'||input=='Q'||action==5)return nova_app_close_from(origin);return app;}
#if NOVA_NATIVE_R7
    if(nova_is_autonomous&&(app==APP_DOCUMENTS||app==APP_PHOTOS)){if(nova_r7_reader_key(app,action,input,backspace,escape))return nova_app_close_from(origin);return app;}
    if(nova_is_autonomous&&app==APP_NETWORK){
        /* Modal accepts typed text incl. R and Q; no shortcut may intercept a
           passphrase character, and no actual character reaches any log. */
        if(nova_wifi_form_l14.phase==NOVA_WIFI_FORM_ENTRY){
            if(escape){nova_wifi_form_reset(&nova_wifi_form_l14);return app;}
            if(backspace){nova_wifi_form_erase(&nova_wifi_form_l14);return app;}
            if(action==5){if(nova_wifi_form_confirm(&nova_wifi_form_l14))nova_r7_trace("WIFI_MOCK",1u,0u,0u);return app;}
            (void)nova_wifi_form_type(&nova_wifi_form_l14,input);
            return app;
        }
        if(nova_wifi_form_l14.phase==NOVA_WIFI_FORM_MOCK){
            if(escape||backspace||action==5){nova_wifi_form_reset(&nova_wifi_form_l14);return app;}
            return app;
        }
        if(escape||backspace||input=='q'||input=='Q')return nova_app_close_from(origin);
        if(input=='r'||input=='R')return app; /* L49 : plus de pont Wi-Fi Windows */
        if(nova_wifi_host.state==NOVA_HOST_WIFI_FOUND){
            if(action==1||action==2||action==5){
                int result=action==5 ?
                    nova_wifi_choice_pick(&nova_wifi_choice_l14,&nova_wifi_host,
                        nova_wifi_choice_l14.index<0?3*nova_wifi_page_l13:nova_wifi_choice_l14.index):
                    nova_wifi_choice_move(&nova_wifi_choice_l14,&nova_wifi_host,action==1?-1:1);
                if(result){nova_wifi_page_l13=nova_wifi_choice_l14.index/3;
                    if(action==5)nova_wifi_form_start(&nova_wifi_form_l14);
                    nova_r7_trace("WIFI_CHOICE",(uint32_t)(nova_wifi_choice_l14.index+1),
                                  (uint32_t)nova_wifi_host.received,0u);}
                return app;
            }
            if(nova_wifi_host.advertised>3){
                if(action==3)nova_wifi_page_l13=0;
                if(action==4)nova_wifi_page_l13=1;
            }
        }
        return app;
    }
#endif
    if(app==APP_FILES){
        int command=FILE_ACT_NONE;
        if(tab&&files_state.count&&!files_state.kind){files_state.selected=(files_state.selected+1)%files_state.count;return app;}
        if(action==1)command=FILE_ACT_SELECT_UP;else if(action==2)command=FILE_ACT_SELECT_DOWN;else if(action==3)command=FILE_ACT_PREV;else if(action==4)command=FILE_ACT_NEXT;
        else if(action==5)command=FILE_ACT_SELECT;else if(backspace)command=FILE_ACT_UP;else if(escape||input=='q'||input=='Q')command=FILE_ACT_LEAVE;else if(input=='r'||input=='R')command=FILE_ACT_REFRESH;
        return nova_app_action(app,command,origin,mode);
    }
    if(app==APP_DOCUMENTS)return nova_app_action(app,escape?DOC_ACT_LEAVE:backspace&&!docs_query_focus?DOC_ACT_BACK:docs_key_action(action,input,backspace,tab),origin,mode);
    if(app==APP_PHOTOS)return nova_app_action(app,escape?PHOTO_ACT_LEAVE:photos_key_action(action,input,backspace,tab),origin,mode);
    if(app==APP_WEB)return nova_app_action(app,nova_web_input_action(action,input,backspace,tab,escape,0),origin,mode);
    if(app==APP_NETWORK)return nova_app_action(app,network_key_event(&nova_route_navigation,action,input,backspace,escape,0),origin,mode);
    if(escape||input=='q'||input=='Q')return nova_app_close_from(origin);
    if(app==APP_SETTINGS||app==APP_ACCESS){
        if(input=='m'||input=='M'){if(!motion_key_down){motion_key_down=1;(void)nova_preferences_set_from(CFG_FIELD_MOTION,!dock_motion_reduced,mode,origin);}}
        else if(input=='c'||input=='C'){if(!nova_contrast_key_down){nova_contrast_key_down=1;(void)nova_preferences_set_from(CFG_FIELD_CONTRAST,!nova_high_contrast,mode,origin);}}
        else if(input=='l'||input=='L')(void)nova_preferences_load(mode);
#if NOVA_NATIVE_R81 && NOVA_L32_DM
        else if(app==APP_ACCESS&&(input=='p'||input=='P'))nova_l33_access_toggle(L33_BIGPTR,mode,origin);
        else if(app==APP_ACCESS&&(input=='k'||input=='K'))nova_l33_access_toggle(L33_VKEY,mode,origin);
        else if(app==APP_ACCESS&&(input=='z'||input=='Z'))nova_l33_access_toggle(L33_LOUPE,mode,origin);
        else if(app==APP_ACCESS&&(input=='g'||input=='G'))nova_l33_access_toggle(L33_EASY,mode,origin);
        else if(app==APP_ACCESS&&tab)nova_l33_tab=(nova_l33_tab+1)%3;
#endif
        else if(input=='h'||input=='H'){if(!nova_is_autonomous&&cfg_recover())nova_preferences_apply(mode);}
        else if(action==3||action==4||action==5)(void)nova_preferences_set_from(CFG_FIELD_SIZE,(*mode+(action==3?2:1))%3,mode,origin);
    }else if(action==5)return nova_app_close_from(origin);return app;
}
static int nova_tools_key(int *selected,int action,char input,int tab,int release,int origin,int *mode){
    if(release){if(action==5)nova_route_enter_held=0;return nova_route_app;}
    if(!selected||!mode)return nova_route_app;
    if(*selected<0||*selected>=NOVA_APP_COUNT)*selected=0;
    if(input=='f'||input=='F'){flow_mode=FLOW_HOME;return -1;}
    if(tab)*selected=(*selected+1)%NOVA_APP_COUNT;
    else if(action==1)*selected=(*selected+NOVA_APP_COUNT-2)%NOVA_APP_COUNT;
    else if(action==2)*selected=(*selected+2)%NOVA_APP_COUNT;
    else if(action==3||action==4)*selected=(*selected%2)?*selected-1:*selected+1;
    else if(action==7)return nova_app_open(APP_ACCESS,origin,mode);
    else if(action==5){if(nova_route_enter_held)return nova_route_app;nova_route_enter_held=1;return nova_app_open(*selected,origin,mode);}
    return nova_route_app;
}

static char azerty_char_set1(uint8_t s){
    if(s>=0x02&&s<=0x0b){static const char d[]="1234567890";return d[s-0x02];}
    switch(s){case 0x10:return'a';case 0x11:return'z';case 0x12:return'e';case 0x13:return'r';case 0x14:return't';case 0x15:return'y';case 0x16:return'u';case 0x17:return'i';case 0x18:return'o';case 0x19:return'p';case 0x1e:return'q';case 0x1f:return's';case 0x20:return'd';case 0x21:return'f';case 0x22:return'g';case 0x23:return'h';case 0x24:return'j';case 0x25:return'k';case 0x26:return'l';case 0x27:return'm';case 0x2c:return'w';case 0x2d:return'x';case 0x2e:return'c';case 0x2f:return'v';case 0x30:return'b';case 0x31:return'n';case 0x39:return' ';case 0x34:return'.';case 0x35:return'/';case 0x0c:return'-';default:return 0;}
}
static uint8_t password_scan1(uint8_t scan,int set2){
    if(!set2)return scan;
    static const uint8_t pairs[][2]={
        {0x16,0x02},{0x1e,0x03},{0x26,0x04},{0x25,0x05},{0x2e,0x06},{0x36,0x07},{0x3d,0x08},{0x3e,0x09},{0x46,0x0a},{0x45,0x0b},{0x4e,0x0c},{0x55,0x0d},
        {0x15,0x10},{0x1d,0x11},{0x24,0x12},{0x2d,0x13},{0x2c,0x14},{0x35,0x15},{0x3c,0x16},{0x43,0x17},{0x44,0x18},{0x4d,0x19},{0x54,0x1a},{0x5b,0x1b},
        {0x1c,0x1e},{0x1b,0x1f},{0x23,0x20},{0x2b,0x21},{0x34,0x22},{0x33,0x23},{0x3b,0x24},{0x42,0x25},{0x4b,0x26},{0x4c,0x27},{0x52,0x28},{0x0e,0x29},{0x5d,0x2b},
        {0x1a,0x2c},{0x22,0x2d},{0x21,0x2e},{0x2a,0x2f},{0x32,0x30},{0x31,0x31},{0x3a,0x32},{0x41,0x33},{0x49,0x34},{0x4a,0x35},{0x29,0x39},{0x61,0x56},
        {0x6c,0x47},{0x75,0x48},{0x7d,0x49},{0x7b,0x4a},{0x6b,0x4b},{0x73,0x4c},{0x74,0x4d},{0x79,0x4e},{0x69,0x4f},{0x72,0x50},{0x7a,0x51},{0x70,0x52},{0x71,0x53},{0x7c,0x37}
    };
    for(unsigned i=0;i<sizeof(pairs)/sizeof(pairs[0]);i++)if(pairs[i][0]==scan)return pairs[i][1];
    return 0;
}
static char password_char(uint8_t scan,int ext,int set2,int shift,int caps,int altgr){
    uint8_t key=password_scan1(scan,set2);
    if(ext)return key==0x35?'/':0;
    if(altgr){
        switch(key){case 0x03:return '~';case 0x04:return '#';case 0x05:return '{';case 0x06:return '[';case 0x07:return '|';case 0x08:return '`';case 0x09:return '\\';case 0x0a:return '^';case 0x0b:return '@';case 0x0c:return ']';case 0x0d:return '}';default:return 0;}
    }
    if(key>=0x02&&key<=0x0d){
        static const char normal[12]={'&',0,'"','\'','(','-',0,'_',0,0,')','='};
        static const char shifted[12]={'1','2','3','4','5','6','7','8','9','0',0,'+'};
        return shift?shifted[key-0x02]:normal[key-0x02];
    }
    char c=azerty_char_set1(key);
    if(c>='a'&&c<='z')return (shift^caps)?(char)(c-'a'+'A'):c;
    switch(key){
        case 0x1a:return shift?0:'^';case 0x1b:return shift?0:'$';case 0x28:return shift?'%':0;
        case 0x2b:return shift?0:'*';case 0x32:return shift?'?':',';case 0x33:return shift?'.':';';
        case 0x34:return shift?'/':':';case 0x35:return shift?0:'!';case 0x56:return shift?'>':'<';case 0x39:return ' ';
        case 0x47:return '7';case 0x48:return '8';case 0x49:return '9';case 0x4b:return '4';case 0x4c:return '5';case 0x4d:return '6';
        case 0x4f:return '1';case 0x50:return '2';case 0x51:return '3';case 0x52:return '0';case 0x53:return '.';
        case 0x4a:return '-';case 0x4e:return '+';case 0x37:return '*';default:return 0;
    }
}
typedef struct {int shift_bits,caps,caps_held,altgr,left_alt,ctrl_bits;} NOVA_MODIFIERS;
static int keyboard_modifier(NOVA_MODIFIERS *m,uint8_t scan,int ext,int set2,int release){
    int left_shift=!ext&&scan==(set2?0x12:0x2a),right_shift=!ext&&scan==(set2?0x59:0x36);
    if(left_shift||right_shift){int bit=left_shift?1:2;if(release)m->shift_bits&=~bit;else m->shift_bits|=bit;return 1;}
    if(!ext&&scan==(set2?0x58:0x3a)){if(release)m->caps_held=0;else if(!m->caps_held){m->caps=!m->caps;m->caps_held=1;}return 1;}
    if(scan==(set2?0x11:0x38)){if(ext)m->altgr=!release;else m->left_alt=!release;return 1;}
    if(scan==(set2?0x14:0x1d)){int bit=ext?2:1;if(release)m->ctrl_bits&=~bit;else m->ctrl_bits|=bit;return 1;}
    return 0;
}

static int keyboard_action(uint8_t scan,int ext,int set2){
    if(set2){if(ext){if(scan==0x75)return 1;if(scan==0x72)return 2;if(scan==0x6b)return 3;if(scan==0x74)return 4;if(scan==0x5a)return 5;}else{if(scan==0x5a)return 5;if(scan==0x76||scan==0x66)return 6;if(scan==0x43)return 7;}}
    else{if(ext){if(scan==0x48)return 1;if(scan==0x50)return 2;if(scan==0x4b)return 3;if(scan==0x4d)return 4;if(scan==0x1c)return 5;}else{if(scan==0x1c)return 5;if(scan==0x01||scan==0x0e)return 6;if(scan==0x17)return 7;}}
    return 0;
}

/* Validate/copy loader-owned resources; this function has no firmware or port
 * side effects and is shared by the real entry and native integration tests. */
#include "nova_usb_ui.h"
static inline uint32_t nova_in32(uint16_t port){uint32_t value;__asm__ __volatile__("inl %1,%0":"=a"(value):"Nd"(port));return value;}
static inline void nova_out32(uint16_t port,uint32_t value){__asm__ __volatile__("outl %0,%1"::"a"(value),"Nd"(port));}
static uint32_t nova_usb_pci_read(void *ctx,uint8_t bus,uint8_t dev,uint8_t fn,uint16_t reg){
    (void)ctx;if(dev>31u||fn>7u||reg>252u||(reg&3u))return UINT32_MAX;
    nova_out32(0xcf8u,0x80000000u|((uint32_t)bus<<16)|((uint32_t)dev<<11)|((uint32_t)fn<<8)|reg);return nova_in32(0xcfcu);
}
static void nova_usb_pci_write(void *ctx,uint8_t bus,uint8_t dev,uint8_t fn,uint16_t reg,uint32_t value){
    (void)ctx;if(dev>31u||fn>7u||reg>252u||(reg&3u))return;
    nova_out32(0xcf8u,0x80000000u|((uint32_t)bus<<16)|((uint32_t)dev<<11)|((uint32_t)fn<<8)|reg);nova_out32(0xcfcu,value);
}
static uint32_t nova_usb_mmio_read(void *ctx,uint64_t address){(void)ctx;return *(volatile uint32_t *)(uintptr_t)address;}
#ifndef NOVA_TEST_DROP_DOORBELL
#define NOVA_TEST_DROP_DOORBELL 0
#endif
#if NOVA_TEST_DROP_DOORBELL
/* BANC D'ESSAI QEMU UNIQUEMENT (jamais dans une cle) : la Nieme commande xHCI n'est
 * pas transmise au controleur -> elle ne repond jamais -> chemin d'abandon (5 s).
 * Sert a verifier nova_xhci_abort_command sans materiel defaillant. */
static unsigned nova_test_doorbells;
static void nova_usb_mmio_write(void *ctx,uint64_t address,uint32_t value){(void)ctx;
    if(nova_usb_controller.doorbell&&address==nova_usb_controller.doorbell&&++nova_test_doorbells==NOVA_TEST_DROP_DOORBELL){nova_usb_ui_trace("TEST_COMMANDE_PERDUE",nova_test_doorbells,0,0);return;}
    *(volatile uint32_t *)(uintptr_t)address=value;}
#else
static void nova_usb_mmio_write(void *ctx,uint64_t address,uint32_t value){(void)ctx;*(volatile uint32_t *)(uintptr_t)address=value;}
#endif
static uint64_t nova_usb_now_ms(void *ctx){(void)ctx;return nova_clock_at(nova_read_tsc());}
static void nova_usb_driver_trace(void *ctx,const char *tag,uint32_t a,uint32_t b,uint32_t c){
    (void)ctx;if(!tag)return;
    if(tag[0]=='N'&&tag[1]=='O'&&tag[2]=='V'&&tag[3]=='A'&&tag[4]=='6'&&tag[5]=='_')nova_usb_ui_trace(tag+6,a,b,c);
}

#include "nova_rapport_l42.h" /* L42 : rapport ecrit sur la cle (n'utilise que les fonctions existantes de nova_xhci.h) */
#if NOVA_NATIVE_R7
#include "nova_native_ui_r7.h"
/* L33 : interrupteur "Clavier a l'ecran" -> le clavier s'ouvre avec NOVA WEB. */
static void nova_l33_web_opened(void){if(nova_l33_vkey_always){nova_r7_keyboard=1;web_state.focus=1;}}
#if NOVA_NATIVE_R8
#include "nova_netdiag_ui_r8.h"
#if NOVA_MATERIEL_DIAG_L22
/* L22 : ecran de diagnostic MATERIEL, lisible sans clavier ni souris.
 * L'utilisateur le photographie. Attente : touche PS/2 ou 90 s. */
static void nova_l22_hex(char *d,int *p,uint32_t v,int digits){
    for(int i=digits-1;i>=0;i--){unsigned n=(v>>(i*4))&15u;d[(*p)++]=(char)(n<10?'0'+n:'A'+n-10);}d[*p]=0;
}
static void nova_l22_cat(char *d,int *p,const char *s){while(*s&&*p<94)d[(*p)++]=*s++;d[*p]=0;}
static void nova_l22_num(char *d,int *p,uint32_t v){if(*p<84)append_uint(d,p,v);d[*p]=0;}
static void nova_l22_line(const NOVA_FRAMEBUFFER *f,int *y,const char *s,uint32_t c){text(f,24,*y,s,2,c);*y+=22;}
static void nova_l22_draw(const NOVA_FRAMEBUFFER *f){
    fill(f,0,0,(int)f->width,(int)f->height,0x061433);
    fill(f,0,0,(int)f->width,44,0x123a7a);
    text(f,24,12,"MJOS NOVA PC - DIAGNOSTIC MATERIEL L52",2,0xffffff);
    int y=56;char l[96];int p;
    nova_l22_line(f,&y,"PHOTOGRAPHIE CET ECRAN ET ENVOIE LA PHOTO",0xffd36b);
    p=0;l[0]=0;nova_l22_cat(l,&p,"RESEAU 8086:");nova_l22_hex(l,&p,nova_r7_ethernet.model,4);
    nova_l22_cat(l,&p," ETAT ");nova_l22_num(l,&p,(uint32_t)nova_r7_ethernet.status);
    nova_l22_cat(l,&p," LIEN ");nova_l22_num(l,&p,nova_r7_ethernet.link);
    nova_l22_line(f,&y,l,nova_r7_ethernet.running&&nova_r7_ethernet.link?0x7dffb0:0xffffff);
    if(nova_r7_ethernet.pch){
        p=0;l[0]=0;nova_l22_cat(l,&p,"PCH ME ");nova_l22_num(l,&p,nova_r7_ethernet.pch_fw_valid);
        nova_l22_cat(l,&p," ULP ");nova_l22_num(l,&p,nova_r7_ethernet.pch_ulp);
        nova_l22_cat(l,&p," CYCLE ");nova_l22_num(l,&p,nova_r7_ethernet.pch_toggled);
        nova_l22_cat(l,&p," PHY ");nova_l22_num(l,&p,nova_r7_ethernet.pch_phy_ok);
        nova_l22_cat(l,&p," ");nova_l22_hex(l,&p,nova_r7_ethernet.pch_phy_id,4);
        nova_l22_cat(l,&p," ET ");nova_l22_num(l,&p,nova_r7_ethernet.pch_step);
        nova_l22_cat(l,&p," MS ");nova_l22_num(l,&p,nova_r7_ethernet.pch_link_ms);
        nova_l22_line(f,&y,l,0xffffff);
    }
    p=0;l[0]=0;nova_l22_cat(l,&p,"DHCP ETAT ");nova_l22_num(l,&p,nova_r8_netdiag_state());
    nova_l22_cat(l,&p," ERREUR ");nova_l22_num(l,&p,nova_r8_netdiag_error());nova_l22_cat(l,&p,"  (3 = ADRESSE RECUE)");
    nova_l22_line(f,&y,l,nova_r8_netdiag_state()==NOVA_R8_DHCP_BOUND?0x7dffb0:0xffffff);
    p=0;l[0]=0;nova_l22_cat(l,&p,"SON ETAT ");nova_l22_num(l,&p,(uint32_t)nova_l19_audio.status);
    nova_l22_cat(l,&p," CODEC ");nova_l22_hex(l,&p,nova_l19_audio.codec_vendor,8);
    nova_l22_cat(l,&p," SORTIES ");nova_l22_num(l,&p,nova_l19_audio.dacs);nova_l22_cat(l,&p,"/");nova_l22_num(l,&p,nova_l19_audio.pins);
    nova_l22_line(f,&y,l,nova_l19_audio.running?0x7dffb0:0xffffff);
    p=0;l[0]=0;nova_l22_cat(l,&p,"USB ");nova_l22_hex(l,&p,nova_usb_controller.pci_id>>16,4);
    nova_l22_cat(l,&p," ETAT ");nova_l22_num(l,&p,(uint32_t)nova_usb_controller.status);
    nova_l22_cat(l,&p," CLAVIER ");nova_l22_num(l,&p,nova_usb_controller.keyboard_count);
    nova_l22_cat(l,&p," SOURIS ");nova_l22_num(l,&p,nova_usb_controller.mouse_count);
    nova_l22_cat(l,&p," RAPPORTS ");nova_l22_num(l,&p,nova_usb_controller.report_count);
    nova_l22_line(f,&y,l,nova_usb_controller.running&&nova_usb_controller.mouse_count?0x7dffb0:0xffffff);
    /* L25 : cle USB lue (lecture seule) : nom, taille, signature du secteur 0. */
    p=0;l[0]=0;nova_l22_cat(l,&p,"CLE USB ");
    if(nova_usb_controller.disk_count){
        nova_l22_cat(l,&p,nova_usb_controller.disk_name);nova_l22_cat(l,&p," | ");
        nova_l22_num(l,&p,(uint32_t)((uint64_t)nova_usb_controller.disk_blocks*nova_usb_controller.disk_block_bytes>>20));
        nova_l22_cat(l,&p," MIO | ");
        nova_l22_cat(l,&p,nova_usb_controller.disk_signature==0xaa55u?"55AA OK":"SANS 55AA");
        nova_l22_cat(l,&p,nova_usb_controller.disk_speed==4?" | USB3":" | USB2");
    }else nova_l22_cat(l,&p,"AUCUNE LUE");
    nova_l22_line(f,&y,l,nova_usb_controller.disk_count?0x7dffb0:0xffffff);
    p=0;l[0]=0;nova_l22_cat(l,&p,"SATA ETAT ");nova_l22_num(l,&p,(uint32_t)nova_l20_ahci.status);
    nova_l22_cat(l,&p," MIO ");nova_l22_num(l,&p,(uint32_t)(nova_l20_ahci.sectors>>11));
    nova_l22_cat(l,&p,nova_l20_ahci.raid?" RAID":"");
    nova_l22_cat(l,&p," | NVME ETAT ");nova_l22_num(l,&p,(uint32_t)nova_l20_nvme.status);
    nova_l22_line(f,&y,l,nova_l20_ahci.running?0x7dffb0:0xffffff);
    y+=6;text(f,24,y,"DERNIERS MESSAGES :",1,0x9fc4ff);y+=14;
    unsigned n=nova_l22_log_count<24u?nova_l22_log_count:24u;
    for(unsigned i=0;i<n&&y<(int)f->height-46;i++){
        text(f,24,y,nova_l22_log[(nova_l22_log_count-n+i)%24u],1,0xd8e6ff);y+=12;
    }
}
/* L40 : consigne claire et en gros, selon l'etat reel (Michel ne savait pas
 * quand toucher ou non a la souris et au clavier). */
static void nova_l22_footer(const NOVA_FRAMEBUFFER *f,uint32_t left){
    char l[120];int p=0;l[0]=0;uint32_t bg=0x123a7a,fg=0xffd36b;
#if NOVA_L30_INPUT_AUTO
    if(nova_l30_usb_deferred&&!nova_l30_ps2_activity){
        nova_l22_cat(l,&p,"NE TOUCHE A RIEN : NOVA PREPARE LA SOURIS ET LE CLAVIER - ");bg=0x8a5a00;fg=0xffffff;}
    else if(nova_usb_controller.running&&!nova_usb_controller.status&&(nova_usb_controller.mouse_count||nova_usb_controller.keyboard_count)){
        nova_l22_cat(l,&p,"PRET : BOUGE LA SOURIS OU APPUIE SUR UNE TOUCHE - ");bg=0x1e7d32;fg=0xffffff;}
    else if(nova_l30_ps2_activity){
        nova_l22_cat(l,&p,"CLAVIER OU SOURIS PS/2 ACTIF - ");bg=0x1e7d32;fg=0xffffff;}
    else{nova_l22_cat(l,&p,"USB NON PRET : PHOTO DE CET ECRAN VERS 2 S - ");bg=0xb3261e;fg=0xffffff;}
#else
    nova_l22_cat(l,&p,"BOUGE LA SOURIS, TAPE DES TOUCHES, PHOTO A LA FIN - ");
#endif
    nova_l22_num(l,&p,left);nova_l22_cat(l,&p," S");
    fill(f,0,(int)f->height-34,(int)f->width,34,bg);
    text(f,24,(int)f->height-26,l,2,fg);
}
static int nova_l23_diag_key;
static void nova_l23_diag_usb(void *c,const NOVA_HID_EVENT *e){
    (void)c;NOVA_USB_INPUT in;
    if(!nova_usb_input_from_hid(e,&in))return;
    if(in.kind!=NOVA_HID_POINTER)nova_l23_diag_key=1;
    else if(in.buttons&1u)nova_l23_diag_key=1;
}
static void nova_l22_diag_screen(const NOVA_FRAMEBUFFER *f,NOVA_XHCI_PLATFORM *platform){
    uint64_t t0=nova_usb_now_ms(0),last_draw=t0;uint32_t shown=0xffffffffu;unsigned drawn_count=0xffffffffu;
    uint32_t limit=30u,usb_sig=0xffffffffu;
    clear_pending();
    nova_l22_draw(f);drawn_count=nova_l22_log_count;
    for(;;){
        (void)nova_r7_service_step();
        uint64_t now=nova_usb_now_ms(0);
        (void)nova_r8_diag_step(now);
#if NOVA_L30_INPUT_AUTO
        /* L31 : aucun signe du clavier/souris via le BIOS apres 8 s -> on lance
         * le pilote USB natif ICI, ecran ouvert 60 s, pour photographier
         * exactement ou il bloque sur ce PC. */
        if(nova_l30_usb_deferred&&!nova_l30_ps2_activity&&now-t0>=8000u){
            nova_l30_usb_deferred=0;limit=60u;
            int us=nova_xhci_start(&nova_usb_controller,platform,&nova_system_arena,&nova_boot_context);
            nova_l23_usb_hybrid=(us==0&&nova_usb_controller.running);
            nova_usb_ui_trace("USB_HYBRIDE",(uint32_t)us,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
        }
        {uint32_t sig=(uint32_t)nova_usb_controller.status*1000003u+nova_usb_controller.keyboard_count*101u+nova_usb_controller.mouse_count*7u+nova_usb_controller.report_count;
         if(sig!=usb_sig&&now-last_draw>=1000u){usb_sig=sig;drawn_count=0xffffffffu;}}
#endif
        if(now<t0||now-t0>=limit*1000u)break;
        /* Redessin complet seulement si un nouveau message est arrive (max 1/s). */
        if(drawn_count!=nova_l22_log_count&&now-last_draw>=1000u){nova_l22_draw(f);drawn_count=nova_l22_log_count;last_draw=now;shown=0xffffffffu;}
        uint32_t left=(uint32_t)(limit-(now-t0)/1000u);
        if(left!=shown){shown=left;nova_l22_footer(f,left);}
        uint8_t st=in8(0x64);
        if(st&1u){uint8_t k=in8(0x60);
#if NOVA_L30_INPUT_AUTO
            nova_l37_ps2_seen(k);
#endif
            if(!(st&0x20u)&&!(k&0x80u)&&k!=0xfau&&k!=0xaau&&k!=0u&&now-t0>1500u)break;}
        /* L23 : une touche ou un clic USB ferme aussi l'ecran (apres 3 s). */
        if(nova_l23_usb_hybrid&&nova_usb_controller.running&&!nova_usb_controller.status){
            nova_l23_diag_key=0;
            (void)nova_xhci_poll(&nova_usb_controller,nova_l23_diag_usb,0,32u);
            if(nova_l23_diag_key&&now-t0>3000u)break;
        }
    }
    nova_diag_emit("NOVA6|L22_DIAG|FIN");
}
/* L35 : ecran d'essai du Wi-Fi natif (etape 1 : ecoute des reseaux).
 * Affiche apres la fiche des composants, seulement si une puce Intel 7260
 * est presente. Ecoute passive : rien n'est emis, rien n'est enregistre. */
#include "nova_wifi_iwm_l35.h"
static const NOVA_FRAMEBUFFER *nova_l35_fb;
static void nova_l35_draw(NOVA_IWM *w){
    const NOVA_FRAMEBUFFER *f=nova_l35_fb;if(!f)return;int W=(int)f->width,H=(int)f->height;uint32_t bg=0xf8f9fa;
    fill(f,0,0,W,H,bg);fill(f,0,0,W,56,0x1a73e8);
    nova_nf_text(f,24,15,W-48,"Wi-Fi NOVA - essai du pilote natif (étape 1 : écoute des réseaux)",18,1,0xffffff,0x1a73e8);
    int y=72;
    for(int i=0;i<w->nlog;i++){int last=i==w->nlog-1;uint32_t c=(w->failed&&last)?0xd93025:0x188038;
        nova_aa_disk(f,32.0f,(float)(y+9),5,c,bg);nova_nf_text(f,46,y,W-70,w->log[i],13,last,0x202124,bg);y+=21;
        if(y>H/2-10)break;}
    if(w->step>=8||w->nnet){
        y+=6;char t[64];int p=0;const char *a="Réseaux Wi-Fi trouvés : ";while(*a)t[p++]=*a++;
        unsigned n=(unsigned)w->nnet;char d[8];int k=0;do{d[k++]=(char)('0'+n%10u);n/=10u;}while(n);while(k)t[p++]=d[--k];t[p]=0;
        nova_nf_text(f,24,y,W-48,t,16,1,0x202124,bg);y+=28;
        int rows=(H-y-40)/30;if(rows<0)rows=0;
        for(int i=0;i<w->nnet&&i<rows;i++){NW_NET *nt=&w->net[i];
            nova_aa_round(f,24,y,W-48,26,8,0xffffff,bg);
            int bars=nt->rssi>-55?4:nt->rssi>-67?3:nt->rssi>-78?2:1;
            for(int b=0;b<4;b++)fill(f,36+b*6,y+19-b*4,4,4+b*4,b<bars?0x1a73e8:0xdadce0);
            nova_nf_text(f,70,y+5,W-330,nt->hidden?"(réseau masqué)":nt->ssid,14,1,0x202124,0xffffff);
            char info[40];int q=0;const char *s=nt->chan>14?"5 GHz, canal ":"2,4 GHz, canal ";while(*s)info[q++]=*s++;
            unsigned c=(unsigned)nt->chan;char e[4];int m=0;do{e[m++]=(char)('0'+c%10u);c/=10u;}while(c&&m<3);while(m)info[q++]=e[--m];info[q]=0;
            nova_nf_text(f,W-260,y+6,150,info,12,0,0x5f6368,0xffffff);
            nova_nf_text(f,W-110,y+6,80,nt->secure?"Sécurisé":"Ouvert",12,1,nt->secure?0x188038:0xb06000,0xffffff);
            y+=30;}
    }
    nova_nf_text(f,24,H-30,W-48,"PRENDS UNE PHOTO DE CET ÉCRAN. Une touche ou 60 secondes : suite. (Aucune donnée envoyée.)",13,1,0x5f6368,bg);
}
static void nova_l35_wifi_screen(const NOVA_FRAMEBUFFER *f,NOVA_XHCI_PLATFORM *platform){
    nova_l35_fb=f;
#if defined(NOVA_L35_FAKE) && NOVA_L35_FAKE==2 /* L49 : etat du portable au 12/11 (mise en page seulement) */
    (void)platform;(void)nova_iwm_scan_run;
    {static const char *st[7]={"Puce Intel Wireless 7260 trouvee","Microprogramme Intel 7260 (version 17) pret","Puce allumee","Microprogramme d'initialisation demarre",
      "Memoire de la carte lue : 2,4 GHz et 5 GHz","Radio calibree","Microprogramme principal demarre"};
     for(int i=0;i<7;i++)nw_log(&nova_iwm,st[i],0,-1);nw_log(&nova_iwm,"Échec : configuration du microprogramme principal",0,1);
     nova_iwm.found=1;nova_iwm.failed=1;nova_iwm.step=7;nova_iwm.nnet=0;}
#elif defined(NOVA_L35_FAKE) /* uniquement pour verifier la mise en page dans le simulateur */
    (void)platform;(void)nova_iwm_scan_run;
    {static const char *st[8]={"Puce Intel Wireless 7260 trouvee","Microprogramme Intel 7260 (version 17) pret","Puce allumee","Microprogramme d'initialisation demarre",
      "Memoire de la carte lue : 2,4 GHz et 5 GHz","Radio calibree","Microprogramme principal demarre","Radio prete : ecoute des reseaux (environ 5 secondes)..."};
     for(int i=0;i<8;i++)nw_log(&nova_iwm,st[i],0,-1);nw_log(&nova_iwm,"Recherche terminee : reseaux trouves",3,0);nova_iwm.step=9;nova_iwm.found=1;
     static const char *nm[3]={"Livebox-EXEMPLE","Voisin_5G","Reseau test"};int rs[3]={-48,-70,-85},ch[3]={6,44,11};
     for(int i=0;i<3;i++){NW_NET *n=&nova_iwm.net[i];nw_copy(n->ssid,nm[i],16);n->rssi=rs[i];n->chan=ch[i];n->secure=i!=2;}nova_iwm.net[3].hidden=1;nova_iwm.net[3].rssi=-80;nova_iwm.net[3].chan=1;nova_iwm.net[3].secure=1;nova_iwm.nnet=4;
     /* L50 : meme nom sur 5 GHz (regroupement) + chiffres de recherche, mise en page seulement */
     {NW_NET *n=&nova_iwm.net[4];nw_copy(n->ssid,nm[0],16);n->rssi=-60;n->chan=52;n->secure=1;n->bssid[0]=0x02;nova_iwm.nnet=5;}
     nova_iwm.sc_passes=3;nova_iwm.sc_done_n=3;nova_iwm.sc_dwell[0]=110;nova_iwm.sc_dwell[1]=nova_iwm.sc_dwell[2]=150;nova_iwm.sc_ms[0]=5600;nova_iwm.sc_ms[1]=nova_iwm.sc_ms[2]=7400;
     nova_iwm.sc_mpdu=812;nova_iwm.frames=640;nova_iwm.sc_iter_n=3;nova_iwm.sc_iter_scanned=37;nova_iwm.sc_iter_last=165;nova_iwm.sc_off_n=3;nova_iwm.sc_chan_hits[6]=300;nova_iwm.sc_chan_hits[44]=200;nova_iwm.sc_chan_hits[52]=140;}
#else
    if(!nova_iwm_scan_run(&nova_iwm,platform,nova_l35_draw)&&!nova_iwm.found)return; /* pas de 7260 : on passe */
#endif
    nova_l35_draw(&nova_iwm);
    uint64_t t0=nova_usb_now_ms(0);clear_pending();
    uint32_t l44_wait=nova_iwm.failed?300000u:60000u; /* L44 : echec = l'ecran reste jusqu'a une touche (5 min max) */
    if(nova_iwm.failed){int H=(int)f->height,W=(int)f->width;fill(f,0,H-44,W,44,0x8a1c14);
        nova_nf_center(f,0,H-40,W,36,"Prends la photo tranquillement, puis appuie sur une touche pour continuer.",15,1,0xffffff,0x8a1c14);}
    for(;;){uint64_t now=nova_usb_now_ms(0);if(now<t0||now-t0>=l44_wait)break;
        uint8_t st=in8(0x64);if((st&1u)&&!(st&0x20u)){uint8_t k=in8(0x60);if(!(k&0x80u)&&now-t0>2000u)break;}else if(st&1u)(void)in8(0x60);}
}

/* ---- L49 : ecran << Reseau et Wi-Fi >> sur un vrai PC (demande de Michel, 12/11) ----
 * Meme style clair que le Gestionnaire de peripheriques. Montre l'etat REEL :
 * carte par cable (nom, cable, adresse) et puce Wi-Fi (etape atteinte par le
 * pilote natif). La liste des reseaux Wi-Fi ne montre QUE des reseaux vraiment
 * entendus par la puce : tant que le pilote n'arrive pas a la recherche, elle
 * reste vide et le dit. Aucun faux reseau. Rien n'est modifie sur le PC. */
static void nova_l49_ip_text(char *out,int cap,uint32_t a){
    int p=0;out[0]=0;for(int k=3;k>=0;k--){if(p+5>=cap)break;append_uint(out,&p,(a>>(8*k))&255u);if(k)out[p++]='.';}out[p]=0;
}
static void nova_l49_bars(const NOVA_FRAMEBUFFER *f,int x,int y,int bars,uint32_t bg){
    for(int b=0;b<4;b++)nova_aa_round(f,x+b*7,y+12-b*4,5,6+b*4,2,b<bars?DM_BLUE:0xdadce0,bg);
}
static void nova_l49_network_draw(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    fill(f,x+3,y+46,w-6,h-49,DM_BG);
    nova_nf_text(f,x+24,y+56,w-48,"Réseau et Wi-Fi",21,1,DM_TEXT,DM_BG);
    nova_nf_text(f,x+24,y+84,w-48,"Connexion par câble et sans fil. Rien n'est modifié sur le PC.",14,0,DM_GREY,DM_BG);
    /* 1. Carte par cable */
    NOVA_UI_RECT c1={x+24,y+104,w-48,64};
    nova_aa_frame(f,c1.x,c1.y,c1.w,c1.h,14,1,DM_ROWLINE,DM_CARD,DM_BG);
    nova_l32_icon(f,c1.x+34,c1.y+c1.h/2,'R',0x1a73e8,DM_CARD);
    char name[96];const char *raw=nova_r7_ethernet.running?nova_l12_pci_name(0x8086u,nova_r7_ethernet.model):0;
    if(raw)nova_l32_nice_name(raw,name,sizeof(name));else copy_text(name,sizeof(name),"Réseau par câble (Ethernet)");
    nova_nf_text(f,c1.x+64,c1.y+10,c1.w-260,name,16,1,DM_TEXT,DM_CARD);
    char line[128];NOVA_L32_PILL p1;
    if(!nova_r7_ethernet.running||nova_r7_ethernet.status){
        copy_text(line,sizeof(line),"Aucune carte réseau compatible démarrée sur ce PC.");p1.text="Pas de pilote";p1.fg=DM_GREY;p1.bg=0xf1f3f4;
    }else if(!nova_r7_ethernet.link){
        copy_text(line,sizeof(line),"Pilote NOVA actif. Aucun câble réseau branché.");p1.text="Câble débranché";p1.fg=0xb06000;p1.bg=0xfef7e0;
    }else if(nova_r8_netdiag_state()==NOVA_R8_DHCP_BOUND){
        int q=0;copy_text(line,sizeof(line),"Câble branché. Adresse reçue : ");while(line[q])q++;
        nova_l49_ip_text(line+q,(int)sizeof(line)-q,nova_r8_netdiag_config()->address);p1.text="Connecté";p1.fg=0x137333;p1.bg=0xe6f4ea;
    }else{
        copy_text(line,sizeof(line),"Câble branché. Adresse en cours de demande.");p1.text="Câble branché";p1.fg=0x137333;p1.bg=0xe6f4ea;
    }
    nova_nf_text(f,c1.x+64,c1.y+36,c1.w-260,line,13,0,DM_GREY,DM_CARD);
    nova_l32_pill(f,c1.x+c1.w-16,c1.y+(c1.h-26)/2,p1,DM_CARD);
    /* 2. Puce Wi-Fi (pilote natif) */
    NOVA_UI_RECT c2={x+24,y+176,w-48,84};
    nova_aa_frame(f,c2.x,c2.y,c2.w,c2.h,14,1,DM_ROWLINE,DM_CARD,DM_BG);
    nova_l32_icon(f,c2.x+34,c2.y+c2.h/2,'W',0x8430ce,DM_CARD);
    NOVA_L32_PILL p2;const char *l2,*l3;char step[96];step[0]=0;
    if(!nova_iwm.found){
        nova_nf_text(f,c2.x+64,c2.y+10,c2.w-260,"Wi-Fi",16,1,DM_TEXT,DM_CARD);
        l2="NOVA n'a pas trouvé de puce Wi-Fi qu'il sait piloter sur ce PC.";l3="Pilote natif disponible pour : Intel Wireless-AC 7260.";
        p2.text="Aucune puce";p2.fg=DM_GREY;p2.bg=0xf1f3f4;
    }else{
        nova_nf_text(f,c2.x+64,c2.y+10,c2.w-260,"Wi-Fi Intel Wireless-AC 7260",16,1,DM_TEXT,DM_CARD);
        l2=nova_iwm.nlog>0?nova_iwm.log[nova_iwm.nlog-1]:"Pilote natif pas encore lancé.";
        int q=0;copy_text(step,sizeof(step),"Étapes du pilote réussies : ");while(step[q])q++;
        unsigned ok=(unsigned)(nova_iwm.nlog>0?nova_iwm.nlog-(nova_iwm.failed?1:0):0);append_uint(step,&q,ok);
        copy_text(step+q,(int)sizeof(step)-q," sur 9. Le pilote avance à chaque version.");l3=step;
        if((nova_iwm.scan_done||nova_iwm.nnet>0)&&!nova_iwm.failed){p2.text="Recherche OK";p2.fg=0x137333;p2.bg=0xe6f4ea;}
        else{p2.text="En construction";p2.fg=0xb06000;p2.bg=0xfef7e0;}
    }
    nova_nf_text(f,c2.x+64,c2.y+36,c2.w-200,l2,13,1,nova_iwm.failed?0xb3261e:DM_GREY,DM_CARD);
    nova_nf_text(f,c2.x+64,c2.y+58,c2.w-200,l3,13,0,DM_GREY,DM_CARD);
    nova_l32_pill(f,c2.x+c2.w-16,c2.y+(c2.h-26)/2,p2,DM_CARD);
    /* 3. Reseaux Wi-Fi a proximite : uniquement ceux reellement entendus.
     * L50 : un meme nom emis sur 2,4 et 5 GHz (box, repeteur) = UNE ligne,
     * comme Windows. Le rapport garde le detail par appareil. */
    typedef struct {int first,rssi,b24,b5,ch,secure,count;} NOVA_L50_GROUP;
    static NOVA_L50_GROUP grp[NW_MAXNET];int ng=0;
    for(int i=0;i<nova_iwm.nnet&&i<NW_MAXNET;i++){NW_NET *nt=&nova_iwm.net[i];int g=-1;
        if(!nt->hidden)for(int k=0;k<ng;k++){NW_NET *o=&nova_iwm.net[grp[k].first];if(o->hidden)continue;int same=1;for(int c=0;c<33;c++){if(o->ssid[c]!=nt->ssid[c]){same=0;break;}if(!o->ssid[c])break;}if(same){g=k;break;}}
        if(g<0){g=ng++;grp[g].first=i;grp[g].rssi=nt->rssi;grp[g].b24=grp[g].b5=0;grp[g].ch=nt->chan;grp[g].secure=0;grp[g].count=0;}
        if(nt->rssi>grp[g].rssi)grp[g].rssi=nt->rssi;if(nt->chan>14)grp[g].b5=1;else grp[g].b24=1;if(nt->secure)grp[g].secure=1;grp[g].count++;}
    int ly=y+268;int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);(void)bx;(void)bw;(void)bh;
    {char t[64];int q=0;copy_text(t,sizeof(t),"Réseaux Wi-Fi à proximité");if(ng>0){while(t[q])q++;t[q++]=' ';t[q++]='(';append_uint(t,&q,(uint32_t)ng);t[q++]=')';t[q]=0;}
     nova_nf_text(f,x+24,ly,w-48,t,16,1,DM_TEXT,DM_BG);}
    ly+=26;int rows=(by-8-ly)/40;if(rows<1)rows=1;
    if(ng<=0){
        NOVA_UI_RECT r={x+24,ly,w-48,36};nova_aa_frame(f,r.x,r.y,r.w,r.h,12,1,DM_ROWLINE,DM_CARD,DM_BG);
        nova_l49_bars(f,r.x+16,r.y+10,0,DM_CARD);
        nova_nf_text(f,r.x+60,r.y+9,r.w-80,!nova_iwm.found?"Aucun réseau : pas de puce Wi-Fi pilotée par NOVA sur ce PC.":
            nova_iwm.scan_done?"Aucun réseau entendu pendant la recherche.":
            "Aucun réseau pour l'instant : le pilote Wi-Fi n'arrive pas encore jusqu'à la recherche.",13,0,DM_GREY,DM_CARD);
    }else{
        int shown=ng<rows?ng:rows;
        for(int i=0;i<shown;i++){NOVA_L50_GROUP *g=&grp[i];NW_NET *nt=&nova_iwm.net[g->first];NOVA_UI_RECT r={x+24,ly+i*40,w-48,36};
            nova_aa_frame(f,r.x,r.y,r.w,r.h,12,1,DM_ROWLINE,DM_CARD,DM_BG);
            nova_l49_bars(f,r.x+16,r.y+10,g->rssi>-55?4:g->rssi>-67?3:g->rssi>-78?2:1,DM_CARD);
            nova_nf_text(f,r.x+60,r.y+8,r.w-330,nt->hidden?"(réseau masqué)":nt->ssid,15,1,DM_TEXT,DM_CARD);
            char info[40];int q=0;
            if(g->b24&&g->b5)copy_text(info,sizeof(info),"2,4 + 5 GHz");
            else{copy_text(info,sizeof(info),g->b5?"5 GHz, canal ":"2,4 GHz, canal ");while(info[q])q++;append_uint(info,&q,(uint32_t)g->ch);info[q]=0;}
            nova_nf_text(f,r.x+r.w-270,r.y+10,140,info,12,0,DM_GREY,DM_CARD);
            NOVA_L32_PILL sp;sp.text=g->secure?"Sécurisé":"Ouvert";sp.fg=g->secure?0x137333:0xb06000;sp.bg=g->secure?0xe6f4ea:0xfef7e0;
            nova_l32_pill(f,r.x+r.w-14,r.y+5,sp,DM_CARD);}
        if(ng>shown){char t[48];int q=0;copy_text(t,sizeof(t),"+ ");q=2;append_uint(t,&q,(uint32_t)(ng-shown));copy_text(t+q,(int)sizeof(t)-q,ng-shown>1?" autres réseaux":" autre réseau");
            nova_nf_text(f,x+28,ly+shown*40,w-56,t,12,0,DM_GREY,DM_BG);}
    }
    nova_l32_chrome(f,"Réseau et Wi-Fi","Retour au bureau");
}

/* ---- L42 : contenu du rapport ecrit sur la cle ---- */
static const NOVA_FRAMEBUFFER *nova_rap_fb;
static void nova_rap_cpuid(uint32_t leaf,uint32_t r[4]){__asm__ __volatile__("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(leaf),"c"(0u));}
static void nova_rap_build(void){
    NOVA_XHCI *u=&nova_usb_controller;
    nova_rap_begin();
    nova_rap_line("MJOS NOVA PC - RAPPORT DE DIAGNOSTIC (ecrit par NOVA sur la cle)");
    nova_rap_line("Version : L52   |   Fichier : EFI\\NOVA\\RAPPORT.TXT   |   A envoyer tel quel.");
    {NOVA_EFI_TIME t;if(nova_wall.valid&&nova_wall_read(&nova_wall,nova_read_tsc(),nova_clock_ticks_per_ms,&t)){
        nova_rap_put("Date du PC : ");nova_rap_dec(t.Day);nova_rap_put("/");nova_rap_dec(t.Month);nova_rap_put("/");nova_rap_dec(t.Year);
        nova_rap_put("  ");nova_rap_dec(t.Hour);nova_rap_put(" h ");nova_rap_dec(t.Minute);nova_rap_nl();}
     else nova_rap_line("Date du PC : inconnue");}
    nova_rap_kv("Rapport numero ",nova_rap.writes+1u);nova_rap_kv(" depuis le demarrage, ",(uint32_t)(nova_usb_now_ms(0)/1000u));nova_rap_line(" s apres le demarrage.");
    nova_rap_nl();nova_rap_line("=== ORDINATEUR ===");
    {uint32_t r[4];nova_rap_cpuid(0x80000000u,r);
     if(r[0]>=0x80000004u){char b[49];int k=0;for(uint32_t l=0x80000002u;l<=0x80000004u;l++){nova_rap_cpuid(l,r);for(int i=0;i<4;i++)for(int j=0;j<4;j++)b[k++]=(char)(r[i]>>(8*j));}
        b[48]=0;for(int i=0;i<48;i++)if(b[i]&&(b[i]<32||b[i]>126))b[i]=' ';const char *q=b;while(*q==' ')q++;nova_rap_put("Processeur : ");nova_rap_line(q);}}
    if(nova_rap_fb){nova_rap_kv("Ecran : ",nova_rap_fb->width);nova_rap_kv(" x ",nova_rap_fb->height);nova_rap_nl();}
    nova_rap_put("Clavier/souris : ");nova_rap_line(nova_input_usb_only?"USB natif":(nova_l30_ps2_activity?"PS/2 actif (vrai port ou emulation du BIOS)":"PS/2 sans activite"));
    nova_rap_nl();nova_rap_line("=== RESUME (memes valeurs que la fiche a l'ecran) ===");
    nova_rap_put("RESEAU 8086:");nova_rap_hex(nova_r7_ethernet.model,4);nova_rap_kv(" ETAT ",(uint32_t)nova_r7_ethernet.status);nova_rap_kv(" LIEN ",nova_r7_ethernet.link);nova_rap_nl();
    nova_rap_kv("DHCP ETAT ",nova_r8_netdiag_state());nova_rap_kv(" ERREUR ",nova_r8_netdiag_error());nova_rap_line("  (3 = adresse recue)");
    nova_rap_kv("SON ETAT ",(uint32_t)nova_l19_audio.status);nova_rap_put(" CODEC ");nova_rap_hex(nova_l19_audio.codec_vendor,8);nova_rap_kv(" SORTIES ",nova_l19_audio.dacs);nova_rap_kv("/",nova_l19_audio.pins);nova_rap_nl();
    nova_rap_put("USB ");nova_rap_hex(u->pci_id>>16,4);nova_rap_kv(" ETAT ",(uint32_t)u->status);nova_rap_kv(" EN MARCHE ",u->running);nova_rap_kv(" CLAVIER ",u->keyboard_count);
    nova_rap_kv(" SOURIS ",u->mouse_count);nova_rap_kv(" RAPPORTS ",u->report_count);nova_rap_kv(" ERREURS ",u->errors);nova_rap_kv(" PORTS ",u->ports);nova_rap_nl();
    nova_rap_put("CLE USB ");if(u->disk_count){nova_rap_put(u->disk_name);nova_rap_kv(" | ",(uint32_t)((uint64_t)u->disk_blocks*u->disk_block_bytes>>20));nova_rap_put(" Mio | port ");nova_rap_dec(u->disk_port);nova_rap_put(u->disk_speed==4?" | USB3":" | USB2");}else nova_rap_put("aucune lue");nova_rap_nl();
    nova_rap_kv("SATA ETAT ",(uint32_t)nova_l20_ahci.status);nova_rap_kv(" Mio ",(uint32_t)(nova_l20_ahci.sectors>>11));nova_rap_put(nova_l20_ahci.raid?" RAID":"");nova_rap_kv(" | NVME ETAT ",(uint32_t)nova_l20_nvme.status);nova_rap_nl();
    nova_rap_nl();nova_rap_line("=== APPAREILS USB RECONNUS ===");
    {unsigned n=0;for(unsigned i=0;i<NOVA_XHCI_MAX_SLOTS;i++){NOVA_XHCI_DEVICE *d=u->devices+i;if(!d->slot)continue;n++;
        nova_rap_kv("port ",d->port);nova_rap_kv(" slot ",d->slot);nova_rap_kv(" vitesse ",d->speed);nova_rap_put(" ID ");nova_rap_hex(d->vendor_id,4);nova_rap_put(":");nova_rap_hex(d->product_id,4);
        nova_rap_put(d->active?" actif":" inactif");if(d->msc)nova_rap_put(" [cle USB]");
        for(unsigned k=0;k<d->functions&&k<2u;k++)nova_rap_put(d->f[k].protocol==1?" [clavier]":d->f[k].protocol==2?" [souris]":" [autre]");nova_rap_nl();}
     if(!n)nova_rap_line("(aucun)");
     nova_rap_put("ports en echec (masque) : ");nova_rap_hex(u->port_failed,8);nova_rap_kv("  branchements a chaud : ",u->hotplug_count);nova_rap_kv("  evenements perdus : ",u->deferred_lost);nova_rap_nl();}
#if NOVA_MATERIEL_DIAG_L22
    nova_rap_nl();nova_rap_line("=== WI-FI INTEL (essai du pilote natif) ===");
    if(!nova_iwm.found)nova_rap_line("Pas de puce Intel 7260 dans ce PC (ou essai non lance).");
    else{nova_rap_put("Puce 8086:");nova_rap_hex(nova_iwm.devid,4);nova_rap_kv("  etape ",(uint32_t)nova_iwm.step);nova_rap_kv("  echec ",(uint32_t)nova_iwm.failed);nova_rap_kv("  rfkill ",(uint32_t)nova_iwm.rfkill);
        nova_rap_put("  erreur microprogramme ");nova_rap_hex(nova_iwm.fw_error_code,8);nova_rap_put("/");nova_rap_hex(nova_iwm.fw_error_cmd,8);nova_rap_nl();
        for(int i=0;i<nova_iwm.nlog;i++){nova_rap_put("  - ");nova_rap_line(nova_iwm.log[i]);}
        nova_rap_put("PCI ");nova_rap_hex(nova_iwm.bus,2);nova_rap_put(":");nova_rap_hex(nova_iwm.dev,2);nova_rap_put(".");nova_rap_dec(nova_iwm.fn);
        nova_rap_put("  BAR ");nova_rap_hex((uint32_t)(nova_iwm.bar>>32),8);nova_rap_hex((uint32_t)nova_iwm.bar,8);nova_rap_put("  HW_REV ");nova_rap_hex(nova_iwm.hw_rev,8);
        nova_rap_put("  PHY_CFG ");nova_rap_hex(nova_iwm.phy_config,8);nova_rap_put("  CAPA0 ");nova_rap_hex(nova_iwm.capa[0],8);nova_rap_kv("  file commandes ",(uint32_t)nova_iwm.cmdq);nova_rap_nl();
        for(int t=0;t<3;t++){if(!nova_iwm.nsect[t])continue;nova_rap_kv("Sections type ",(uint32_t)t);nova_rap_put(" :");
            for(int i=0;i<nova_iwm.nsect[t]&&i<16;i++){nova_rap_put(" [");nova_rap_hex(nova_iwm.sect[t][i].devoff,8);nova_rap_put("+");nova_rap_dec(nova_iwm.sect[t][i].len);nova_rap_put("]");}nova_rap_nl();}
        nova_rap_kv("Morceaux du microprogramme copies : ",(uint32_t)nova_iwm.nchunk);nova_rap_line("  (drapeaux : 1 = fini, 2 = canal au repos, 4 = FH_TX deja leve avant ; +256 x type)");
        for(int i=0;i<nova_iwm.nchunk&&i<12;i++){nova_rap_put("  morceau ");nova_rap_dec((uint32_t)i);nova_rap_put(" vers ");nova_rap_hex(nova_iwm.chunk_dst[i],8);nova_rap_kv(" taille ",nova_iwm.chunk_len[i]);
            nova_rap_kv(" duree ",nova_iwm.chunk_us[i]);nova_rap_put(" us  drapeaux ");nova_rap_hex(nova_iwm.chunk_flags[i],4);nova_rap_nl();}
        nova_rap_kv("Calibrations recues : ",nova_iwm.pdb_count);nova_rap_kv("  autres types ",nova_iwm.pdb_other);nova_rap_kv("  taille max ",nova_iwm.pdb_max);nova_rap_kv("  dernier type ",nova_iwm.pdb_last_type);
        nova_rap_kv("  manquantes ",(uint32_t)nova_iwm.pdb_missing);nova_rap_put("  declencheurs INIT ");nova_rap_hex(nw_calib[1][0],8);nova_rap_put("/");nova_rap_hex(nw_calib[1][1],8);nova_rap_put(" NORMAL ");nova_rap_hex(nw_calib[0][0],8);nova_rap_put("/");nova_rap_hex(nw_calib[0][1],8);nova_rap_nl();
        nova_rap_put("  tailles vues/gardees (CFG, NCH, PAPD x9, TXP x9) :");for(int i=0;i<20;i++){nova_rap_put(" ");nova_rap_dec(nova_iwm.pdb_seen[i]);nova_rap_put("/");nova_rap_dec(nova_iwm.phydb_len[i]);}nova_rap_nl();
        nova_rap_put("Dernieres commandes (code:resultat ; 0 ok, 1 sans reponse, 2 verrou, 3 trop grande, 4 refusee, 5 sans attente) :");nova_rap_nl();nova_rap_put(" ");
        {uint32_t n=nova_iwm.ct_n<48u?nova_iwm.ct_n:48u;for(uint32_t i=0;i<n;i++){uint32_t k=(nova_iwm.ct_n-n+i)%48u;nova_rap_put(" ");nova_rap_hex(nova_iwm.ct_code[k],nova_iwm.ct_code[k]>0xffu?4:2);nova_rap_put(":");nova_rap_dec(nova_iwm.ct_res[k]);if((i%16u)==15u){nova_rap_nl();nova_rap_put(" ");}}nova_rap_nl();}
        nova_rap_put("Drapeaux d'initialisation ");nova_rap_hex((uint32_t)nova_iwm.init_flags,8);nova_rap_put("  erreur logicielle puce ");nova_rap_dec((uint32_t)nova_iwm.fw_error);nova_rap_nl();
        nova_rap_kv("Commandes envoyees ",(uint32_t)nova_iwm.cf_sent);nova_rap_kv(", repondues ",(uint32_t)nova_iwm.cf_done);nova_rap_nl();
        if(nova_iwm.cf_valid){static const char *const nm[16]={"CODE","IDX","INT","FH_INT","GP_CNTRL","RX_CLOSED","RX_CUR","FW_ERR","Q_RDPTR","Q_WRPTR","Q_STATUS","TXFACT","EN_CTRL","FH_TX_STATUS","FH_TX_ERROR","SCHED_BASE"};
            nova_rap_line("Releve commande sans reponse :");
            for(int i=0;i<16;i++){nova_rap_put(i%4?"  ":"   ");nova_rap_put(nm[i]);nova_rap_put("=");nova_rap_hex(nova_iwm.cf[i],8);if((i&3)==3)nova_rap_nl();}}
        if(nova_iwm.dg_valid){nova_rap_put("Releve a l'echec ALIVE : INT=");nova_rap_hex(nova_iwm.dg_int,8);nova_rap_put(" FH_INT=");nova_rap_hex(nova_iwm.dg_fh,8);nova_rap_put(" GP_CNTRL=");nova_rap_hex(nova_iwm.dg_gp,8);
            nova_rap_put(" RESET=");nova_rap_hex(nova_iwm.dg_reset,8);nova_rap_nl();nova_rap_put("                         HW_IF=");nova_rap_hex(nova_iwm.dg_hwif,8);nova_rap_put(" RX_CLOSED=");nova_rap_hex(nova_iwm.dg_rxclosed,8);
            nova_rap_put(" FH_TX_STATUS=");nova_rap_hex(nova_iwm.dg_tssr,8);nova_rap_put(" FH_TX_ERROR=");nova_rap_hex(nova_iwm.dg_txerr,8);nova_rap_nl();}
        nova_rap_kv("Reseaux trouves : ",(uint32_t)nova_iwm.nnet);nova_rap_nl();
        for(int i=0;i<nova_iwm.nnet&&i<NW_MAXNET;i++){NW_NET *nt=&nova_iwm.net[i];nova_rap_put("  * ");nova_rap_put(nt->hidden?"(masque)":nt->ssid);
            nova_rap_kv(" | canal ",(uint32_t)nt->chan);nova_rap_put(" | signal ");nova_rap_int(nt->rssi);nova_rap_put(nt->secure?" dBm | securise":" dBm | ouvert");
            nova_rap_put(" | adresse ");for(int k=0;k<6;k++){nova_rap_hex(nt->bssid[k],2);if(k<5)nova_rap_put(":");} /* L50 : marque de l'appareil */
            nova_rap_nl();}
        /* L50 : detail de la recherche (ecoute passive, rien n'est emis) */
        nova_rap_kv("Recherche : passages ",(uint32_t)nova_iwm.sc_passes);nova_rap_kv(", complets ",(uint32_t)nova_iwm.sc_done_n);
        nova_rap_put(", ecoute par canal (ms)");for(int k=0;k<nova_iwm.sc_passes&&k<3;k++)nova_rap_kv(k?"/":" ",(uint32_t)nova_iwm.sc_dwell[k]);
        nova_rap_put(", duree (ms)");for(int k=0;k<nova_iwm.sc_passes&&k<3;k++)nova_rap_kv(k?"/":" ",nova_iwm.sc_ms[k]);nova_rap_nl();
        nova_rap_kv("Trames recues ",nova_iwm.sc_mpdu);nova_rap_kv(", CRC faux ",nova_iwm.sc_crc_bad);nova_rap_kv(", balises et reponses ",(uint32_t)nova_iwm.frames);nova_rap_nl();
        nova_rap_kv("Fins de tour ",(uint32_t)nova_iwm.sc_iter_n);nova_rap_kv(" (canaux ",nova_iwm.sc_iter_scanned);nova_rap_kv(", dernier ",nova_iwm.sc_iter_last);
        nova_rap_kv(", statut ",nova_iwm.sc_iter_status);nova_rap_kv(")  fins de recherche ",(uint32_t)nova_iwm.sc_off_n);nova_rap_kv(" (statut ",nova_iwm.sc_off_status);nova_rap_line(")");
        nova_rap_put("Canaux entendus (canal:balises) :");{int any=0;for(unsigned c=1;c<200u;c++)if(nova_iwm.sc_chan_hits[c]){nova_rap_kv(" ",c);nova_rap_kv(":",nova_iwm.sc_chan_hits[c]);any=1;}if(!any)nova_rap_put(" aucun");}nova_rap_nl();}
#endif
    nova_rap_nl();nova_rap_line("=== COMPOSANTS PCI (bus:appareil.fonction fabricant:modele classe) ===");
    {unsigned shown=0;for(unsigned bus=0;bus<256u&&shown<120u;bus++)for(unsigned dev=0;dev<32u&&shown<120u;dev++){
        unsigned fns=1;for(unsigned fn=0;fn<fns&&fn<8u;fn++){
            uint32_t id=nova_usb_pci_read(0,(uint8_t)bus,(uint8_t)dev,(uint8_t)fn,0);
            if((id&0xffffu)==0xffffu||id==0u){if(!fn)break;continue;}
            uint32_t cls=nova_usb_pci_read(0,(uint8_t)bus,(uint8_t)dev,(uint8_t)fn,8),hdr=nova_usb_pci_read(0,(uint8_t)bus,(uint8_t)dev,(uint8_t)fn,12);
            if(!fn&&(hdr&0x00800000u))fns=8;
            nova_rap_hex(bus,2);nova_rap_put(":");nova_rap_hex(dev,2);nova_rap_put(".");nova_rap_dec(fn);nova_rap_put("  ");
            nova_rap_hex(id&0xffffu,4);nova_rap_put(":");nova_rap_hex(id>>16,4);nova_rap_put("  classe ");nova_rap_hex(cls>>8,6);nova_rap_nl();shown++;}}}
    nova_rap_nl();nova_rap_line("=== JOURNAL COMPLET (du plus ancien au plus recent) ===");
    {unsigned n=nova_rap_log_count<NOVA_RAP_LOG_LINES?nova_rap_log_count:NOVA_RAP_LOG_LINES;
     if(nova_rap_log_count>NOVA_RAP_LOG_LINES){nova_rap_kv("(les ",nova_rap_log_count-NOVA_RAP_LOG_LINES);nova_rap_line(" premieres lignes ne tiennent plus dans le journal)");}
     for(unsigned i=0;i<n;i++)nova_rap_line(nova_rap_log[(nova_rap_log_count-n+i)%NOVA_RAP_LOG_LINES]);}
    nova_rap_nl();nova_rap_line("=== FIN DU RAPPORT ===");
}
/* Construit et ecrit le rapport ; ne plante jamais le demarrage si la cle refuse. */
static NOVA_XHCI_PLATFORM *nova_rap_platform;
static int nova_rap_at_shutdown; /* L43 : rapport reporte a l'extinction (USB pas demarre) */
static int nova_rap_write_now(void){
    nova_rap_build();
    int r=nova_rap_save(&nova_usb_controller);
    nova_usb_ui_trace("RAPPORT",(uint32_t)r,nova_rap.detail,nova_rap.written);
    nova_usb_ui_trace("RAPPORT_SYNC",(uint32_t)(nova_rap_sync_status+1),0,0); /* L49 : 1 = cle OK, 2 = refusee, 0 = pas tentee */
    return r;
}
static void nova_rap_wait_ms(uint32_t ms){uint64_t t0=nova_usb_now_ms(0);for(;;){uint64_t n=nova_usb_now_ms(0);if(n<t0||n-t0>=ms)break;}}
/* L44 : le rapport A L'ECRAN, page par page, quand il ne peut pas etre ecrit sur
 * la cle. Chaque page attend une touche (aucune limite courte) : Michel peut
 * photographier tranquillement. Echap = quitter. */
static int nova_rap_key_wait(uint32_t max_ms){ /* 0 = delai ecoule, 1 = touche, 2 = Echap */
    uint64_t t0=nova_usb_now_ms(0);clear_pending();nova_l23_diag_key=0;
    for(;;){uint64_t now=nova_usb_now_ms(0);if(now<t0||now-t0>=max_ms)return 0;
        uint8_t st=in8(0x64);
        if((st&1u)&&!(st&0x20u)){uint8_t k=in8(0x60);if(!(k&0x80u)&&now-t0>700u)return k==0x01?2:1;}else if(st&1u)(void)in8(0x60);
        if(nova_usb_controller.running&&!nova_usb_controller.status){(void)nova_xhci_poll(&nova_usb_controller,nova_l23_diag_usb,0,16);if(nova_l23_diag_key&&now-t0>700u)return 1;}}
}
static void nova_rap_view(const NOVA_FRAMEBUFFER *f){
    int W=(int)f->width,H=(int)f->height;const uint32_t bg=0xffffff,fg=0x101418;
    nova_rap_build();nova_rap_text[nova_rap_len<NOVA_RAP_TEXT_BYTES?nova_rap_len:NOVA_RAP_TEXT_BYTES-1u]=0;
    int size=W>=1200?14:12,lh=size+5,top=46,per=(H-top-34)/lh;if(per<8)per=8;
    /* compte des lignes */
    uint32_t total=0;for(uint32_t i=0;i<nova_rap_len;i++)if(nova_rap_text[i]=='\n')total++;
    uint32_t pages=(total+(uint32_t)per-1u)/(uint32_t)per;if(!pages)pages=1;
    uint32_t pos=0;
    for(uint32_t pg=0;pg<pages;pg++){
        fill(f,0,0,W,H,bg);fill(f,0,0,W,38,0x1a73e8);
        {char t[96];int p=0;const char *a="Rapport NOVA L52  -  page ";while(*a)t[p++]=*a++;append_uint(t,&p,pg+1u);t[p++]=' ';t[p++]='/';t[p++]=' ';append_uint(t,&p,pages);t[p]=0;
         nova_nf_text(f,14,9,W-28,t,17,1,0xffffff,0x1a73e8);}
        for(int l=0;l<per&&pos<nova_rap_len;l++){
            char line[200];int n=0;
            while(pos<nova_rap_len&&nova_rap_text[pos]!='\n'){char c=nova_rap_text[pos++];if(c!='\r'&&n<199)line[n++]=c;}
            if(pos<nova_rap_len)pos++;line[n]=0;
            if(n)nova_nf_text(f,10,top+l*lh,W-20,line,size,line[0]=='=',fg,bg);
        }
        fill(f,0,H-30,W,30,0x8a1c14);
        nova_nf_center(f,0,H-29,W,28,pg+1u<pages?"PHOTO de cette page, puis une touche = page suivante   (Echap = arreter)":"PHOTO de cette derniere page, puis une touche = bureau",14,1,0xffffff,0x8a1c14);
        if(nova_rap_key_wait(600000u)==2)break;
    }
}
/* L43 : avant Eteindre / Redemarrer. Si le pilote USB natif n'a jamais demarre
 * (portable : clavier et pave tactile PS/2), NOVA le demarre MAINTENANT : le
 * clavier ne sert plus, il n'y a donc aucun risque de le perdre. */
static void nova_rap_shutdown_hook(void){
    const NOVA_FRAMEBUFFER *f=nova_rap_fb;int W=f?(int)f->width:0,H=f?(int)f->height:0;uint32_t bg=0x0b1220;
    if(f)nova_nf_center(f,0,H/2+40,W,30,"Écriture du rapport sur la clé...",15,0,0xc8d6f0,bg);
    if(!nova_usb_controller.running&&nova_rap_platform){
        int us=nova_xhci_start(&nova_usb_controller,nova_rap_platform,&nova_system_arena,&nova_boot_context);
        nova_usb_ui_trace("USB_POUR_RAPPORT",(uint32_t)us,nova_usb_controller.keyboard_count,nova_usb_controller.disk_count);
    }
    int r=nova_rap_write_now();
    if(!f)return;
    uint32_t c=r==NOVA_RAP_OK?0x0f5a2a:0x8a1c14;fill(f,0,H/2+30,W,90,c);
    nova_nf_center(f,0,H/2+36,W,36,r==NOVA_RAP_OK?"Rapport enregistré sur la clé":"Rapport NON enregistré",20,1,0xffffff,c);
    nova_nf_center(f,0,H/2+76,W,30,r==NOVA_RAP_OK?"EFI \\ NOVA \\ RAPPORT.TXT":nova_rap_status_text(r),14,1,0xffffff,c);
    if(r==NOVA_RAP_OK)nova_rap_wait_ms(4000u); /* L49 : laisser a la cle le temps d enregistrer avant la coupure */
    else{nova_rap_wait_ms(4000u);nova_rap_view(f);} /* L44 : a defaut de fichier, le rapport s'affiche avant de couper */
}
/* Ecran apres la fiche : dit clairement si le rapport est sur la cle. */
static void nova_rap_screen(const NOVA_FRAMEBUFFER *f,NOVA_XHCI_PLATFORM *platform){
    nova_rap_fb=f;nova_rap_platform=platform;nova_rap_hook=nova_rap_shutdown_hook;
    int W=(int)f->width,H=(int)f->height;
    /* USB natif pas demarre (clavier / pave tactile PS/2 actifs) : on ne le lance
     * pas maintenant, pour ne pas risquer le clavier. Rapport a l'extinction. */
    if(!nova_usb_controller.running&&!nova_usb_controller.status){
        nova_rap_at_shutdown=1;nova_usb_ui_trace("RAPPORT_REPORTE",0,0,0);uint32_t bg=0x8a5a00;
        fill(f,0,0,W,H,0x061433);fill(f,0,H/2-80,W,160,bg);
        nova_nf_center(f,0,H/2-70,W,44,"Le rapport sera écrit à l'extinction",25,1,0xffffff,bg);
        nova_nf_center(f,0,H/2-22,W,28,"Quand tu as fini : bouton marche-arrêt en bas à gauche du bureau,",15,1,0xffffff,bg);
        nova_nf_center(f,0,H/2+4,W,28,"puis Éteindre ou Redémarrer. NOVA écrit alors le rapport sur la clé.",15,1,0xffffff,bg);
        nova_nf_center(f,0,H/2+38,W,24,"Fichier : EFI \\ NOVA \\ RAPPORT.TXT  -  pas besoin de photo.",13,0,0xfff0d0,bg);
        nova_nf_center(f,0,H-60,W,24,"Le bureau arrive dans 12 secondes (ou appuie sur une touche).",14,0,0xc8d6f0,0x061433);
        uint64_t t0=nova_usb_now_ms(0);clear_pending();
        for(;;){uint64_t now=nova_usb_now_ms(0);if(now<t0||now-t0>=12000u)break;
            uint8_t st=in8(0x64);if((st&1u)&&!(st&0x20u)){uint8_t k=in8(0x60);if(!(k&0x80u)&&now-t0>1500u)break;}else if(st&1u)(void)in8(0x60);}
        return;
    }
    int r=nova_rap_write_now();uint32_t bg=r==NOVA_RAP_OK?0x0f5a2a:0x8a1c14;
    fill(f,0,0,W,H,0x061433);fill(f,0,H/2-80,W,160,bg);
    nova_nf_center(f,0,H/2-70,W,44,r==NOVA_RAP_OK?"Rapport enregistré sur la clé":"Rapport NON enregistré",25,1,0xffffff,bg);
    nova_nf_center(f,0,H/2-18,W,32,r==NOVA_RAP_OK?"Fichier : EFI \\ NOVA \\ RAPPORT.TXT  -  pas besoin de photo.":nova_rap_status_text(r),r==NOVA_RAP_OK?14:17,1,0xffffff,bg);
    {char l[64];int p=0;const char *a=r==NOVA_RAP_OK?"Secteurs écrits : ":"Code : ";while(*a)l[p++]=*a++;append_uint(l,&p,r==NOVA_RAP_OK?nova_rap.written:(uint32_t)r);
     if(r!=NOVA_RAP_OK){l[p++]=' ';l[p++]='/';l[p++]=' ';append_uint(l,&p,nova_rap.detail);}l[p]=0;
     nova_nf_center(f,0,H/2+26,W,24,l,13,0,0xdfe9ff,bg);}
    if(r!=NOVA_RAP_OK)nova_nf_center(f,0,H/2+50,W,24,"Pas grave : le rapport va s'afficher à l'écran, à photographier page par page.",13,0,0xffe0dc,bg);
    nova_nf_center(f,0,H-60,W,24,r==NOVA_RAP_OK?"Le bureau arrive dans quelques secondes.":"Appuie sur une touche : le rapport va s'afficher à l'écran, page par page.",14,r!=NOVA_RAP_OK,0xc8d6f0,0x061433);
    uint64_t t0=nova_usb_now_ms(0);clear_pending();uint32_t limit=r==NOVA_RAP_OK?4000u:60000u;
    nova_l23_diag_key=0;
    for(;;){uint64_t now=nova_usb_now_ms(0);if(now<t0||now-t0>=limit)break;
        if(r!=NOVA_RAP_OK){ /* L43 : l'ecran rouge reste jusqu'a une touche (PS/2 ou USB) */
            uint8_t st=in8(0x64);if((st&1u)&&!(st&0x20u)){uint8_t k=in8(0x60);if(!(k&0x80u)&&now-t0>2500u)break;}else if(st&1u)(void)in8(0x60);
            if(nova_usb_controller.running&&!nova_usb_controller.status){(void)nova_xhci_poll(&nova_usb_controller,nova_l23_diag_usb,0,16);if(nova_l23_diag_key&&now-t0>2500u)break;}
        }else{uint8_t st=in8(0x64);if(st&1u)(void)in8(0x60);}}
    if(r!=NOVA_RAP_OK)nova_rap_view(f); /* L44 : a defaut de fichier, le rapport s'affiche */
}
#endif
#endif
#endif
#if NOVA_NATIVE_R81
/* A fresh, read-only confirmation for the exact controller actually owned by
 * the running driver. Never infer ACTIVE from a PCI class or cached label. */
static NOVA_UPDATE_R81_ASSESSMENT nova_r81_update_assessment(const NOVA_UPDATE_R81_DEVICE *d){
    const NOVA_UPDATE_R81_TARGET target={"x86_64",NOVA_UPDATE_R81_KERNEL_VERSION};
    NOVA_UPDATE_R81_RUNTIME runtime;size_t count=0;
    NOVA_UPDATE_R81_READ32 read32=nova_r81_update_ui.read32;void *ctx=nova_r81_update_ui.context;
    NOVA_UPDATE_R81_DRIVER driver=NOVA_UPDATE_R81_DRIVER_NONE;
    if(d&&read32&&(d->metadata&NOVA_UPDATE_R81_META_CLASS)){
#if NOVA_NATIVE_R7
        if(nova_r7_ethernet.running&&nova_r7_ethernet.status==NOVA_E1000_R7_OK&&
           nova_r7_ethernet.bus==d->bus&&nova_r7_ethernet.dev==d->device&&nova_r7_ethernet.fn==d->function&&
           nova_r7_ethernet.io.pci_read32==read32&&nova_r7_ethernet.io.context==ctx)driver=NOVA_UPDATE_R81_DRIVER_E1000;
#endif
        if(nova_usb_controller.running&&nova_usb_controller.status==NOVA_XHCI_OK&&
           nova_usb_controller.bus==d->bus&&nova_usb_controller.dev==d->device&&nova_usb_controller.fn==d->function&&
           nova_usb_controller.io.pci_read32==read32&&nova_usb_controller.io.context==ctx)driver=NOVA_UPDATE_R81_DRIVER_XHCI;
        if(nova_l19_audio.running&&nova_l19_audio.status==NOVA_HDA_OK&&
           nova_l19_audio.bus==d->bus&&nova_l19_audio.dev==d->device&&nova_l19_audio.fn==d->function&&
           nova_l19_audio.io.pci_read32==read32&&nova_l19_audio.io.context==ctx)driver=NOVA_UPDATE_R81_DRIVER_HDA;
        if(nova_l20_ahci.running&&nova_l20_ahci.status==NOVA_STO_OK&&nova_l20_ahci.bus==d->bus&&
           nova_l20_ahci.dev==d->device&&nova_l20_ahci.fn==d->function&&nova_l20_ahci.io.pci_read32==read32)
            driver=NOVA_UPDATE_R81_DRIVER_AHCI;
        if(nova_l20_nvme.running&&nova_l20_nvme.status==NOVA_STO_OK&&nova_l20_nvme.bus==d->bus&&
           nova_l20_nvme.dev==d->device&&nova_l20_nvme.fn==d->function&&nova_l20_nvme.io.pci_read32==read32)
            driver=NOVA_UPDATE_R81_DRIVER_NVME;
#if NOVA_NATIVE_R7
        if(nova_l21_use_rtl&&nova_l21_rtl.running&&nova_l21_rtl.status==NOVA_RTL_OK&&nova_l21_rtl.bus==d->bus&&
           nova_l21_rtl.dev==d->device&&nova_l21_rtl.fn==d->function&&nova_l21_rtl.io.pci_read32==read32)
            driver=NOVA_UPDATE_R81_DRIVER_RTL8139;
#endif
        if(driver!=NOVA_UPDATE_R81_DRIVER_NONE){
            uint32_t id=read32(ctx,d->bus,d->device,d->function,0);
            uint32_t cls=read32(ctx,d->bus,d->device,d->function,8);nova_r81_update_ui.runtime_reads+=2u;
            uint32_t expected_id=((uint32_t)d->device_id<<16)|d->vendor_id;
            uint32_t expected_cls=((uint32_t)d->class_code<<24)|((uint32_t)d->subclass<<16)|((uint32_t)d->prog_if<<8)|d->revision;
            int still_running=driver==NOVA_UPDATE_R81_DRIVER_XHCI?(nova_usb_controller.running&&nova_usb_controller.status==NOVA_XHCI_OK):0;
#if NOVA_NATIVE_R7
            if(driver==NOVA_UPDATE_R81_DRIVER_E1000)still_running=nova_r7_ethernet.running&&nova_r7_ethernet.status==NOVA_E1000_R7_OK;
#endif
            if(driver==NOVA_UPDATE_R81_DRIVER_HDA)still_running=nova_l19_audio.running&&nova_l19_audio.status==NOVA_HDA_OK;
            if(driver==NOVA_UPDATE_R81_DRIVER_AHCI)still_running=nova_l20_ahci.running&&nova_l20_ahci.status==NOVA_STO_OK;
            if(driver==NOVA_UPDATE_R81_DRIVER_NVME)still_running=nova_l20_nvme.running&&nova_l20_nvme.status==NOVA_STO_OK;
#if NOVA_NATIVE_R7
            if(driver==NOVA_UPDATE_R81_DRIVER_RTL8139)still_running=nova_l21_rtl.running&&nova_l21_rtl.status==NOVA_RTL_OK;
#endif
            if(id==expected_id&&cls==expected_cls&&still_running){
                runtime.vendor_id=(uint16_t)id;runtime.device_id=(uint16_t)(id>>16);runtime.revision=(uint8_t)cls;
                runtime.bus=d->bus;runtime.device=d->device;runtime.function=d->function;runtime.active=1;
                runtime.driver=driver;runtime.architecture="x86_64";runtime.kernel_version=NOVA_UPDATE_R81_KERNEL_VERSION;count=1;
            }
        }
    }
    return nova_update_r81_assess(d,&target,count?&runtime:0,count);
}
/* L49 : ce composant est-il la puce son que le pilote NOVA fait fonctionner ? */
static int nova_l49_audio_is(const NOVA_UPDATE_R81_DEVICE *d){
    return d&&nova_l19_audio.running&&nova_l19_audio.status==NOVA_HDA_OK&&
           nova_l19_audio.bus==d->bus&&nova_l19_audio.dev==d->device&&nova_l19_audio.fn==d->function;
}
/* L07: an explicit read-only user test of one selected PCI device.
 * Drivers continue their normal boot path; never reset E1000 or USB. */
static void nova_l07_check_selected(void){
    if(!nova_r81_update_ui.detail_open||
       nova_r81_update_ui.detail_index>=nova_r81_update_ui.scan.record_count)return;
    unsigned index=nova_r81_update_ui.detail_index;
    const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[index];
    NOVA_UPDATE_R81_READ32 read32=nova_r81_update_ui.read32;
    void *ctx=nova_r81_update_ui.context;
    NOVA_L07_CHECK outcome=NOVA_L07_NO_SUPPORTED_DRIVER;
    uint32_t id=UINT32_MAX,cls=UINT32_MAX;
    /* L49 : << Verifier >> adapte au composant. Avant, tous recevaient le
     * message reseau (<< pas de pilote reseau >> pour l'affichage, le son...).
     * Son actif : le bouton devient << Tester le son >> et joue le carillon. */
    NOVA_UPDATE_R81_CATEGORY l49_cat=nova_update_r81_classify(d);
    if(l49_cat!=NOVA_UPDATE_R81_NETWORK){
        int code=8;
        if(l49_cat==NOVA_UPDATE_R81_AUDIO&&nova_l49_audio_is(d))code=nova_hda_l19_chime(&nova_l19_audio)?5:6;
        nova_r81_update_ui.check_done=1;nova_r81_update_ui.check_index=(int)index;
        nova_r81_update_ui.check_code=code;nova_r81_update_ui.check_link=0;
        nova_usb_ui_trace("VERIFIER",(uint32_t)l49_cat,(uint32_t)code,nova_l19_audio.played_ms);
        return;
    }
    if(read32 && (d->metadata&NOVA_UPDATE_R81_META_CLASS)){
        id=read32(ctx,d->bus,d->device,d->function,0u);
        cls=read32(ctx,d->bus,d->device,d->function,8u);
        nova_r81_update_ui.runtime_reads+=2u;
        int same_bdf=nova_r7_ethernet.bus==d->bus&&
                     nova_r7_ethernet.dev==d->device&&nova_r7_ethernet.fn==d->function;
        int running=nova_r7_ethernet.running&&nova_r7_ethernet.status==NOVA_E1000_R7_OK;
        int link=0;
        if(running&&same_bdf&&nova_r7_ethernet.base){
            /* Read E1000 STATUS; does not write PCI config, DMA, or Ethernet. */
            link=(nova_e1000_r7_read(&nova_r7_ethernet,8u)&2u)!=0u;
        }
        outcome=nova_l07_e1000_check(d,id,cls,running,nova_r7_ethernet.status,same_bdf,link);
    }
    nova_r81_update_ui.check_done=1;
    nova_r81_update_ui.check_index=(int)index;
    nova_r81_update_ui.check_code=(int)outcome;
    nova_r81_update_ui.check_link=outcome==NOVA_L07_RUNNING_WITH_LINK;
    if(nova_diag_enabled){
        char line[112];int p=18;copy_text(line,sizeof(line),"NOVA7|DRIVER_TEST|");
        append_uint(line,&p,d->bus);line[p++]='|';append_uint(line,&p,d->device);line[p++]='|';
        append_uint(line,&p,d->function);line[p++]='|';append_uint(line,&p,(uint32_t)outcome);
        line[p++]='|';append_uint(line,&p,(uint32_t)nova_r81_update_ui.check_link);
        line[p]=0;nova_diag_emit(line);
    }
}
#endif
int nova_kernel_prepare_boot(const NOVA_BOOT_INFO *boot){
#if NOVA_NATIVE_R7
    nova_r7_prepare();
#endif
    nova_diag_enabled=0;nova_is_autonomous=1;nova_local_ready=0;nova_local_session=0;
    memset(&nova_local_fs,0,sizeof(nova_local_fs));memset(&nova_system_arena,0,sizeof(nova_system_arena));
    copy_text(nova_local_fault,sizeof(nova_local_fault),"ARCHIVE RAM NON DISPONIBLE.");
    if(!nova_boot_info_valid(boot))return 0;
    nova_boot_context=*boot;nova_is_autonomous=boot->mode==NOVA_BOOT_MODE_AUTONOMOUS;
    if(!nova_is_autonomous)return 1;
    if(!nova_arena_init(&nova_system_arena,boot->arena_base,boot->arena_bytes))return 0;
    nova_local_session=nova_arena_alloc(&nova_system_arena,sizeof(*nova_local_session),16u);
    if(!nova_local_session){copy_text(nova_local_fault,sizeof(nova_local_fault),"MEMOIRE PRIVEE INSUFFISANTE.");return 1;}
    if(boot->initrd_status!=NOVA_INITRD_OK){
        static const char *const errors[]={"OK","ARCHIVE RAM ABSENTE DU MEDIA.","LECTURE ARCHIVE UEFI IMPOSSIBLE.","ARCHIVE TROP GRANDE.","ALLOCATION ARCHIVE IMPOSSIBLE."};
        copy_text(nova_local_fault,sizeof(nova_local_fault),errors[boot->initrd_status]);return 1;
    }
    if(!nova_ramfs_mount(&nova_local_fs,boot->initrd,(size_t)boot->initrd_bytes)||!nova_local_files_init(nova_local_session,&nova_local_fs,54u)){
        copy_text(nova_local_fault,sizeof(nova_local_fault),"ARCHIVE RAM INVALIDE - AUCUN SECOURS HOTE.");return 1;
    }
    nova_local_ready=1;return 1;
}
/* Best-effort fatal display. No recovery, IRQ handling or emergency IST stack
 * is claimed. The preview is shared with native guard/render tests. */
static void nova_fault_hex(char out[17],uint64_t value){
    static const char hex[]="0123456789ABCDEF";
    for(unsigned i=0;i<16u;i++)out[i]=hex[(value>>((15u-i)*4u))&15u];out[16]=0;
}
static void nova_fault_draw(const NOVA_FRAMEBUFFER *f,uint64_t vector,uint64_t error,uint64_t rip,uint64_t cr2){
    if(!nova_framebuffer_valid(f))return;
    int width=(int)f->width-40;
    fill(f,20,20,width,260,0x201526);border(f,20,20,width,260,0x8c6fe8,3);
    text(f,36,42,"NOVA - ARRET DU NOYAU",3,0xffcf7a);
    text(f,36,88,vector==14u?"ACCES MEMOIRE INVALIDE":"EXCEPTION OU CONTRAT INVALIDE",2,0xeafaff);
    char line[80];copy_text(line,sizeof(line),"VECTEUR ");int p=8;append_uint(line,&p,(uint32_t)vector);
    copy_text(line+p,(int)sizeof(line)-p," | ERREUR ");p+=10;append_uint(line,&p,(uint32_t)error);line[p]=0;text(f,36,126,line,2,0x4ee9de);
    char hex[17];nova_fault_hex(hex,rip);text(f,36,164,"RIP",1,0x9abbd0);text(f,78,164,hex,1,0xeafaff);
    if(vector==14u){nova_fault_hex(hex,cr2);text(f,36,188,"CR2",1,0x9abbd0);text(f,78,188,hex,1,0xeafaff);}
    text(f,36,226,"DIAGNOSTIC FATAL - AUCUNE REPRISE AUTOMATIQUE",1,0xffcf7a);
}
_Noreturn void nova_fault_stop(uint64_t vector,uint64_t error,uint64_t rip,uint64_t cr2){
    __asm__ __volatile__("cli":::"memory");
    if(!nova_fault_active){nova_fault_active=1;
        nova_fault_draw(&nova_boot_context.framebuffer,vector,error,rip,cr2);
        char line[80];copy_text(line,sizeof(line),"NOVA5|FAULT|");int p=12;append_uint(line,&p,(uint32_t)vector);line[p++]='|';append_uint(line,&p,(uint32_t)error);line[p]=0;nova_diag_emit(line);
    }
    for(;;)__asm__ __volatile__("cli; hlt");
}

void nova_kernel_boot(const NOVA_BOOT_INFO *boot){
    __asm__ __volatile__("cli":::"memory");
    if(nova_kernel_prepare_boot(boot)){
        nova_input_usb_only=nova_is_autonomous && !NOVA_QEMU_PS2_INPUT_L04;
        nova_fault_active=0;
        if(!nova_exceptions_prepare(&nova_exception_table,nova_exceptions_current_cs()))nova_fault_stop(255u,1u,0,0);
        nova_exceptions_install(&nova_exception_table); /* IF remains clear: polling only. */
        if(nova_is_autonomous){
            serial_init();nova_diag_enabled=1;
            nova_diag_emit("NOVA5|BOOT|AUTO");
            nova_diag_emit(nova_input_usb_only?"NOVA6|BOOT|USB_ONLY":"NOVA6|BOOT|PS2_TEST_L04");
            nova_diag_emit(nova_input_usb_only?"NOVA6|PS2|OFF":"NOVA6|PS2|ON_TEST");
        }
        nova_kernel_start(&nova_boot_context.framebuffer,nova_boot_context.memory_map,nova_boot_context.memory_map_bytes,nova_boot_context.descriptor_size);
    }
    if(boot&&nova_framebuffer_valid(&boot->framebuffer)){
        fill(&boot->framebuffer,20,20,(int)boot->framebuffer.width-40,96,0x301629u);
        text(&boot->framebuffer,36,38,"NOVA : CONTRAT DE DEMARRAGE INVALIDE",2,0xffcf7a);
    }
    for(;;)__asm__ __volatile__("cli; hlt");
}

void nova_kernel_start(const NOVA_FRAMEBUFFER *f,const void *map,EFI_UINTN map_bytes,EFI_UINTN desc_bytes){
    (void)map;(void)map_bytes;(void)desc_bytes;
    if(!nova_framebuffer_valid(f))return;
    int selected=0,open_app=-1,gaze=0,gaze_notice=0,display_mode=DISPLAY_LARGE,last_origin=ORIGIN_NONE;
    int extended=0,set2=0,release_prefix=0,i_held=0;NOVA_MODIFIERS modifiers={0};NOVA_NAVIGATION_KEYS navigation_keys={0};
    NOVA_MOUSE mouse;mouse_reset(&mouse,(int)f->width,(int)f->height);
    int ps2_mouse_seen=0,ps2_click_seen=0,ps2_bottom_seen=0,ps2_dock_seen=0; /* bounded non-sensitive diagnostic */
    dock_reset_animation();
    nova_host_wifi_begin(&nova_wifi_host);
    /* No scan has been requested at boot: avoid a false 35-second timeout. */
    nova_wifi_host.state=NOVA_HOST_WIFI_ABSENT;nova_wifi_host.ready=1;
    nova_wifi_choice_reset(&nova_wifi_choice_l14);
    nova_wifi_form_reset(&nova_wifi_form_l14);
    nova_route_reset();if(!nova_is_autonomous)serial_init();(void)nova_preferences_load(&display_mode);
#if NOVA_COM2_DIAG_TEST
    nova_usb_ui_trace("FRAME",f->width,f->height,0);
#endif
#if NOVA_COM2_QEMU_SYNTHETIC
    /* VM-only experimental binary: never boot this profile on physical hardware. */
    if(nova_is_autonomous)(void)nova_com2_synthetic_start();
#endif
    /* COM3 communicates only with an optional 127.0.0.1 read-only Wi-Fi bridge. */
    if(nova_is_autonomous){nova_wifi_io_init();nova_wifi_io_active=nova_wifi_com3_ready;}
    NOVA_USB_UI usb_ui={f,&mouse,&selected,&open_app,&gaze,&gaze_notice,&display_mode,&last_origin};
    /* L06: PCI inventory and Ethernet driver are independent of whether
     * the USER INPUT is USB or PS/2. L05 incorrectly tied both to USB-only.
     * This does not switch or poll the mouse and does not touch the host.
     * The E1000 driver still refuses unsupported IDs/hardware itself. */
    NOVA_XHCI_PLATFORM platform={0,nova_usb_pci_read,nova_usb_pci_write,nova_usb_mmio_read,nova_usb_mmio_write,nova_usb_now_ms,nova_usb_driver_trace};
#if NOVA_NATIVE_R81
    nova_r81_update_bind(platform.pci_read32,platform.context);
    if(nova_is_autonomous)nova_usb_ui_trace("PCI_SCAN_READY",1u,0u,0u);
#endif
    if(nova_input_usb_only){
        (void)nova_xhci_start(&nova_usb_controller,&platform,&nova_system_arena,&nova_boot_context);
        nova_usb_ui_trace("INPUT_STATE",(uint32_t)nova_usb_controller.status,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
    }else{
        int ps2_controller_status=init_ps2();
        int ps2_mouse_status=ps2_controller_status?99:init_mouse();
#if NOVA_NATIVE_R81
        nova_r81_update_ui.ps2_controller=ps2_controller_status;
        nova_r81_update_ui.ps2_mouse=ps2_mouse_status;
#endif
        if(nova_is_autonomous)nova_usb_ui_trace("PS2_INIT",(uint32_t)ps2_controller_status,(uint32_t)ps2_mouse_status,0);
#if NOVA_USB_HYBRIDE_L23
#if NOVA_L30_INPUT_AUTO
        if(nova_is_autonomous&&ps2_controller_status==0){nova_l30_usb_deferred=1;nova_l30_t0=nova_usb_now_ms(0);nova_usb_ui_trace("L30_USB_DIFFERE",0,0,0);}
        else
#endif
        if(nova_is_autonomous){
            int us=nova_xhci_start(&nova_usb_controller,&platform,&nova_system_arena,&nova_boot_context);
            nova_l23_usb_hybrid=(us==0&&nova_usb_controller.running);
            nova_usb_ui_trace("USB_HYBRIDE",(uint32_t)us,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
        }
#endif
    }
#if NOVA_NATIVE_R7
    /* Boot-time driver binding: run native compiled E1000 once, in either
     * input mode. It checks the exact 8086:100e PCI ID, BAR, timeouts and DMA.
     * A successful return is NOT evidence of working Internet/DNS/TLS. */
    nova_r7_network_boot(&platform);
    if(nova_is_autonomous)nova_usb_ui_trace("AUTODRIVER",(uint32_t)nova_r7_ethernet.status,
                                              (uint32_t)nova_r7_ethernet.running,(uint32_t)nova_r7_ethernet.link);
#if NOVA_NATIVE_R8
    /* L09: existing DHCP engine, once at startup, strictly within QEMU's
     * isolated user-network. This is a read-only connectivity diagnostic:
     * no Windows Wi-Fi interaction, no persistent IP/routing/DNS changes,
     * and it never claims browsing or external Internet succeeded. */
    if(nova_is_autonomous){
        int allow=nova_l09_can_probe(nova_r7_ethernet.running,(int)nova_r7_ethernet.status,
                                    nova_r7_ethernet.link,nova_r7_pending,nova_r8_netdiag_busy());
        int started=allow?nova_r8_diag_request(nova_usb_now_ms(0)):0;
        nova_r7_trace("DHCP_AUTO",(uint32_t)started,
                      (uint32_t)nova_l09_network_state(nova_r7_ethernet.running,
                                      (int)nova_r7_ethernet.status,nova_r7_ethernet.link,
                                      nova_r8_netdiag_state()),
                      (uint32_t)nova_r8_netdiag_error());
    }
#endif
#endif
    /* L19 : pilote audio HD natif, une seule tentative au demarrage. Si une
     * sortie est confirmee, bref repere sonore d'arrivee sur le bureau
     * (~0,45 s). Aucun son n'est annonce sans DMA reellement consomme. */
    if(nova_is_autonomous){
        int hda=nova_hda_l23_start_best(&nova_l19_audio,&platform,&nova_system_arena,&nova_boot_context);
        nova_usb_ui_trace("HDA_INIT",(uint32_t)hda,nova_l19_audio.dacs,nova_l19_audio.pins);
        if(hda==NOVA_HDA_OK){
            int played=nova_hda_l19_chime(&nova_l19_audio);
            nova_usb_ui_trace("HDA_CHIME",(uint32_t)played,nova_l19_audio.frames_played,nova_l19_audio.played_ms);
        }
    }
    /* L20 : disques en LECTURE SEULE (IDENTIFY + secteur 0). Aucune ecriture. */
    if(nova_is_autonomous){
        int st=nova_ahci_l23_start_best(&nova_l20_ahci,&platform,&nova_system_arena,&nova_boot_context);
        nova_usb_ui_trace("AHCI_INIT",(uint32_t)st,(uint32_t)(nova_l20_ahci.sectors>>11),nova_l20_ahci.sector0_sig);
        st=nova_nvme_l20_start(&nova_l20_nvme,&platform,&nova_system_arena,&nova_boot_context);
        nova_usb_ui_trace("NVME_INIT",(uint32_t)st,
            (uint32_t)(nova_l20_nvme.sector_bytes?nova_l20_nvme.sectors*nova_l20_nvme.sector_bytes>>20:0),nova_l20_nvme.sector0_sig);
    }
    /* L15: ask the Windows HOST for the active Wi-Fi network once at boot,
     * read-only; no additional driver or automatic association requested. */
    if(nova_is_autonomous&&nova_wifi_com3_ready)nova_wifi_host_request();
#if NOVA_MATERIEL_DIAG_L22
    if(nova_is_autonomous)nova_l22_diag_screen(f,&platform);
    if(nova_is_autonomous)nova_l35_wifi_screen(f,&platform); /* L35 : Wi-Fi natif, etape 1 */
    if(nova_is_autonomous)nova_rap_screen(f,&platform);      /* L42/L43 : rapport ecrit sur la cle */
#endif
    desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);
    if(nova_is_autonomous)nova_diag_emit(nova_input_usb_only?"NOVA6|READY|USB":"NOVA5|READY|PS2");
    for(;;){
#if NOVA_COM2_TEST
        if(nova_com2_bound){if(nova_com2_test_step(nova_usb_now_ms(0))&&open_app==APP_WEB)
            window(f,open_app,&mouse,display_mode,last_origin);}
        else
#endif
#if NOVA_WEB_FAKE_TEST
        if(nova_web_fake_active()&&nova_fake_web_tick(nova_usb_now_ms(0))&&open_app==APP_WEB)
            window(f,open_app,&mouse,display_mode,last_origin);
#endif
#if NOVA_NATIVE_R81
        /* Before all input branches/USB continues: read-only budget eight. */
        if(nova_r81_update_step()&&open_app==APP_SETTINGS&&nova_r81_update_ui.visible)
            window(f,open_app,&mouse,display_mode,last_origin);
#endif
        /* Bounded COM3 polling, never blocks PS/2 input or Ethernet service. */
        if(nova_wifi_host_step()){
            nova_r7_trace("WIFI_HOST",(uint32_t)nova_wifi_host.state,(uint32_t)nova_wifi_host.received,(uint32_t)nova_wifi_io_active);
            /* No SSIDs or secrets in COM1: anonymous host association state. */
            nova_r7_trace("WIFI_ACTIVE",(uint32_t)nova_wifi_host.active_state,
                          (uint32_t)nova_l15_windows_connected(&nova_wifi_host),0u);
            if(open_app==APP_NETWORK)window(f,open_app,&mouse,display_mode,last_origin);
            else if(open_app<0&&flow_mode==FLOW_HOME&&dock_hover==3)
                dock_redraw_region(f,&mouse);
        }
        (void)nova_clock_render_tick(f,open_app,selected,&mouse,gaze,gaze_notice,display_mode,last_origin,nova_read_tsc());
        /* Run before every input branch: PS/2 traffic and keyboard prefixes
         * cannot skip the animation scheduler through a continue statement. */
        if(open_app<0&&flow_mode==FLOW_HOME){
            int animated=nova_clock_ticks_per_ms?dock_tick(nova_clock_at(nova_read_tsc())):dock_snap_untimed();
            if(animated)dock_redraw_region(f,&mouse);
        }

#if NOVA_NATIVE_R7
        if(nova_is_autonomous){
            int network_changed=nova_r7_service_step();
#if NOVA_NATIVE_R8
            network_changed|=nova_r8_diag_step(nova_usb_now_ms(0));
#endif
            if(network_changed&&(open_app==APP_WEB||open_app==APP_NETWORK))window(f,open_app,&mouse,display_mode,last_origin);
        }
#endif
        if(nova_input_usb_only){
            uint32_t keys=nova_usb_controller.keyboard_count,pointers=nova_usb_controller.mouse_count;int state=nova_usb_controller.status;
            (void)nova_xhci_poll(&nova_usb_controller,nova_usb_ui_event,&usb_ui,32u);
            if(keys!=nova_usb_controller.keyboard_count||pointers!=nova_usb_controller.mouse_count||state!=nova_usb_controller.status){
                nova_usb_ui_trace("INPUT_STATE",(uint32_t)nova_usb_controller.status,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);
            }
            __asm__ __volatile__("pause");continue;
        }
        if(nova_l23_usb_hybrid&&nova_usb_controller.running&&!nova_usb_controller.status){
            uint32_t reports=nova_usb_controller.report_count;
            (void)nova_xhci_poll(&nova_usb_controller,nova_usb_ui_event,&usb_ui,32u);
            if(nova_usb_controller.status){
                nova_usb_ui_trace("INPUT_STATE",(uint32_t)nova_usb_controller.status,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
                nova_l23_usb_hybrid=0;
            }
            if(reports!=nova_usb_controller.report_count&&!nova_l23_usb_seen){
                nova_l23_usb_seen=1;nova_diag_emit("NOVA6|USB|PREMIER_RAPPORT");
            }
        }
#if NOVA_L30_INPUT_AUTO
        if(nova_l30_usb_deferred&&!nova_l30_ps2_activity&&nova_usb_now_ms(0)-nova_l30_t0>=8000u){
            nova_l30_usb_deferred=0;
            int us=nova_xhci_start(&nova_usb_controller,&platform,&nova_system_arena,&nova_boot_context);
            nova_l23_usb_hybrid=(us==0&&nova_usb_controller.running);
            nova_usb_ui_trace("USB_HYBRIDE",(uint32_t)us,nova_usb_controller.keyboard_count,nova_usb_controller.mouse_count);
        }
#endif
        uint8_t status=in8(0x64);
        if(status&1u){
            uint8_t scan=in8(0x60);
#if NOVA_L30_INPUT_AUTO
            nova_l37_ps2_seen(scan);
#endif
            if(status&0x20u){
                /* Every AUX stream byte is packet data here, including FA/FE
                 * in movement slots. Command replies were consumed at init. */
                if(mouse_feed(&mouse,scan)){
                    if(!ps2_mouse_seen){ps2_mouse_seen=1;nova_diag_emit("NOVA6|PS2|MOUSE_PACKET");}
                    if(mouse.left_pressed&&!ps2_click_seen){ps2_click_seen=1;nova_diag_emit("NOVA6|PS2|FIRST_CLICK");}
                    /* Diagnostics only: never change cursor coordinates or mouse driver. */
                    if(!ps2_bottom_seen&&mouse.y>=(int)f->height-90){ps2_bottom_seen=1;
                        nova_r7_trace("MOUSE_BOTTOM",(uint32_t)mouse.y,(uint32_t)f->height,0u);}
                    if(!ps2_dock_seen&&dock_hit_at(f,mouse.x,mouse.y)>=0){ps2_dock_seen=1;
                        nova_r7_trace("MOUSE_DOCK",(uint32_t)mouse.y,(uint32_t)f->height,0u);}
                    int redraw=mouse.left_pressed,old_selected=selected;
                    int l34pw=open_app<0?nova_l34_power_mouse(f,mouse.x,mouse.y,mouse.left_pressed):0;
                    if(l34pw){redraw=l34pw==1;}
                    else if(open_app<0){
                        if(flow_mode==FLOW_HOME){
                            if(dock_keyboard_focus>=0){dock_keyboard_focus=-1;redraw=1;}
                            if(flow_home_focus>=0){flow_home_focus=-1;redraw=1;}
                            int hover=flow_mouse_choice(f,mouse.x,mouse.y);
                            if(hover!=flow_home_hover){flow_home_hover=hover;redraw=1;}
                            (void)dock_set_hover(f,mouse.x,mouse.y);
                        }else if(dock_hover>=0){(void)dock_set_hover(f,-1,-1);redraw=1;}
                        if(flow_mode==FLOW_HOME && mouse.left_pressed && dock_hit_at(f,mouse.x,mouse.y)>=0){
                            int dock_index=dock_hit_at(f,mouse.x,mouse.y);
                            if(dock_index==0){flow_mode=FLOW_TOOLS;open_app=-1;}
                            else open_app=dock_apps[dock_index];
                            gaze=0;gaze_notice=0;last_origin=ORIGIN_MOUSE;redraw=1;
                            if(open_app>=0)open_app=nova_app_open(open_app,last_origin,&display_mode);
                        }else if((flow_mode==FLOW_HOME||flow_mode==FLOW_LIBRARY) && mouse.left_pressed &&
                                  nova_approved_sidebar_action(f,mouse.x,mouse.y)!=SIDEBAR_NONE){
                            int action=nova_approved_sidebar_action(f,mouse.x,mouse.y);
                            if(action==SIDEBAR_TOOLS){flow_mode=FLOW_TOOLS;open_app=-1;}
                            else if(action==SIDEBAR_HOME){(void)flow_perform(FLOW_ACTION_HOME);open_app=-1;}
                            else if(action==SIDEBAR_CREATION){flow_selected=1;(void)flow_perform(FLOW_ACTION_CHOOSE);open_app=-1;}
                            else open_app=action;
                            last_origin=ORIGIN_MOUSE;redraw=1;
                            if(open_app>=0)open_app=nova_app_open(open_app,last_origin,&display_mode);
                        }else if(flow_mode==FLOW_TOOLS){
                            if(mouse.left_pressed&&flow_mouse_action(f,mouse.x,mouse.y)==FLOW_ACTION_HOME){
                                (void)flow_perform(FLOW_ACTION_HOME);redraw=1;last_origin=ORIGIN_MOUSE;
                            }else{
                                int hit=tile_at(f,mouse.x,mouse.y);if(hit>=0)selected=hit;
                                if(mouse.left_pressed&&hit>=0){gaze=0;gaze_notice=0;last_origin=ORIGIN_MOUSE;open_app=nova_app_open(hit,last_origin,&display_mode);}
                            }
                        }else{
                            int choice=flow_mouse_choice(f,mouse.x,mouse.y);
                            if(choice>=0){
                                if(flow_mode==FLOW_HOME&&flow_selected!=choice){flow_selected=choice;redraw=1;}
                                if(flow_mode==FLOW_DETAIL&&flow_detail_selected!=choice){flow_detail_selected=choice;redraw=1;}
                            }
                            if(mouse.left_pressed){
                                int action=flow_mouse_action(f,mouse.x,mouse.y);
                                if(action!=FLOW_ACTION_NONE){
                                    int target=flow_perform(action);
                                    last_origin=ORIGIN_MOUSE;redraw=1;
                                    if(target>=0){gaze=0;gaze_notice=0;open_app=action==FLOW_ACTION_RESUME?nova_app_resume(last_origin,&display_mode):nova_app_open(target,last_origin,&display_mode);}
                                }
                            }
                        }
                    }else if(mouse.left_pressed){
                        if(open_app==APP_WEB){
                            int action=web_mouse_action(f,mouse.x,mouse.y);last_origin=ORIGIN_MOUSE;
                            if(web_action_waits(action)){web_state.loading=1;window(f,open_app,&mouse,display_mode,last_origin);}
                            open_app=nova_app_action(open_app,action,last_origin,&display_mode);
                        }else if(open_app==APP_NETWORK){
                            last_origin=ORIGIN_MOUSE;
                            if(nova_is_autonomous){
                                /* L13 regression: legacy NET hitboxes ignored the L13
                                 * autonomous HOME/refresh/page/SSID controls. */
                                open_app=nova_app_mouse(f,open_app,mouse.x,mouse.y,last_origin,&display_mode);
                            }else{
                                int action=network_mouse_action(f,mouse.x,mouse.y);
                                if(network_action_waits(action)){copy_text(net_state.message,241,action==NET_ACT_CONNECT?"CONNEXION EN COURS - PATIENTEZ SANS RECLIQUER":"CHARGEMENT DES RESEAUX...");window(f,open_app,&mouse,display_mode,last_origin);}
                                open_app=nova_app_action(open_app,action,last_origin,&display_mode);
                            }
                        }else{last_origin=ORIGIN_MOUSE;open_app=nova_app_mouse(f,open_app,mouse.x,mouse.y,last_origin,&display_mode);}
                    }
                    if(redraw||selected!=old_selected){if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);}
                    else render_move_cursor(f,&mouse);
                }continue;
            }
            if(scan==0xFA||scan==0xFE)continue;
            if(scan==0xE0||scan==0xE1){extended=1;continue;}
            if(scan==0xF0){release_prefix=1;set2=1;continue;}
            int ext=extended;extended=0;int release=0;
            if(set2){release=release_prefix;release_prefix=0;}else{release=(scan&0x80u)!=0;scan=(uint8_t)(scan&0x7fu);}
            if(keyboard_modifier(&modifiers,scan,ext,set2,release))continue;
            int a=keyboard_action(scan,ext,set2);
            int backspace=!ext&&scan==(set2?0x66:0x0e),escape=!ext&&scan==(set2?0x76:0x01);
            if(release){char released=password_char(scan,ext,set2,0,0,0);(void)nova_app_key(open_app,a,released,backspace,0,escape,1,last_origin,&display_mode);(void)network_key_event(&navigation_keys,a,0,backspace,escape,1);if(a==7)i_held=0;continue;}
            if(nova_app_unavailable(open_app)||open_app==APP_FILES||open_app==APP_DOCUMENTS||open_app==APP_PHOTOS){
                char typed=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr);
                int tab=!ext&&scan==(set2?0x0d:0x0f);
                last_origin=ORIGIN_KEYBOARD;
                open_app=nova_app_key(open_app,a,typed,backspace,tab,escape,0,last_origin,&display_mode);
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);
                else window(f,open_app,&mouse,display_mode,last_origin);
                continue;
            }
            if(open_app==APP_NETWORK){
                char input=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr||(modifiers.ctrl_bits&&modifiers.left_alt));
                last_origin=ORIGIN_KEYBOARD;
                if(nova_is_autonomous){
                    open_app=nova_app_key(open_app,a,input,backspace,0,escape,0,last_origin,&display_mode);
                }else{
                    if(a==5&&nova_route_enter_held)continue;if(a==5)nova_route_enter_held=1;
                    int action=network_key_event(&navigation_keys,a,input,backspace,escape,0);
                    if(network_action_waits(action)){copy_text(net_state.message,241,action==NET_ACT_CONNECT?"CONNEXION EN COURS - PATIENTEZ SANS REAPPUYER":"CHARGEMENT DES RESEAUX...");window(f,open_app,&mouse,display_mode,last_origin);}
                    open_app=nova_app_action(open_app,action,last_origin,&display_mode);
                }
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);
                continue;
            }
            if(open_app==APP_WEB){
                if(a==5&&nova_route_enter_held)continue;if(a==5)nova_route_enter_held=1;
                char input=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr||(modifiers.ctrl_bits&&modifiers.left_alt));
                int tab=!ext&&scan==(set2?0x0d:0x0f);
                int paste=modifiers.ctrl_bits&&!modifiers.left_alt&&!modifiers.altgr&&!ext&&scan==(set2?0x2a:0x2f);
                int action=nova_web_input_action(a,input,backspace,tab,escape,paste);last_origin=ORIGIN_KEYBOARD;
                if(web_action_waits(action)){web_state.loading=1;window(f,open_app,&mouse,display_mode,last_origin);}
                open_app=nova_app_action(open_app,action,last_origin,&display_mode);
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);
                continue;
            }
            if(open_app>=0){
                char typed=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr);
                int tab=!ext&&scan==(set2?0x0d:0x0f);last_origin=ORIGIN_KEYBOARD;
                open_app=nova_app_key(open_app,a,typed,backspace,tab,escape||a==6,0,last_origin,&display_mode);
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);
                continue;
            }
            if(flow_mode!=FLOW_TOOLS){
                if(a==5&&nova_route_enter_held)continue;
                char typed=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr);
                int action=FLOW_ACTION_NONE;
                int dock_target=-2;
                int tab=!ext&&scan==(set2?0x0d:0x0f);
                if(nova_l34_power_open){if(a==6)nova_l34_power_open=0;desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);continue;}
                if(flow_mode==FLOW_HOME&&home_dock_key(a,tab,&dock_target)){
                    if(a==5)nova_route_enter_held=1;
                    if(dock_target==-1)flow_mode=FLOW_TOOLS;
                    else if(dock_target>=0){
                        gaze=0;gaze_notice=0;open_app=nova_app_open(dock_target,ORIGIN_KEYBOARD,&display_mode);
                    }
                    last_origin=ORIGIN_KEYBOARD;
                    if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);
                    else window(f,open_app,&mouse,display_mode,last_origin);
                    continue;
                }
                if(flow_mode==FLOW_HOME){
                    /* L05: keyboard shortcuts bypass difficult QEMU pointer edges.
                     * No mouse/controller change, only native navigation. */
                    if(typed=='u'||typed=='U'){
                        open_app=nova_app_open(APP_SETTINGS,ORIGIN_KEYBOARD,&display_mode);
                        nova_r81_update_open();last_origin=ORIGIN_KEYBOARD;
                        window(f,open_app,&mouse,display_mode,last_origin);continue;
                    }
                    if(typed=='n'||typed=='N'){
                        open_app=nova_app_open(APP_NETWORK,ORIGIN_KEYBOARD,&display_mode);
                        last_origin=ORIGIN_KEYBOARD;
                        window(f,open_app,&mouse,display_mode,last_origin);continue;
                    }
                    if(typed=='w'||typed=='W'){ /* L26 : navigateur au clavier */
                        open_app=nova_app_open(APP_WEB,ORIGIN_KEYBOARD,&display_mode);
                        last_origin=ORIGIN_KEYBOARD;
                        window(f,open_app,&mouse,display_mode,last_origin);continue;
                    }
                    if(a==1||a==3){flow_home_navigate(-1);}
                    else if(a==2||a==4){flow_home_navigate(1);}
                    else if(a==5){nova_route_enter_held=1;flow_home_focus=flow_selected;action=flow_selected==4?FLOW_ACTION_LIBRARY:FLOW_ACTION_CHOOSE;}
                    else if(typed=='t'||typed=='T')action=FLOW_ACTION_TOOLS;
                    else if(typed=='d'||typed=='D')action=FLOW_ACTION_TOUR;
                    else if(typed=='m'||typed=='M'){if(!motion_key_down){motion_key_down=1;(void)nova_preferences_set_from(CFG_FIELD_MOTION,!dock_motion_reduced,&display_mode,ORIGIN_KEYBOARD);}}
                    else if(typed=='r'||typed=='R')action=FLOW_ACTION_RESUME;
                }else if(flow_mode==FLOW_LIBRARY){
                    if(a==1||a==3)flow_library_navigate(-1);
                    else if(a==2||a==4)flow_library_navigate(1);
                    else if(a==6)action=FLOW_ACTION_HOME;
                    else if(a==5){nova_route_enter_held=1;action=flow_library_selected_action();}
                }else{
                    if(a==1||a==3)flow_detail_navigate(-1);
                    else if(a==2||a==4)flow_detail_navigate(1);
                    else if(a==6)action=FLOW_ACTION_BACK;
                    else if(a==5){nova_route_enter_held=1;action=flow_detail_selected==0?FLOW_ACTION_START:flow_detail_selected==1?(flow_mode==FLOW_TOUR?FLOW_ACTION_NEXT:FLOW_ACTION_BACK):(flow_mode==FLOW_TOUR?FLOW_ACTION_HOME:FLOW_ACTION_TOOLS);}
                }
                if(action!=FLOW_ACTION_NONE){int target=flow_perform(action);
                    if(target>=0){gaze=0;gaze_notice=0;open_app=action==FLOW_ACTION_RESUME?nova_app_resume(ORIGIN_KEYBOARD,&display_mode):nova_app_open(target,ORIGIN_KEYBOARD,&display_mode);}
                }
                last_origin=ORIGIN_KEYBOARD;
                if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);
                else window(f,open_app,&mouse,display_mode,last_origin);
                continue;
            }
            if(a==7&&i_held)continue;if(a==7)i_held=1;
            {char typed=password_char(scan,ext,set2,modifiers.shift_bits!=0,modifiers.caps,modifiers.altgr);
             int tab=!ext&&scan==(set2?0x0d:0x0f);last_origin=ORIGIN_KEYBOARD;
             if(a==6){gaze=0;gaze_notice=0;}
             open_app=nova_tools_key(&selected,a,typed,tab,0,last_origin,&display_mode);}
            if(open_app<0)desktop(f,selected,&mouse,gaze,gaze_notice,display_mode,last_origin);else window(f,open_app,&mouse,display_mode,last_origin);
        }
        __asm__ __volatile__("pause");
    }
}
