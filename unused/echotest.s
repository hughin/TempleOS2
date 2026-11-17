BITS 32
ORG 0

%define SYS_EXIT     2
%define SYS_READ     5
%define SYS_WRITE_FD 6

    mov eax, SYS_WRITE_FD
    mov ebx, 1
    mov ecx, prompt
    mov edx, prompt_end - prompt
    int 0x80

again:
    mov eax, SYS_READ
    mov ebx, 0                  ; fd 0 = stdin
    mov ecx, buf
    mov edx, 1
    int 0x80                    ; blocks until a key is pressed
    test eax, eax
    jle fail

    cmp byte [buf], 'q'
    je done

    mov eax, SYS_WRITE_FD       ; echo it back
    mov ebx, 1
    mov ecx, buf
    mov edx, 1
    int 0x80
    jmp again

done:
    mov eax, SYS_EXIT
    mov ebx, 0
    int 0x80

fail:
    mov eax, SYS_EXIT
    mov ebx, 1
    int 0x80

prompt: db "Type something (q to quit): "
prompt_end:
buf:    db 0