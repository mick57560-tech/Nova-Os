; Hermès OS - talons d'interruption (exceptions 0-31, IRQ 32-47)
[bits 32]
section .text
extern isr_dispatch
global isr_table

%macro ISR_NOERR 1
isr%1:
    push dword 0
    push dword %1
    jmp isr_common
%endmacro
%macro ISR_ERR 1
isr%1:
    push dword %1
    jmp isr_common
%endmacro

%assign i 0
%rep 48
%if i = 8 || (i >= 10 && i <= 14) || i = 17 || i = 21 || i = 29 || i = 30
    ISR_ERR %[i]
%else
    ISR_NOERR %[i]
%endif
%assign i i+1
%endrep

isr_common:
    pusha
    push ds
    push es
    push fs
    push gs
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    push esp            ; pointeur vers struct regs
    call isr_dispatch
    add esp, 4
    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8          ; numéro + code d'erreur
    iret

section .data
isr_table:
%assign i 0
%rep 48
    dd isr%[i]
%assign i i+1
%endrep
