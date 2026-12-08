#ifndef NOVA_QEMU_GUARD_H
#define NOVA_QEMU_GUARD_H
#include <stdint.h>
/* Reduces accidental physical starts. Hypervisor CPUID is forgeable and is
 * never sufficient proof of VM identity, ownership or confidentiality. */
static inline int nova_tcg_signature(int hv,uint32_t ebx,uint32_t ecx,uint32_t edx){
 return hv&&ebx==0x54474354u&&ecx==0x43544743u&&edx==0x47435447u;
}
static inline void nova_cpuid(uint32_t leaf,uint32_t *a,uint32_t *b,uint32_t *c,uint32_t *d){
 __asm__ __volatile__("cpuid":"=a"(*a),"=b"(*b),"=c"(*c),"=d"(*d):"a"(leaf),"c"(0));
}
static inline int nova_is_qemu_tcg(void){
 uint32_t a,b,c,d;nova_cpuid(0,&a,&b,&c,&d);if(a<1u)return 0;
 nova_cpuid(1,&a,&b,&c,&d);if(!(c&0x80000000u))return 0;
 nova_cpuid(0x40000000u,&a,&b,&c,&d);
 return a>=0x40000000u&&nova_tcg_signature(1,b,c,d);
}
#endif
