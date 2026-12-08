#ifndef NOVA_RAMFS_H
#define NOVA_RAMFS_H
#include "nova_wire.h"

/* NOVARD1 is immutable caller-owned RAM. Mount validates the whole archive
 * before publishing any pointer. No heap, firmware, port or host filesystem. */
#define NOVA_RAMFS_MAX_SIZE (2u*1024u*1024u)
#define NOVA_RAMFS_MAX_FILES 64u
#define NOVA_RAMFS_MAX_FILE_SIZE (512u*1024u)
#define NOVA_RAMFS_HEADER_SIZE 32u
#define NOVA_RAMFS_ENTRY_SIZE 112u
typedef struct { const uint8_t *bytes; size_t size; uint32_t count; } NOVA_RAMFS;
typedef struct { const char *path; uint32_t offset,size,crc32,entry_index; } NOVA_RAMFS_ENTRY;
typedef struct { char name[96]; uint32_t entry_index; int is_dir; } NOVA_RAMFS_CHILD;

static inline uint32_t nova_ramfs_u32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}

static inline size_t nova_ramfs_length(const char *path){
    if(!path)return 96u;
    size_t n=0;while(n<96u&&path[n])n++;return n;
}

static inline int nova_ramfs_path(const char *path,size_t length){
    if(!path||!length||length>=96u)return 0;
    size_t columns=0;
    if(!nova_wire_utf8((const uint8_t *)path,length,&columns))return 0;
    size_t segment=0;unsigned segments=1;
    for(size_t i=0;i<=length;i++){
        if(i<length&&(path[i]=='\\'||path[i]==':'))return 0;
        if(i==length||path[i]=='/'){
            size_t n=i-segment;
            if(!n||(n==1u&&path[segment]=='.')||(n==2u&&path[segment]=='.'&&path[segment+1u]=='.'))return 0;
            if(i<length&&++segments>8u)return 0;
            segment=i+1u;
        }
    }
    return 1;
}

static inline uint8_t nova_ramfs_fold(uint8_t c){return (c>='A'&&c<='Z')?(uint8_t)(c+('a'-'A')):c;}

/* Reject ASCII case aliases of files AND implicit directories, and a file
 * that would also have to be a directory. Unicode identity is exact UTF-8. */
static inline int nova_ramfs_conflict(const char *a,const char *b){
    size_t i=0;int differs=0;
    while(a[i]&&b[i]){
        if(nova_ramfs_fold((uint8_t)a[i])!=nova_ramfs_fold((uint8_t)b[i]))return 0;
        if(a[i]=='/'&&differs)return 1;
        if(a[i]!=b[i])differs=1;
        i++;
    }
    return (!a[i]&&!b[i])||(!a[i]&&b[i]=='/')||(!b[i]&&a[i]=='/');
}

static inline int nova_ramfs_mount(NOVA_RAMFS *fs,const void *bytes,size_t size){
    if(!fs)return 0;
    fs->bytes=0;fs->size=0;fs->count=0;
    if(!bytes||size<NOVA_RAMFS_HEADER_SIZE||size>NOVA_RAMFS_MAX_SIZE)return 0;
    const uint8_t *p=(const uint8_t *)bytes;
    const uint8_t magic[8]={'N','O','V','A','R','D','1',0};
    for(size_t i=0;i<8u;i++)if(p[i]!=magic[i])return 0;
    uint32_t count=nova_ramfs_u32(p+16u);
    if(nova_ramfs_u32(p+8u)!=1u||nova_ramfs_u32(p+12u)!=NOVA_RAMFS_ENTRY_SIZE||count>NOVA_RAMFS_MAX_FILES||nova_ramfs_u32(p+20u)!=size)return 0;
    size_t start=NOVA_RAMFS_HEADER_SIZE+(size_t)count*NOVA_RAMFS_ENTRY_SIZE;
    if(start>size||nova_wire_crc32(p+NOVA_RAMFS_HEADER_SIZE,start-NOVA_RAMFS_HEADER_SIZE)!=nova_ramfs_u32(p+24u)||nova_wire_crc32(p+start,size-start)!=nova_ramfs_u32(p+28u))return 0;
    for(uint32_t i=0;i<count;i++){
        const uint8_t *entry=p+NOVA_RAMFS_HEADER_SIZE+(size_t)i*NOVA_RAMFS_ENTRY_SIZE;
        size_t length=nova_ramfs_length((const char *)entry);
        if(!nova_ramfs_path((const char *)entry,length))return 0;
        for(size_t j=length;j<96u;j++)if(entry[j])return 0;
        uint32_t offset=nova_ramfs_u32(entry+96u),n=nova_ramfs_u32(entry+100u);
        if(nova_ramfs_u32(entry+108u)||offset<start||(offset&3u)||offset>size||n>NOVA_RAMFS_MAX_FILE_SIZE||n>size-offset||nova_wire_crc32(p+offset,n)!=nova_ramfs_u32(entry+104u))return 0;
        for(uint32_t j=0;j<i;j++){
            const uint8_t *other=p+NOVA_RAMFS_HEADER_SIZE+(size_t)j*NOVA_RAMFS_ENTRY_SIZE;
            uint32_t left=nova_ramfs_u32(other+96u),length2=nova_ramfs_u32(other+100u);
            if(nova_ramfs_conflict((const char *)entry,(const char *)other))return 0;
            if(n&&length2&&left<offset+n&&offset<left+length2)return 0;
        }
    }
    fs->bytes=p;fs->size=size;fs->count=count;return 1;
}

