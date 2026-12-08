#ifndef NOVA_IO_H
#define NOVA_IO_H
#include <stdint.h>
#define NOVA_TRANSPORT_DEADLINE 1
#define NOVA_TRANSPORT_FALLBACK_POLLS 8000000u
/* One bounded transaction includes command TX and every response line.
 * An override belongs to the next serial_send only, after its SYNC barrier. */
typedef struct {
    uint64_t start,rate;
    uint32_t budget_ms,polls_left;
    int active,expired;
} NOVA_TRANSPORT_STATE;
typedef struct {uint64_t start;uint32_t limit_ms,polls_left;} NOVA_TRANSPORT_LINE;
static NOVA_TRANSPORT_STATE nova_transport_state;
static uint32_t nova_transport_next_ms;
static inline void nova_transport_begin(uint32_t milliseconds){
    nova_transport_next_ms=milliseconds>30000u?30000u:milliseconds;
}
static inline void nova_transport_open(uint32_t default_ms,uint64_t clock_rate){
    uint32_t ms=nova_transport_next_ms?nova_transport_next_ms:default_ms;
    nova_transport_next_ms=0;
    nova_transport_state.start=nova_read_tsc();nova_transport_state.rate=clock_rate;
    nova_transport_state.budget_ms=ms;nova_transport_state.polls_left=NOVA_TRANSPORT_FALLBACK_POLLS;
    nova_transport_state.active=1;nova_transport_state.expired=0;
}
static inline void nova_transport_fail(void){nova_transport_state.expired=1;}
static inline NOVA_TRANSPORT_LINE nova_transport_line_begin(uint32_t spins){
    uint32_t ms=spins/10000u+(spins%10000u!=0u);if(ms>12000u)ms=12000u;
    NOVA_TRANSPORT_LINE line={nova_read_tsc(),ms,spins};return line;
}
static inline int nova_transport_poll(NOVA_TRANSPORT_LINE *line){
    if(nova_transport_state.expired)return 0;
    if(line&&!line->limit_ms){nova_transport_fail();return 0;}
    if(nova_transport_state.rate){
        uint64_t now=nova_read_tsc(),rate=nova_transport_state.rate;
        if(now<nova_transport_state.start||now-nova_transport_state.start>=rate*nova_transport_state.budget_ms||
           (line&&(now<line->start||now-line->start>=rate*line->limit_ms))){nova_transport_fail();return 0;}
    }else{
        /* Never refill this pool at a line boundary or for the next TX byte. */
        if(!nova_transport_state.polls_left||(line&&!line->polls_left)){nova_transport_fail();return 0;}
        nova_transport_state.polls_left--;if(line)line->polls_left--;
    }
    return 1;
}
#endif
