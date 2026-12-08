#ifndef NOVA_SERIAL_PUMP_H
#define NOVA_SERIAL_PUMP_H
#include "nova_web_wire.h"
typedef int (*NOVA_SERIAL_READ)(void *,unsigned char *);
typedef int (*NOVA_SERIAL_WRITE)(void *,unsigned char);
typedef struct {NOVA_WEB_WIRE wire;char tx[640];unsigned txlen,txpos;int failed;} NOVA_SERIAL_PUMP;
static int nova_serial_init(NOVA_SERIAL_PUMP *s,const char *session){
 if(!s||!nova_wire_init(&s->wire,session))return 0;
 s->txlen=s->txpos=0;s->failed=0;return 1;
}
static int nova_serial_queue(NOVA_SERIAL_PUMP *s,uint32_t id,const char *payload){
 if(!s||s->failed||s->txpos<s->txlen||!payload)return 0;
 int n=nova_wire_encode(s->wire.session,id,'Q',payload,s->tx,sizeof(s->tx));
 if(n<=0)return 0;s->txlen=(unsigned)n;s->txpos=0;return 1;
}
static int nova_serial_abort(NOVA_SERIAL_PUMP *s){
 volatile char *p=s->tx;for(unsigned i=0;i<sizeof(s->tx);i++)p[i]=0;
 s->txlen=s->txpos=0;s->failed=1;return -1;
}
/* read/write MUST be nonblocking: 1 byte transferred, 0 not ready, -1 error.
 * Each invocation transfers at most 16 bytes each way. 1=sent, 2=frame ready. */
static int nova_serial_step(NOVA_SERIAL_PUMP *s,void *context,NOVA_SERIAL_READ read,NOVA_SERIAL_WRITE write){
 if(!s||s->failed||!read||!write)return -1;int flags=0;
 for(unsigned i=0;i<16&&s->txpos<s->txlen;i++){
  int n=write(context,(unsigned char)s->tx[s->txpos]);
  if(n==0)break;if(n!=1)return nova_serial_abort(s);s->txpos++;
 }
 if(s->txlen&&s->txpos==s->txlen){
  volatile char *p=s->tx;for(unsigned i=0;i<s->txlen;i++)p[i]=0;
  s->txlen=s->txpos=0;flags|=1;
 }
 for(unsigned i=0;i<16;i++){
  unsigned char b=0;int n=read(context,&b);
  if(n==0)break;if(n!=1)return nova_serial_abort(s);
  int result=nova_wire_feed(&s->wire,b);
  if(result<0)return nova_serial_abort(s);if(result==1){flags|=2;break;}
 }
 return flags;
}
#endif
