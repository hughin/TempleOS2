#ifndef INTERRUPT_H
#define INTERRUPT_H
#include "stdint.h"

struct cpu_state {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax; // pushad order, as in idt_asm.s
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags;
    uint32_t useresp, ss;
};

#endif