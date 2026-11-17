// tss.c task state segment
#include "gdt.h"
#include "log.h"

typedef struct {
    unsigned int prev_tss;
    unsigned int esp0;      // Kernel stack pointer for ring 0
    unsigned int ss0;       // Kernel stack segment for ring 0
    unsigned int esp1, ss1, esp2, ss2;
    unsigned int cr3, eip, eflags;
    unsigned int eax, ecx, edx, ebx, esp, ebp, esi, edi;
    unsigned int es, cs, ss, ds, fs, gs;
    unsigned int ldt;
    unsigned short trap;
    unsigned short iomap_base;
} __attribute__((packed)) tss_entry_t;

static tss_entry_t tss;
static unsigned char kernel_stack[4096] __attribute__((aligned(16))); // Dedicated kernel stack

extern void tss_flush(void); // Assembly function to run ltr (load task register)

void tss_init(void) {
    // 1. Zero out the TSS
    unsigned char *p = (unsigned char*)&tss;
    for (unsigned int i = 0; i < sizeof(tss_entry_t); i++) p[i] = 0;

    // 2. Set critical fields
    tss.ss0  = 0x10; // Kernel data segment selector
    tss.esp0 = (unsigned int)kernel_stack + sizeof(kernel_stack); // Top of kernel stack
    tss.iomap_base = sizeof(tss_entry_t); // No I/O permission bitmap

    // 3. Add the TSS descriptor to the GDT at index 5 (selector 0x28)
    // Access byte 0x89 = Present, DPL 0, System (S=0), 32-bit Available TSS
    // Granularity 0x00 = Byte granularity (limit is in bytes, not pages)
    gdt_set_gate(5, (unsigned int)&tss, sizeof(tss_entry_t) - 1, 0x89, 0x00);

    // 4. Load the Task Register
    tss_flush();
}

void tss_set_kernel_stack(unsigned int esp0) {
    tss.esp0 = esp0;
}