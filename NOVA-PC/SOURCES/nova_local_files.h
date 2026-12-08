#ifndef NOVA_LOCAL_FILES_H
#define NOVA_LOCAL_FILES_H
#include "nova_ramfs.h"
#if NOVA_NATIVE_R8
#include "nova_text_layout_r8.h"
#endif
typedef enum { NOVA_LOCAL_OK=0,NOVA_LOCAL_NOTFOUND,NOVA_LOCAL_FORMAT,NOVA_LOCAL_UTF8,NOVA_LOCAL_CORRUPT,NOVA_LOCAL_BOUNDS } NOVA_LOCAL_RESULT;
typedef enum { NOVA_LOCAL_ROOT=0,NOVA_LOCAL_REFRESH,NOVA_LOCAL_PAGE,NOVA_LOCAL_OPEN,NOVA_LOCAL_BACK } NOVA_LOCAL_ACTION;
#define NOVA_LOCAL_DIRECTORY 0
#define NOVA_LOCAL_TEXT 1
typedef struct { char rows[6][385]; uint8_t row_is_dir[6]; uint32_t total,offset,count,selected; int kind,has_parent; char title[96],status[96]; } NOVA_LOCAL_VIEW;
typedef struct { char path[96]; uint32_t offset,selected; } NOVA_LOCAL_FRAME;
typedef struct { NOVA_RAMFS fs; NOVA_LOCAL_VIEW view; NOVA_LOCAL_FRAME stack[8]; uint32_t depth,file_index,columns,anchor; } NOVA_LOCAL_FILES;
_Static_assert(sizeof(NOVA_LOCAL_FILES)<4096u,"Local files state must stay below 4 KiB");

/* This layer owns no firmware/port/heap callback. Rows contain whole UTF-8
 * scalars. Reflow counts scalars, not font-dependent graphemes. A tab becomes
 * one ASCII space; CRLF, LF and lone CR are line breaks. Trailing newline does
 * not invent another row. A blank logical line produces one empty row. */
static inline void nova_local_zero(void *out,size_t n){volatile uint8_t *p=(volatile uint8_t *)out;for(size_t i=0;i<n;i++)p[i]=0;}
static inline void nova_local_copy(void *out,const void *source,size_t n){volatile uint8_t *p=(volatile uint8_t *)out;const uint8_t *q=(const uint8_t *)source;for(size_t i=0;i<n;i++)p[i]=q[i];}
static inline void nova_local_string(char *out,const char *source,size_t cap){size_t i=0;while(i+1u<cap&&source[i]){out[i]=source[i];i++;}out[i]=0;}

static inline NOVA_LOCAL_RESULT nova_local_directory(const NOVA_RAMFS *fs,const char *path,uint32_t offset,uint32_t selected,NOVA_LOCAL_VIEW *view){
    nova_local_zero(view,sizeof(*view));view->kind=NOVA_LOCAL_DIRECTORY;view->offset=offset;view->has_parent=path[0]!=0;
    nova_local_string(view->title,path[0]?path:"Racine",96u);nova_local_string(view->status,"Dossier en RAM",96u);
    NOVA_RAMFS_CHILD child;
    while(view->total<NOVA_RAMFS_MAX_FILES&&nova_ramfs_child(fs,path,view->total,&child)){
        if(view->total>=offset&&view->count<6u){
            nova_local_string(view->rows[view->count],child.name,385u);view->row_is_dir[view->count]=(uint8_t)child.is_dir;view->count++;
        }
        view->total++;
    }
    if((view->total&&offset>=view->total)||(!view->total&&offset))return NOVA_LOCAL_BOUNDS;
    view->selected=view->total?(selected<view->total?selected:offset):UINT32_MAX;return NOVA_LOCAL_OK;
}

static inline int nova_local_text_extension(const char *path){
    size_t length=nova_ramfs_length(path),dot=length;
    for(size_t i=0;i<length;i++)if(path[i]=='.')dot=i;
    size_t n=length-dot;
    if(n==3u)return nova_ramfs_fold((uint8_t)path[dot+1u])=='m'&&nova_ramfs_fold((uint8_t)path[dot+2u])=='d';
    if(n!=4u)return 0;
    uint8_t a=nova_ramfs_fold((uint8_t)path[dot+1u]),b=nova_ramfs_fold((uint8_t)path[dot+2u]),c=nova_ramfs_fold((uint8_t)path[dot+3u]);
    return (a=='t'&&b=='x'&&c=='t')||(a=='l'&&b=='o'&&c=='g');
}

typedef struct { NOVA_LOCAL_VIEW *view; uint32_t offset,total,anchor,mapped,first; } NOVA_LOCAL_SCAN;
static inline void nova_local_emit(NOVA_LOCAL_SCAN *scan,const char *row,size_t n,uint32_t byte){
    if(byte<=scan->anchor)scan->mapped=scan->total;
    if(scan->view&&scan->total>=scan->offset&&scan->view->count<6u){
        uint32_t i=scan->view->count++;
        for(size_t j=0;j<n;j++)scan->view->rows[i][j]=row[j];
        scan->view->rows[i][n]=0;
        if(scan->total==scan->offset)scan->first=byte;
    }
    scan->total++;
}

#if NOVA_NATIVE_R8
typedef struct {NOVA_LOCAL_SCAN *scan;const uint8_t *source;uint32_t base;} NOVA_LOCAL_R8_ROWS;
static inline int nova_local_r8_row(void *ctx,uint32_t index,uint32_t start,uint32_t end){
    NOVA_LOCAL_R8_ROWS *r=(NOVA_LOCAL_R8_ROWS *)ctx;char row[385];(void)index;
    if(!nova_r8_text_row(row,sizeof(row),r->source,start,end))return 0;
    nova_local_emit(r->scan,row,(size_t)(end-start),r->base+start);return 1;
}
#endif
static inline NOVA_LOCAL_RESULT nova_local_scan(const NOVA_RAMFS *fs,const NOVA_RAMFS_ENTRY *entry,uint32_t columns,NOVA_LOCAL_SCAN *scan){
#if NOVA_NATIVE_R8
    const uint8_t *s=fs->bytes+entry->offset;uint32_t base=0,total=0;
    if(entry->size>=3u&&s[0]==0xefu&&s[1]==0xbbu&&s[2]==0xbfu)base=3u;
    NOVA_LOCAL_R8_ROWS rows={scan,s+base,base};
    NOVA_R8_LAYOUT_RESULT result=nova_r8_text_walk(s+base,entry->size-base,columns,UINT32_MAX,nova_local_r8_row,&rows,&total);
    return result==NOVA_R8_LAYOUT_OK?NOVA_LOCAL_OK:result==NOVA_R8_LAYOUT_UTF8?NOVA_LOCAL_UTF8:NOVA_LOCAL_FORMAT;
#else
    size_t pos=0,n=0,width=0;int logical=0;char row[385];uint32_t start=0;
    if(entry->size>=3u){
        uint8_t bom[3];size_t got=0;
        if(!nova_ramfs_read(fs,entry,0,bom,3u,&got)||got!=3u)return NOVA_LOCAL_CORRUPT;
        if(bom[0]==0xefu&&bom[1]==0xbbu&&bom[2]==0xbfu)pos=3u;
    }
    start=(uint32_t)pos;
    while(pos<entry->size){
        uint8_t bytes[4];size_t got=0,used=0;uint32_t code=0;
        if(!nova_ramfs_read(fs,entry,pos,bytes,4u,&got))return NOVA_LOCAL_CORRUPT;
        if(!nova_utf8_next(bytes,got,&code,&used))return NOVA_LOCAL_UTF8;
        if(code=='\n'||code=='\r'){
            if(n||!logical)nova_local_emit(scan,row,n,start);
            pos+=used;
            if(code=='\r'&&pos<entry->size){uint8_t next;size_t count=0;if(!nova_ramfs_read(fs,entry,pos,&next,1u,&count)||count!=1u)return NOVA_LOCAL_CORRUPT;if(next=='\n')pos++;}
            n=0;width=0;logical=0;start=(uint32_t)pos;continue;
        }
        if((code<32u&&code!='\t')||(code>=127u&&code<=159u))return NOVA_LOCAL_FORMAT;
        if(!n)start=(uint32_t)pos;
        if(code=='\t')row[n++]=' ';
        else for(size_t i=0;i<used;i++)row[n++]=(char)bytes[i];
        pos+=used;logical=1;width++;
        if(width==columns){nova_local_emit(scan,row,n,start);n=0;width=0;start=(uint32_t)pos;}
    }
    if(n)nova_local_emit(scan,row,n,start);
    return NOVA_LOCAL_OK;
#endif
}

