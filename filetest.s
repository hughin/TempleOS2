BITS 32
ORG 0

%define SYS_EXIT     2
%define SYS_OPEN     4
%define SYS_READ     5
%define SYS_WRITE_FD 6
%define SYS_CLOSE    7

    mov eax, SYS_OPEN
    mov ebx, path
    int 0x80
    test eax, eax
    js fail                     ; negative = error
    mov esi, eax                ; esi = fd (the stub preserves esi/edi across syscalls)

    mov eax, SYS_READ
    mov ebx, esi
    mov ecx, buf
    mov edx, 128
    int 0x80
    test eax, eax
    jle fail                    ; error, or empty file
    mov edi, eax                ; edi = bytes read

    mov eax, SYS_WRITE_FD
    mov ebx, 1                  ; fd 1 = stdout = /dev/console
    mov ecx, buf
    mov edx, edi
    int 0x80

    mov eax, SYS_CLOSE
    mov ebx, esi
    int 0x80

    mov eax, SYS_EXIT
    mov ebx, 0
    int 0x80

fail:
    mov eax, SYS_EXIT
    mov ebx, 1
    int 0x80

path: db "/hello.txt", 0
buf:  times 128 db 0