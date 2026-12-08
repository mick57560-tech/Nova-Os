#ifndef NOVA_EXCEPTIONS_H
#define NOVA_EXCEPTIONS_H
#include <stdint.h>
#include <stddef.h>

/* Intel SDM vol3A, chapter7.14: 16-byte gates, 64-bit stack-frame slots.
 * https://cdrdv2-public.intel.com/835754/253668-sdm-vol-3a.pdf
 * AMD APM vol2, 8.2/15.28/15.35.5: #VC29 and #SX30 also carry error codes.
 * https://www.amd.com/content/dam/amd/en/documents/processor-tech-docs/programmer-references/24593.pdf
 * Microsoft x64 ABI: RCX,RDX,R8,R9 and 32-byte caller shadow space.
 * https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention
 *
 * Fatal ring0 diagnostics only. No IRQ/APIC, no resume/IRET, no GDT/TSS/IST.
 * The existing firmware code selector and a valid kernel stack are required.
 * Stack corruption/double-fault recovery is NOT provided without an IST stack.
 * Do not software-INT a vector whose hardware exception pushes an error code.
 * Installation and real hardware delivery remain separate validation steps. */
#define NOVA_EXCEPTION_COUNT 32u
typedef struct {
    uint16_t offset_low,selector;
    uint8_t ist,attributes;
    uint16_t offset_middle;
    uint32_t offset_high,reserved;
} NOVA_IDT_GATE;
typedef struct __attribute__((packed)) {uint16_t limit;uint64_t base;} NOVA_IDTR;
typedef struct __attribute__((aligned(16))) {
    NOVA_IDT_GATE gates[NOVA_EXCEPTION_COUNT];
    NOVA_IDTR idtr;
} NOVA_EXCEPTIONS;
_Static_assert(sizeof(NOVA_IDT_GATE)==16,"x64 IDT gate size");
_Static_assert(offsetof(NOVA_IDT_GATE,selector)==2,"IDT selector position");
_Static_assert(offsetof(NOVA_IDT_GATE,attributes)==5,"IDT attributes position");
_Static_assert(offsetof(NOVA_IDT_GATE,offset_high)==8,"IDT high offset position");
_Static_assert(sizeof(NOVA_IDTR)==10,"x64 IDTR operand size");
_Static_assert(offsetof(NOVA_IDTR,base)==2,"IDTR base position");

_Noreturn void nova_fault_stop(uint64_t vector,uint64_t error,uint64_t rip,uint64_t cr2);

/* No interrupted register restoration is needed: this path never resumes.
 * Capture the normalized frame before aligning RSP or reserving shadow space.
 * CR2 is sampled immediately, and is meaningful as an address only for #PF. */
__attribute__((naked,used,noreturn)) static void nova_exception_common(void){
    __asm__ __volatile__(
        "cli\n\t"
        "cld\n\t"
        "movq %cr2, %r9\n\t"
        "movq (%rsp), %rcx\n\t"
        "movq 8(%rsp), %rdx\n\t"
        "movq 16(%rsp), %r8\n\t"
        "andq $-16, %rsp\n\t"
        "subq $32, %rsp\n\t"
        "callq nova_fault_stop\n\t"
        "1: cli\n\thlt\n\tjmp 1b\n\t");
}
#define NOVA_EXCEPTION_NO_ERROR(vector) \
    __attribute__((naked,noreturn)) static void nova_exception_stub_##vector(void){ \
        __asm__ __volatile__("pushq $0\n\tpushq $" #vector "\n\tjmp nova_exception_common\n\t"); \
    }
#define NOVA_EXCEPTION_ERROR(vector) \
    __attribute__((naked,noreturn)) static void nova_exception_stub_##vector(void){ \
        __asm__ __volatile__("pushq $" #vector "\n\tjmp nova_exception_common\n\t"); \
    }
