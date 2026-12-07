; Hermès OS - démarrage d'un programme : [esp] = argc, [esp+4] = argv
[bits 32]
section .text.start
global _start
extern main
extern exit
_start:
    mov eax, [esp]
    mov ebx, [esp + 4]
    push ebx
    push eax
    call main
    push eax
    call exit
.h: jmp .h