static inline NOVA_LOCAL_RESULT nova_local_text(const NOVA_RAMFS *fs,uint32_t file,uint32_t columns,uint32_t offset,int remap,uint32_t anchor,NOVA_LOCAL_VIEW *view,uint32_t *new_anchor){
    NOVA_RAMFS_ENTRY entry;size_t got=0;
    if(!nova_ramfs_entry(fs,file,&entry)||!nova_ramfs_read(fs,&entry,0,0,0,&got))return NOVA_LOCAL_CORRUPT;
    if(!nova_local_text_extension(entry.path))return NOVA_LOCAL_FORMAT;
    if(nova_wire_crc32(fs->bytes+entry.offset,entry.size)!=entry.crc32)return NOVA_LOCAL_CORRUPT;
    if(remap){
        NOVA_LOCAL_SCAN mapping={0,0,0,anchor,0,0};
        NOVA_LOCAL_RESULT result=nova_local_scan(fs,&entry,columns,&mapping);
        if(result!=NOVA_LOCAL_OK)return result;
        offset=mapping.mapped;
    }
    nova_local_zero(view,sizeof(*view));view->kind=NOVA_LOCAL_TEXT;view->has_parent=1;view->offset=offset;
    const char *title=entry.path;for(size_t i=0;entry.path[i];i++)if(entry.path[i]=='/')title=entry.path+i+1u;
    nova_local_string(view->title,title,96u);
    NOVA_LOCAL_SCAN scan={view,offset,0,0,0,0};
    NOVA_LOCAL_RESULT result=nova_local_scan(fs,&entry,columns,&scan);
    if(result!=NOVA_LOCAL_OK)return result;
    view->total=scan.total;
    if((scan.total&&offset>=scan.total)||(!scan.total&&offset))return NOVA_LOCAL_BOUNDS;
    view->selected=scan.total?offset:UINT32_MAX;
#if NOVA_NATIVE_R8
    /* Do not replace the user's anchor with the beginning of its newly wider
     * row: that would drift backwards on every size round trip. Only explicit
     * pagination chooses a new anchor. */
    *new_anchor=remap?anchor:scan.first;
#else
    *new_anchor=scan.first;
#endif
    nova_local_string(view->status,scan.total?"Texte UTF8 en RAM":"Fichier vide",96u);return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_local_valid(const NOVA_LOCAL_FILES *state){
    if(!state||state->depth>=8u||state->columns<16u||state->columns>96u||(state->view.kind!=NOVA_LOCAL_DIRECTORY&&state->view.kind!=NOVA_LOCAL_TEXT))return NOVA_LOCAL_CORRUPT;
    NOVA_RAMFS checked;
    if(!nova_ramfs_mount(&checked,state->fs.bytes,state->fs.size)||checked.count!=state->fs.count)return NOVA_LOCAL_CORRUPT;
    return NOVA_LOCAL_OK;
}

/* Init returns a boolean; requests and resizing return NOVA_LOCAL_RESULT.
 * Every rejected operation leaves every byte of state/view unchanged. */
static inline int nova_local_files_init(NOVA_LOCAL_FILES *state,const NOVA_RAMFS *fs,uint32_t columns){
    if(!state||!fs||columns<16u||columns>96u)return 0;
    NOVA_RAMFS checked;
    if(!nova_ramfs_mount(&checked,fs->bytes,fs->size)||checked.count!=fs->count)return 0;
    NOVA_LOCAL_VIEW next;
    if(nova_local_directory(&checked,"",0,0,&next)!=NOVA_LOCAL_OK)return 0;
    nova_local_zero(state,sizeof(*state));state->fs=checked;state->columns=columns;state->file_index=UINT32_MAX;
    nova_local_copy(&state->view,&next,sizeof(next));state->stack[0].selected=next.selected;return 1;
}
static inline const NOVA_LOCAL_VIEW *nova_local_files_view(const NOVA_LOCAL_FILES *state){return state?&state->view:0;}

static inline NOVA_LOCAL_RESULT nova_local_files_request(NOVA_LOCAL_FILES *state,NOVA_LOCAL_ACTION action,uint32_t argument){
    if(action<NOVA_LOCAL_ROOT||action>NOVA_LOCAL_BACK||((action==NOVA_LOCAL_ROOT||action==NOVA_LOCAL_REFRESH||action==NOVA_LOCAL_BACK)&&argument))return NOVA_LOCAL_BOUNDS;
    NOVA_LOCAL_RESULT valid=nova_local_valid(state);if(valid!=NOVA_LOCAL_OK)return valid;
    NOVA_LOCAL_VIEW next;NOVA_LOCAL_RESULT result;uint32_t anchor=0;
    NOVA_LOCAL_FRAME *frame=&state->stack[state->depth];
    if(action==NOVA_LOCAL_ROOT){
        result=nova_local_directory(&state->fs,"",0,0,&next);if(result!=NOVA_LOCAL_OK)return result;
        nova_local_zero(state->stack,sizeof(state->stack));state->depth=0;state->stack[0].selected=next.selected;state->file_index=UINT32_MAX;state->anchor=0;
    }else if(action==NOVA_LOCAL_BACK){
        uint32_t depth=state->depth;
        if(state->view.kind==NOVA_LOCAL_DIRECTORY){if(!depth)return NOVA_LOCAL_OK;depth--;}
        NOVA_LOCAL_FRAME *parent=&state->stack[depth];
        result=nova_local_directory(&state->fs,parent->path,parent->offset,parent->selected,&next);if(result!=NOVA_LOCAL_OK)return result;
        state->depth=depth;state->file_index=UINT32_MAX;state->anchor=0;
    }else if(action==NOVA_LOCAL_OPEN){
        if(state->view.kind!=NOVA_LOCAL_DIRECTORY)return NOVA_LOCAL_FORMAT;
        NOVA_RAMFS_CHILD child;if(!nova_ramfs_child(&state->fs,frame->path,argument,&child))return NOVA_LOCAL_NOTFOUND;
        if(child.is_dir){
            if(state->depth+1u>=8u)return NOVA_LOCAL_BOUNDS;
            char path[96];size_t length=nova_ramfs_length(frame->path),n=nova_ramfs_length(child.name);
            if(length+n+(length?1u:0u)>=96u)return NOVA_LOCAL_BOUNDS;
            for(size_t i=0;i<length;i++)path[i]=frame->path[i];
            if(length)path[length++]='/';
            for(size_t i=0;i<=n;i++)path[length+i]=child.name[i];
            result=nova_local_directory(&state->fs,path,0,0,&next);if(result!=NOVA_LOCAL_OK)return result;
            if(argument<frame->offset||argument-frame->offset>=6u)frame->offset=(argument/6u)*6u;
            frame->selected=argument;state->depth++;
            NOVA_LOCAL_FRAME *target=&state->stack[state->depth];nova_local_zero(target,sizeof(*target));nova_local_string(target->path,path,96u);target->selected=next.selected;state->file_index=UINT32_MAX;state->anchor=0;
        }else{
            result=nova_local_text(&state->fs,child.entry_index,state->columns,0,0,0,&next,&anchor);if(result!=NOVA_LOCAL_OK)return result;
            if(argument<frame->offset||argument-frame->offset>=6u)frame->offset=(argument/6u)*6u;
            frame->selected=argument;state->file_index=child.entry_index;state->anchor=anchor;
        }
    }else if(state->view.kind==NOVA_LOCAL_TEXT){
        uint32_t offset=action==NOVA_LOCAL_PAGE?argument:state->view.offset;
#if NOVA_NATIVE_R8
        result=nova_local_text(&state->fs,state->file_index,state->columns,offset,action==NOVA_LOCAL_REFRESH,state->anchor,&next,&anchor);
#else
        result=nova_local_text(&state->fs,state->file_index,state->columns,offset,0,0,&next,&anchor);
#endif
        if(result!=NOVA_LOCAL_OK)return result;
        state->anchor=anchor;
    }else{
        uint32_t offset=action==NOVA_LOCAL_PAGE?argument:frame->offset;
        uint32_t selected=action==NOVA_LOCAL_PAGE?argument:frame->selected;
        result=nova_local_directory(&state->fs,frame->path,offset,selected,&next);if(result!=NOVA_LOCAL_OK)return result;
        frame->offset=offset;frame->selected=next.selected;
    }
    nova_local_copy(&state->view,&next,sizeof(next));return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_local_files_set_columns(NOVA_LOCAL_FILES *state,uint32_t columns){
    if(columns<16u||columns>96u)return NOVA_LOCAL_BOUNDS;
    NOVA_LOCAL_RESULT valid=nova_local_valid(state);if(valid!=NOVA_LOCAL_OK)return valid;
    if(columns==state->columns)return NOVA_LOCAL_OK;
    if(state->view.kind==NOVA_LOCAL_TEXT){
        NOVA_LOCAL_VIEW next;uint32_t anchor=0;
        NOVA_LOCAL_RESULT result=nova_local_text(&state->fs,state->file_index,columns,0,1,state->anchor,&next,&anchor);
        if(result!=NOVA_LOCAL_OK)return result;
        nova_local_copy(&state->view,&next,sizeof(next));state->anchor=anchor;
    }
    state->columns=columns;return NOVA_LOCAL_OK;
}
#endif
