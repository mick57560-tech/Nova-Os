#ifndef NOVA_UPDATE_UI_R81_H
#define NOVA_UPDATE_UI_R81_H
/* Native Settings subview. Included after the kernel's drawing primitives.
 * No host service, download, installation, DMA or PCI configuration write. */
#include "nova_pci_labels_l12.h"
#ifndef NOVA_L32_DM
#define NOVA_L32_DM 1 /* L32 : gestionnaire de peripheriques redessine */
#endif
static unsigned nova_r81_page_size=3u;
#define NOVA_R81_UPDATE_PAGE_SIZE nova_r81_page_size
#define NOVA_R81_UPDATE_TRACE_AVAILABLE 1
#if NOVA_NATIVE_R82
#define NOVA_R82_USB_INVENTORY 1
#endif
enum {NOVA_R81_UPDATE_REFRESH=1,NOVA_R81_UPDATE_PREV,NOVA_R81_UPDATE_NEXT,NOVA_R81_UPDATE_BACK,NOVA_R81_UPDATE_CHECK};
typedef struct {
    int visible;
    unsigned page,usb_mode,detail_open,detail_index,selected_index;
    int check_done,check_index,check_code,check_link;
    int ps2_controller,ps2_mouse;
    uint32_t runtime_reads,max_step_reads;
    NOVA_UPDATE_R81_SCAN scan;
    NOVA_UPDATE_R81_READ32 read32;
    void *context;
} NOVA_R81_UPDATE_UI;
static NOVA_R81_UPDATE_UI nova_r81_update_ui;
static void nova_diag_emit(const char *line);
static NOVA_UPDATE_R81_ASSESSMENT nova_r81_update_assessment(const NOVA_UPDATE_R81_DEVICE *device);
static void nova_l07_check_selected(void);
static void nova_r81_update_trace(void) {
    if(!nova_diag_enabled)return;
    char line[128];int p=11;copy_text(line,sizeof(line),"NOVA81|PCI|");
    append_uint(line,&p,(uint32_t)nova_r81_update_ui.scan.state);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.scan.config_reads);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.scan.step_calls);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.max_step_reads);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.scan.record_count);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.scan.detected_count);line[p++]='|';
    append_uint(line,&p,nova_r81_update_ui.scan.dropped_count);line[p]=0;
    nova_diag_emit(line);
}
static void nova_r81_update_reset(void) {
    nova_r81_update_ui.visible=0;nova_r81_update_ui.page=0;nova_r81_update_ui.usb_mode=0;
    nova_r81_update_ui.detail_open=0;nova_r81_update_ui.detail_index=0;nova_r81_update_ui.selected_index=0;
    nova_r81_update_ui.check_done=0;nova_r81_update_ui.check_index=-1;
    nova_r81_update_ui.check_code=-1;nova_r81_update_ui.check_link=0;
    nova_r81_update_ui.ps2_controller=-1;nova_r81_update_ui.ps2_mouse=-1;
    nova_r81_update_ui.runtime_reads=0;nova_r81_update_ui.max_step_reads=0;
    nova_r81_update_ui.read32=0;nova_r81_update_ui.context=0;
    (void)nova_update_r81_scan_init(&nova_r81_update_ui.scan,0,0);
}
static void nova_r81_update_bind(NOVA_UPDATE_R81_READ32 read32,void *context) {
    nova_r81_update_ui.read32=read32;nova_r81_update_ui.context=context;
}
static void nova_r81_update_open(void) {
    nova_r81_update_ui.visible=1;nova_r81_update_ui.page=0;nova_r81_update_ui.usb_mode=0;
    nova_r81_update_ui.detail_open=0;nova_r81_update_ui.selected_index=0;
    nova_r81_update_ui.check_done=0;nova_r81_update_ui.check_index=-1;
    nova_r81_update_ui.runtime_reads=0;nova_r81_update_ui.max_step_reads=0;
    (void)nova_update_r81_scan_init(&nova_r81_update_ui.scan,nova_r81_update_ui.read32,nova_r81_update_ui.context);
}
#if NOVA_NATIVE_R82
static const NOVA_XHCI_DEVICE *nova_r82_usb_at(unsigned index) {
    if(!nova_usb_controller.running||nova_usb_controller.status!=NOVA_XHCI_OK)return 0;
    unsigned slots=nova_usb_controller.slots;
    if(slots>NOVA_XHCI_MAX_SLOTS)slots=NOVA_XHCI_MAX_SLOTS;
    for(unsigned i=0;i<slots;i++){
        const NOVA_XHCI_DEVICE *d=&nova_usb_controller.devices[i];
        if(d->active&&d->identity_valid&&d->functions){
            if(!index)return d;index--;
        }
    }
    return 0;
}
static unsigned nova_r82_usb_count(void) {
    unsigned n=0;while(n<NOVA_XHCI_MAX_SLOTS&&nova_r82_usb_at(n))n++;return n;
}
static NOVA_UI_RECT nova_r82_usb_toggle_rect(const NOVA_FRAMEBUFFER *f) {
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    NOVA_UI_RECT r={x+w-192,y+52,158,24};return r;
}
#endif
static unsigned nova_r81_update_pages(void) {
    unsigned count=nova_r81_update_ui.scan.record_count;
#if NOVA_NATIVE_R82
    if(nova_r81_update_ui.usb_mode==1u)count=nova_r82_usb_count();
    if(nova_r81_update_ui.usb_mode==2u)count=2;
#endif
    unsigned n=(count+NOVA_R81_UPDATE_PAGE_SIZE-1u)/NOVA_R81_UPDATE_PAGE_SIZE;
    return n?n:1u;
}
static void nova_r81_update_trace_device(const NOVA_UPDATE_R81_DEVICE *d) {
    if(!nova_diag_enabled || !d)return;
    char line[96];int p=0;copy_text(line,sizeof(line),"NOVADEV|PCI|");p=12;
    append_uint(line,&p,d->bus);line[p++]='|';append_uint(line,&p,d->device);line[p++]='|';
    append_uint(line,&p,d->function);line[p++]='|';append_uint(line,&p,d->vendor_id);line[p++]='|';
    append_uint(line,&p,d->device_id);line[p++]='|';append_uint(line,&p,d->class_code);line[p]=0;
    nova_diag_emit(line);
}
static int nova_r81_update_step(void) {
    NOVA_UPDATE_R81_SCAN *s=&nova_r81_update_ui.scan;
    uint32_t before=s->functions_examined/256u,records=s->record_count;
    NOVA_UPDATE_R81_SCAN_STATE state=s->state;
    unsigned reads=nova_update_r81_scan_step(s,8u);
    if(reads>nova_r81_update_ui.max_step_reads)nova_r81_update_ui.max_step_reads=reads;
    for(uint32_t i=records;i<s->record_count;i++)nova_r81_update_trace_device(&s->records[i]);
    /* Pending IDs are counted before publication. Emit only at settled
     * boundaries so every trace has detected == stored + omitted.
     * At most 128 discovery lines plus one terminal line per scan. */
    if(!s->phase && (records!=s->record_count || state!=s->state))nova_r81_update_trace();
    /* Redraw on real discoveries, state transitions or coarse progress only.
     * Every service iteration still advances at most eight reads. */
    return records!=s->record_count || state!=s->state || before!=s->functions_examined/256u;
}
static NOVA_UI_RECT nova_r81_update_entry_rect(const NOVA_FRAMEBUFFER *f) {
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
#if NOVA_L32_DM
    {NOVA_UI_RECT q={x+24,y+58,w-48,72};return q;} /* L32 : en haut des Parametres, bien visible */
#endif
    NOVA_UI_RECT r={x+34,y+350,w-68,48};return r;
}
static NOVA_UI_RECT nova_r81_update_card_rect(const NOVA_FRAMEBUFFER *f,unsigned row) {
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
#if NOVA_L32_DM
    {NOVA_UI_RECT q={x+24,y+150+(int)row*66,w-48,row<NOVA_R81_UPDATE_PAGE_SIZE?58:0};return q;}
#endif
    NOVA_UI_RECT r={x+34,y+116+(int)row*76,w-68,row<NOVA_R81_UPDATE_PAGE_SIZE?70:0};return r;
}
static NOVA_UI_RECT nova_r81_update_button_rect(const NOVA_FRAMEBUFFER *f,unsigned action) {
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    NOVA_UI_RECT r={0,0,0,0};
    if(action==NOVA_R81_UPDATE_BACK) {return_button_rect(f,&r.x,&r.y,&r.w,&r.h);return r;}
#if NOVA_L32_DM
    {int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);
     if(action==NOVA_R81_UPDATE_REFRESH){r.w=118;r.h=32;r.x=x+w-24-r.w;r.y=y+108;return r;}
     if(action==NOVA_R81_UPDATE_CHECK){r.w=150;r.h=40;r.x=x+w-24-20-r.w;r.y=y+h-84-20-r.h;return r;}
     if(action==NOVA_R81_UPDATE_PREV){r.w=150;r.h=40;r.x=x+24;r.y=by+6;if(r.x+r.w>bx-8)r.w=bx-8-r.x;return r;}
     if(action==NOVA_R81_UPDATE_NEXT){r.w=150;r.h=40;r.x=x+w-24-r.w;r.y=by+6;if(r.x<bx+bw+8){r.x=bx+bw+8;r.w=x+w-24-r.x;}return r;}}
