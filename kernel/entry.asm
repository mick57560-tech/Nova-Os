; Hermès OS - point d'entrée du noyau (chargé à 0x10000 par boot.asm)
[bits 32]
section .text.entry
global _start
extern kmain
extern __bss_start
extern __bss_end
_start:
    cld
    ; Remise à zéro de la .bss (le binaire plat ne la contient pas)
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb
    mov esp, stack_top
    xor ebp, ebp
    call kmain
.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 32768
stack_top:
