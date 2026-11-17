#include "pfa.h"
#include "multiboot.h"
#include "log.h"
#include "stdint.h"
//page frame allocator
#define PAGE_SIZE 4096
#define MAX_PAGES (1024 * 1024)

// Bitmap: 1 bit per page. 1 = used, 0 = free.
static uint8_t page_bitmap[MAX_PAGES / 8];
static uint32_t total_pages = 0;

// Helper to set/clear bits
static void set_bit(uint32_t bit) {
	page_bitmap[bit / 8] |= (1 << (bit % 8)); 
}
static void clear_bit(uint32_t bit) {
	page_bitmap[bit / 8] &= ~(1 << (bit % 8));
}
static int test_bit(uint32_t bit) {
	return (page_bitmap[bit / 8] >> (bit % 8)) & 1;
}

void pfa_init(multiboot_info_t *mbinfo, uint32_t phys_start, uint32_t phys_end) {

	uint32_t mem_size = (mbinfo->mem_upper + 1024) * 1024;
    total_pages = mem_size / PAGE_SIZE;
    if (total_pages > MAX_PAGES) total_pages = MAX_PAGES;

    for (uint32_t i = 0; i < total_pages; i++) set_bit(i);

    for (uint32_t i = phys_start / PAGE_SIZE;
         i <= phys_end / PAGE_SIZE && i < total_pages; i++) {
        set_bit(i);
    }

    /* Free available RAM above 1 MB, excluding the kernel.
       Use the mmap if it looks valid, otherwise just free everything
       above 1 MB (the mem_upper fallback). */
    if (mbinfo->mmap_length > 0 && mbinfo->mmap_addr != 0) {
        uint32_t mmap_addr = mbinfo->mmap_addr + 0xC0000000;
        uint32_t mmap_end  = mmap_addr + mbinfo->mmap_length;
        for (uint32_t addr = mmap_addr; addr < mmap_end; ) {
            multiboot_memory_map_t *entry = (multiboot_memory_map_t *) addr;
            if (entry->type == 1) {
                uint32_t s = (uint32_t)(entry->addr / PAGE_SIZE);
                uint32_t e = (uint32_t)((entry->addr + entry->len) / PAGE_SIZE);
                for (uint32_t p = s; p < e && p < total_pages; p++) {
    				if (p < 0x00100000 / PAGE_SIZE) continue;   // never free low 1 MB 
    				uint32_t pa = p * PAGE_SIZE;
    				if (pa >= phys_start && pa <= phys_end) continue;
    				clear_bit(p);
				}
            }
            addr += entry->size + sizeof(entry->size);
        }
    } else {
        for (uint32_t i = 0x00100000 / PAGE_SIZE; i < total_pages; i++) {
            uint32_t pa = i * PAGE_SIZE;
            if (pa >= phys_start && pa <= phys_end) continue;
            clear_bit(i);
        }
    }

    log_printf("pfa_init: total_pages=%d\n", total_pages);
}

// Allocate a single page frame
uint32_t pfa_alloc_page() {
    for (uint32_t i = 0; i < total_pages; i++) {
        if (!test_bit(i)) {
            set_bit(i);
            return i * PAGE_SIZE; // Return physical address
        }
    }
    return 0; // Out of memory
}

void pfa_free_page(uint32_t phys_addr) {
    clear_bit(phys_addr / PAGE_SIZE);
}

void pfa_reserve(uint32_t phys_start, uint32_t phys_end){
	for(uint32_t p = phys_start / PAGE_SIZE; 
		p <= phys_end / PAGE_SIZE && p < total_pages; p++){

		set_bit(p);
	}
}

uint32_t pfa_free_count(void) {
    uint32_t n = 0;
    for (uint32_t i = 0; i < total_pages; i++)
        if (!test_bit(i)) n++;
    return n;
}