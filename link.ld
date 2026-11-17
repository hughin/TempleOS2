ENTRY(loader)                /* the name of the entry label */

/* updated to use relocation (.) and load address (AT), telling linker that
   the code thinks it lives at 0xC0100000, but GRUB bootloader should
   load it at physical 0x00100000 */


SECTIONS {
    . = 0xC0100000;          /* the code should be loaded at 3 GB + 1 MB */

    kernel_virtual_start = .;
	kernel_physical_start = . - 0xC0000000;

    /* align at 4 KB and load at 1 MB*/
    .text ALIGN (0x1000) : AT(ADDR(.text)-0xC0000000)
    {
        *(.text)             /* all text sections from all files */
    }

    /* align at 4 KB and load at 1 MB*/
    .rodata ALIGN (0x1000) : AT(ADDR(.rodata)-0xC0000000)
    {
        *(.rodata*)          /* all read-only data sections from all files */
    }

    /* align at 4 KB and load at 1 MB*/
    .data ALIGN (0x1000) : AT(ADDR(.data)-0xC0000000)
    {
        *(.data)             /* all data sections from all files */
    }

    /* align at 4 KB and load at 1 MB*/
    .bss ALIGN (0x1000) : AT(ADDR(.bss)-0xC0000000)
    {
        *(COMMON)            /* all COMMON sections from all files */
        *(.bss)              /* all bss sections from all files */
    }

    kernel_virtual_end = .;
	kernel_physical_end = . - 0xC0000000;
}

