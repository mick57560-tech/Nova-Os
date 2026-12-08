#ifndef NOVA_UPDATE_R81_H
#define NOVA_UPDATE_R81_H
/* NOVA UPDATE R8.1: bounded, read-only conventional PCI inventory and local
 * compiled-driver catalogue. Original implementation; no imported driver.
 * No allocator, firmware, Windows, network, port-I/O, MMIO or config writes.
 * The caller supplies a safe read32 callback and truthful runtime evidence.
 */
#include <stdint.h>
#include <stddef.h>
#ifndef NOVA_UPDATE_R81_KERNEL_VERSION
#define NOVA_UPDATE_R81_KERNEL_VERSION "NOVA-R8.1"
#endif
#ifndef NOVA_UPDATE_R81_HAS_E1000
#define NOVA_UPDATE_R81_HAS_E1000 0
#endif
#ifndef NOVA_UPDATE_R81_HAS_XHCI
#define NOVA_UPDATE_R81_HAS_XHCI 0
#endif
#ifndef NOVA_UPDATE_R81_HAS_HDA
#define NOVA_UPDATE_R81_HAS_HDA 0
#endif
#ifndef NOVA_UPDATE_R81_HAS_STORAGE
#define NOVA_UPDATE_R81_HAS_STORAGE 0
#endif
#define NOVA_UPDATE_R81_CAPACITY 128u
#define NOVA_UPDATE_R81_MAX_READS_PER_STEP 16u

typedef enum {NOVA_UPDATE_R81_UNKNOWN=0,NOVA_UPDATE_R81_SCANNING,NOVA_UPDATE_R81_COMPLETE,
    NOVA_UPDATE_R81_TRUNCATED,NOVA_UPDATE_R81_ERROR} NOVA_UPDATE_R81_SCAN_STATE;
typedef enum {NOVA_UPDATE_R81_OTHER=0,NOVA_UPDATE_R81_STORAGE,NOVA_UPDATE_R81_NVME,
    NOVA_UPDATE_R81_AHCI,NOVA_UPDATE_R81_VIDEO,NOVA_UPDATE_R81_AUDIO,
    NOVA_UPDATE_R81_USB,NOVA_UPDATE_R81_NETWORK} NOVA_UPDATE_R81_CATEGORY;
typedef enum {NOVA_UPDATE_R81_PRESENCE_UNKNOWN=0,NOVA_UPDATE_R81_PRESENT,NOVA_UPDATE_R81_ABSENT} NOVA_UPDATE_R81_PRESENCE;
enum {NOVA_UPDATE_R81_META_CLASS=1,NOVA_UPDATE_R81_META_HEADER=2};
typedef struct {
    uint16_t vendor_id,device_id;
    uint8_t bus,device,function,revision,class_code,subclass,prog_if;
    uint8_t header_raw,header_type,multifunction,metadata;
} NOVA_UPDATE_R81_DEVICE;
typedef uint32_t (*NOVA_UPDATE_R81_READ32)(void *,uint8_t,uint8_t,uint8_t,uint16_t);
typedef struct {
    NOVA_UPDATE_R81_READ32 read32;
    void *context;
    NOVA_UPDATE_R81_SCAN_STATE state;
    NOVA_UPDATE_R81_DEVICE records[NOVA_UPDATE_R81_CAPACITY],pending;
    uint32_t record_count,detected_count,dropped_count,config_reads,functions_examined;
    uint32_t step_calls,last_step_reads,unknown_class_count,unknown_header_count,category_mask;
    uint16_t bus;
    uint8_t device,function,phase;
} NOVA_UPDATE_R81_SCAN;
typedef enum {NOVA_UPDATE_R81_DRIVER_NONE=0,NOVA_UPDATE_R81_DRIVER_E1000,NOVA_UPDATE_R81_DRIVER_XHCI,NOVA_UPDATE_R81_DRIVER_HDA,
    NOVA_UPDATE_R81_DRIVER_AHCI,NOVA_UPDATE_R81_DRIVER_NVME,NOVA_UPDATE_R81_DRIVER_RTL8139} NOVA_UPDATE_R81_DRIVER;
