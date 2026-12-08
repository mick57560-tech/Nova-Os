#ifndef NOVA_EVENTS_H
#define NOVA_EVENTS_H
#include <stdint.h>

#ifndef NOVA_EVENTS_CAPACITY
#define NOVA_EVENTS_CAPACITY 32u
#endif
#if NOVA_EVENTS_CAPACITY != 32u && NOVA_EVENTS_CAPACITY != 64u
#error "NOVA_EVENTS_CAPACITY must be 32 or 64"
#endif
#define NOVA_EVENTS_ABI_VERSION 1u
#define NOVA_EVENT_VOICE_ENABLED 0
#define NOVA_EVENT_GAZE_ENABLED 0
#define NOVA_EVENT_HAPTIC_ENABLED 0

enum {NOVA_EVENT_OPEN=1,NOVA_EVENT_BACK=2,NOVA_EVENT_RESUME=3,NOVA_EVENT_PREFERENCE=4};
enum {
    NOVA_EVENT_APP_SETTINGS=0,NOVA_EVENT_APP_FILES=1,NOVA_EVENT_APP_ACCESS=2,
    NOVA_EVENT_APP_NETWORK=3,NOVA_EVENT_APP_WEB=4,NOVA_EVENT_APP_ABOUT=5,
    NOVA_EVENT_APP_DOCUMENTS=6,NOVA_EVENT_APP_PHOTOS=7,NOVA_EVENT_APP_DESKTOP=8
};
enum {NOVA_EVENT_SYSTEM=0,NOVA_EVENT_KEYBOARD=1,NOVA_EVENT_MOUSE=2};
enum {NOVA_EVENT_OK=1,NOVA_EVENT_FAILED=2,NOVA_EVENT_REJECTED=3};
enum {NOVA_EVENTS_EXHAUSTED=-1,NOVA_EVENTS_INVALID=0,NOVA_EVENTS_RECORDED=1};

/* Only closed numeric categories. No content, resource identifier, timestamp, pointer,
 * allocation, I/O or action execution. Producers report actual outcomes. */
typedef struct {
    uint64_t sequence;
    uint32_t action,app,input,result;
} NOVA_EVENT;
_Static_assert(sizeof(NOVA_EVENT)==24u,"event record must contain only fixed numeric fields");
typedef struct {
    NOVA_EVENT items[NOVA_EVENTS_CAPACITY];
    uint64_t last_sequence,overwritten;
    uint32_t head,count,overflow_saturated;
} NOVA_EVENT_JOURNAL;
_Static_assert(sizeof(NOVA_EVENT_JOURNAL)<=1600u,"bounded journal storage");

/* Caller serializes access; no interrupt/thread synchronization is implied. */
static inline int nova_events_storage_valid(const NOVA_EVENT_JOURNAL *journal){
    return journal&&journal->head<NOVA_EVENTS_CAPACITY&&journal->count<=NOVA_EVENTS_CAPACITY;
}
static inline void nova_events_clear(NOVA_EVENT_JOURNAL *journal){
    if(!journal)return;
    /* Explicit erasure is observable even when the journal is later unused.
     * Preserve the session sequence/counters so clear cannot reuse identities. */
    for(uint32_t i=0;i<NOVA_EVENTS_CAPACITY;i++){
        volatile NOVA_EVENT *event=&journal->items[i];
        event->sequence=0;event->action=0;event->app=0;event->input=0;event->result=0;
    }
    journal->head=journal->count=0;
}
static inline void nova_events_init(NOVA_EVENT_JOURNAL *journal){
    if(!journal)return;nova_events_clear(journal);
    journal->last_sequence=journal->overwritten=0;journal->overflow_saturated=0;
}
static inline int nova_events_record(NOVA_EVENT_JOURNAL *journal,int action,int app,int input,int result){
    if(!nova_events_storage_valid(journal)||action<NOVA_EVENT_OPEN||action>NOVA_EVENT_PREFERENCE||
       app<NOVA_EVENT_APP_SETTINGS||app>NOVA_EVENT_APP_DESKTOP||input<NOVA_EVENT_SYSTEM||input>NOVA_EVENT_MOUSE||
       result<NOVA_EVENT_OK||result>NOVA_EVENT_REJECTED)return NOVA_EVENTS_INVALID;
    if(journal->last_sequence==UINT64_MAX)return NOVA_EVENTS_EXHAUSTED;
    uint32_t slot;
    if(journal->count<NOVA_EVENTS_CAPACITY){slot=(journal->head+journal->count)%NOVA_EVENTS_CAPACITY;journal->count++;}
    else{
        slot=journal->head;journal->head=(journal->head+1u)%NOVA_EVENTS_CAPACITY;
        if(journal->overwritten<UINT64_MAX)journal->overwritten++;
        else journal->overflow_saturated=1;
    }
    NOVA_EVENT *event=&journal->items[slot];
    event->sequence=++journal->last_sequence;event->action=(uint32_t)action;
    event->app=(uint32_t)app;event->input=(uint32_t)input;event->result=(uint32_t)result;
    return NOVA_EVENTS_RECORDED;
}
static inline uint32_t nova_events_count(const NOVA_EVENT_JOURNAL *journal){
    return nova_events_storage_valid(journal)?journal->count:0;
}
/* Index zero is the oldest retained event. Failure leaves output unchanged. */
static inline int nova_events_get(const NOVA_EVENT_JOURNAL *journal,uint32_t index,NOVA_EVENT *out){
    if(!out||!nova_events_storage_valid(journal)||index>=journal->count)return 0;
    *out=journal->items[(journal->head+index)%NOVA_EVENTS_CAPACITY];return 1;
}
static inline uint64_t nova_events_last_sequence(const NOVA_EVENT_JOURNAL *journal){return journal?journal->last_sequence:0;}
static inline uint64_t nova_events_overwritten(const NOVA_EVENT_JOURNAL *journal){return journal?journal->overwritten:0;}
static inline int nova_events_counter_saturated(const NOVA_EVENT_JOURNAL *journal){return journal&&journal->overflow_saturated!=0;}
static inline int nova_events_sequence_exhausted(const NOVA_EVENT_JOURNAL *journal){return journal&&journal->last_sequence==UINT64_MAX;}
#endif
