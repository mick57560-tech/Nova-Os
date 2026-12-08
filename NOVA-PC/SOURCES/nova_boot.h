#ifndef NOVA_BOOT_H
#define NOVA_BOOT_H
#include "nova_uefi.h"

#define NOVA_BOOT_MAGIC UINT64_C(0x4e4f5641424f4f54)
#define NOVA_BOOT_VERSION 1u
#define NOVA_BOOT_MODE_LAB 0u
#define NOVA_BOOT_MODE_AUTONOMOUS 1u
#define NOVA_INITRD_MAX_BYTES UINT64_C(2097152)
#define NOVA_PRIVATE_ARENA_BYTES UINT64_C(1048576)
#define NOVA_MEMORY_MAP_MAX_BYTES UINT64_C(262144)
enum {
    NOVA_INITRD_OK=0, NOVA_INITRD_MISSING=1, NOVA_INITRD_IO=2,
    NOVA_INITRD_TOO_LARGE=3, NOVA_INITRD_ALLOCATION_FAILED=4
};

/* All ranges persist after ExitBootServices. The map is informational: only
 * arena_base is available to the private allocator; no general RAM reclaim. */
typedef struct NOVA_BOOT_INFO {
    uint64_t magic;
    uint32_t version,size,mode,initrd_status;
    NOVA_FRAMEBUFFER framebuffer;
    const void *memory_map;
    uint64_t memory_map_bytes,descriptor_size;
    uint32_t descriptor_version,reserved;
    const void *initrd;
    uint64_t initrd_bytes;
    void *arena_base;
    uint64_t arena_bytes;
} NOVA_BOOT_INFO;
_Static_assert(sizeof(NOVA_BOOT_INFO)==120,"NOVA boot ABI size");
_Static_assert(offsetof(NOVA_BOOT_INFO,framebuffer)==24,"NOVA framebuffer ABI");
_Static_assert(offsetof(NOVA_BOOT_INFO,memory_map)==56,"NOVA map ABI");
_Static_assert(offsetof(NOVA_BOOT_INFO,initrd)==88,"NOVA archive ABI");
_Static_assert(offsetof(NOVA_BOOT_INFO,arena_base)==104,"NOVA arena ABI");

typedef struct {uint8_t *base;uint64_t capacity,used;} NOVA_ARENA;
static inline int nova_arena_init(NOVA_ARENA *arena,void *base,uint64_t bytes){
    if(!arena)return 0;
    arena->base=0;arena->capacity=0;arena->used=0;
    uint64_t address=(uint64_t)(uintptr_t)base;
    if(!address||!bytes||bytes>NOVA_PRIVATE_ARENA_BYTES||address>UINTPTR_MAX-bytes)return 0;
    arena->base=base;arena->capacity=bytes;return 1;
}
static inline void *nova_arena_alloc(NOVA_ARENA *arena,uint64_t bytes,uint64_t alignment){
    if(!arena||!arena->base||!bytes||!alignment||(alignment&(alignment-1u))||arena->used>arena->capacity)return 0;
    uint64_t base=(uint64_t)(uintptr_t)arena->base;
    if(base>UINTPTR_MAX-arena->used)return 0;
    uint64_t address=base+arena->used;
    uint64_t padding=(0u-address)&(alignment-1u);
    uint64_t remaining=arena->capacity-arena->used;
    if(padding>remaining||bytes>remaining-padding||address>UINTPTR_MAX-padding||address+padding>UINTPTR_MAX-bytes)return 0;
    arena->used+=padding+bytes;
    return (void *)(uintptr_t)(address+padding);
}

/* Byte reads accept firmware descriptor strides without unaligned C loads.
 * UEFI2.11 section7.2.3 guarantees backwards-compatible descriptor prefixes. */
static inline uint64_t nova_boot_u64(const uint8_t *p){
    uint64_t value=0;for(unsigned i=0;i<8u;i++)value|=(uint64_t)p[i]<<(i*8u);return value;
}
static inline int nova_memory_map_valid(const void *map,uint64_t bytes,uint64_t stride,uint32_t version){
    if(!map||!bytes||bytes>NOVA_MEMORY_MAP_MAX_BYTES||stride<40u||stride>256u||stride%8u||bytes%stride||!version)return 0;
    if((uint64_t)(uintptr_t)map>UINTPTR_MAX-bytes)return 0;
    const uint8_t *raw=map;
    for(uint64_t offset=0;offset<bytes;offset+=stride){
        uint64_t physical=nova_boot_u64(raw+offset+8u);
        uint64_t pages=nova_boot_u64(raw+offset+24u);
        if(physical%4096u||!pages||pages>UINT64_MAX/4096u||physical>UINT64_MAX-pages*4096u)return 0;
    }
    return 1;
}
static inline int nova_boot_info_valid(const NOVA_BOOT_INFO *boot){
    if(!boot||boot->magic!=NOVA_BOOT_MAGIC||boot->version!=NOVA_BOOT_VERSION||boot->size<sizeof(*boot)||boot->reserved)return 0;
    if(boot->mode>NOVA_BOOT_MODE_AUTONOMOUS||!nova_framebuffer_valid(&boot->framebuffer))return 0;
    if(!nova_memory_map_valid(boot->memory_map,boot->memory_map_bytes,boot->descriptor_size,boot->descriptor_version))return 0;
    uint64_t arena=(uint64_t)(uintptr_t)boot->arena_base;
    if(!arena||arena%4096u||!boot->arena_bytes||boot->arena_bytes>NOVA_PRIVATE_ARENA_BYTES||arena>UINTPTR_MAX-boot->arena_bytes)return 0;
    uint64_t arena_end=arena+boot->arena_bytes;
    uint64_t map=(uint64_t)(uintptr_t)boot->memory_map;
    uint64_t framebuffer=boot->framebuffer.address;
    uint64_t framebuffer_bytes=boot->framebuffer.size;
    if(framebuffer>UINTPTR_MAX-framebuffer_bytes)return 0;
    if((arena<map+boot->memory_map_bytes&&map<arena_end)||
       (arena<framebuffer+framebuffer_bytes&&framebuffer<arena_end)||
       (map<framebuffer+framebuffer_bytes&&framebuffer<map+boot->memory_map_bytes))return 0;
    if(boot->initrd_status>NOVA_INITRD_ALLOCATION_FAILED)return 0;
    if(boot->initrd_status!=NOVA_INITRD_OK)return !boot->initrd&&!boot->initrd_bytes;
    uint64_t initrd=(uint64_t)(uintptr_t)boot->initrd;
    if(!initrd||boot->initrd_bytes>NOVA_INITRD_MAX_BYTES||initrd>UINTPTR_MAX-boot->initrd_bytes)return 0;
    if(!boot->initrd_bytes)return 1;
    return !(arena<initrd+boot->initrd_bytes&&initrd<arena_end)&&
        !(map<initrd+boot->initrd_bytes&&initrd<map+boot->memory_map_bytes)&&
        !(framebuffer<initrd+boot->initrd_bytes&&initrd<framebuffer+framebuffer_bytes);
}
void nova_kernel_boot(const NOVA_BOOT_INFO *boot);
#endif
