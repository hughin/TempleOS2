#include "io.h"
#include "log.h"
#include "fb.h"
#include "serial.h"
#include "interrupt.h"
#include "syscall.h"
#include "exceptions.h"
#include "timer.h"
#include "pic.h"
#include "process.h"
#include "keyboard.h"

#define KBD_DATA_PORT 0x60
#define PIC1_CMD	  0x20
#define PIC2_CMD      0xA0
#define PIC_ACK		  0X20

#define PIC1_START    0x20
#define PIC2_START    0x28
#define PIC2_END      0x2F
#define KBD_BUF_SIZE 128

static volatile unsigned char kbd_buf[KBD_BUF_SIZE];
static volatile unsigned int  kbd_head = 0;   // written by the IRQ handler
static volatile unsigned int  kbd_tail = 0;   // written by readers         
static int kbd_shift = 0;      // bit 0 = left shift held, bit 1 = right shift held 
static int kbd_caps  = 0;      // caps lock on 
static int kbd_ext   = 0;      // the previous byte was the 0xE0 "extended key" prefix 

char kbd_wait;				   // its address is the sleep channel; the value is never used

void kbd_push(char c)
{
    unsigned int next = (kbd_head + 1) % KBD_BUF_SIZE;
    if (next == kbd_tail) return;             // buffer full: drop the key
    kbd_buf[kbd_head] = (unsigned char)c;
    kbd_head = next;
}

// returns the next buffered character, or -1 if there is none 
int kbd_read_char(void)
{
    if (kbd_tail == kbd_head) return -1;
    unsigned char c = kbd_buf[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUF_SIZE;
    return c;
}

static const char kbd_us[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '-', '=', '\b',                         // Backspace 
    '\t',                                             // Tab 
    'q', 'w', 'e', 'r',                               
    't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',     // Enter key 
    0,                                                // 29 - Control 
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', 
    '\'', '`',   0,                                   // Left shift 
    '\\', 'z', 'x', 'c', 'v', 'b', 'n',               
    'm', ',', '.', '/',   0,                          // Right shift 
    '*',
    0,                                                // Alt 
    ' ',                                              // Space bar 
    0,                                                // Caps lock 
    // ... rest are zero (F-keys, etc.) ... 
};

static const char kbd_us_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*',
    '(', ')', '_', '+', '\b',
    '\t',
    'Q', 'W', 'E', 'R',
    'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
    '"', '~',   0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N',
    'M', '<', '>', '?',   0,
    '*',
    0,
    ' ',
    0,
};

unsigned char read_scan_code(void){
	return inb(KBD_DATA_PORT); //give what is in keyboard data port
}

// called from asm
void interrupt_handler(struct cpu_state *r){
	//no parsing stack now; just read keys
	unsigned int interrupt = r->int_no;
	if (interrupt < 32) {
		exception_handler(r);      // never returns 
	}

	if (interrupt == 39 || interrupt == 47) {
		if (pic_is_spurious(interrupt)) {
			return;                       // nothing happened: no EOI, just return 
		}
		// a real IRQ7/IRQ15: fall through to the normal EOI code at the bottom
	}

	if(interrupt == SYSCALL_INT){
		syscall_dispatch(r);
	}
	if (interrupt == 32) {
        outb(PIC1_CMD, PIC_ACK);        // EOI first! see below
        timer_tick();
        return;
    }
	if (interrupt == 33) {                  // keyboard IRQ1
		unsigned char sc = read_scan_code();

		if (sc == 0xE0) {                   // prefix for arrows, right ctrl, ...: ignore the pair 
			kbd_ext = 1;
		} else if (kbd_ext) {
			kbd_ext = 0;
		} else {
			int release = sc & 0x80;
			unsigned char code = sc & 0x7F;

			if (code == 0x2A) {             // left shift 
				if (release) {
					kbd_shift &= ~1;
				} else {
					kbd_shift |= 1;
				}
			} else if (code == 0x36) {      // right shift 
				if (release) {
					kbd_shift &= ~2;
				} else {
					kbd_shift |= 2;
				}
			} else if (!release && code == 0x3A) {
				kbd_caps = !kbd_caps;       // caps lock toggles on press 
			} else if (!release) {
				char base = kbd_us[code];
				int use_shift = (kbd_shift != 0);

				// caps lock flips the case of letters only 
				if (kbd_caps && base >= 'a' && base <= 'z') use_shift = !use_shift;

				char c = use_shift ? kbd_us_shift[code] : base;
				if (c != 0) {
					kbd_push(c);
					process_wakeup(&kbd_wait); //wake whoever is waiting for a key
				}
			}
		}
	}

    // Acknowledge whichever PIC raised the interrupt
    if (interrupt >= PIC1_START && interrupt <= PIC2_END) {
        if (interrupt < PIC2_START) {
            outb(PIC1_CMD, PIC_ACK);
        } else {
            outb(PIC2_CMD, PIC_ACK);
            outb(PIC1_CMD, PIC_ACK);        //slave also needs master ack
        }
    }
}