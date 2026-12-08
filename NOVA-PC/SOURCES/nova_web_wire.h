#ifndef NOVA_WEB_WIRE_H
#define NOVA_WEB_WIRE_H
#include <stddef.h>
#include <stdint.h>
typedef struct {char session[33],buffer[640],payload[513];unsigned used,discard;uint32_t id;char kind;} NOVA_WEB_WIRE;
static int nova_wire_session_ok(const char *p){
 if(!p)return 0;for(unsigned i=0;i<32;i++)if(!p[i]||!((p[i]>='0'&&p[i]<='9')||(p[i]>='a'&&p[i]<='f')))return 0;
 return p[32]==0;
}
static int nova_wire_init(NOVA_WEB_WIRE *s,const char *session){
 if(!s||!nova_wire_session_ok(session))return 0;
 for(unsigned i=0;i<32;i++)s->session[i]=session[i];s->session[32]=0;
 s->used=s->discard=0;s->id=0;s->kind=0;s->payload[0]=0;return 1;
}
static int nova_wire_encode(const char *session,uint32_t id,char kind,const char *payload,char *out,unsigned cap){
 if(!nova_wire_session_ok(session)||!id||(kind!='Q'&&kind!='R')||!payload||!out)return 0;
 unsigned n=0;while(payload[n]){if(n>=512||(unsigned char)payload[n]<32||(unsigned char)payload[n]>126)return 0;n++;}
 if(!n)return 0;char digits[10];unsigned count=0;uint32_t v=id;do{digits[count++]=(char)('0'+v%10u);v/=10u;}while(v);
 unsigned needed=4+32+1+count+1+1+1+n+1;if(cap<=needed)return 0;
 unsigned p=0;const char *prefix="NW1|";for(unsigned i=0;i<4;i++)out[p++]=prefix[i];
 for(unsigned i=0;i<32;i++)out[p++]=session[i];out[p++]='|';while(count)out[p++]=digits[--count];
 out[p++]='|';out[p++]=kind;out[p++]='|';for(unsigned i=0;i<n;i++)out[p++]=payload[i];
 out[p++]='\n';out[p]=0;return (int)p;
}
static int nova_wire_feed(NOVA_WEB_WIRE *s,unsigned char byte){
 if(!s)return -1;
 if(s->discard){if(byte=='\n'){s->discard=0;s->used=0;return -1;}return 0;}
 if(byte!='\n'){
  if(byte<32||byte>126||s->used>=sizeof(s->buffer)-1u){s->used=0;s->discard=1;return 0;}
  s->buffer[s->used++]=(char)byte;return 0;
 }
 unsigned len=s->used;s->buffer[len]=0;s->used=0;
 if(len<42||s->buffer[0]!='N'||s->buffer[1]!='W'||s->buffer[2]!='1'||s->buffer[3]!='|')return -1;
 for(unsigned i=0;i<32;i++)if(s->buffer[4+i]!=s->session[i])return -1;
 unsigned p=36;if(s->buffer[p++]!='|')return -1;
 uint32_t id=0;unsigned digits=0;
 while(p<len&&s->buffer[p]>='0'&&s->buffer[p]<='9'){
  uint32_t d=(uint32_t)(s->buffer[p++]-'0');if(++digits>10||id>(UINT32_MAX-d)/10u)return -1;id=id*10u+d;
 }
 if(!digits||!id||p+3u>len||s->buffer[p++]!='|')return -1;
 char kind=s->buffer[p++];if((kind!='Q'&&kind!='R')||s->buffer[p++]!='|')return -1;
 unsigned n=len-p;if(!n||n>512)return -1;
 for(unsigned i=0;i<n;i++)s->payload[i]=s->buffer[p+i];s->payload[n]=0;s->id=id;s->kind=kind;return 1;
}
#endif