typedef struct {const char *architecture,*kernel_version;} NOVA_UPDATE_R81_TARGET;
typedef struct {
    uint16_t vendor_id,device_id;
    uint8_t bus,device,function,revision,active;
    NOVA_UPDATE_R81_DRIVER driver;
    const char *architecture,*kernel_version;
} NOVA_UPDATE_R81_RUNTIME;
typedef enum {NOVA_UPDATE_R81_DRIVER_UNKNOWN=0,NOVA_UPDATE_R81_UNSUPPORTED,
    NOVA_UPDATE_R81_COMPILED_CANDIDATE,NOVA_UPDATE_R81_CLASS_CANDIDATE,NOVA_UPDATE_R81_ACTIVE} NOVA_UPDATE_R81_DRIVER_STATE;
typedef enum {NOVA_UPDATE_R81_IDENTITY_INCOMPLETE=0,NOVA_UPDATE_R81_NO_DRIVER,
    NOVA_UPDATE_R81_ARCH_MISMATCH,NOVA_UPDATE_R81_KERNEL_MISMATCH,
    NOVA_UPDATE_R81_RUNTIME_UNCONFIRMED,NOVA_UPDATE_R81_CLASS_ONLY_LIMITED,
    NOVA_UPDATE_R81_RUNTIME_CONFIRMED} NOVA_UPDATE_R81_REASON;
typedef enum {NOVA_UPDATE_R81_INSTALL_UNAVAILABLE=0} NOVA_UPDATE_R81_INSTALLATION;
typedef enum {NOVA_UPDATE_R81_SIGNED_CATALOG_ABSENT=0} NOVA_UPDATE_R81_PACKAGE;
typedef struct {
    NOVA_UPDATE_R81_DRIVER driver;
    const char *name,*driver_version,*architecture,*kernel_version,*scope;
    uint16_t vendor_id,device_id;
    uint32_t class_value;
    uint8_t class_only;
} NOVA_UPDATE_R81_CATALOG_ENTRY;
typedef struct {
    NOVA_UPDATE_R81_DRIVER_STATE state;
    NOVA_UPDATE_R81_REASON reason;
    const NOVA_UPDATE_R81_CATALOG_ENTRY *entry;
    NOVA_UPDATE_R81_INSTALLATION installation;
    NOVA_UPDATE_R81_PACKAGE package;
} NOVA_UPDATE_R81_ASSESSMENT;

static inline NOVA_UPDATE_R81_CATEGORY nova_update_r81_classify(const NOVA_UPDATE_R81_DEVICE *d) {
    if(!d || !(d->metadata&NOVA_UPDATE_R81_META_CLASS))return NOVA_UPDATE_R81_OTHER;
    if(d->class_code==1u) {
        if(d->subclass==8u && d->prog_if==2u)return NOVA_UPDATE_R81_NVME;
        if(d->subclass==6u && d->prog_if==1u)return NOVA_UPDATE_R81_AHCI;
        return NOVA_UPDATE_R81_STORAGE;
    }
    if(d->class_code==3u)return NOVA_UPDATE_R81_VIDEO;
    if(d->class_code==4u && (d->subclass==1u || d->subclass==3u))return NOVA_UPDATE_R81_AUDIO;
    if(d->class_code==12u && d->subclass==3u)return NOVA_UPDATE_R81_USB;
    if(d->class_code==2u)return NOVA_UPDATE_R81_NETWORK;
    return NOVA_UPDATE_R81_OTHER;
}
/* init resets only live counters/cursors: no 128-record clearing pause.
 * Old array bytes are inaccessible through record_count after a restart. */
static inline int nova_update_r81_scan_init(NOVA_UPDATE_R81_SCAN *s,NOVA_UPDATE_R81_READ32 read32,void *context) {
    if(!s)return 0;
    s->read32=read32;s->context=context;
    s->record_count=0;s->detected_count=0;s->dropped_count=0;
    s->config_reads=0;s->functions_examined=0;s->step_calls=0;s->last_step_reads=0;
    s->unknown_class_count=0;s->unknown_header_count=0;s->category_mask=0;
    s->bus=0;s->device=0;s->function=0;s->phase=0;
    s->state=read32?NOVA_UPDATE_R81_SCANNING:NOVA_UPDATE_R81_ERROR;
    return read32!=0;
}
static inline void nova_update_r81_advance(NOVA_UPDATE_R81_SCAN *s) {
    s->phase=0;
    if(++s->function==8u) {
        s->function=0;
        if(++s->device==32u) {s->device=0;s->bus++;}
    }
    if(s->bus==256u)s->state=s->dropped_count?NOVA_UPDATE_R81_TRUNCATED:NOVA_UPDATE_R81_COMPLETE;
}
/* Each iteration invokes read32 exactly once. No work proportional to the
 * entire PCI space occurs in a single call. All 8 functions are conservatively
 * probed even with absent function 0 or an inaccurate multifunction flag.
 * Only offsets 0x00, 0x08 and 0x0c are read; never BAR sizing/config mutation.
 */
