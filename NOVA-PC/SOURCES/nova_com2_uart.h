#ifndef NOVA_COM2_UART_H
#define NOVA_COM2_UART_H
#include <stdint.h>
typedef int (*NOVA_PORT_READ)(void *,uint16_t,uint8_t *);
typedef int (*NOVA_PORT_WRITE)(void *,uint16_t,uint8_t);
typedef struct {void *context;NOVA_PORT_READ read;NOVA_PORT_WRITE write;} NOVA_COM2_UART;
/* Injected callbacks only. This header never calls hardware I/O instructions. */
static int nova_com2_uart_init(NOVA_COM2_UART *u,void *ctx,NOVA_PORT_READ read,NOVA_PORT_WRITE write){
 if(!u||!read||!write)return 0;u->context=ctx;u->read=read;u->write=write;
 /* 16550-compatible COM2: divisor 1, 8N1, polling, no interrupts. */
 if(write(ctx,0x2fbu,0x80u)!=1||write(ctx,0x2f8u,1u)!=1||write(ctx,0x2f9u,0u)!=1||
    write(ctx,0x2fbu,3u)!=1||write(ctx,0x2f9u,0u)!=1||write(ctx,0x2fau,7u)!=1){
  u->read=0;u->write=0;return 0;
 }
 return 1;
}
static int nova_com2_uart_read(void *ctx,unsigned char *out){
 NOVA_COM2_UART *u=(NOVA_COM2_UART *)ctx;uint8_t status=0,value=0;
 if(!u||!u->read||!out||u->read(u->context,0x2fdu,&status)!=1)return -1;
 if(!(status&1u))return 0;
 if(u->read(u->context,0x2f8u,&value)!=1)return -1;*out=value;return 1;
}
static int nova_com2_uart_write(void *ctx,unsigned char byte){
 NOVA_COM2_UART *u=(NOVA_COM2_UART *)ctx;uint8_t status=0;
 if(!u||!u->read||!u->write||u->read(u->context,0x2fdu,&status)!=1)return -1;
 if(!(status&0x20u))return 0;
 return u->write(u->context,0x2f8u,byte)==1?1:-1;
}
#endif
