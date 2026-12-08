#ifndef NOVA_CONFIG_H
#define NOVA_CONFIG_H
#include "nova_wire.h"

/* Native preferences client. Only the host's explicit LAB store persists. */
enum {CFG_FIELD_SIZE=0,CFG_FIELD_MOTION=1,CFG_FIELD_CONTRAST=2};
enum {
    CFG_STATUS_UNAVAILABLE=0,CFG_STATUS_OK,CFG_STATUS_EMPTY,CFG_STATUS_RECOVERED,
    CFG_STATUS_INPUT,CFG_STATUS_RID,CFG_STATUS_RID_OLD,CFG_STATUS_CORRUPT,
    CFG_STATUS_UNSUPPORTED,CFG_STATUS_UNSAFE,CFG_STATUS_ACCESS,CFG_STATUS_BUSY,
    CFG_STATUS_LAB_NOT_OWNED,CFG_STATUS_WRITE_FAILED,CFG_STATUS_VALIDATION,
    CFG_STATUS_RECOVERY_CONFLICT,CFG_STATUS_STORE_ERROR,CFG_STATUS_MALFORMED,
    CFG_STATUS_TIMEOUT,CFG_STATUS_EXHAUSTED
};
typedef struct {uint32_t revision;int size,motion,contrast,status;} NOVA_CFG_STATE;
static NOVA_CFG_STATE cfg_state={0,1,0,0,CFG_STATUS_UNAVAILABLE};
static uint32_t cfg_request_id,cfg_pending_rid;
static int cfg_pending;
static char cfg_pending_operation[40],cfg_pending_command[80];

static int cfg_equal(const char *a,const char *b){size_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];}
static inline int cfg_text_size(void){return cfg_state.size;}
static inline int cfg_motion(void){return cfg_state.motion;}
static inline int cfg_contrast(void){return cfg_state.contrast;}
static inline int cfg_status(void){return cfg_state.status;}
static inline const char *cfg_status_text(void){
    static const char *const names[]={"UNAVAILABLE","OK","EMPTY","RECOVERED","INPUT","RID","RID_OLD","CORRUPT",
        "UNSUPPORTED","UNSAFE","ACCESS","BUSY","LAB_NOT_OWNED","WRITE_FAILED","VALIDATION","RECOVERY_CONFLICT",
        "STORE_ERROR","MALFORMED","TIMEOUT","EXHAUSTED"};
    return cfg_state.status>=0&&cfg_state.status<(int)(sizeof(names)/sizeof(names[0]))?names[cfg_state.status]:"STORE_ERROR";
}
static inline void cfg_reset(void){
    cfg_state.revision=0;cfg_state.size=1;cfg_state.motion=0;cfg_state.contrast=0;cfg_state.status=CFG_STATUS_UNAVAILABLE;
    cfg_request_id=cfg_pending_rid=0;cfg_pending=0;cfg_pending_operation[0]=cfg_pending_command[0]=0;
}
static int cfg_error_code(const char *code){
    if(cfg_equal(code,"UNAVAILABLE"))return CFG_STATUS_UNAVAILABLE;
    if(cfg_equal(code,"INPUT"))return CFG_STATUS_INPUT;
    if(cfg_equal(code,"RID"))return CFG_STATUS_RID;
    if(cfg_equal(code,"RID_OLD"))return CFG_STATUS_RID_OLD;
    if(cfg_equal(code,"CORRUPT"))return CFG_STATUS_CORRUPT;
    if(cfg_equal(code,"UNSUPPORTED"))return CFG_STATUS_UNSUPPORTED;
    if(cfg_equal(code,"UNSAFE"))return CFG_STATUS_UNSAFE;
    if(cfg_equal(code,"ACCESS"))return CFG_STATUS_ACCESS;
    if(cfg_equal(code,"BUSY"))return CFG_STATUS_BUSY;
    if(cfg_equal(code,"LAB_NOT_OWNED"))return CFG_STATUS_LAB_NOT_OWNED;
    if(cfg_equal(code,"WRITE_FAILED"))return CFG_STATUS_WRITE_FAILED;
    if(cfg_equal(code,"VALIDATION"))return CFG_STATUS_VALIDATION;
    if(cfg_equal(code,"RECOVERY_CONFLICT"))return CFG_STATUS_RECOVERY_CONFLICT;
    if(cfg_equal(code,"STORE_ERROR"))return CFG_STATUS_STORE_ERROR;
    return -1;
}

/* Two transport attempts per call. An unconfirmed command remains pending:
 * an identical user retry uses its original RID and cached host result.
 * A different operation gets a fresh identity, allowing GET to reconcile. */