#endif
    if(action==NOVA_R81_UPDATE_CHECK){
        r.w=205;r.h=34;r.x=x+w-34-r.w;r.y=y+h-122;return r;
    }
    if(action<NOVA_R81_UPDATE_REFRESH || action>NOVA_R81_UPDATE_NEXT)return r;
    r.w=(w-92)/3;r.h=34;r.x=x+34+(int)(action-1u)*(r.w+12);r.y=y+h-122;return r;
}
static void nova_l07_select(int direction){
    if(nova_r81_update_ui.usb_mode||!nova_r81_update_ui.scan.record_count)return;
    unsigned count=nova_r81_update_ui.scan.record_count;
    if(nova_r81_update_ui.selected_index>=count)nova_r81_update_ui.selected_index=count-1u;
    else if(direction>0 && nova_r81_update_ui.selected_index+1u<count)nova_r81_update_ui.selected_index++;
    else if(direction<0 && nova_r81_update_ui.selected_index>0u)nova_r81_update_ui.selected_index--;
    nova_r81_update_ui.page=nova_r81_update_ui.selected_index/NOVA_R81_UPDATE_PAGE_SIZE;
}
/* Keyboard accessibility: E jumps to the discovered E1000 record. */
static int nova_l07_open_ethernet(void){
    if(nova_r81_update_ui.usb_mode)return 0;
    for(unsigned i=0;i<nova_r81_update_ui.scan.record_count;i++){
        const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[i];
        if(d->vendor_id==0x8086u && d->device_id==0x100eu &&
           (d->metadata&NOVA_UPDATE_R81_META_CLASS) && d->class_code==2u){
            nova_r81_update_ui.selected_index=i;
            nova_r81_update_ui.page=i/NOVA_R81_UPDATE_PAGE_SIZE;
            nova_r81_update_ui.detail_index=i;
            nova_r81_update_ui.detail_open=1;
            return 1;
        }
    }
    return 0;
}
static void nova_r81_update_command(unsigned action) {
    if(nova_r81_update_ui.detail_open) {
        if(action==NOVA_R81_UPDATE_CHECK)nova_l07_check_selected();
        else nova_r81_update_ui.detail_open=0;
        return;
    }
    if(action==NOVA_R81_UPDATE_REFRESH) {
        if(nova_r81_update_ui.usb_mode)nova_r81_update_ui.page=0;
        else nova_r81_update_open();
    }
    else if(action==NOVA_R81_UPDATE_PREV && nova_r81_update_ui.page){
        nova_r81_update_ui.page--;
        nova_r81_update_ui.selected_index=nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE;
    }
    else if(action==NOVA_R81_UPDATE_NEXT && nova_r81_update_ui.page+1u<nova_r81_update_pages()){
        nova_r81_update_ui.page++;
        nova_r81_update_ui.selected_index=nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE;
    }
    else if(action==NOVA_R81_UPDATE_BACK)nova_r81_update_ui.visible=0;
}
static void nova_r81_update_mouse(const NOVA_FRAMEBUFFER *f,int x,int y) {
#if NOVA_L32_DM && NOVA_NATIVE_R82
    {extern int nova_l32_tab_hit(const NOVA_FRAMEBUFFER *f,int x,int y);
     int t=nova_l32_tab_hit(f,x,y);if(t>=0){nova_r81_update_ui.usb_mode=(unsigned)t;nova_r81_update_ui.page=0;nova_r81_update_ui.detail_open=0;return;}}
    if(nova_r81_update_ui.detail_open&&!nova_ui_contains(nova_r81_update_button_rect(f,NOVA_R81_UPDATE_CHECK),x,y)){
        if(nova_ui_contains(nova_r81_update_button_rect(f,NOVA_R81_UPDATE_REFRESH),x,y)){nova_r81_update_ui.detail_open=0;return;}
    }
#endif
    if(nova_r81_update_ui.detail_open){
        if(nova_ui_contains(nova_r81_update_button_rect(f,NOVA_R81_UPDATE_CHECK),x,y)){
            nova_r81_update_command(NOVA_R81_UPDATE_CHECK);return;
        }
    }
#if NOVA_NATIVE_R82
    if(nova_ui_contains(nova_r82_usb_toggle_rect(f),x,y)){
        nova_r81_update_ui.usb_mode=(nova_r81_update_ui.usb_mode+1u)%3u;
        nova_r81_update_ui.page=0;nova_r81_update_ui.detail_open=0;return;
    }
#endif
    if(!nova_r81_update_ui.usb_mode && !nova_r81_update_ui.detail_open){
        for(unsigned row=0;row<NOVA_R81_UPDATE_PAGE_SIZE;row++){
            NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);
            unsigned idx=nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE+row;
            if(idx<nova_r81_update_ui.scan.record_count && nova_ui_contains(r,x,y)){
                nova_r81_update_ui.detail_index=idx;nova_r81_update_ui.selected_index=idx;
                nova_r81_update_ui.detail_open=1;return;
            }
        }
    }
    for(unsigned a=NOVA_R81_UPDATE_REFRESH;a<=NOVA_R81_UPDATE_NEXT;a++)
        if(nova_ui_contains(nova_r81_update_button_rect(f,a),x,y)) {nova_r81_update_command(a);return;}
}
static void nova_r81_update_add(char *line,int *pos,const char *value) {
    for(unsigned i=0;value && value[i] && *pos<126;i++)line[(*pos)++]=value[i];line[*pos]=0;
}
static void nova_r81_update_hex(char *line,int *pos,unsigned value,unsigned digits) {
    static const char hex[]="0123456789ABCDEF";
    for(unsigned i=digits;i && *pos<126;i--)line[(*pos)++]=hex[(value>>((i-1u)*4u))&15u];line[*pos]=0;
}
static const char *nova_r81_update_category(const NOVA_UPDATE_R81_DEVICE *d) {
    if(!(d->metadata&NOVA_UPDATE_R81_META_CLASS))return "CLASSE INCONNUE";
    switch(nova_update_r81_classify(d)) {
    case NOVA_UPDATE_R81_STORAGE:return "STOCKAGE";case NOVA_UPDATE_R81_NVME:return "STOCKAGE NVME";
    case NOVA_UPDATE_R81_AHCI:return "STOCKAGE AHCI";case NOVA_UPDATE_R81_VIDEO:return "AFFICHAGE";
    case NOVA_UPDATE_R81_AUDIO:return "AUDIO";case NOVA_UPDATE_R81_USB:return "USB";
    case NOVA_UPDATE_R81_NETWORK:return "RESEAU";default:return "AUTRE COMPOSANT";
    }
}
static const char *nova_r81_update_driver_text(NOVA_UPDATE_R81_ASSESSMENT a) {
    if(a.state==NOVA_UPDATE_R81_DRIVER_UNKNOWN)return "PILOTE INCONNU | IDENTITE INCOMPLETE";
    if(a.state==NOVA_UPDATE_R81_UNSUPPORTED) {
        if(a.reason==NOVA_UPDATE_R81_ARCH_MISMATCH)return "AUCUN PILOTE COMPATIBLE | ARCHITECTURE";
        if(a.reason==NOVA_UPDATE_R81_KERNEL_MISMATCH)return "AUCUN PILOTE COMPATIBLE | VERSION NOYAU";
        return "AUCUN PILOTE NOVA | NON PRIS EN CHARGE";
    }
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_HDA)
        return "AUDIO HDA L19 | SON ACTIF (VALIDE QEMU)";
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_AHCI)
        return "SATA AHCI L20 | DISQUE LU (LECTURE SEULE)";
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_RTL8139)
        return "RTL8139 L21 | PILOTE INITIALISE (ETHERNET QEMU)";
    if(a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_RTL8139)
        return "RTL8139 L21 | PILOTE PRESENT, NON INITIALISE";
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_NVME)
        return "NVME L20 | DISQUE LU (LECTURE SEULE)";
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_AHCI)
        return "SATA AHCI L20 | PILOTE PRET, AUCUN DISQUE LU";
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_NVME)
        return "NVME L20 | PILOTE PRET, AUCUN DISQUE LU";
    if(a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_E1000&&nova_update_r81_text_equal(a.entry->driver_version,"L22"))
        return a.state==NOVA_UPDATE_R81_ACTIVE?"INTEL I217/I218 L22 | PILOTE INITIALISE":"INTEL I217/I218 L22 | PRESENT, NON INITIALISE";
    if(a.state==NOVA_UPDATE_R81_ACTIVE)return a.entry && a.entry->driver==NOVA_UPDATE_R81_DRIVER_E1000?
        "E1000 | PILOTE INITIALISE (ETHERNET QEMU)":"XHCI BOOT HID R6 | ACTIF CONFIRME";
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_HDA)
        return "AUDIO HDA L19 | PRESENT, NON DEMARRE";
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE)return "XHCI R6 | CLASSE : COMPATIBILITE A VALIDER";
    return "E1000 | PILOTE PRESENT, NON INITIALISE";
}
static void nova_r81_update_identity(const NOVA_UPDATE_R81_DEVICE *d,char line[128]) {
    int p=0;line[0]=0;nova_r81_update_add(line,&p,"BDF ");nova_r81_update_hex(line,&p,d->bus,2);
    nova_r81_update_add(line,&p,":");nova_r81_update_hex(line,&p,d->device,2);nova_r81_update_add(line,&p,".");
    nova_r81_update_hex(line,&p,d->function,1);nova_r81_update_add(line,&p," | ");nova_r81_update_add(line,&p,nova_r81_update_category(d));
}
static void nova_r81_update_identifiers(const NOVA_UPDATE_R81_DEVICE *d,char line[128]) {
    int p=0;line[0]=0;nova_r81_update_add(line,&p,"ID ");nova_r81_update_hex(line,&p,d->vendor_id,4);
    nova_r81_update_add(line,&p,":");nova_r81_update_hex(line,&p,d->device_id,4);nova_r81_update_add(line,&p," | REV ");
    if(d->metadata&NOVA_UPDATE_R81_META_CLASS)nova_r81_update_hex(line,&p,d->revision,2);else nova_r81_update_add(line,&p,"--");
    nova_r81_update_add(line,&p," | CL ");
    if(d->metadata&NOVA_UPDATE_R81_META_CLASS) {
        nova_r81_update_hex(line,&p,d->class_code,2);nova_r81_update_add(line,&p,":");nova_r81_update_hex(line,&p,d->subclass,2);
        nova_r81_update_add(line,&p,":");nova_r81_update_hex(line,&p,d->prog_if,2);
    } else nova_r81_update_add(line,&p,"--:--:--");
    nova_r81_update_add(line,&p," | MF ");nova_r81_update_add(line,&p,d->metadata&NOVA_UPDATE_R81_META_HEADER?(d->multifunction?"1":"0"):"?");
}
static const char *nova_r81_update_scan_text(void) {
    switch(nova_r81_update_ui.scan.state) {
    case NOVA_UPDATE_R81_SCANNING:return "EN COURS";case NOVA_UPDATE_R81_COMPLETE:return "TERMINE";
    case NOVA_UPDATE_R81_TRUNCATED:return "TRONQUE";case NOVA_UPDATE_R81_ERROR:return "ACCES PCI INDISPONIBLE";
    default:return "INCONNU";
    }
}
#if NOVA_NATIVE_R82
static void nova_r82_usb_draw(const NOVA_FRAMEBUFFER *f,int mode) {
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);char line[128];int p=0;
    unsigned pages=nova_r81_update_pages();if(nova_r81_update_ui.page>=pages)nova_r81_update_ui.page=pages-1u;
    fit_text(f,x+34,y+58,w-230,"USB HID",mode==DISPLAY_XL?3:2,0x8ffff8);
    NOVA_UI_RECT toggle=nova_r82_usb_toggle_rect(f);fill(f,toggle.x,toggle.y,toggle.w,toggle.h,0x123247);
    border(f,toggle.x,toggle.y,toggle.w,toggle.h,0x4ee9de,1);fit_text(f,toggle.x+8,toggle.y+4,toggle.w-16,"VOIR PS/2",mode==DISPLAY_XL?2:1,0xeafaff);
    fit_text(f,x+34,y+82,w-68,"DERNIERE ENUMERATION | HID BOOT SEULEMENT | SANS RECONNEXION AUTO",1,0x9abbd0);
    line[0]=0;nova_r81_update_add(line,&p,"ETAT CONNU ");append_uint(line,&p,nova_r82_usb_count());
    nova_r81_update_add(line,&p," | PAGE ");append_uint(line,&p,nova_r81_update_ui.page+1u);
    nova_r81_update_add(line,&p,"/");append_uint(line,&p,pages);line[p]=0;
    fit_text(f,x+34,y+99,w-68,line,mode==DISPLAY_XL?2:1,0xffcf7a);
    for(unsigned row=0;row<NOVA_R81_UPDATE_PAGE_SIZE;row++) {
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);
        const NOVA_XHCI_DEVICE *d=nova_r82_usb_at(nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE+row);
        fill(f,r.x,r.y,r.w,r.h,0x10283c);border(f,r.x,r.y,r.w,r.h,0x244b67,1);
        if(!d){
            if(!row)fit_text(f,r.x+10,r.y+20,r.w-20,!nova_usb_controller.running||nova_usb_controller.status?
                "CONTROLEUR USB INDISPONIBLE":"AUCUN HID INITIALISE CONNU",2,0x9abbd0);
            continue;
        }
        p=0;line[0]=0;nova_r81_update_add(line,&p,d->functions>1?"CLAVIER + SOURIS USB":d->f[0].protocol==1?"CLAVIER HID BOOT":"SOURIS HID BOOT");
        fit_text(f,r.x+10,r.y+6,r.w-20,line,mode==DISPLAY_XL?3:2,0xeafaff);
        p=0;line[0]=0;nova_r81_update_add(line,&p,"VID ");nova_r81_update_hex(line,&p,d->vendor_id,4);
        nova_r81_update_add(line,&p," | PID ");nova_r81_update_hex(line,&p,d->product_id,4);
        nova_r81_update_add(line,&p," | PORT ");append_uint(line,&p,d->port);line[p]=0;
        fit_text(f,r.x+10,r.y+30,r.w-20,line,mode?2:1,0x9abbd0);
        fit_text(f,r.x+10,r.y+50,r.w-20,"INITIALISE | DERNIER ETAT SIGNALE",mode?2:1,0x8ffff8);
    }
    fit_text(f,x+34,y+h-143,w-68,"RAFRAICHIR LA VUE NE REDETECTE PAS LES PERIPHERIQUES",1,0xffcf7a);
    for(unsigned action=1;action<=3;action++) {
        NOVA_UI_RECT r=nova_r81_update_button_rect(f,action);
        int enabled=action==1u || (action==2u?nova_r81_update_ui.page>0u:nova_r81_update_ui.page+1u<pages);
        fill(f,r.x,r.y,r.w,r.h,enabled?0x123247:0x101e2d);border(f,r.x,r.y,r.w,r.h,enabled?0x4ee9de:0x3a4554,1);
        fit_text(f,r.x+10,r.y+10,r.w-20,action==1u?"REVOIR":action==2u?"< PRECEDENT":"SUIVANT >",2,enabled?0xeafaff:0x718494);
    }
}
#endif
/* L05 native device details: these are roles, not unverified driver claims. */
static const char *nova_l05_device_role(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "ROLE : ACCES AUX DISQUES VIRTUELS DE LA VM";
    case NOVA_UPDATE_R81_NETWORK:return "ROLE : COMMUNICATION ETHERNET VIRTUELLE";
    case NOVA_UPDATE_R81_USB:return "ROLE : CONTROLE DES PERIPHERIQUES USB";
    case NOVA_UPDATE_R81_AUDIO:return "ROLE : ENTREE ET SORTIE AUDIO";
    case NOVA_UPDATE_R81_VIDEO:return "ROLE : AFFICHAGE ET RENDU GRAPHIQUE";
    default:return "ROLE : COMPOSANT PCI - FONCTION A PRECISER";
    }
}
static const char *nova_l05_device_impact(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "SANS PILOTE : SUPPORTS NON ACCESSIBLES A NOVA";
    case NOVA_UPDATE_R81_NETWORK:return "SANS PILOTE : RESEAU VIRTUEL INUTILISABLE";
    case NOVA_UPDATE_R81_USB:return "SANS PILOTE : CERTAINS USB INUTILISABLES";
    case NOVA_UPDATE_R81_AUDIO:return "SANS PILOTE : SON INDISPONIBLE";
    case NOVA_UPDATE_R81_VIDEO:return "SANS PILOTE : AFFICHAGE LIMITE / DE SECOURS";
    default:return "IMPACT : INCONNU - A DIAGNOSTIQUER";
    }
}
/* Short truthful labels let XL keep larger glyphs within the 800x600 UI.
 * Detailed identities stay available on the adjacent technical line. */
