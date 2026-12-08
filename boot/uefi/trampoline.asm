; Hermès OS - passage du mode 64 bits (UEFI) au mode protégé 32 bits du noyau
; Copié par le chargeur à l'adresse 0x7000, après ExitBootServices.
;  1. charge une GDT avec un segment de code 32 bits et saute dedans (mode compatibilité)
;  2. coupe la pagination : le processeur quitte le mode long
;  3. efface LME (EFER) et les options de CR4 inconnues d'un noyau 32 bits
;  4. recopie le noyau à 0x10000 et y saute, exactement comme le secteur d'amorçage BIOS
[bits 64]
[org 0x7000]
    jmp near start64                ; 5 octets
    times 8 - ($ - $$) db 0
src:  dd 0                          ; offset 8  : adresse du noyau en mémoire (rempli par le chargeur)
size: dd 0                          ; offset 12 : taille du noyau
start64:
    cli
    mov rax, cr4
    and rax, ~(1 << 17)             ; PCIDE doit être à 0 pour quitter le mode long
    mov cr4, rax
    lgdt [rel gdt_desc]
    push 0x08                       ; segment de code 32 bits
    lea rax, [rel prot32]
    push rax
    retfq                           ; -> mode compatibilité (32 bits sous le mode long)
[bits 32]
prot32:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov eax, cr0
    and eax, 0x7FFFFFFF             ; plus de pagination : on sort du mode long
    mov cr0, eax
    mov ecx, 0xC0000080             ; EFER
    rdmsr
    and eax, ~((1 << 8) | (1 << 11)); LME, NXE
    wrmsr
    mov eax, cr4                    ; PAE, PGE, PCIDE, SMEP, SMAP, PKE, CET : inconnus du noyau 32 bits
    and eax, ~((1 << 5) | (1 << 7) | (1 << 17) | (1 << 20) | (1 << 21) | (1 << 22) | (1 << 23))
    mov cr4, eax
    mov esi, [src]
    mov edi, 0x10000
    mov ecx, [size]
    cld
    rep movsb                       ; noyau à sa place
    mov esp, 0x7000
    jmp 0x08:0x10000

align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF           ; 0x08 : code 32 bits, base 0, 4 Gio
    dq 0x00CF92000000FFFF           ; 0x10 : données 32 bits
gdt_desc:
    dw gdt_desc - gdt - 1
    dq gdt
