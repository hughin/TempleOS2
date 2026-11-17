#include "io.h"

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1

#define ICW1_INIT 0x11
#define ICW4_8086 0x01

#define PIC_READ_ISR 0x0B

static unsigned char pic_read_isr(unsigned short cmd_port)
{
    outb(cmd_port, PIC_READ_ISR);
    return inb(cmd_port);
}

// 1 if `vector` (39 or 47) is a spurious interrupt that must be ignored. 
int pic_is_spurious(unsigned int vector)
{
    if (vector == 39) {
        return !(pic_read_isr(PIC1_CMD) & 0x80);      // no EOI for a spurious IRQ7 
    }
    if (vector == 47) {
        if (!(pic_read_isr(PIC2_CMD) & 0x80)) {
            outb(PIC1_CMD, 0x20);                     // the master did see IRQ2: ack it, not the slave 
            return 1;
        }
    }
    return 0;
}

//programmable interrupt controller
void pic_remap(void)
{
    // Start initialization (cascade, ICW4 needed) 
    outb(PIC1_CMD, ICW1_INIT);
    outb(PIC2_CMD, ICW1_INIT);

    // ICW2: vector offsets 
    outb(PIC1_DATA, 0x20);   // Master: IRQ0-7 -> 32-39 
    outb(PIC2_DATA, 0x28);   // Slave:  IRQ8-15 -> 40-47 

    // ICW3: cascade wiring 
    outb(PIC1_DATA, 0x04);   // Master has slave on IRQ2 
    outb(PIC2_DATA, 0x02);   // Slave cascade identity 

    // ICW4: 8086 mode 
    outb(PIC1_DATA, ICW4_8086);
    outb(PIC2_DATA, ICW4_8086);

    // Mask everything except IRQ1 (keyboard) for now 
	outb(PIC1_DATA, 0xFD);   // 1111 1101: only bit 1 (keyboard) is clear 
	outb(PIC2_DATA, 0xFF);   // all slave IRQs masked 
}

static unsigned char master_mask = 0xFD;
static unsigned char slave_mask  = 0xFF;

void pic_unmask_irq(unsigned char irq)
{
    if (irq < 8) {
        master_mask &= (unsigned char)~(1u << irq);
        outb(PIC1_DATA, master_mask);
    } else {
        slave_mask &= (unsigned char)~(1u << (irq - 8));
        outb(PIC2_DATA, slave_mask);
        master_mask &= (unsigned char)~(1u << 2);   //open the cascade line 
        outb(PIC1_DATA, master_mask);
    }
}