static const char *nova_l08_role_short(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "ROLE : STOCKAGE";
    case NOVA_UPDATE_R81_NETWORK:return "ROLE : RESEAU";
    case NOVA_UPDATE_R81_USB:return "ROLE : USB";
    case NOVA_UPDATE_R81_AUDIO:return "ROLE : AUDIO";
    case NOVA_UPDATE_R81_VIDEO:return "ROLE : AFFICHAGE";
    default:return "ROLE : PCI INCONNU";
    }
}
static const char *nova_l08_impact_short(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "SANS PILOTE : PAS DE DISQUE";
    case NOVA_UPDATE_R81_NETWORK:return "SANS PILOTE : PAS DE RESEAU";
    case NOVA_UPDATE_R81_USB:return "SANS PILOTE : USB LIMITE";
    case NOVA_UPDATE_R81_AUDIO:return "SANS PILOTE : PAS DE SON";
    case NOVA_UPDATE_R81_VIDEO:return "SANS PILOTE : VIDEO LIMITEE";
    default:return "IMPACT : A IDENTIFIER";
    }
}
static const char *nova_l08_driver_short(NOVA_UPDATE_R81_ASSESSMENT a){
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_HDA)return "AUDIO : ACTIF";
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&(a.entry->driver==NOVA_UPDATE_R81_DRIVER_AHCI||
       a.entry->driver==NOVA_UPDATE_R81_DRIVER_NVME))return "DISQUE : LU";
    if(a.state==NOVA_UPDATE_R81_ACTIVE&&a.entry&&a.entry->driver==NOVA_UPDATE_R81_DRIVER_RTL8139)return "RTL8139 : INITIALISE";
    if(a.state==NOVA_UPDATE_R81_ACTIVE)return a.entry && a.entry->driver==NOVA_UPDATE_R81_DRIVER_E1000?
        "E1000 : INITIALISE":"PILOTE : ACTIF";
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE)return "PILOTE : A VERIFIER";
    if(a.state==NOVA_UPDATE_R81_DRIVER_UNKNOWN)return "IDENTITE : INCOMPLETE";
    if(a.state==NOVA_UPDATE_R81_UNSUPPORTED)return "AUCUN PILOTE NOVA";
    return "PILOTE : NON CHARGE";
}
static void nova_l05_device_detail_draw(const NOVA_FRAMEBUFFER *f,int mode){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);char line[128];int p=0;
    if(nova_r81_update_ui.detail_index>=nova_r81_update_ui.scan.record_count){nova_r81_update_ui.detail_open=0;return;}
    const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[nova_r81_update_ui.detail_index];
    NOVA_UPDATE_R81_ASSESSMENT a=nova_r81_update_assessment(d);
    NOVA_UPDATE_R81_CATEGORY c=nova_update_r81_classify(d);
    fit_text(f,x+34,y+58,w-68,mode==DISPLAY_XL?"GESTIONNAIRE | FICHE PCI":"GESTIONNAIRE DE PERIPHERIQUES | NOVA UPDATE",ui_body_scale(mode),0x8ffff8);
    fit_text(f,x+34,y+88,w-68,mode==DISPLAY_XL?"BDF : ADRESSE PCI":"BDF : BUS / APPAREIL / FONCTION (ADRESSE PCI)",mode==DISPLAY_XL?2:1,0xffcf7a);
    nova_r81_update_identity(d,line);fit_text(f,x+34,y+127,w-68,line,mode==DISPLAY_XL?3:2,0xeafaff);
    nova_r81_update_identifiers(d,line);fit_text(f,x+34,y+157,w-68,line,mode==DISPLAY_XL?2:1,0x9abbd0);
    const char *device_name=nova_l12_pci_name(d->vendor_id,d->device_id);
    fit_text(f,x+34,y+201,w-68,device_name?device_name:
        (mode==DISPLAY_XL?nova_l08_role_short(c):nova_l05_device_role(c)),
        mode==DISPLAY_XL?3:2,0xeafaff);
    fit_text(f,x+34,y+234,w-68,mode==DISPLAY_XL?nova_l08_impact_short(c):nova_l05_device_impact(c),mode==DISPLAY_XL?2:1,0xffcf7a);
    fit_text(f,x+34,y+273,w-68,"PILOTE NOVA :",mode==DISPLAY_XL?3:1,0x9abbd0);
    fit_text(f,x+34,mode==DISPLAY_XL?y+299:y+293,w-68,mode==DISPLAY_XL?nova_l08_driver_short(a):nova_r81_update_driver_text(a),mode==DISPLAY_XL?3:1,a.state==NOVA_UPDATE_R81_ACTIVE?0x8ffff8:0xffcf7a);
    fit_text(f,x+34,y+326,w-68,mode==DISPLAY_XL?"CONSTRUCTEUR : NON CONFIRME":"CONSTRUCTEUR : AUCUN DEVELOPPEMENT CONFIRME",mode==DISPLAY_XL?2:1,0x9abbd0);
    fit_text(f,x+34,y+345,w-68,mode==DISPLAY_XL?"T : VERIFIER SANS MODIFIER":"T : VERIFIER PCI + PILOTE SANS MODIFIER LE MATERIEL",mode==DISPLAY_XL?2:1,0xffcf7a);
    if(nova_r81_update_ui.check_done && (unsigned)nova_r81_update_ui.check_index==nova_r81_update_ui.detail_index){
        const char *result="CONTROLE NON EFFECTUE";
        switch(nova_r81_update_ui.check_code){
        case 0:result="AUCUN PILOTE E1000 POUR CETTE IDENTITE";break;
        case 1:result="PILOTE INTEGRE, MAIS NON INITIALISE";break;
        case 2:result="PILOTE ACTIF | LIEN ETHERNET ABSENT";break;
        case 3:result="PILOTE ACTIF | LIEN ETHERNET PRESENT";break;
        case 4:result="IDENTITE PCI MODIFIEE : VERIFICATION INVALIDE";break;
        }
        fit_text(f,x+34,y+364,w-68,result,mode==DISPLAY_XL?2:1,nova_r81_update_ui.check_code>=2&&nova_r81_update_ui.check_code<=3?0x8ffff8:0xffcf7a);
    }
    NOVA_UI_RECT check=nova_r81_update_button_rect(f,NOVA_R81_UPDATE_CHECK);
    fill(f,check.x,check.y,check.w,check.h,0x123247);border(f,check.x,check.y,check.w,check.h,0x4ee9de,1);
    fit_text(f,check.x+10,check.y+10,check.w-20,"VERIFIER | T",2,0xeafaff);
    NOVA_UI_RECT r=nova_r81_update_button_rect(f,NOVA_R81_UPDATE_REFRESH);
    fill(f,r.x,r.y,r.w,r.h,0x123247);border(f,r.x,r.y,r.w,r.h,0x4ee9de,1);
    fit_text(f,r.x+10,r.y+10,r.w-20,"RETOUR LISTE",2,0xeafaff);
    (void)p;
}
#if NOVA_NATIVE_R82
static void nova_l05_ps2_draw(const NOVA_FRAMEBUFFER *f,int mode){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fit_text(f,x+34,y+58,w-230,mode==DISPLAY_XL?"PS/2 QEMU":"PERIPHERIQUES PS/2 QEMU",mode==DISPLAY_XL?3:2,0x8ffff8);
    NOVA_UI_RECT toggle=nova_r82_usb_toggle_rect(f);
    fill(f,toggle.x,toggle.y,toggle.w,toggle.h,0x123247);
    border(f,toggle.x,toggle.y,toggle.w,toggle.h,0x4ee9de,1);
    fit_text(f,toggle.x+8,toggle.y+4,toggle.w-16,"VOIR PCI",mode==DISPLAY_XL?2:1,0xeafaff);
    fit_text(f,x+34,y+82,w-68,"CONTROLEUR I8042 QEMU - PAS LES ENTREES PHYSIQUES WINDOWS",1,0x9abbd0);
    for(unsigned row=0;row<2u;row++){
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);
        fill(f,r.x,r.y,r.w,r.h,0x10283c);border(f,r.x,r.y,r.w,r.h,0x244b67,1);
        fit_text(f,r.x+10,r.y+6,r.w-20,row==0u?"CLAVIER PS/2 EMULE":"SOURIS PS/2 EMULEE",2,0xeafaff);
        int status=row==0u?nova_r81_update_ui.ps2_controller:nova_r81_update_ui.ps2_mouse;
        fit_text(f,r.x+10,r.y+32,r.w-20,status==0?"INITIALISATION : CODE 0":"INITIALISATION : NON CONFIRMEE",1,status==0?0x8ffff8:0xffcf7a);
        fit_text(f,r.x+10,r.y+51,r.w-20,"EVENEMENTS ET CLICS : TEST UTILISATEUR NECESSAIRE",1,0x9abbd0);
    }
    fit_text(f,x+34,y+340,w-68,"LES AUTRES PERIPHERIQUES NON-PCI RESTENT HORS INVENTAIRE",1,0xffcf7a);
}
#endif
#if NOVA_L32_DM
#include "nova_devices_l32.h"
int nova_l32_tab_hit(const NOVA_FRAMEBUFFER *f,int x,int y){if(nova_r81_update_ui.detail_open)return -1;for(unsigned i=0;i<3u;i++)if(nova_ui_contains(nova_l32_tab_rect(f,i),x,y))return (int)i;return -1;}
#endif
static void nova_r81_update_draw(const NOVA_FRAMEBUFFER *f,int mode) {
#if NOVA_L32_DM
    (void)mode;nova_l32_dm_draw(f);return;
#endif
    if(nova_r81_update_ui.detail_open){nova_l05_device_detail_draw(f,mode);return;}
#if NOVA_NATIVE_R82
    if(nova_r81_update_ui.usb_mode==1u){nova_r82_usb_draw(f,mode);return;}
    if(nova_r81_update_ui.usb_mode==2u){nova_l05_ps2_draw(f,mode);return;}
#endif
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);char line[128];int p=0;
    fit_text(f,x+34,y+58,w-68,"NOVA UPDATE | GESTIONNAIRE",ui_body_scale(mode),0x8ffff8);
