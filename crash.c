#include "ulib.h"

int main(void)
{
    u_puts("crash: reading kernel memory at 0xC0000000...\n");

    volatile unsigned int *kernel = (volatile unsigned int *)0xC0000000;
    unsigned int x = *kernel;        // the CPU refuses, and the kernel kills this process
    (void)x;

    u_puts("crash: this line should never print\n");
    return 0;
}