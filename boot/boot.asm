; =============================================================================
;  Hermès OS - Secteur d'amorçage (MBR, 512 octets)
;  Écrit de zéro : aucun GRUB, aucun Linux.
;
;  1. Charge le noyau (secteurs 1..N) à l'adresse physique 0x10000 (INT 13h LBA)
;  2. Récupère la carte mémoire du BIOS (E820) et la range à 0x8000
;  3. Active la ligne A20, installe une GDT plate et passe en mode protégé 32 bits
;  4. Saute au point d'entrée du noyau (0x10000)
; =============================================================================
[bits 16]
[org 0x7c00]

%ifndef KERNEL_SECTORS
%define KERNEL_SECTORS 64
%endif

KERNEL_SEG  equ 0x1000          ; 0x1000:0000 = 0x10000
MMAP_ADDR   equ 0x8000          ; [u32 nb][entrées E820 de 24 octets]

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
    mov [boot_drive], dl
    mov dword [0x7E00], 0       ; pas de bloc d'informations UEFI

    mov si, msg_boot
    call print

    ; --- Vérifie les extensions INT 13h (lecture LBA) ---
    mov ah, 0x41
    mov bx, 0x55aa
    mov dl, [boot_drive]
    int 0x13
    jc disk_err

    ; --- Charge le noyau par blocs de 64 secteurs (32 Kio) ---
.read_loop:
    mov ax, [remaining]
    test ax, ax
    jz .read_done
    cmp ax, 64
    jbe .count_ok
    mov ax, 64
.count_ok:
    mov [dap_count], ax
    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc disk_err
    mov ax, [dap_count]
    sub [remaining], ax
    add [dap_lba], ax
    adc word [dap_lba+2], 0
    shl ax, 5                   ; secteurs * 512 / 16 = incrément de segment
    add [dap_seg], ax
    jmp .read_loop
.read_done:

    ; --- Carte mémoire E820 ---
    xor ebx, ebx
    xor bp, bp
    mov di, MMAP_ADDR + 4
.e820:
    mov eax, 0xE820
    mov edx, 0x534D4150         ; 'SMAP'
    mov ecx, 24
    mov dword [es:di + 20], 1
    int 0x15
    jc .e820_done
    cmp eax, 0x534D4150
    jne .e820_done
    inc bp
    add di, 24
    test ebx, ebx
    jz .e820_done
    cmp bp, 32
    jb .e820
.e820_done:
    mov [MMAP_ADDR], bp
    mov word [MMAP_ADDR + 2], 0

    ; --- Ligne A20 (BIOS puis « fast A20 ») ---
    mov ax, 0x2401
    int 0x15
    in al, 0x92
    or al, 2
    and al, 0xFE
    out 0x92, al

    ; --- Passage en mode protégé ---
    cli
    lgdt [gdt_desc]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pmode

; Affichage texte via le BIOS (SI = chaîne terminée par 0)
print:
    lodsb
    test al, al
    jz .end
    mov ah, 0x0e
    mov bx, 0x0007
    int 0x10
    jmp print
.end:
    ret

disk_err:
    mov si, msg_err
    call print
.halt:
    hlt
    jmp .halt

[bits 32]
pmode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7c00
    jmp 0x08:0x10000

; --- Données ---
align 4
dap:
    db 0x10, 0
dap_count: dw 0
dap_off:   dw 0
dap_seg:   dw KERNEL_SEG
dap_lba:   dd 1, 0

remaining:  dw KERNEL_SECTORS
boot_drive: db 0

align 8
gdt:
    dq 0                        ; descripteur nul
    dq 0x00CF9A000000FFFF       ; 0x08 : code 32 bits, base 0, limite 4 Gio
    dq 0x00CF92000000FFFF       ; 0x10 : données 32 bits
gdt_desc:
    dw gdt_desc - gdt - 1
    dd gdt

msg_boot: db "Hermes: chargement...", 13, 10, 0
msg_err:  db "Hermes: erreur disque", 0

times 510 - ($ - $$) db 0
dw 0xAA55
