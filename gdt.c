#include "gdt.h"

// One 8-byte segment descriptor 
struct gdt_entry {
    unsigned short limit_low;
    unsigned short base_low;
    unsigned char  base_middle;
    unsigned char  access;
    unsigned char  granularity;
    unsigned char  base_high;
} __attribute__((packed));

// The pointer passed to lgdt
struct gdt_ptr {
    unsigned short limit;
    unsigned int   base;
} __attribute__((packed));

struct gdt_entry gdt[6];
struct gdt_ptr   gp;

// External assembly function to load the GDT and reload segments
extern void gdt_flush(unsigned int gdt_ptr_addr);

void gdt_set_gate(int num, unsigned int base, unsigned int limit,
                         unsigned char access, unsigned char gran)
{
    gdt[num].base_low    = (base & 0xFFFF);
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high   = (base >> 24) & 0xFF;

    gdt[num].limit_low   = (limit & 0xFFFF);
    gdt[num].granularity = ((limit >> 16) & 0x0F);

    gdt[num].granularity |= (gran & 0xF0);
    gdt[num].access      = access;
}

void gdt_init(void)
{
    gp.limit = (sizeof(struct gdt_entry) * 6) - 1;
    gp.base  = (unsigned int) &gdt;

    // 0: Null descriptor 
    gdt_set_gate(0, 0, 0, 0, 0);

    // 1: Kernel code segment (0x08): base=0, limit=4GB, RX, DPL0 
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

    // 2: Kernel data segment (0x10): base=0, limit=4GB, RW, DPL0 
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    // 3: User code (0x18): base=0, limit=4GB, RX, DPL3 
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
    
    // 4: User data (0x20): base=0, limit=4GB, RW, DPL3 
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    // Load the GDT and reload segment registers 
    gdt_flush((unsigned int) &gp);
}