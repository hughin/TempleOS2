#ifndef SYSCALL_H
#define SYSCALL_H
#include "interrupt.h" //needed for cpu_state

#define SYSCALL_INT 0x80
#define SYS_WRITE	 1
#define SYS_EXIT   	 2
#define SYS_YIELD	 3
#define SYS_OPEN     4      // ebx = path                       -> fd or -1   
#define SYS_WRITE_FD 6      // ebx = fd, ecx = buf, edx = len   -> bytes or -1 
#define SYS_READ     5      // ebx = fd, ecx = buf, edx = len   -> bytes or -1 
#define SYS_CLOSE    7      // ebx = fd
#define SYS_SPAWN    8      // ebx = path   -> child pid, or -1 
#define SYS_WAIT     9      // ebx = pid    -> 0 when it has finished, -1 on error 
#define SYS_GETPID  10
#define SYS_UNLINK	11
#define SYS_MKDIR	12
#define SYS_RMDIR	13
#define SYS_CHDIR	14
#define SYS_GETCWD	15
#define SYS_SLEEP	16
#define SYS_PS		17

void syscall_dispatch(struct cpu_state *r);

#endif