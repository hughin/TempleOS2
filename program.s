BITS 32
ORG 0

%define SYS_WRITE 1
%define SYS_EXIT  2

    mov esi, 300                ; characters to print

again:
    mov ecx, 0x100000           ; busy-wait (tune this)
.delay:
    dec ecx
    jnz .delay

    mov eax, SYS_WRITE
    mov ebx, letter
    mov ecx, 1
    int 0x80

    dec esi
    jnz again

    mov eax, SYS_EXIT
    mov ebx, 0
    int 0x80

    jmp $

letter:  db "A"