static inline unsigned nova_update_r81_scan_step(NOVA_UPDATE_R81_SCAN *s,unsigned budget) {
    if(!s)return 0;
    s->last_step_reads=0;
    if(s->state!=NOVA_UPDATE_R81_SCANNING)return 0;
    s->step_calls++;
    if(!s->read32 || s->bus>255u || s->device>31u || s->function>7u || s->phase>2u || s->record_count>NOVA_UPDATE_R81_CAPACITY) {
        s->state=NOVA_UPDATE_R81_ERROR;return 0;
    }
    if(budget>NOVA_UPDATE_R81_MAX_READS_PER_STEP)budget=NOVA_UPDATE_R81_MAX_READS_PER_STEP;
    while(s->last_step_reads<budget && s->state==NOVA_UPDATE_R81_SCANNING) {
        uint16_t offset=s->phase==0u?0u:s->phase==1u?8u:12u;
        uint32_t value=s->read32(s->context,(uint8_t)s->bus,s->device,s->function,offset);
        s->config_reads++;s->last_step_reads++;
        if(s->phase==0u) {
            s->functions_examined++;
            if((value&65535u)==65535u) {nova_update_r81_advance(s);continue;}
            NOVA_UPDATE_R81_DEVICE *p=&s->pending;
            p->vendor_id=(uint16_t)value;p->device_id=(uint16_t)(value>>16);
            p->bus=(uint8_t)s->bus;p->device=s->device;p->function=s->function;
            p->revision=255u;p->class_code=255u;p->subclass=255u;p->prog_if=255u;
            p->header_raw=0;p->header_type=0;p->multifunction=0;p->metadata=0;
            s->detected_count++;s->phase=1;
        } else if(s->phase==1u) {
            if(value!=UINT32_MAX) {
                s->pending.revision=(uint8_t)value;
                s->pending.prog_if=(uint8_t)(value>>8);
                s->pending.subclass=(uint8_t)(value>>16);
                s->pending.class_code=(uint8_t)(value>>24);
                s->pending.metadata|=NOVA_UPDATE_R81_META_CLASS;
            } else s->unknown_class_count++;
            s->phase=2;
        } else {
            if(value!=UINT32_MAX) {
                uint8_t raw=(uint8_t)(value>>16);
                s->pending.header_raw=raw;s->pending.header_type=raw&127u;
                s->pending.multifunction=(uint8_t)((raw&128u)!=0u);
                s->pending.metadata|=NOVA_UPDATE_R81_META_HEADER;
            } else s->unknown_header_count++;
            if(s->pending.metadata&NOVA_UPDATE_R81_META_CLASS) {
                NOVA_UPDATE_R81_CATEGORY category=nova_update_r81_classify(&s->pending);
                s->category_mask|=1u<<(unsigned)category;
                if(s->pending.class_code==1u)s->category_mask|=1u<<NOVA_UPDATE_R81_STORAGE;
            }
            if(s->record_count<NOVA_UPDATE_R81_CAPACITY)s->records[s->record_count++]=s->pending;
            else s->dropped_count++;
            nova_update_r81_advance(s);
        }
    }
    return (unsigned)s->last_step_reads;
}
static inline NOVA_UPDATE_R81_PRESENCE nova_update_r81_category_status(const NOVA_UPDATE_R81_SCAN *s,NOVA_UPDATE_R81_CATEGORY category) {
    if(!s || (unsigned)category>(unsigned)NOVA_UPDATE_R81_NETWORK ||
       (s->state!=NOVA_UPDATE_R81_SCANNING && s->state!=NOVA_UPDATE_R81_COMPLETE && s->state!=NOVA_UPDATE_R81_TRUNCATED))
        return NOVA_UPDATE_R81_PRESENCE_UNKNOWN;
    if(s->category_mask&(1u<<(unsigned)category))return NOVA_UPDATE_R81_PRESENT;
    if((s->state==NOVA_UPDATE_R81_COMPLETE || s->state==NOVA_UPDATE_R81_TRUNCATED) && !s->unknown_class_count)
        return NOVA_UPDATE_R81_ABSENT;
    return NOVA_UPDATE_R81_PRESENCE_UNKNOWN;
}
static inline int nova_update_r81_text_equal(const char *a,const char *b) {
    if(!a || !b)return 0;
    /* Caller-owned identity strings are bounded to 63 bytes including NUL.
     * Reject unterminated/overlong identities instead of scanning unbounded. */
    for(unsigned i=0;i<63u;i++) {
        if(a[i]!=b[i])return 0;
        if(a[i]==0)return 1;
    }
    return 0;
}
/* These describe source drivers, not downloadable packages. Entries become
 * candidates only when the integrating kernel explicitly opts in to a driver
 * it actually compiles. Neither ID nor class alone proves runtime success. */
