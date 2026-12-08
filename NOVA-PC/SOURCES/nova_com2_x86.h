#ifndef NOVA_COM2_X86_H
#define NOVA_COM2_X86_H
/* Backend primitives must be supplied by the isolated profile. The host test
 * replaces both with fake functions and therefore executes no I/O instruction. */
#ifndef NOVA_X86_IN
#error NOVA_X86_IN must be provided
#endif
#ifndef NOVA_X86_OUT
#error NOVA_X86_OUT must be provided
#endif
static int nova_com2_x86_read(void *ctx,uint16_t port,uint8_t *out){
 (void)ctx;if(!out||(port!=0x2f8u&&port!=0x2fdu))return 0;
 *out=NOVA_X86_IN(port);return 1;
}
static int nova_com2_x86_write(void *ctx,uint16_t port,uint8_t value){
 (void)ctx;if(port<0x2f8u||port>0x2fbu)return 0;
 NOVA_X86_OUT(port,value);return 1;
}
#endif
