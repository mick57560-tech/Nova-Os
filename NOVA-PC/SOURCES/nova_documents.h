#ifndef NOVA_DOCUMENTS_H
#define NOVA_DOCUMENTS_H
#include "nova_wire.h"
#include "nova_text.h"
#include "nova_app.h"

/* DOC1, read-only native reader. Include after the kernel graphics and UART
 * primitives. Whole frames are staged in bounded BSS, never on the EFI stack.
 * No filenames, paths or document text are sent back to the host as paths. */
enum {DOC_ACT_NONE=0,DOC_ACT_BACK=1,DOC_ACT_PREV,DOC_ACT_NEXT,DOC_ACT_REFRESH,
      DOC_ACT_ZOOM,DOC_ACT_SORT,DOC_ACT_SEARCH,DOC_ACT_MARK,DOC_ACT_GOTO,
      DOC_ACT_CLEAR,DOC_ACT_RESUME,DOC_ACT_LEAVE,DOC_ACT_QUERY,
      DOC_ACT_FIND_NEXT,DOC_ACT_FIND_PREV,DOC_ACT_INFO,DOC_ACT_ROW=32,DOC_ACT_CRUMB=64};
enum {DOC_NAME_CAP=1024,DOC_ROW_CAP=320,DOC_CRUMBS=33,DOC_FRAME_LINES=512};
typedef struct {uint8_t bytes[DOC_NAME_CAP+1];uint16_t len,part;uint8_t done;} NOVA_DOC_NAME;
typedef struct {uint8_t bytes[DOC_ROW_CAP+1];uint16_t len,part;uint8_t done;} NOVA_DOC_TEXT;
typedef struct {char id[33],type[6],size[21],date[21];NOVA_DOC_NAME name;} NOVA_DOC_ENTRY;
typedef struct {char id[33];NOVA_DOC_NAME name;} NOVA_DOC_CRUMB;
typedef struct {uint32_t anchor,kind,level;NOVA_DOC_TEXT text;} NOVA_DOC_ROW;
typedef struct {
    uint32_t ready,kind,sid,rid,rev,catrev,total,offset,count,columns,anchor,flags,crumb_count;
    uint32_t item_used,row_used,crumb_used;
    char docid[33];
    NOVA_DOC_ENTRY entries[6];NOVA_DOC_CRUMB crumbs[DOC_CRUMBS];NOVA_DOC_ROW rows[6];
} NOVA_DOC_STATE;
static NOVA_DOC_STATE docs_state;
static struct {uint32_t before;NOVA_DOC_STATE state;uint32_t after;} docs_stage_store={0x91a2b3c4u,{0},0x91a2b3c4u};
#define docs_stage (docs_stage_store.state)
_Static_assert(sizeof(NOVA_DOC_STATE)<=65536u,"DOC1 stage must fit 64 KiB BSS");
static int docs_mode,docs_selected,docs_query_focus,docs_sort_mode,docs_info_mode;
static uint32_t docs_info_page;
static uint8_t docs_info_line_buffer[1025];
static uint8_t docs_query[97],docs_last_title[1025];
static size_t docs_query_len,docs_last_title_len;
static char docs_status[128];
static struct {char parent[33],selected[33];uint8_t query[97];uint16_t query_len;uint8_t sort;} docs_focus_history[DOC_CRUMBS];
static unsigned docs_focus_next;

