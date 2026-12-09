#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

void kbd_push(char c);

// returns the next buffered character, or -1 if there is none 
int kbd_read_char(void);
unsigned char read_scan_code(void);

struct cpu_state;
void interrupt_handler(struct cpu_state *r);

extern char kbd_wait; //sleep channel. processes waiting for a key sleep on &kbd_wait

#endif