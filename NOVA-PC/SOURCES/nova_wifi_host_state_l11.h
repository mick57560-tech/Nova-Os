#ifndef NOVA_WIFI_HOST_STATE_L11_H
#define NOVA_WIFI_HOST_STATE_L11_H
/* NOVA L11 - diagnostic-only host Wi-Fi listing protocol. Input ASCII, bounded.
 * No Windows driver, Wi-Fi connect, password, network change, or SSID log.
 */
#include <stdint.h>
enum { NOVA_HOST_WIFI_ABSENT=0,NOVA_HOST_WIFI_SCANNING=1,NOVA_HOST_WIFI_FOUND=2,
       NOVA_HOST_WIFI_EMPTY=3,NOVA_HOST_WIFI_PERMISSION=4,NOVA_HOST_WIFI_NO_ADAPTER=5,
       NOVA_HOST_WIFI_ERROR=6, NOVA_HOST_WIFI_FORMAT=7, NOVA_HOST_WIFI_NO_SERVICE=8 };
#define NOVA_HOST_WIFI_LIMIT 6
#define NOVA_HOST_WIFI_TEXT 35
typedef struct {
  int state,expected,received,advertised,ready,rxlen,pending_status,active_state;
  char ssids[NOVA_HOST_WIFI_LIMIT][NOVA_HOST_WIFI_TEXT];
  char active_ssid[NOVA_HOST_WIFI_TEXT];
  char rx[128];
} NOVA_HOST_WIFI;
static inline void nova_host_wifi_begin(NOVA_HOST_WIFI *s){
  if(!s)return;
  s->state=NOVA_HOST_WIFI_SCANNING;s->expected=s->received=s->advertised=s->ready=s->rxlen=s->pending_status=s->active_state=0;
  for(int j=0;j<NOVA_HOST_WIFI_TEXT;j++)s->active_ssid[j]=0;
  for(int i=0;i<NOVA_HOST_WIFI_LIMIT;i++)for(int j=0;j<NOVA_HOST_WIFI_TEXT;j++)s->ssids[i][j]=0;
}
static inline int nova_host_wifi_parse_uint(const char *p){
  int n=0,k=0;if(!p||!*p)return -1;
  while(*p){if(*p<'0'||*p>'9'||++k>3)return -1;n=n*10+(*p++-'0');}
  return n;
}
static inline int nova_host_wifi_prefix(const char *p,const char *v){
  while(*v){if(*p++!=*v++)return 0;}return 1;
}
static inline int nova_host_wifi_line(NOVA_HOST_WIFI *s,const char *p){
  if(!s||!p||s->state!=NOVA_HOST_WIFI_SCANNING||s->ready)return 0;
  /* L15: separate read-only WINDOWS current association status from NOVA mock.
   * Unknown=0, confirmed Windows connected=1, confirmed disconnected=2. */
  if(nova_host_wifi_prefix(p,"ACTIVE|CONNECTED|")){
    const char *v=p+17;int n=0;
    while(v[n]&&n<NOVA_HOST_WIFI_TEXT-1&&v[n]!='|'){
      if(v[n]<32||v[n]>126)return 0;
      s->active_ssid[n]=v[n];n++;
    }
    if(v[n]||!n)return 0;
    s->active_ssid[n]=0;s->active_state=1;return 0;
  }
  if(nova_host_wifi_prefix(p,"ACTIVE|NO")&&p[9]==0){s->active_state=2;return 0;}
  if(nova_host_wifi_prefix(p,"ACTIVE|UNKNOWN")&&p[14]==0){s->active_state=0;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|OK|")){
    int n=nova_host_wifi_parse_uint(p+9);if(n<0||n>99){s->state=NOVA_HOST_WIFI_ERROR;s->ready=1;return 1;}
    s->advertised=n;s->expected=n>NOVA_HOST_WIFI_LIMIT?NOVA_HOST_WIFI_LIMIT:n;return 0;
  }
  if(nova_host_wifi_prefix(p,"STATE|PERMISSION")){s->pending_status=NOVA_HOST_WIFI_PERMISSION;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|NO_ADAPTER")){s->pending_status=NOVA_HOST_WIFI_NO_ADAPTER;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|NO_SERVICE")){s->pending_status=NOVA_HOST_WIFI_NO_SERVICE;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|FORMAT")){s->pending_status=NOVA_HOST_WIFI_FORMAT;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|EMPTY")){s->pending_status=NOVA_HOST_WIFI_EMPTY;return 0;}
  if(nova_host_wifi_prefix(p,"STATE|ERROR")){s->pending_status=NOVA_HOST_WIFI_ERROR;return 0;}
  if(nova_host_wifi_prefix(p,"SSID|")&&s->advertised>=0){
    if(s->received>=s->expected)return 0;
    const char *value=p+5;int n=0;while(value[n]&&n<NOVA_HOST_WIFI_TEXT-1&&value[n]!='|'){
      char c=value[n];if(c<32||c>126)return 0;s->ssids[s->received][n]=c;n++;
    }
    s->ssids[s->received][n]=0;
    if(n)s->received++;
    return 0;
  }
  if(nova_host_wifi_prefix(p,"END")){
    s->state=s->pending_status?s->pending_status:(s->received?NOVA_HOST_WIFI_FOUND:NOVA_HOST_WIFI_EMPTY);
    if(!s->pending_status&&s->advertised>0&&!s->received)s->state=NOVA_HOST_WIFI_ERROR;
    s->ready=1;return 1;
  }
  return 0;
}
static inline int nova_host_wifi_byte(NOVA_HOST_WIFI *s,unsigned c){
  if(!s||s->ready||s->state!=NOVA_HOST_WIFI_SCANNING)return 0;
  if(c=='\n'){
    s->rx[s->rxlen]=0;s->rxlen=0;
    return nova_host_wifi_line(s,s->rx);
  }
  if(c=='\r')return 0;
  if(c<32||c>126||s->rxlen>=(int)sizeof(s->rx)-1){s->state=NOVA_HOST_WIFI_ERROR;s->ready=1;return 1;}
  s->rx[s->rxlen++]=(char)c;return 0;
}
#endif