static int docs_eq(const char *a,const char *b){size_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
static size_t docs_len(const char *s){size_t n=0;while(s[n])n++;return n;}
static void docs_zero(void *p,size_t n){uint8_t *b=(uint8_t *)p;for(size_t i=0;i<n;i++)b[i]=0;}
static void docs_copy(char *d,size_t cap,const char *s){size_t i=0;if(!cap)return;while(s[i]&&i+1<cap){d[i]=s[i];i++;}d[i]=0;}
static int docs_id(const char *s){if(docs_len(s)!=32)return 0;for(size_t i=0;i<32;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return 0;return 1;}
static int docs_size(const char *s){uint64_t v=0;size_t n=docs_len(s);if(!n||n>20||(s[0]=='0'&&n>1))return 0;for(size_t i=0;i<n;i++){if(s[i]<'0'||s[i]>'9')return 0;unsigned d=(unsigned)(s[i]-'0');if(v>(UINT64_MAX-d)/10u)return 0;v=v*10u+d;}return 1;}
static int docs_date(const char *s){
    if(docs_eq(s,"-"))return 1;if(docs_len(s)!=20)return 0;
    for(int i=0;i<20;i++){char want=i==4||i==7?'-':i==10?'T':i==13||i==16?':':i==19?'Z':0;if(want){if(s[i]!=want)return 0;}else if(s[i]<'0'||s[i]>'9')return 0;}return 1;
}
static int docs_columns(int mode){return mode==2?27:mode==1?36:54;}
static void docs_message(const char *message){docs_copy(docs_status,sizeof(docs_status),message);}
static inline void docs_reset(void){
    docs_zero(&docs_state,sizeof(docs_state));docs_zero(&docs_stage,sizeof(docs_stage));
    docs_zero(docs_focus_history,sizeof(docs_focus_history));docs_focus_next=0;
    docs_mode=docs_selected=docs_query_focus=docs_sort_mode=docs_info_mode=0;docs_info_page=0;docs_query_len=docs_last_title_len=0;
    docs_query[0]=docs_last_title[0]=0;docs_status[0]=0;
}
static int docs_stage_id_used(const char *id){
    for(uint32_t i=0;i<docs_stage.crumb_used;i++)if(docs_eq(id,docs_stage.crumbs[i].id))return 1;
    for(uint32_t i=0;i<docs_stage.item_used;i++)if(docs_eq(id,docs_stage.entries[i].id))return 1;return 0;
}
static int docs_header(char **p,int n,uint32_t rid){
    uint32_t value[12];
    if(n!=15||!docs_eq(p[0],"DOC1BEGIN")||!nova_wire_u32(p[1],&value[0])||!value[0]||
       !nova_wire_u32(p[2],&value[1])||value[1]!=rid||!nova_wire_u32(p[3],&value[2])||value[2]<=docs_state.rev)return 0;
    if(docs_state.ready&&value[0]!=docs_state.sid)return 0;
    if(!docs_eq(p[4],"DIR")&&!docs_eq(p[4],"TEXT"))return 0;
    for(int i=5;i<=13;i++)if(!nova_wire_u32(p[i],&value[i-2]))return 0;
    uint32_t kind=(uint32_t)docs_eq(p[4],"TEXT"),total=value[4],offset=value[5],count=value[6];
    if(!value[3]||total>(kind?32768u:4096u)||count>6u||offset>total||count>total-offset||offset%6u||
       count!=(total-offset<6u?total-offset:6u)||
       (total&&(!count||offset>=total))||(!total&&(count||offset||kind))||
       value[7]<10u||value[7]>80u||value[8]!=6u||value[9]>2000000u||value[10]>31u||
       !value[11]||value[11]>DOC_CRUMBS||(kind?!docs_id(p[14]):!docs_eq(p[14],"-")))return 0;
    docs_zero(&docs_stage,sizeof(docs_stage));
    docs_stage.sid=value[0];docs_stage.rid=rid;docs_stage.rev=value[2];docs_stage.kind=kind;docs_stage.catrev=value[3];
    docs_stage.total=total;docs_stage.offset=offset;docs_stage.count=count;docs_stage.columns=value[7];
    docs_stage.anchor=value[9];docs_stage.flags=value[10];docs_stage.crumb_count=value[11];docs_copy(docs_stage.docid,33,p[14]);return 1;
}
static int docs_append_utf8(uint8_t *bytes,size_t cap,uint16_t *length,uint16_t *part,uint8_t *done,char **p){
    uint32_t sequence,last;size_t hexlen=docs_len(p[6]),used=0;
    if(*done||!nova_wire_u32(p[4],&sequence)||sequence!=*part||!nova_wire_u32(p[5],&last)||last>1u||
       hexlen>192u||(!last&&hexlen!=192u)||(*length>cap)||
       !nova_wire_hex(p[6],hexlen,bytes+*length,cap-*length,&used))return 0;
    *length=(uint16_t)(*length+used);bytes[*length]=0;(*part)++;
    if(last){size_t columns=0;if(!nova_wire_utf8(bytes,*length,&columns))return 0;*done=1;}return 1;
}
static int docs_body(char **p,int n,uint32_t rid){
    uint32_t got=0;if(n<2||!nova_wire_u32(p[1],&got)||got!=rid)return 0;
    if(docs_eq(p[0],"DOC1CRUMB")){
        uint32_t level;if(n!=4||docs_stage.crumb_used>=docs_stage.crumb_count||!docs_id(p[2])||docs_stage_id_used(p[2])||
          !nova_wire_u32(p[3],&level)||level!=docs_stage.crumb_used)return 0;
        docs_copy(docs_stage.crumbs[docs_stage.crumb_used++].id,33,p[2]);return 1;
    }
    if(docs_eq(p[0],"DOC1ITEM")){
        uint32_t limit=docs_stage.kind?1u:docs_stage.count;
        if(n!=6||docs_stage.item_used>=limit||!docs_id(p[2])||docs_stage_id_used(p[2])||
           (!docs_eq(p[3],"DIR")&&!docs_eq(p[3],"TXT")&&!docs_eq(p[3],"DOCX")&&!docs_eq(p[3],"PDF")&&!docs_eq(p[3],"OTHER"))||
           !docs_size(p[4])||!docs_date(p[5])||(docs_stage.kind&&(docs_eq(p[3],"DIR")||!docs_eq(p[2],docs_stage.docid))))return 0;
        NOVA_DOC_ENTRY *e=&docs_stage.entries[docs_stage.item_used++];docs_copy(e->id,33,p[2]);docs_copy(e->type,6,p[3]);docs_copy(e->size,21,p[4]);docs_copy(e->date,21,p[5]);return 1;
    }
    if(docs_eq(p[0],"DOC1ROW")){
        uint32_t index,anchor,level;if(n!=6||!docs_stage.kind||docs_stage.row_used>=docs_stage.count||
          !nova_wire_u32(p[2],&index)||index!=docs_stage.offset+docs_stage.row_used||!nova_wire_u32(p[3],&anchor)||anchor>2000000u||
          !nova_wire_u32(p[5],&level)||level>32u||(!docs_eq(p[4],"PARA")&&!docs_eq(p[4],"HEAD")&&!docs_eq(p[4],"LIST")))return 0;
        if(docs_stage.row_used&&anchor<docs_stage.rows[docs_stage.row_used-1].anchor)return 0;
        NOVA_DOC_ROW *r=&docs_stage.rows[docs_stage.row_used++];r->anchor=anchor;r->level=level;r->kind=docs_eq(p[4],"HEAD")?1u:docs_eq(p[4],"LIST")?2u:0u;return 1;
    }
    if(docs_eq(p[0],"DOC1STR")){
        if(n!=7)return 0;
        if(docs_eq(p[2],"NAME")){
            NOVA_DOC_NAME *name=0;
            for(uint32_t i=0;i<docs_stage.crumb_used;i++)if(docs_eq(p[3],docs_stage.crumbs[i].id))name=&docs_stage.crumbs[i].name;
            for(uint32_t i=0;i<docs_stage.item_used;i++)if(docs_eq(p[3],docs_stage.entries[i].id))name=&docs_stage.entries[i].name;
            return name&&docs_append_utf8(name->bytes,DOC_NAME_CAP,&name->len,&name->part,&name->done,p);
        }
        if(docs_eq(p[2],"TEXT")){
            uint32_t index;if(!nova_wire_u32(p[3],&index)||index<docs_stage.offset||index-docs_stage.offset>=docs_stage.row_used)return 0;
            NOVA_DOC_TEXT *t=&docs_stage.rows[index-docs_stage.offset].text;
            return docs_append_utf8(t->bytes,DOC_ROW_CAP,&t->len,&t->part,&t->done,p);
        }
    }return 0;
}
static int docs_complete(void){
    if(docs_stage.crumb_used!=docs_stage.crumb_count||docs_stage.item_used!=(docs_stage.kind?1u:docs_stage.count)||
       docs_stage.row_used!=(docs_stage.kind?docs_stage.count:0u))return 0;
    for(uint32_t i=0;i<docs_stage.crumb_used;i++)if(!docs_stage.crumbs[i].name.done||!docs_stage.crumbs[i].name.len)return 0;
    for(uint32_t i=0;i<docs_stage.item_used;i++)if(!docs_stage.entries[i].name.done||!docs_stage.entries[i].name.len)return 0;
    for(uint32_t i=0;i<docs_stage.row_used;i++){size_t columns=0;NOVA_DOC_TEXT *t=&docs_stage.rows[i].text;if(!t->done||!nova_wire_utf8(t->bytes,t->len,&columns)||columns>docs_stage.columns)return 0;}
    docs_stage.ready=1;return 1;
}
static int docs_error_frame(char **p,int n,uint32_t rid){
    uint32_t sid,reply,revision;if(n!=5||!docs_eq(p[0],"DOC1ERROR")||!nova_wire_u32(p[1],&sid)||!sid||
       (docs_state.ready&&sid!=docs_state.sid)||!nova_wire_u32(p[2],&reply)||reply!=rid||
       !nova_wire_u32(p[3],&revision)||revision!=docs_state.rev)return 0;
    size_t len=docs_len(p[4]);if(!len||len>40)return 0;
    for(size_t i=0;i<len;i++)if(!((p[4][i]>='A'&&p[4][i]<='Z')||p[4][i]=='_'))return 0;
    docs_copy(docs_status,sizeof(docs_status),"ERREUR DOCUMENTS : ");size_t at=docs_len(docs_status);docs_copy(docs_status+at,sizeof(docs_status)-at,p[4]);return 1;
}
/* A malformed line drains only this bounded frame through END. A new SYNC
 * barrier then discards any late response before the single identical retry. */
static int docs_receive(uint32_t rid){
    char line[385],*parts[16];int bad=0;
    for(int guard=0;guard<DOC_FRAME_LINES;guard++){
        int result=serial_readline_exact(line,sizeof(line),80000000u);if(result<=0)return 0;
        int n=nova_wire_split(line,sizeof(line),parts,16);
        if(!guard){if(docs_error_frame(parts,n,rid))return 2;if(!docs_header(parts,n,rid))bad=1;continue;}
        if(n&&docs_eq(parts[0],"DOC1END")){
            uint32_t sid,reply,revision;
            if(bad||n!=4||!nova_wire_u32(parts[1],&sid)||sid!=docs_stage.sid||!nova_wire_u32(parts[2],&reply)||reply!=rid||
              !nova_wire_u32(parts[3],&revision)||revision!=docs_stage.rev||!docs_complete())return 0;
            return 1;
        }
        if(!bad&&!docs_body(parts,n,rid))bad=1;
    }return 0;
}
static void docs_remember_focus(void){
    if(!docs_state.ready||docs_state.kind||!docs_state.count||docs_selected<0||(uint32_t)docs_selected>=docs_state.count)return;
    const char *parent=docs_state.crumbs[docs_state.crumb_count-1].id;unsigned index=DOC_CRUMBS;
    for(unsigned i=0;i<DOC_CRUMBS;i++)if(docs_eq(docs_focus_history[i].parent,parent)){index=i;break;}
    if(index==DOC_CRUMBS){index=docs_focus_next++%DOC_CRUMBS;docs_copy(docs_focus_history[index].parent,33,parent);}
    docs_copy(docs_focus_history[index].selected,33,docs_state.entries[docs_selected].id);
    docs_focus_history[index].query_len=(uint16_t)docs_query_len;
    docs_focus_history[index].sort=(uint8_t)docs_sort_mode;
    for(size_t i=0;i<=docs_query_len;i++)docs_focus_history[index].query[i]=docs_query[i];
}
static void docs_commit(const char *op){
    char focus[33]={0};
    int new_query=docs_stage.kind?(!docs_state.kind||!docs_eq(docs_state.docid,docs_stage.docid)):
        (!docs_state.ready||docs_state.kind||!docs_eq(docs_state.crumbs[docs_state.crumb_count-1].id,docs_stage.crumbs[docs_stage.crumb_count-1].id));
    int fresh_directory=!docs_stage.kind&&(docs_eq(op,"ROOT")||docs_eq(op,"OPEN"));
    if(fresh_directory)new_query=1;
    if(new_query){docs_query_len=0;docs_query[0]=0;if(!docs_stage.kind)docs_sort_mode=0;}
    if(!docs_stage.kind){
        if(docs_state.kind)docs_copy(focus,33,docs_state.docid);
        for(unsigned i=0;i<DOC_CRUMBS;i++)if(docs_eq(docs_focus_history[i].parent,docs_stage.crumbs[docs_stage.crumb_count-1].id)){
            if(!focus[0])docs_copy(focus,33,docs_focus_history[i].selected);
            if(new_query&&!fresh_directory){docs_query_len=docs_focus_history[i].query_len;docs_sort_mode=docs_focus_history[i].sort;for(size_t j=0;j<=docs_query_len;j++)docs_query[j]=docs_focus_history[i].query[j];}break;
        }
    }
    docs_state=docs_stage;docs_selected=0;docs_info_mode=0;docs_info_page=0;
    if(!docs_state.kind)for(uint32_t i=0;i<docs_state.count;i++)if(docs_eq(docs_state.entries[i].id,focus)){docs_selected=(int)i;break;}
    if(docs_state.kind){docs_last_title_len=docs_state.entries[0].name.len;for(size_t i=0;i<=docs_last_title_len;i++)docs_last_title[i]=docs_state.entries[0].name.bytes[i];}
    docs_mode=docs_state.columns<=27u?2:docs_state.columns<=36u?1:0;
    docs_message((docs_state.flags&8u)?"CONFIGURATION LAB INDISPONIBLE - position conservee en session.":"");
}
static int docs_cat(char *dest,size_t cap,size_t *at,const char *s){for(size_t i=0;s[i];i++){if(*at+1>=cap)return 0;dest[(*at)++]=s[i];}dest[*at]=0;return 1;}
static int docs_num(char *dest,size_t cap,size_t *at,uint32_t n){char b[11];int pos=0;append_uint(b,&pos,n);b[pos]=0;return docs_cat(dest,cap,at,b);}
static int docs_request(const char *op,const char *args){
    char command[385],ack[96];size_t at=0;
    if(!bridge_sync()){docs_message("PONT DOCUMENTS INDISPONIBLE - REESSAYEZ ACTUALISER.");return 0;}
    uint32_t rid=bridge_sync_nonce;
    if(!docs_cat(command,sizeof(command),&at,"DOC1|")||!docs_num(command,sizeof(command),&at,docs_state.ready?docs_state.sid:0)||
       !docs_cat(command,sizeof(command),&at,"|")||!docs_num(command,sizeof(command),&at,rid)||!docs_cat(command,sizeof(command),&at,"|")||
       !docs_num(command,sizeof(command),&at,docs_state.rev)||!docs_cat(command,sizeof(command),&at,"|")||!docs_cat(command,sizeof(command),&at,op)||
       (args&&(!docs_cat(command,sizeof(command),&at,"|")||!docs_cat(command,sizeof(command),&at,args))))return 0;
    for(int attempt=0;attempt<2;attempt++){
        if(attempt&&!bridge_sync())break;
#ifdef NOVA_TRANSPORT_DEADLINE
        nova_transport_begin(15000u);
#endif
        serial_send(command);int result=docs_receive(rid);
        if(result==2)return 0;
        if(result==1){
            docs_commit(op);at=0;docs_cat(ack,sizeof(ack),&at,"DOC1_ACK|");docs_num(ack,sizeof(ack),&at,docs_state.sid);
            docs_cat(ack,sizeof(ack),&at,"|");docs_num(ack,sizeof(ack),&at,rid);docs_cat(ack,sizeof(ack),&at,"|");docs_num(ack,sizeof(ack),&at,docs_state.rev);serial_send(ack);return 1;
        }
    }
    docs_message("REPONSE DOCUMENTS INVALIDE OU INCOMPLETE - REESSAYEZ ACTUALISER.");return 0;
}
static void docs_set_mode(int mode){
    if(mode<0||mode>2)return;
    if(!docs_state.ready){docs_mode=mode;return;}
    if(docs_state.columns==(uint32_t)docs_columns(mode)){docs_mode=mode;return;}
    char columns[12];int p=0;append_uint(columns,&p,(uint32_t)docs_columns(mode));columns[p]=0;docs_request("WIDTH",columns);
}
static int docs_get_mode(void){return docs_mode;}
static void docs_start(int displaymode){
    if(!docs_state.ready)docs_request("ROOT",0);
    if(docs_state.ready)docs_set_mode(displaymode);
}
static void docs_open_id(const char *id32){
    if(!docs_id(id32)){docs_message("IDENTIFIANT DOCUMENT INVALIDE.");return;}
    if(!docs_state.ready)docs_start(docs_mode);
    if(docs_state.ready){docs_remember_focus();docs_request("OPEN",id32);}
}
static int docs_has_document(void){return docs_state.ready&&docs_state.kind;}
static int docs_resume_available(void){return docs_state.ready&&(docs_has_document()||(docs_state.flags&4u));}
static const uint8_t *docs_title_u8(size_t *length){if(length)*length=docs_last_title_len;return docs_last_title;}
static void docs_resume(void){if(!docs_state.ready)docs_start(docs_mode);if(docs_state.ready)docs_request("RESUME",0);}

static NOVA_DOC_ENTRY *docs_info_entry(void){return &docs_state.entries[docs_state.kind?0:docs_selected];}
/* Complete names are inspectable in six native, paged rows. Combining marks
 * stay with their base cell across lines, including at the edge of a page. */
static uint32_t docs_info_lines(void){
    NOVA_DOC_NAME *name=&docs_info_entry()->name;size_t at=0;uint32_t lines=1,cells=0,columns=docs_state.columns?docs_state.columns:54u;
    while(at<name->len){uint32_t cp;size_t used;if(!nova_utf8_next(name->bytes+at,name->len-at,&cp,&used))break;
        int combining=nova_combining_mark(cp)&&cells;if(!combining&&cells==columns){lines++;cells=0;}if(!combining)cells++;at+=used;
    }return lines;
}
static uint32_t docs_info_pages(void){return (docs_info_lines()+5u)/6u;}
static const uint8_t *docs_info_line(int row,size_t *length){
    NOVA_DOC_NAME *name=&docs_info_entry()->name;size_t at=0,start=0;uint32_t line=0,cells=0,columns=docs_state.columns?docs_state.columns:54u;
    uint32_t wanted=docs_info_page*6u+(uint32_t)row;*length=0;docs_info_line_buffer[0]=0;
    if(row<0||row>=6)return docs_info_line_buffer;
    while(at<name->len){uint32_t cp;size_t used;if(!nova_utf8_next(name->bytes+at,name->len-at,&cp,&used))return docs_info_line_buffer;
        int combining=nova_combining_mark(cp)&&cells;
        if(!combining&&cells==columns){if(line==wanted)break;line++;cells=0;start=at;}
        if(!combining)cells++;at+=used;
    }
    if(line==wanted){*length=at-start;for(size_t i=0;i<*length;i++)docs_info_line_buffer[i]=name->bytes[start+i];docs_info_line_buffer[*length]=0;}
    return docs_info_line_buffer;
}
static int docs_enabled(int action){
    if(docs_info_mode){if(action==DOC_ACT_PREV)return docs_info_page>0;if(action==DOC_ACT_NEXT)return docs_info_page+1u<docs_info_pages();return action==DOC_ACT_LEAVE||action==DOC_ACT_INFO||action==DOC_ACT_BACK;}
    if(action==DOC_ACT_LEAVE||action==DOC_ACT_REFRESH||action==DOC_ACT_QUERY)return 1;
    if(!docs_state.ready)return 0;
    if(action==DOC_ACT_BACK)return !!(docs_state.flags&1u);
    if(action==DOC_ACT_PREV)return docs_state.offset>0;
    if(action==DOC_ACT_NEXT)return docs_state.offset+docs_state.count<docs_state.total;
    if(action==DOC_ACT_SORT)return !docs_state.kind;
    if(action==DOC_ACT_MARK||action==DOC_ACT_CLEAR||action==DOC_ACT_GOTO||action==DOC_ACT_FIND_NEXT||action==DOC_ACT_FIND_PREV)
        return docs_state.kind&&((action!=DOC_ACT_GOTO&&action!=DOC_ACT_CLEAR)||(docs_state.flags&2u));
    if(action==DOC_ACT_RESUME)return !!(docs_state.flags&4u);
    if(action==DOC_ACT_INFO)return docs_state.kind||docs_state.count;
    if(action>=DOC_ACT_ROW&&action<DOC_ACT_ROW+6)return !docs_state.kind&&(uint32_t)(action-DOC_ACT_ROW)<docs_state.count;
    if(action>=DOC_ACT_CRUMB&&action<DOC_ACT_CRUMB+DOC_CRUMBS)return (uint32_t)(action-DOC_ACT_CRUMB)<docs_state.crumb_count;
    return action==DOC_ACT_ZOOM||action==DOC_ACT_SEARCH;
}
static NOVA_UI_RECT docs_rect(const NOVA_FRAMEBUFFER *f,int action){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);NOVA_UI_RECT r={0,0,0,0};
    static const int toolbar[8]={DOC_ACT_BACK,DOC_ACT_REFRESH,DOC_ACT_ZOOM,DOC_ACT_SORT,DOC_ACT_MARK,DOC_ACT_GOTO,DOC_ACT_CLEAR,DOC_ACT_RESUME};
    for(int i=0;i<8;i++)if(action==toolbar[i]){int cell=(w-24)/8;r.x=x+12+i*cell;r.y=y+50;r.w=cell-3;r.h=22;return r;}
    if(action==DOC_ACT_QUERY){r.x=x+12;r.y=y+98;r.w=w-106;r.h=22;return r;}
    if(action==DOC_ACT_SEARCH){r.x=x+w-88;r.y=y+98;r.w=76;r.h=22;return r;}
    if(action==DOC_ACT_INFO){r.x=x+w-144;r.y=y+122;r.w=132;r.h=16;return r;}
    if(action==DOC_ACT_PREV||action==DOC_ACT_NEXT){r.x=x+12+(action==DOC_ACT_NEXT?76:0);r.y=y+h-42;r.w=70;r.h=28;return r;}
    if(action==DOC_ACT_LEAVE){r.w=176;r.h=32;r.x=x+w-r.w-12;r.y=y+h-46;return r;}
    if(action>=DOC_ACT_ROW&&action<DOC_ACT_ROW+6){int rh=(h-210)/6;r.x=x+12;r.y=y+140+(action-DOC_ACT_ROW)*rh;r.w=w-24;r.h=rh-2;return r;}
    if(action>=DOC_ACT_CRUMB&&action<DOC_ACT_CRUMB+DOC_CRUMBS){
        int index=action-DOC_ACT_CRUMB,count=(int)docs_state.crumb_count,slot=index,shown=count;
        if(count>4){shown=4;if(index==0)slot=0;else if(index>=count-3)slot=index-count+4;else return r;}
        if(index>=count||!shown)return r;int cell=(w-24)/shown;r.x=x+12+slot*cell;r.y=y+76;r.w=cell-4;r.h=18;return r;
    }return r;
}
static int docs_mouse_action(const NOVA_FRAMEBUFFER *f,int x,int y){
    if(nova_app_close_hit(f,x,y))return DOC_ACT_LEAVE;
    static const int controls[]={DOC_ACT_LEAVE,DOC_ACT_BACK,DOC_ACT_REFRESH,DOC_ACT_ZOOM,DOC_ACT_SORT,DOC_ACT_MARK,DOC_ACT_GOTO,DOC_ACT_CLEAR,DOC_ACT_RESUME,DOC_ACT_QUERY,DOC_ACT_SEARCH,DOC_ACT_PREV,DOC_ACT_NEXT,DOC_ACT_INFO};
    for(size_t i=0;i<sizeof(controls)/sizeof(controls[0]);i++)if(docs_enabled(controls[i])&&nova_ui_contains(docs_rect(f,controls[i]),x,y))return controls[i];
    for(int i=0;i<DOC_CRUMBS;i++)if(docs_enabled(DOC_ACT_CRUMB+i)&&nova_ui_contains(docs_rect(f,DOC_ACT_CRUMB+i),x,y))return DOC_ACT_CRUMB+i;
    for(int i=0;i<6;i++)if(docs_enabled(DOC_ACT_ROW+i)&&nova_ui_contains(docs_rect(f,DOC_ACT_ROW+i),x,y))return DOC_ACT_ROW+i;return 0;
}
static void docs_hex_query(char *out){static const char hex[]="0123456789ABCDEF";for(size_t i=0;i<docs_query_len;i++){out[i*2]=hex[docs_query[i]>>4];out[i*2+1]=hex[docs_query[i]&15u];}out[docs_query_len*2]=0;}
static int docs_perform_action(int action){
    if(action==DOC_ACT_LEAVE){docs_query_focus=docs_info_mode=0;return 1;}
    if(!docs_enabled(action))return 0;
    if(action==DOC_ACT_INFO){docs_info_mode=!docs_info_mode;docs_info_page=0;docs_query_focus=0;return 0;}
    if(docs_info_mode){if(action==DOC_ACT_BACK)docs_info_mode=0;else if(action==DOC_ACT_PREV)docs_info_page--;else if(action==DOC_ACT_NEXT)docs_info_page++;return 0;}
    if(action==DOC_ACT_QUERY){docs_query_focus=1;return 0;}
    if(action==DOC_ACT_REFRESH){if(docs_state.ready)docs_request("REFRESH",0);else docs_start(docs_mode);}
    else if(action==DOC_ACT_BACK){docs_remember_focus();docs_request("BACK",0);}
    else if(action==DOC_ACT_ZOOM)docs_set_mode((docs_mode+1)%3);
    else if(action==DOC_ACT_RESUME)docs_resume();
    else if(action==DOC_ACT_MARK)docs_request("BOOKMARK","SET");
    else if(action==DOC_ACT_GOTO)docs_request("BOOKMARK","GOTO");
    else if(action==DOC_ACT_CLEAR)docs_request("BOOKMARK","CLEAR");
    else if(action==DOC_ACT_SORT){static const char *const kinds[]={"name|0","type|0","size|0","date|0","name|1","type|1","size|1","date|1"};int next=(docs_sort_mode+1)%8;if(docs_request("SORT",kinds[next]))docs_sort_mode=next;}
    else if(action==DOC_ACT_PREV||action==DOC_ACT_NEXT){char page[12];int p=0;uint32_t n=docs_state.offset/6u+(action==DOC_ACT_NEXT?1u:(uint32_t)-1);append_uint(page,&p,n);page[p]=0;docs_request("PAGE",page);}
    else if(action==DOC_ACT_SEARCH||action==DOC_ACT_FIND_NEXT||action==DOC_ACT_FIND_PREV){
        char argument[208];docs_hex_query(argument);size_t at=docs_len(argument);
        if(docs_state.kind)docs_cat(argument,sizeof(argument),&at,action==DOC_ACT_FIND_NEXT?"|NEXT":action==DOC_ACT_FIND_PREV?"|PREV":"|START");
        if(docs_request(docs_state.kind?"FIND":"QUERY",argument))docs_query_focus=0;
    }
    else if(action>=DOC_ACT_ROW&&action<DOC_ACT_ROW+6){docs_selected=action-DOC_ACT_ROW;docs_open_id(docs_state.entries[docs_selected].id);}
    else if(action>=DOC_ACT_CRUMB&&action<DOC_ACT_CRUMB+DOC_CRUMBS){docs_remember_focus();docs_request("JUMP",docs_state.crumbs[action-DOC_ACT_CRUMB].id);}
    return 0;
}
static int docs_key_action(int action,char input,int backspace,int tab){
    if(docs_info_mode){if(input=='q'||input=='Q')return DOC_ACT_LEAVE;if(input=='i'||input=='I'||input=='u'||input=='U')return DOC_ACT_INFO;if(action==3)return DOC_ACT_PREV;if(action==4)return DOC_ACT_NEXT;return 0;}
    if(tab){docs_query_focus=!docs_query_focus;return 0;}
    if(docs_query_focus){
        if(backspace){if(docs_query_len){do{docs_query_len--;}while(docs_query_len&&(docs_query[docs_query_len]&0xc0u)==0x80u);docs_query[docs_query_len]=0;}return 0;}
        if(action==5)return DOC_ACT_SEARCH;
        unsigned char typed=(unsigned char)input;
        if(typed>=32u&&typed<=126u&&docs_query_len<96u){docs_query[docs_query_len++]=typed;docs_query[docs_query_len]=0;}
        else if(typed>=160u&&docs_query_len<=94u){docs_query[docs_query_len++]=(uint8_t)(0xc0u|(typed>>6));docs_query[docs_query_len++]=(uint8_t)(0x80u|(typed&63u));docs_query[docs_query_len]=0;}
        return 0;
    }
    if(input=='q'||input=='Q')return DOC_ACT_LEAVE;
    if(input=='i'||input=='I')return DOC_ACT_INFO;
    if(input=='r'||input=='R')return DOC_ACT_REFRESH;
    if(input=='s'||input=='S')return DOC_ACT_SORT;
    if(input=='v'||input=='V')return DOC_ACT_RESUME;
    if(input=='u'||input=='U')return DOC_ACT_BACK;
    if(input=='f'||input=='F')return DOC_ACT_QUERY;
    if(input=='b'||input=='B')return DOC_ACT_MARK;
    if(input=='g'||input=='G')return DOC_ACT_GOTO;
    if(input=='x'||input=='X')return DOC_ACT_CLEAR;
    if(input=='+'||input=='=')return DOC_ACT_ZOOM;
    if(docs_state.kind&&(input=='n'||input=='N'))return DOC_ACT_FIND_NEXT;
    if(docs_state.kind&&(input=='p'||input=='P'))return DOC_ACT_FIND_PREV;
    if(action==3)return DOC_ACT_PREV;if(action==4)return DOC_ACT_NEXT;
    if(!docs_state.kind&&docs_state.count){if(action==1&&docs_selected>0)docs_selected--;if(action==2&&(uint32_t)(docs_selected+1)<docs_state.count)docs_selected++;if(action==5)return DOC_ACT_ROW+docs_selected;}
    return 0;
}

static void docs_button(const NOVA_FRAMEBUFFER *f,int action,const char *label){
    NOVA_UI_RECT r=docs_rect(f,action);int enabled=docs_enabled(action);if(!r.w)return;
    fill(f,r.x,r.y,r.w,r.h,enabled?0x173e54:0x142536);border(f,r.x,r.y,r.w,r.h,enabled?0x4ccbc9:0x344455,1);
    fit_text(f,r.x+5,r.y+(r.h-7)/2,r.w-10,label,1,enabled?0xeafaff:0x8096a7);
}
static void docs_draw(const NOVA_FRAMEBUFFER *f,int displaymode,int origin){
    nova_app_chrome(f,"DOCUMENTS",displaymode,origin);int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    docs_button(f,DOC_ACT_BACK,"DOSSIER U");docs_button(f,DOC_ACT_REFRESH,"ACTUAL.R");
    docs_button(f,DOC_ACT_ZOOM,docs_mode==2?"TAILLE XL":docs_mode==1?"GRAND":"NORMAL");
    static const char *const sorts[]={"NOM A-Z","TYPE A-Z","TAILLE +","DATE +","NOM Z-A","TYPE Z-A","TAILLE -","DATE -"};docs_button(f,DOC_ACT_SORT,sorts[docs_sort_mode]);
    docs_button(f,DOC_ACT_MARK,(docs_state.flags&16u)?"MARQUER*":"MARQUER B");docs_button(f,DOC_ACT_GOTO,"AU REP.G");docs_button(f,DOC_ACT_CLEAR,"EFFAC.X");docs_button(f,DOC_ACT_RESUME,"REPRISE V");
    for(uint32_t i=0;i<docs_state.crumb_count;i++){
        NOVA_UI_RECT r=docs_rect(f,DOC_ACT_CRUMB+(int)i);if(!r.w)continue;fill(f,r.x,r.y,r.w,r.h,0x122c43);
        nova_text_u8(f,r.x+4,r.y+3,r.w-16,docs_state.crumbs[i].name.bytes,docs_state.crumbs[i].name.len,1,0x9deee6);
        text(f,r.x+r.w-9,r.y+5,">",1,0x9deee6);
    }
    NOVA_UI_RECT query=docs_rect(f,DOC_ACT_QUERY);fill(f,query.x,query.y,query.w,query.h,0x08172a);border(f,query.x,query.y,query.w,query.h,docs_query_focus?0xffcf7a:0x426980,1);
    if(docs_query_len)nova_text_u8(f,query.x+6,query.y+5,query.w-12,docs_query,docs_query_len,1,0xf1fbff);
    else fit_text(f,query.x+6,query.y+7,query.w-12,docs_state.kind?"CHERCHER DANS LE TEXTE (TAB)":"RECHERCHER UN NOM (TAB)",1,0x819bb2);
    docs_button(f,DOC_ACT_SEARCH,"CHERCHER");
    if(docs_state.kind){
        NOVA_DOC_ENTRY *e=&docs_state.entries[0];int reserve=docs_eq(e->type,"PDF")?292:200;
        nova_text_u8(f,x+14,y+124,w-reserve-28,e->name.bytes,e->name.len,1,0xe8f7ff);
        fit_text(f,x+w-reserve,y+126,reserve-150,docs_eq(e->type,"PDF")?"PDF - TEXTE RECOMPOSE":e->type,1,0x94d5e7);
        int scale=docs_mode+1;
        for(uint32_t i=0;i<docs_state.count;i++){
            NOVA_UI_RECT r=docs_rect(f,DOC_ACT_ROW+(int)i);NOVA_DOC_ROW *row=&docs_state.rows[i];
            uint32_t color=row->kind==1?0x8ffff1:row->kind==2?0xffdcaa:0xecf3ff;
            if(row->kind==1)fill(f,r.x,r.y,r.w,r.h,0x123549);
            /* The pure parser keeps a canonical '- ' marker for positions.
             * Draw that structural marker as a real native bullet; all source
             * UTF8 after it and every canonical anchor remain unchanged. */
            if(row->kind==2&&row->text.len>=2&&row->text.bytes[0]=='-'&&row->text.bytes[1]==' '){
                static const uint8_t bullet[]={0xe2u,0x80u,0xa2u};
                nova_text_u8(f,r.x+6,r.y+1,6*scale,bullet,sizeof(bullet),scale,color);
                nova_text_u8(f,r.x+6+12*scale,r.y+1,r.w-12-12*scale,row->text.bytes+2,row->text.len-2,scale,color);
            }else nova_text_u8(f,r.x+6,r.y+1,r.w-12,row->text.bytes,row->text.len,scale,color);
        }
    }else{
        fit_text(f,x+14,y+126,w-180,"NOM / TYPE / TAILLE / DATE UTC",1,0x94d5e7);
        for(uint32_t i=0;i<docs_state.count;i++){
            NOVA_UI_RECT r=docs_rect(f,DOC_ACT_ROW+(int)i);NOVA_DOC_ENTRY *e=&docs_state.entries[i];int selected=(int)i==docs_selected;
            fill(f,r.x,r.y,r.w,r.h,selected?0x16445a:0x10293e);if(selected)border(f,r.x,r.y,r.w,r.h,0xffcf7a,1);
            /* Icon and name share the exact same row action rectangle. */
            fill(f,r.x+6,r.y+5,19,r.h-10,docs_eq(e->type,"DIR")?0xc39d4c:0x6aaacb);text(f,r.x+12,r.y+9,docs_eq(e->type,"DIR")?">":"D",1,0x102436);
            nova_text_u8(f,r.x+34,r.y+3,r.w-42,e->name.bytes,e->name.len,1,0xf0f9ff);
            char meta[96];size_t at=0;docs_cat(meta,sizeof(meta),&at,e->type);docs_cat(meta,sizeof(meta),&at,"  ");docs_cat(meta,sizeof(meta),&at,e->size);docs_cat(meta,sizeof(meta),&at," octets  ");docs_cat(meta,sizeof(meta),&at,e->date);
            fit_text(f,r.x+34,r.y+17,r.w-42,meta,1,0xa7c9dc);
        }
    }
    if(docs_info_mode){
        NOVA_DOC_ENTRY *e=docs_info_entry();fill(f,x+10,y+76,w-20,h-144,0x10293e);
        text(f,x+18,y+82,"NOM COMPLET - INFORMATIONS DU CATALOGUE",1,0x8ffff1);
        char meta[96];size_t m=0;docs_cat(meta,sizeof(meta),&m,e->type);docs_cat(meta,sizeof(meta),&m,"  ");docs_cat(meta,sizeof(meta),&m,e->size);docs_cat(meta,sizeof(meta),&m," octets  ");docs_cat(meta,sizeof(meta),&m,e->date);fit_text(f,x+18,y+106,w-36,meta,1,0xa7c9dc);
        for(int i=0;i<6;i++){NOVA_UI_RECT r=docs_rect(f,DOC_ACT_ROW+i);size_t length;const uint8_t *line=docs_info_line(i,&length);nova_text_u8(f,r.x+6,r.y+1,r.w-12,line,length,docs_mode+1,0xf0f9ff);}
    }
    docs_button(f,DOC_ACT_INFO,docs_info_mode?"FERMER INFOS (I)":"NOM COMPLET (I)");
    fit_text(f,x+14,y+h-66,w-28,docs_info_mode?"NOM INTEGRAL / I FERMER / FLECHES CHANGER DE PAGE":docs_status[0]?docs_status:(docs_state.flags&16u)?"* REPERES DE CETTE SESSION | TAB RECHERCHE | Q QUITTER":"REPERES LAB | TAB RECHERCHE | N/P OCCURRENCE | Q QUITTER",1,docs_status[0]?0xffcf7a:0x9bbbd0);
    docs_button(f,DOC_ACT_PREV,"< PREC.");docs_button(f,DOC_ACT_NEXT,"SUIV. >");docs_button(f,DOC_ACT_LEAVE,"QUITTER DOCUMENTS (Q)");
    char counter[64];size_t at=0;docs_cat(counter,sizeof(counter),&at,docs_info_mode?"NOM ":"PAGE ");docs_num(counter,sizeof(counter),&at,docs_info_mode?docs_info_page+1u:docs_state.total?docs_state.offset/6u+1u:0);
    docs_cat(counter,sizeof(counter),&at," / ");docs_num(counter,sizeof(counter),&at,docs_info_mode?docs_info_pages():(docs_state.total+5u)/6u);
    fit_text(f,x+170,y+h-32,w-370,counter,1,0xd5effa);
}
#endif
