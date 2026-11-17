BITS 32
ORG 0

%define SYS_WRITE 1

    mov eax, SYS_WRITE
    mov ebx, msg
    mov ecx, msg_end - msg
    int 0x80

    mov eax, [0xC0000000]       ; read kernel memory: should fault

    jmp $                       ; never reached

msg:     db "C: reading kernel memory...", 10
msg_end: