BITS 32

; user_enter.s
global enter_user_mode
enter_user_mode:
    mov ecx, [esp+4]        ; user_eip
    mov edx, [esp+8]        ; user_esp
    mov eax, [esp+12]
	mov cr3, eax
	push eax                ; save eax
	mov ax, 0x23
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax
	pop eax
    cli
    push dword 0x23
    push edx
    pushfd
    pop eax
	or eax, 0x200           ; set IF: interrupts ON in user mode
    push eax
    push dword 0x1B
    push ecx
    iret