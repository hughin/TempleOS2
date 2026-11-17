global loader                   ; the entry symbol for ELF
global boot_page_directory
extern kmain

    MAGIC_NUMBER 	equ 0x1BADB002     ; define the magic number constant
    ALIGN_MODULES   equ 0x00000003      ; tell GRUB to align modules
    CHECKSUM     	equ -(MAGIC_NUMBER + ALIGN_MODULES)  ; calculate the checksum
                                    ; (magic number + checksum + flags should equal 0)

KERNEL_STACK_SIZE equ 4096                  ; size of stack in bytes
KERNEL_VIRTUAL_BASE equ 0xC0000000
KERNEL_PAGE_NUMBER equ (KERNEL_VIRTUAL_BASE >> 22)

section .bss
align 4                                     ; align at 4 bytes
kernel_stack:                               ; label points to beginning of memory
        resb KERNEL_STACK_SIZE                  ; reserve stack for the kernel

section .data
align 4096
boot_page_directory:
	dd 0x00000083
	times (KERNEL_PAGE_NUMBER - 1) dd 0
	dd 0x00000083
	times (1024 - KERNEL_PAGE_NUMBER - 1) dd 0

section .text                  ; start of the text (code) section
	align 4                         ; the code must be 4 byte aligned
		dd MAGIC_NUMBER             ; write the magic number to the machine code,
        dd ALIGN_MODULES			; flags
        dd CHECKSUM                 ; and the checksum

loader:                         ; the loader label (defined as entry point in linker script)
	; ---- bootstrap runs at physical 0x00100000 ----

	mov ecx, (boot_page_directory - KERNEL_VIRTUAL_BASE)
	mov cr3, ecx

	mov ecx, cr4
	or  ecx, 0x00000010
	mov cr4, ecx

	mov ecx, cr0
	or  ecx, 0x80000000
	mov cr0, ecx

	lea ecx, [higher_half]
	jmp ecx

higher_half:
	; ---- now running at virtual address 0xC01xxxxx ----

	mov esp, kernel_stack + KERNEL_STACK_SIZE	; point esp to start of stack

	extern kernel_physical_end
    extern kernel_physical_start
    extern kernel_virtual_end
    extern kernel_virtual_start

    
	push ebx					; pass multiboot info pointer as argument
	push kernel_physical_end
    push kernel_physical_start
    push kernel_virtual_end
    push kernel_virtual_start
    
	call kmain					; call func, result in eax
	
.loop:
	jmp .loop                   ; loop forever