static int cfg_request(const char *operation){
    if(!cfg_pending||!cfg_equal(cfg_pending_operation,operation)){
        if(cfg_request_id==UINT32_MAX){cfg_state.status=CFG_STATUS_EXHAUSTED;return 0;}
        cfg_pending_rid=++cfg_request_id;copy_text(cfg_pending_operation,sizeof(cfg_pending_operation),operation);
        int p=5;copy_text(cfg_pending_command,sizeof(cfg_pending_command),"CFG1|");append_uint(cfg_pending_command,&p,cfg_pending_rid);
        cfg_pending_command[p++]='|';copy_text(cfg_pending_command+p,(int)sizeof(cfg_pending_command)-p,operation);cfg_pending=1;
    }
    int failure=CFG_STATUS_UNAVAILABLE;
    for(unsigned attempt=0;attempt<2;attempt++){
        if(!bridge_sync()){failure=CFG_STATUS_UNAVAILABLE;continue;}
#if defined(NOVA_TRANSPORT_DEADLINE)
        nova_transport_begin(5000u);
#endif
        serial_send(cfg_pending_command);
        char line[128],*parts[8];int received=serial_readline_exact(line,sizeof(line),50000000u);
        if(received<=0){failure=received<0?CFG_STATUS_MALFORMED:CFG_STATUS_TIMEOUT;continue;}
        int count=nova_wire_split(line,sizeof(line),parts,8);uint32_t rid;
        if(count<2||!nova_wire_u32(parts[1],&rid)||rid!=cfg_pending_rid){failure=CFG_STATUS_MALFORMED;continue;}
        if(count==3&&cfg_equal(parts[0],"CFG1ERROR")){
            int code=cfg_error_code(parts[2]);if(code<0){failure=CFG_STATUS_MALFORMED;continue;}
            cfg_pending=0;cfg_state.status=code;return 0;
        }
        uint32_t version,revision,size,motion,contrast;
        if(count!=8||!cfg_equal(parts[0],"CFG1STATE")||!nova_wire_u32(parts[2],&version)||version!=1||
           !nova_wire_u32(parts[3],&revision)||revision>2147483647u||!nova_wire_u32(parts[4],&size)||size>2||
           !nova_wire_u32(parts[5],&motion)||motion>1||!nova_wire_u32(parts[6],&contrast)||contrast>1){failure=CFG_STATUS_MALFORMED;continue;}
        int status=cfg_equal(parts[7],"OK")?CFG_STATUS_OK:(cfg_equal(parts[7],"EMPTY")?CFG_STATUS_EMPTY:(cfg_equal(parts[7],"RECOVERED")?CFG_STATUS_RECOVERED:-1));
        if(status<0||(status==CFG_STATUS_EMPTY&&(revision||size!=1||motion||contrast))){failure=CFG_STATUS_MALFORMED;continue;}
        received=serial_readline_exact(line,sizeof(line),50000000u);
        if(received<=0){failure=received<0?CFG_STATUS_MALFORMED:CFG_STATUS_TIMEOUT;continue;}
        count=nova_wire_split(line,sizeof(line),parts,8);
        if(count!=2||!cfg_equal(parts[0],"CFG1END")||!nova_wire_u32(parts[1],&rid)||rid!=cfg_pending_rid){failure=CFG_STATUS_MALFORMED;continue;}
        /* END is the only commit point. In particular, a host may already
         * have saved a SET whose response was lost; never invent success. */
        cfg_state.revision=revision;cfg_state.size=(int)size;cfg_state.motion=(int)motion;cfg_state.contrast=(int)contrast;
        cfg_state.status=status;cfg_pending=0;return 1;
    }
    cfg_state.status=failure;return 0;
}
static inline int cfg_load(void){return cfg_request("GET");}
static inline int cfg_recover(void){return cfg_request("RECOVER");}
static inline int cfg_set(int field,int value){
    if(field<CFG_FIELD_SIZE||field>CFG_FIELD_CONTRAST||value<0||value>(field==CFG_FIELD_SIZE?2:1)){
        cfg_state.status=CFG_STATUS_INPUT;return 0;
    }
    char operation[32];int p=4;copy_text(operation,sizeof(operation),"SET|");
    const char *name=field==CFG_FIELD_SIZE?"SIZE":(field==CFG_FIELD_MOTION?"MOTION":"CONTRAST");
    for(size_t i=0;name[i];i++)operation[p++]=name[i];operation[p++]='|';operation[p++]=(char)('0'+value);operation[p]=0;
    return cfg_request(operation);
}
#endif
