#include "idt.h"

// one 8-byte IDT entry 
struct idt_entry {
	unsigned short offset_low;
	unsigned short selector;
	unsigned char  zero;
	unsigned char  type_attr;
	unsigned short offset_high;
}__attribute__((packed));

// Pointer passed to LIDT 
struct idt_ptr {
	unsigned short limit;
	unsigned int   base;
}__attribute__((packed));

struct idt_entry idt[256];
struct idt_ptr   idtp;

// assembly function to load IDT 
extern void idt_load(unsigned int idt_ptr_addr);

extern void interrupt_handler_0(void);
extern void interrupt_handler_1(void);
extern void interrupt_handler_32(void);
extern void interrupt_handler_33(void);

extern void interrupt_handler_39(void);
extern void interrupt_handler_47(void);

extern void interrupt_handler_6(void);
extern void interrupt_handler_8(void);

extern void interrupt_handler_13(void);
extern void interrupt_handler_14(void);
extern void interrupt_handler_128(void);

//set one IDT gate
static void idt_set_gate(unsigned char num, unsigned int base,
						 unsigned short sel, unsigned char flags){
	idt[num].offset_low  = base & 0xFFFF;
    idt[num].offset_high = (base >> 16) & 0xFFFF; 
    idt[num].selector    = sel;
    idt[num].zero        = 0;
    idt[num].type_attr   = flags;   // 0x8E = present, ring 0, 32-bit interrupt gate 
}

void idt_init(void){
	idtp.limit = (sizeof(struct idt_entry)* 256) - 1;
	idtp.base = (unsigned int) &idt;

	idt_set_gate(0,  (unsigned int)interrupt_handler_0,  0x08, 0x8E);
	idt_set_gate(1,  (unsigned int)interrupt_handler_1,  0x08, 0x8E);
	idt_set_gate(32, (unsigned int)interrupt_handler_32, 0x08, 0x8E);
	idt_set_gate(33, (unsigned int)interrupt_handler_33, 0x08, 0x8E);

	idt_set_gate(39, (unsigned int)interrupt_handler_39, 0x08, 0x8E);
    idt_set_gate(47, (unsigned int)interrupt_handler_47, 0x08, 0x8E);
	
	idt_set_gate(6,  (unsigned int)interrupt_handler_6,  0x08, 0x8E);
	idt_set_gate(8,  (unsigned int)interrupt_handler_8,  0x08, 0x8E);

	idt_set_gate(13,  (unsigned int)interrupt_handler_13,  0x08, 0x8E);
	idt_set_gate(14,  (unsigned int)interrupt_handler_14,  0x08, 0x8E);
	idt_set_gate(128, (unsigned int)interrupt_handler_128, 0x08, 0xEE); // 0xEE: DPL=3 (Ring 3)

    idt_load((unsigned int) &idtp);
}