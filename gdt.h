#ifndef INCLUDE_GDT_H
#define INCLUDE_GDT_H

void gdt_init(void);
void gdt_set_gate(int num, unsigned int base, unsigned int limit,
                  unsigned char access, unsigned char gran);

#endif