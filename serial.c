#include "serial.h"
#include "io.h"

// Port offsets relative to the base port 
#define SERIAL_DATA_PORT(base)          (base)
#define SERIAL_FIFO_COMMAND_PORT(base)  (base + 2)
#define SERIAL_LINE_COMMAND_PORT(base)  (base + 3)
#define SERIAL_MODEM_COMMAND_PORT(base) (base + 4)
#define SERIAL_LINE_STATUS_PORT(base)   (base + 5)

#define SERIAL_COM1_BASE 0x3F8

// Tells the port to expect the high byte of the divisor first
#define SERIAL_LINE_ENABLE_DLAB 0x80

void serial_configure_baud_rate(unsigned short com, unsigned short divisor)
{
    outb(SERIAL_LINE_COMMAND_PORT(com), SERIAL_LINE_ENABLE_DLAB);
    outb(SERIAL_DATA_PORT(com), (divisor >> 8) & 0x00FF);
    outb(SERIAL_DATA_PORT(com), divisor & 0x00FF);
}

void serial_configure_line(unsigned short com)
{
    // 0x03 = 8 data bits, no parity, 1 stop bit, break control disabled
    outb(SERIAL_LINE_COMMAND_PORT(com), 0x03);
}

void serial_configure_fifo(unsigned short com)
{
    // 0xC7 = enable FIFO, clear both queues, 14-byte threshold
    outb(SERIAL_FIFO_COMMAND_PORT(com), 0xC7);
}

void serial_configure_modem(unsigned short com)
{
    // 0x03 = RTS = 1, DTR = 1, no interrupts
    outb(SERIAL_MODEM_COMMAND_PORT(com), 0x03);
}

int serial_is_transmit_fifo_empty(unsigned int com)
{
    // 0x20 = bit 5 of line status = transmit FIFO empty 
    return inb(SERIAL_LINE_STATUS_PORT(com)) & 0x20;
}

// Send a single character: wait for the FIFO to be empty, then write to the data port

void serial_putc(unsigned short com, char c)
{
    while (serial_is_transmit_fifo_empty(com) == 0)
        ;
    outb(SERIAL_DATA_PORT(com), (unsigned char)c);
}

// Send a string of specified length (similar to fb_write)
int serial_write(unsigned short com, char *buf, unsigned int len)
{
    for (unsigned int i = 0; i < len; i++)
        serial_putc(com, buf[i]);
    return len;
}

void serial_init(unsigned short com){
	serial_configure_baud_rate(com, 1);
    serial_configure_line(com);
    serial_configure_fifo(com);
    serial_configure_modem(com);
}
