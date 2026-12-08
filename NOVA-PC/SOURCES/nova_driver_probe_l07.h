#ifndef NOVA_DRIVER_PROBE_L07_H
#define NOVA_DRIVER_PROBE_L07_H
/* L07: pure verification policy, called with read-only PCI evidence.
 * No installation, PCI configuration writes, network request, or driver reset. */
#include "nova_update_r81.h"
typedef enum {
    NOVA_L07_NO_SUPPORTED_DRIVER=0,
    NOVA_L07_COMPILED_NOT_STARTED=1,
    NOVA_L07_RUNNING_NO_LINK=2,
    NOVA_L07_RUNNING_WITH_LINK=3,
    NOVA_L07_PCI_IDENTITY_CHANGED=4
} NOVA_L07_CHECK;
static inline NOVA_L07_CHECK nova_l07_e1000_check(const NOVA_UPDATE_R81_DEVICE *d,
        uint32_t pci_id,uint32_t pci_class,int driver_running,int driver_status,
        int driver_on_same_bdf,int live_link){
    if(!d||!(d->metadata&NOVA_UPDATE_R81_META_CLASS)||
       d->vendor_id!=0x8086u||d->device_id!=0x100eu||
       d->class_code!=2u||d->subclass!=0u||d->prog_if!=0u)
        return NOVA_L07_NO_SUPPORTED_DRIVER;
    if(pci_id!=(((uint32_t)d->device_id<<16)|d->vendor_id)||
       pci_class!=(((uint32_t)d->class_code<<24)|((uint32_t)d->subclass<<16)|
                   ((uint32_t)d->prog_if<<8)|d->revision))
        return NOVA_L07_PCI_IDENTITY_CHANGED;
    if(!driver_running||driver_status!=0||!driver_on_same_bdf)
        return NOVA_L07_COMPILED_NOT_STARTED;
    return live_link?NOVA_L07_RUNNING_WITH_LINK:NOVA_L07_RUNNING_NO_LINK;
}
#endif
