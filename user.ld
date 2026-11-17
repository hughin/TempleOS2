OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)

SECTIONS
{
    . = 0;

    .text   : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data   : { *(.data .data.*) }
    .bss    : { *(.bss .bss.* COMMON) }

    _end = .;
    ASSERT(_end <= 4096, "user program does not fit in one page")

    /DISCARD/ : { *(.eh_frame) *(.note*) *(.comment) }
}