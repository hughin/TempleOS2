#ifndef INCLUDE_PFA_H
#define INCLUDE_PFA_H

#include <stdint.h>
#include "multiboot.h"

void pfa_init(multiboot_info_t *mbinfo, uint32_t phys_start, uint32_t phys_end);

// Allocate a single page frame
uint32_t pfa_alloc_page(void);

void pfa_free_page(uint32_t phys_addr);
void pfa_reserve(uint32_t phys_start, uint32_t phys_end);
uint32_t pfa_free_count(void);

#endif