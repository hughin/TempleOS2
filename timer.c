#include "timer.h"
#include "io.h"
#include "process.h"

#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43
#define PIT_BASE_HZ   1193182u
#define TIMER_HZ      100u

static volatile uint32_t ticks = 0;

void timer_init(void)
{
    uint32_t divisor = PIT_BASE_HZ / TIMER_HZ;          /* 11931 -> ~100 Hz */

    // 0x36 = channel 0, low byte then high byte, mode 3 (square wave), binary
    /* 0x36 = 0011 0110
    bit 7, 6: channel select. channel 0.
    bit 5, 4: access mode: 00 = latch cmd, 01 = low byte only, 10 = high byte only, 
    		  11 = low byte then high byte. tells PIT how to load 16bit divisor 
    		  into counters internal register
    bit 3-1 : 0 = interrupt on terminal count / one-shot, 2 = rate generator, 3 = square wave mode, 
    		  4 = software-triggered strobe, 5 = hardware-triggered strobe.)
    bit 0:  : 0 = count in binary, 1 = BCD counting

    */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, (unsigned char)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (unsigned char)((divisor >> 8) & 0xFF));
}

void timer_tick(void)
{
    ticks++;
    process_wakeup_due((void *)&ticks, ticks); //wakes only sleepers whose time has come
    process_timer_tick();
}

uint32_t timer_ticks(void)
{
    return ticks;
}

void timer_sleep(uint32_t n){
	uint32_t wake = ticks + n;
	current_process->wake_tick = wake; //tell timer when to wake us

	while((int)(ticks - wake) < 0){
		process_sleep((void*)&ticks);
	}
}