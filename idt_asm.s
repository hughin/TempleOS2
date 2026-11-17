; idt_asm.s
extern interrupt_handler       ; the C function

global idt_load
global interrupt_handler_0
global interrupt_handler_1
global interrupt_handler_32   ; timer (IRQ0)
global interrupt_handler_33   ; keyboard (IRQ1)

; Load the IDT
idt_load:
    mov eax, [esp + 4]
    lidt [eax]
    ret

; Macro for interrupts WITHOUT an error code
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0                ; fake error code
    push dword %1               ; interrupt number
    jmp common_interrupt_handler
%endmacro

; Macro for interrupts WITH an error code (8, 10-14, 17)
%macro error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword %1               ; interrupt number (error code already on stack)
    jmp common_interrupt_handler
%endmacro

common_interrupt_handler:
    ; Save all registers (pushad pushes EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI)
    pushad
    push ds
    push es
    push fs
    push gs
    mov ax, 0x10            ; kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp				; argument: pointer to struct cpu_state
    call interrupt_handler
    add esp, 4 			  ; drop the argument

    pop gs
    pop fs
    pop es
    pop ds
    popad
    add esp, 8              ; drop interrupt number + error code

    ; Return to the interrupted code
    iret

; CPU exceptions (no error code for 0, 1)
no_error_code_interrupt_handler 0
no_error_code_interrupt_handler 1

; Hardware interrupts (after PIC remap, IRQ0 -> 32, IRQ1 -> 33)
no_error_code_interrupt_handler 32
no_error_code_interrupt_handler 33
no_error_code_interrupt_handler 39      ; IRQ7  (master PIC spurious)
no_error_code_interrupt_handler 47      ; IRQ15 (slave PIC spurious)
no_error_code_interrupt_handler 128    ; 0x80 = syscall

no_error_code_interrupt_handler 6      ; invalid opcode
error_code_interrupt_handler 8         ; double fault

error_code_interrupt_handler 13        ; general protection fault
error_code_interrupt_handler 14        ; page fault