static inline const NOVA_UPDATE_R81_CATALOG_ENTRY *nova_update_r81_catalog(size_t *count) {
    static const NOVA_UPDATE_R81_CATALOG_ENTRY entries[]={
#if NOVA_UPDATE_R81_HAS_E1000 == 1
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA E1000","R7","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "82540EM QEMU uniquement; materiel physique non valide",0x8086,0x100e,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA E1000E 82574L","L21","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "82574L QEMU (e1000e); cartes I217/I219 physiques non prises en charge",0x8086,0x10d3,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA E1000 82545EM","L21","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "82545EM QEMU; materiel physique non valide",0x8086,0x100f,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA E1000 82544GC","L21","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "82544GC QEMU; materiel physique non valide",0x8086,0x100c,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I217-LM","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x153a,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I217-V","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x153b,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-LM","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x155a,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-V","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x1559,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-LM","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x15a0,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-V","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x15a1,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-LM","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x15a2,0x020000u,0},
        {NOVA_UPDATE_R81_DRIVER_E1000,"NOVA INTEL I218-V","L22","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Puce PCH; ecrit d apres fiche Intel; NON EMULEE QEMU; test materiel requis",0x8086,0x15a3,0x020000u,0},
#endif
#if NOVA_UPDATE_R81_HAS_XHCI == 1
        {NOVA_UPDATE_R81_DRIVER_XHCI,"NOVA xHCI USB boot HID","R6","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Classe xHCI candidate; validation QEMU limitee; pas tous PC ni tous USB",0,0,0x0c0330u,1},
#endif
#if NOVA_UPDATE_R81_HAS_HDA == 1
        {NOVA_UPDATE_R81_DRIVER_HDA,"NOVA AUDIO HDA","L19","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Classe audio HD; valide QEMU ich9-intel-hda; cartes son physiques non validees",0,0,0x040300u,1},
#endif
#if NOVA_UPDATE_R81_HAS_STORAGE == 1
        {NOVA_UPDATE_R81_DRIVER_AHCI,"NOVA DISQUE SATA AHCI","L20","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Lecture seule; valide QEMU ich9-ahci; disques physiques non valides",0,0,0x010601u,1},
        {NOVA_UPDATE_R81_DRIVER_NVME,"NOVA DISQUE NVME","L20","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "Lecture seule; valide QEMU nvme; disques physiques non valides",0,0,0x010802u,1},
        {NOVA_UPDATE_R81_DRIVER_RTL8139,"NOVA REALTEK RTL8139","L21","x86_64",NOVA_UPDATE_R81_KERNEL_VERSION,
         "RTL8139 QEMU; cartes Realtek physiques (RTL8111...) non prises en charge",0x10ec,0x8139,0x020000u,0},
#endif
        {NOVA_UPDATE_R81_DRIVER_NONE,0,0,0,0,0,0,0,0,0}
    };
    if(count)*count=(sizeof(entries)/sizeof(entries[0]))-1u;
    return entries;
}
static inline int nova_update_r81_driver_compiled(NOVA_UPDATE_R81_DRIVER driver) {
    return (driver==NOVA_UPDATE_R81_DRIVER_E1000 && NOVA_UPDATE_R81_HAS_E1000==1) ||
           (driver==NOVA_UPDATE_R81_DRIVER_XHCI && NOVA_UPDATE_R81_HAS_XHCI==1) ||
           (driver==NOVA_UPDATE_R81_DRIVER_HDA && NOVA_UPDATE_R81_HAS_HDA==1) ||
           ((driver==NOVA_UPDATE_R81_DRIVER_AHCI||driver==NOVA_UPDATE_R81_DRIVER_NVME||driver==NOVA_UPDATE_R81_DRIVER_RTL8139) && NOVA_UPDATE_R81_HAS_STORAGE==1);
}
static inline int nova_update_r81_runtime_matches(const NOVA_UPDATE_R81_DEVICE *d,const NOVA_UPDATE_R81_CATALOG_ENTRY *entry,
        const NOVA_UPDATE_R81_TARGET *target,const NOVA_UPDATE_R81_RUNTIME *r) {
    return r->active==1u && r->driver==entry->driver && r->bus==d->bus && r->device==d->device &&
        r->function==d->function && r->vendor_id==d->vendor_id && r->device_id==d->device_id && r->revision==d->revision &&
        nova_update_r81_text_equal(r->architecture,target->architecture) &&
        nova_update_r81_text_equal(r->kernel_version,target->kernel_version);
}
static inline NOVA_UPDATE_R81_ASSESSMENT nova_update_r81_assess(const NOVA_UPDATE_R81_DEVICE *d,const NOVA_UPDATE_R81_TARGET *target,const NOVA_UPDATE_R81_RUNTIME *runtime,size_t count) {
    NOVA_UPDATE_R81_ASSESSMENT a;
    a.state=NOVA_UPDATE_R81_DRIVER_UNKNOWN;a.reason=NOVA_UPDATE_R81_IDENTITY_INCOMPLETE;a.entry=0;
    a.installation=NOVA_UPDATE_R81_INSTALL_UNAVAILABLE;a.package=NOVA_UPDATE_R81_SIGNED_CATALOG_ABSENT;
    if(!d || !target || !target->architecture || !target->kernel_version ||
       d->device>31u || d->function>7u || d->vendor_id==65535u || !(d->metadata&NOVA_UPDATE_R81_META_CLASS))return a;
    a.state=NOVA_UPDATE_R81_UNSUPPORTED;a.reason=NOVA_UPDATE_R81_NO_DRIVER;
    uint32_t cls=((uint32_t)d->class_code<<16)|((uint32_t)d->subclass<<8)|d->prog_if;
    size_t entries_count=0;
    const NOVA_UPDATE_R81_CATALOG_ENTRY *entries=nova_update_r81_catalog(&entries_count);
    for(size_t i=0;i<entries_count;i++) {
        const NOVA_UPDATE_R81_CATALOG_ENTRY *entry=entries+i;
        if(!nova_update_r81_driver_compiled(entry->driver) || cls!=entry->class_value ||
           (!entry->class_only && (entry->vendor_id!=d->vendor_id || entry->device_id!=d->device_id)))continue;
        a.entry=entry;
        if(!nova_update_r81_text_equal(target->architecture,entry->architecture)) {a.reason=NOVA_UPDATE_R81_ARCH_MISMATCH;return a;}
        if(!nova_update_r81_text_equal(target->kernel_version,entry->kernel_version)) {a.reason=NOVA_UPDATE_R81_KERNEL_MISMATCH;return a;}
        a.state=entry->class_only?NOVA_UPDATE_R81_CLASS_CANDIDATE:NOVA_UPDATE_R81_COMPILED_CANDIDATE;
        a.reason=entry->class_only?NOVA_UPDATE_R81_CLASS_ONLY_LIMITED:NOVA_UPDATE_R81_RUNTIME_UNCONFIRMED;
        /* The caller must provide a bounded snapshot, never a package claim.
         * Oversized/null evidence arrays cannot grant ACTIVE. */
        if(runtime && count<=NOVA_UPDATE_R81_CAPACITY)for(size_t j=0;j<count;j++) {
            if(nova_update_r81_runtime_matches(d,entry,target,runtime+j)) {
                a.state=NOVA_UPDATE_R81_ACTIVE;a.reason=NOVA_UPDATE_R81_RUNTIME_CONFIRMED;break;
            }
        }
        return a;
    }
    return a;
}
#endif
