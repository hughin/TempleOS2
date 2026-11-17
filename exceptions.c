#include "exceptions.h"
#include "log.h"
#include "process.h"

static const char *exc_name(unsigned int n)
{
    switch (n) {
    case 0:  return "divide error";
    case 1:  return "debug";
    case 6:  return "invalid opcode";
    case 8:  return "double fault";
    case 13: return "general protection fault";
    case 14: return "page fault";
    default: return "exception";
    }
}

void exception_handler(struct cpu_state *r)
{
	//cr2 holds faulting address, but only for page faults (14)
    uint32_t cr2;
    __asm__ volatile ("mov %%cr2, %0" : "=r"(cr2));

    log_printf("\n*** %s (#%d) ***\n", exc_name(r->int_no), r->int_no);
    log_printf("err=%x eip=%x cs=%x eflags=%x\n",
               r->err_code, r->eip, r->cs, r->eflags);
    if (r->int_no == 13 && r->err_code != 0) {
        log_printf("selector error: %s entry %d%s\n",
                   (r->err_code & 2) ? "IDT" : ((r->err_code & 4) ? "LDT" : "GDT"),
                   (int)(r->err_code >> 3),
                   (r->err_code & 1) ? " (external event)" : "");
    }
    /*
	The decoding of the error-code bits is for the page fault: 
	bit 0 set means the page was present but access was denied,
	bit 1 means a write, and bit 2 means the access came from 
	user mode.
    */

    if (r->int_no == 14) {
        log_printf("cr2=%x: %s, %s, %s access\n", cr2,
                   (r->err_code & 1) ? "protection violation" : "page not present",
                   (r->err_code & 2) ? "write" : "read",
                   (r->err_code & 4) ? "user" : "supervisor");
    }

    if (r->cs & 3){
        log_printf("fault from user mode: esp=%x ss=%x, killing process\n", r->useresp, r->ss);

    	process_exit(-1);
    }
    else {
        log_printf("fault from kernel mode\n");
    }

    log_printf("kernel fault: halting\n");
    log_printf("eax=%x ebx=%x ecx=%x edx=%x\n", r->eax, r->ebx, r->ecx, r->edx);

    for (;;) __asm__ volatile ("cli; hlt");
}