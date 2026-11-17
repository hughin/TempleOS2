#ifndef INCLUDE_TSS_H
#define INCLUDE_TSS_H

void tss_init(void);
void tss_set_kernel_stack(unsigned int esp0);

#endif