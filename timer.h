#ifndef TIMER_H
#define TIMER_H

#include "stdint.h"

void     timer_init(void);      // program the PIT to fire IRQ0 at ~100 Hz
void     timer_tick(void);      // called from the IRQ0 handler           
uint32_t timer_ticks(void);     // ticks since boot
void timer_sleep(uint32_t n);	// demo for sleeping processes

#endif