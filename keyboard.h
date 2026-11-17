#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

void kbd_push(char c);

// returns the next buffered character, or -1 if there is none 
int kbd_read_char(void);
unsigned char read_scan_code(void);
void interrupt_handler(unsigned int interrupt);

#endif