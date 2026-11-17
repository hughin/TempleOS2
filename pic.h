#ifndef INCLUDE_PIC_H
#define INCLUDE_PIC_H

// programmable interrupt controller
int pic_is_spurious(unsigned int vector);
void pic_remap(void);
void pic_unmask_irq(unsigned char irq);


#endif