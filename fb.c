#include "fb.h"
#include "io.h"

#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

#define FB_COLS 80
#define FB_ROWS 25

#define FB_DARK_GREY  8
#define FB_LIGHT_GREY 7
#define FB_GREEN      2
#define FB_BLACK      0
#define FB_ORANGE	  6

// The VGA text buffer is at physical 0xB8000 
char *fb = (char *) 0xC00B8000;

static unsigned int cursor = 0;   // 0 .. FB_COLS*FB_ROWS - 1 

void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT,    ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT,    pos & 0x00FF);
}

// Write one character+attribute at cell index i (0..1999). first half of cell is char, 2nd is atrributes. 
void fb_write_cell(unsigned int cell, char c, unsigned char fg, unsigned char bg){
	fb[cell*2] = c;									  
	fb[cell * 2 + 1] = (unsigned char)((bg & 0x0F) << 4) | (fg & 0x0F); //mask out higher 4 bits in fg and bg chars;
												  //then shift bg left to the higher 4 bits;
												  //then OR to combine them into one byte
}

// Move rows 1..24 up one row and blank the bottom row. 
static void fb_scroll(void) {
    for (unsigned int i = 0; i < (FB_ROWS - 1) * FB_COLS * 2; i++)
        fb[i] = fb[i + FB_COLS * 2];

    for (unsigned int col = 0; col < FB_COLS; col++)
        fb_write_cell((FB_ROWS - 1) * FB_COLS + col, ' ', FB_LIGHT_GREY, FB_BLACK);
}

// Write a string, advancing the cursor and scrolling if needed 
static int fb_write_fg(char *buf, unsigned int len, unsigned char fg) {
    for (unsigned int i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            cursor += FB_COLS - (cursor % FB_COLS);     // start of next line 
        } else if (buf[i] == '\b') {
        	cursor--;
        	fb_write_cell(cursor, ' ', fg, FB_BLACK); 	// erase prev char

        }else {
            fb_write_cell(cursor, buf[i], fg, FB_BLACK);
            cursor++;
        }

        if (cursor >= FB_COLS * FB_ROWS) {              // ran off the bottom: scroll
            fb_scroll();
            cursor = (FB_ROWS - 1) * FB_COLS;           //start of the bottom row
        }
    }

    fb_move_cursor((unsigned short)cursor);
    return (int)len;
}

/*FOR KERNEL MSGS*/
int fb_write(char *buf, unsigned int len) {
    return fb_write_fg(buf, len, FB_ORANGE);
}

// Output with a chosen foreground color (per process output) 
int fb_write_color(char *buf, unsigned int len, unsigned char fg) {
    return fb_write_fg(buf, len, fg);
}