#if NOVA_NATIVE_R82
    NOVA_UI_RECT toggle=nova_r82_usb_toggle_rect(f);fill(f,toggle.x,toggle.y,toggle.w,toggle.h,0x123247);
    border(f,toggle.x,toggle.y,toggle.w,toggle.h,0x4ee9de,1);fit_text(f,toggle.x+8,toggle.y+4,toggle.w-16,"VOIR USB",mode==DISPLAY_XL?2:1,0xeafaff);
#endif
    fit_text(f,x+34,y+82,w-68,mode==DISPLAY_XL?"DETECTION PCI QEMU | PILOTES NATIFS":"AUTODETECTION PCI QEMU | PILOTES NATIFS COMPATIBLES AU BOOT",mode==DISPLAY_XL?2:1,0x9abbd0);
    line[0]=0;nova_r81_update_add(line,&p,nova_r81_update_scan_text());nova_r81_update_add(line,&p," | DETECTES ");
    append_uint(line,&p,nova_r81_update_ui.scan.detected_count);nova_r81_update_add(line,&p," | FICHES ");
    append_uint(line,&p,nova_r81_update_ui.scan.record_count);nova_r81_update_add(line,&p," | OMIS ");
    append_uint(line,&p,nova_r81_update_ui.scan.dropped_count);nova_r81_update_add(line,&p," | PAGE ");
    append_uint(line,&p,nova_r81_update_ui.page+1u);nova_r81_update_add(line,&p,"/");append_uint(line,&p,nova_r81_update_pages());line[p]=0;
    fit_text(f,x+34,y+99,w-68,line,mode==DISPLAY_XL?2:1,0xffcf7a);
    for(unsigned row=0;row<NOVA_R81_UPDATE_PAGE_SIZE;row++) {
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);unsigned index=nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE+row;
        fill(f,r.x,r.y,r.w,r.h,0x10283c);border(f,r.x,r.y,r.w,r.h,0x244b67,1);
        if(index>=nova_r81_update_ui.scan.record_count) {
            if(row==0u)fit_text(f,r.x+10,r.y+20,r.w-20,nova_r81_update_ui.scan.state==NOVA_UPDATE_R81_SCANNING?
                "LECTURE PCI EN COURS...":nova_r81_update_ui.scan.state==NOVA_UPDATE_R81_COMPLETE?
                "AUCUN PERIPHERIQUE PCI DETECTE DANS CE DOMAINE":"INVENTAIRE INCONNU : ACCES PCI INDISPONIBLE",2,0x9abbd0);
            continue;
        }
        const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[index];
        NOVA_UPDATE_R81_ASSESSMENT a=nova_r81_update_assessment(d);
        if(index==nova_r81_update_ui.selected_index){
            border(f,r.x-2,r.y-2,r.w+4,r.h+4,0xffcf7a,2);
        }
        const char *name=nova_l12_pci_name(d->vendor_id,d->device_id);
        fit_text(f,r.x+10,r.y+6,r.w-20,name?name:nova_r81_update_category(d),mode==DISPLAY_XL?3:2,0xeafaff);
        nova_r81_update_identity(d,line);fit_text(f,r.x+10,r.y+30,r.w-20,line,mode?2:1,0x9abbd0);
        fit_text(f,r.x+10,r.y+50,r.w-20,nova_r81_update_driver_text(a),mode?2:1,a.state==NOVA_UPDATE_R81_ACTIVE?0x8ffff8:0xffcf7a);
    }
    p=0;line[0]=0;nova_r81_update_add(line,&p,"LECTURES ");append_uint(line,&p,nova_r81_update_ui.scan.config_reads);
    nova_r81_update_add(line,&p," | ETAPES ");append_uint(line,&p,nova_r81_update_ui.scan.step_calls);
    nova_r81_update_add(line,&p," | CONFIRMATIONS PCI ");append_uint(line,&p,nova_r81_update_ui.runtime_reads);line[p]=0;
    fit_text(f,x+34,y+h-160,w-68,line,mode==DISPLAY_XL?2:1,0x9abbd0);
    fit_text(f,x+34,y+h-143,w-68,mode==DISPLAY_XL?"FLECHES : FICHE | E : E1000 | T : TEST":"FLECHES : FICHE | E : ETHERNET | T : VERIFIER",mode==DISPLAY_XL?2:1,0xffcf7a);
    for(unsigned action=1;action<=3;action++) {
        NOVA_UI_RECT r=nova_r81_update_button_rect(f,action);
        int enabled=action==1u || (action==2u?nova_r81_update_ui.page>0u:nova_r81_update_ui.page+1u<nova_r81_update_pages());
        fill(f,r.x,r.y,r.w,r.h,enabled?0x123247:0x101e2d);border(f,r.x,r.y,r.w,r.h,enabled?0x4ee9de:0x3a4554,1);
        fit_text(f,r.x+10,r.y+10,r.w-20,action==1u?"ACTUALISER | R":action==2u?"< PRECEDENT":"SUIVANT >",2,enabled?0xeafaff:0x718494);
    }
}
#endif