NOVA_EXCEPTION_NO_ERROR(0)  NOVA_EXCEPTION_NO_ERROR(1)
NOVA_EXCEPTION_NO_ERROR(2)  NOVA_EXCEPTION_NO_ERROR(3)
NOVA_EXCEPTION_NO_ERROR(4)  NOVA_EXCEPTION_NO_ERROR(5)
NOVA_EXCEPTION_NO_ERROR(6)  NOVA_EXCEPTION_NO_ERROR(7)
NOVA_EXCEPTION_ERROR(8)     NOVA_EXCEPTION_NO_ERROR(9)
NOVA_EXCEPTION_ERROR(10)    NOVA_EXCEPTION_ERROR(11)
NOVA_EXCEPTION_ERROR(12)    NOVA_EXCEPTION_ERROR(13)
NOVA_EXCEPTION_ERROR(14)    NOVA_EXCEPTION_NO_ERROR(15)
NOVA_EXCEPTION_NO_ERROR(16) NOVA_EXCEPTION_ERROR(17)
NOVA_EXCEPTION_NO_ERROR(18) NOVA_EXCEPTION_NO_ERROR(19)
NOVA_EXCEPTION_NO_ERROR(20) NOVA_EXCEPTION_ERROR(21)
NOVA_EXCEPTION_NO_ERROR(22) NOVA_EXCEPTION_NO_ERROR(23)
NOVA_EXCEPTION_NO_ERROR(24) NOVA_EXCEPTION_NO_ERROR(25)
NOVA_EXCEPTION_NO_ERROR(26) NOVA_EXCEPTION_NO_ERROR(27)
NOVA_EXCEPTION_NO_ERROR(28) NOVA_EXCEPTION_ERROR(29)
NOVA_EXCEPTION_ERROR(30)    NOVA_EXCEPTION_NO_ERROR(31)
#undef NOVA_EXCEPTION_NO_ERROR
#undef NOVA_EXCEPTION_ERROR
static void (*const nova_exception_handlers[NOVA_EXCEPTION_COUNT])(void)={
    nova_exception_stub_0,nova_exception_stub_1,nova_exception_stub_2,nova_exception_stub_3,
    nova_exception_stub_4,nova_exception_stub_5,nova_exception_stub_6,nova_exception_stub_7,
    nova_exception_stub_8,nova_exception_stub_9,nova_exception_stub_10,nova_exception_stub_11,
    nova_exception_stub_12,nova_exception_stub_13,nova_exception_stub_14,nova_exception_stub_15,
    nova_exception_stub_16,nova_exception_stub_17,nova_exception_stub_18,nova_exception_stub_19,
    nova_exception_stub_20,nova_exception_stub_21,nova_exception_stub_22,nova_exception_stub_23,
    nova_exception_stub_24,nova_exception_stub_25,nova_exception_stub_26,nova_exception_stub_27,
    nova_exception_stub_28,nova_exception_stub_29,nova_exception_stub_30,nova_exception_stub_31
};

/* Pure construction: caller supplies current ring0 CS. Invalid targets/CS
 * clear a valid destination, leaving no present gate. Addresses are encoded as
 * given; mapping/executable memory and active VA width are caller contracts. */
static inline int nova_exceptions_build(NOVA_EXCEPTIONS *state,const uint64_t targets[NOVA_EXCEPTION_COUNT],uint16_t cs){
    if(!state||(uint64_t)(uintptr_t)state>UINTPTR_MAX-sizeof(*state)||
       (uintptr_t)state%_Alignof(NOVA_EXCEPTIONS))return 0;
    uint8_t *raw=(uint8_t *)state;
    for(size_t i=0;i<sizeof(*state);i++)raw[i]=0;
    if(!targets||!(cs&0xfff8u)||(cs&3u))return 0;
    for(unsigned i=0;i<NOVA_EXCEPTION_COUNT;i++)if(!targets[i])return 0;
    for(unsigned i=0;i<NOVA_EXCEPTION_COUNT;i++){
        NOVA_IDT_GATE *gate=&state->gates[i];
        gate->offset_low=(uint16_t)targets[i];gate->selector=cs;
        gate->attributes=0x8eu;gate->offset_middle=(uint16_t)(targets[i]>>16);
        gate->offset_high=(uint32_t)(targets[i]>>32);
    }
    state->idtr.limit=(uint16_t)(sizeof(state->gates)-1u);
    state->idtr.base=(uint64_t)(uintptr_t)state->gates;
    return 1;
}
static inline int nova_exceptions_prepare(NOVA_EXCEPTIONS *state,uint16_t cs){
    uint64_t targets[NOVA_EXCEPTION_COUNT];
    for(unsigned i=0;i<NOVA_EXCEPTION_COUNT;i++)targets[i]=(uint64_t)(uintptr_t)nova_exception_handlers[i];
    return nova_exceptions_build(state,targets,cs);
}
static inline uint16_t nova_exceptions_current_cs(void){
    uint16_t cs;__asm__ __volatile__("movw %%cs, %0":"=r"(cs));return cs;
}
/* Privileged, never called by a host DLL test. State must remain resident.
 * Keep IF clear: polling kernel has no IRQ handlers in this minimal IDT. */
static inline void nova_exceptions_install(const NOVA_EXCEPTIONS *state){
    __asm__ __volatile__("cli; lidt %0"::"m"(state->idtr):"memory");
}
#endif
