#ifndef NOVA_WIFI_FORM_L14_H
#define NOVA_WIFI_FORM_L14_H
/* L14 prototype: only a count of printable characters is retained in RAM.
   Actual password characters are NEVER stored, passed to the host, transmitted,
   compared against Wi-Fi credentials, saved to disk, or printed in serial logs.
   State 2 is only a visual mock: no physical/virtual Wi-Fi is authenticated. */
enum { NOVA_WIFI_FORM_LIST=0, NOVA_WIFI_FORM_ENTRY=1, NOVA_WIFI_FORM_MOCK=2 };
typedef struct { int phase; unsigned count; } NOVA_WIFI_FORM;
static inline void nova_wifi_form_reset(NOVA_WIFI_FORM *s){if(s){s->phase=NOVA_WIFI_FORM_LIST;s->count=0u;}}
static inline void nova_wifi_form_start(NOVA_WIFI_FORM *s){if(s){s->phase=NOVA_WIFI_FORM_ENTRY;s->count=0u;}}
static inline int nova_wifi_form_type(NOVA_WIFI_FORM *s,char ch){
    if(!s||s->phase!=NOVA_WIFI_FORM_ENTRY||ch<32||ch>126||s->count>=63u)return 0;
    s->count++;return 1; /* deliberately does not remember ch */
}
static inline void nova_wifi_form_erase(NOVA_WIFI_FORM *s){
    if(s&&s->phase==NOVA_WIFI_FORM_ENTRY&&s->count>0u)s->count--;
}
static inline int nova_wifi_form_confirm(NOVA_WIFI_FORM *s){
    if(!s||s->phase!=NOVA_WIFI_FORM_ENTRY||s->count<8u)return 0;
    s->count=0u;s->phase=NOVA_WIFI_FORM_MOCK;return 1;
}
#endif
