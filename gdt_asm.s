; gdt.s
global gdt_flush

; gdt_flush - load the GDT and reload segment registers
; stack: [esp + 4] address of the gdt_ptr struct
gdt_flush:
    mov eax, [esp + 4]   ; get pointer to gdt_ptr
    lgdt [eax]           ; load the GDT

    ; Reload data segment registers with the kernel data segment (0x10)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Far jump to reload cs with the kernel code segment (0x08)
    jmp 0x08:flush_cs

flush_cs:
    ret                  ; cs is now 0x08, return to C