static inline void nova_ramfs_clear_entry(NOVA_RAMFS_ENTRY *entry){
    if(entry){entry->path=0;entry->offset=0;entry->size=0;entry->crc32=0;entry->entry_index=0;}
}

static inline int nova_ramfs_entry(const NOVA_RAMFS *fs,uint32_t index,NOVA_RAMFS_ENTRY *entry){
    nova_ramfs_clear_entry(entry);
    if(!fs||!fs->bytes||!entry||index>=fs->count||fs->count>NOVA_RAMFS_MAX_FILES)return 0;
    size_t at=NOVA_RAMFS_HEADER_SIZE+(size_t)index*NOVA_RAMFS_ENTRY_SIZE;
    if(at>fs->size||NOVA_RAMFS_ENTRY_SIZE>fs->size-at)return 0;
    const uint8_t *p=fs->bytes+at;
    entry->path=(const char *)p;entry->offset=nova_ramfs_u32(p+96u);entry->size=nova_ramfs_u32(p+100u);entry->crc32=nova_ramfs_u32(p+104u);entry->entry_index=index;return 1;
}

static inline int nova_ramfs_equal(const char *a,const char *b){
    size_t i=0;while(i<96u&&a[i]&&a[i]==b[i])i++;
    return i<96u&&a[i]==b[i];
}

static inline int nova_ramfs_lookup(const NOVA_RAMFS *fs,const char *path,NOVA_RAMFS_ENTRY *entry){
    nova_ramfs_clear_entry(entry);
    if(!fs||!entry||!nova_ramfs_path(path,nova_ramfs_length(path)))return 0;
    for(uint32_t i=0;i<fs->count;i++){
        NOVA_RAMFS_ENTRY candidate;
        if(!nova_ramfs_entry(fs,i,&candidate))return 0;
        if(nova_ramfs_equal(path,candidate.path)){*entry=candidate;return 1;}
    }
    return 0;
}

/* Success may be a short read at EOF. used is always zero on failure. Entry
 * must be the exact canonical tuple returned by entry/lookup for this mount. */
static inline int nova_ramfs_read(const NOVA_RAMFS *fs,const NOVA_RAMFS_ENTRY *entry,size_t offset,void *out,size_t capacity,size_t *used){
    if(used)*used=0;
    if(!used||!entry||(!out&&capacity))return 0;
    NOVA_RAMFS_ENTRY canonical;
    if(!nova_ramfs_entry(fs,entry->entry_index,&canonical)||entry->path!=canonical.path||entry->offset!=canonical.offset||entry->size!=canonical.size||entry->crc32!=canonical.crc32||offset>canonical.size||canonical.offset>fs->size||canonical.size>fs->size-canonical.offset)return 0;
    size_t n=canonical.size-offset;if(n>capacity)n=capacity;
    uint8_t *target=(uint8_t *)out;
    for(size_t i=0;i<n;i++)target[i]=fs->bytes[canonical.offset+offset+i];
    *used=n;return 1;
}

static inline const char *nova_ramfs_relative(const char *path,const char *dir,size_t length){
    if(!length)return path;
    for(size_t i=0;i<length;i++)if(!path[i]||path[i]!=dir[i])return 0;
    return path[length]=='/'?path+length+1u:0;
}

/* Stable TOC order; each immediate child once. Root is "". Directories are
 * implicit and have entry_index=UINT32_MAX; files have their canonical index. */
static inline int nova_ramfs_child(const NOVA_RAMFS *fs,const char *dir,uint32_t index,NOVA_RAMFS_CHILD *child){
    if(child){for(size_t i=0;i<96u;i++)child->name[i]=0;child->entry_index=0;child->is_dir=0;}
    if(!fs||!fs->bytes||!dir||!child)return 0;
    size_t length=nova_ramfs_length(dir);
    if(length&& !nova_ramfs_path(dir,length))return 0;
    uint32_t found=0;
    for(uint32_t i=0;i<fs->count;i++){
        NOVA_RAMFS_ENTRY candidate;
        if(!nova_ramfs_entry(fs,i,&candidate))return 0;
        const char *relative=nova_ramfs_relative(candidate.path,dir,length);
        if(!relative)continue;
        size_t n=0;while(relative[n]&&relative[n]!='/')n++;
        int repeated=0;
        for(uint32_t j=0;j<i;j++){
            NOVA_RAMFS_ENTRY prior;
            if(!nova_ramfs_entry(fs,j,&prior))return 0;
            const char *other=nova_ramfs_relative(prior.path,dir,length);
            if(!other)continue;
            size_t k=0;while(k<n&&other[k]==relative[k])k++;
            if(k==n&&(other[k]==0||other[k]=='/')){repeated=1;break;}
        }
        if(repeated)continue;
        if(found++!=index)continue;
        for(size_t j=0;j<n;j++)child->name[j]=relative[j];
        child->name[n]=0;child->is_dir=relative[n]=='/';child->entry_index=child->is_dir?UINT32_MAX:i;return 1;
    }
    return 0;
}
#endif
