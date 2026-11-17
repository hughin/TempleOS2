BITS 32
global _start
extern main
BITS 32

section .text
_start:
    call main               ; eax = main's return value
    mov ebx, eax            ; exit code
    mov eax, 2              ; SYS_EXIT
    int 0x80
.hang:
    jmp .hang