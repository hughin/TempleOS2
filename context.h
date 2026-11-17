#ifndef CONTEXT_H
#define CONTEXT_H

#include "stdint.h"

// defined in context_switch.s 
void switch_context(uint32_t *old_esp_save, uint32_t new_esp);

#endif