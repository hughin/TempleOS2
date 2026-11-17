BITS 32
ORG 0

%define SYS_EXIT     2
%define SYS_WRITE_FD 6
%define SYS_SPAWN    8
%define SYS_WAIT     9

    mov eax, SYS_WRITE_FD
    mov ebx, 1
    mov ecx, msg1
    mov edx, msg1_end - msg1
    int 0x80

    mov eax, SYS_SPAWN
    mov ebx, child
    int 0x80
    test eax, eax
    js fail                     ; -1: could not start it
    mov esi, eax                ; esi = child pid

    mov eax, SYS_WAIT
    mov ebx, esi
    int 0x80                    ; blocks until the child is done

    mov eax, SYS_WRITE_FD
    mov ebx, 1
    mov ecx, msg2
    mov edx, msg2_end - msg2
    int 0x80

    mov eax, SYS_EXIT
    mov ebx, 0
    int 0x80

fail:
    mov eax, SYS_EXIT
    mov ebx, 1
    int 0x80

msg1:  db "launcher: starting /program2", 10
msg1_end:
msg2:  db "launcher: child finished", 10
msg2_end:
child: db "/program2", 0