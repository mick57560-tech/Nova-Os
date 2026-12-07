/* Programmes Hermès : liés à 0x40000000 ; code (lecture seule) et données sur des pages distinctes */
ENTRY(_start)
SECTIONS
{
    . = 0x40000000;
    .text   : { *(.text.start) *(.text*) }
    .rodata : { *(.rodata*) }
    . = ALIGN(4096);
    .data   : { *(.data*) }
    .bss    : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
