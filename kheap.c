#include "kheap.h"
#include "log.h"

/* K&R-style (the C programming language book) header. The union forces alignment.
free list allocator: circular linked list of memory blocks, each one having a header
to record its size and a pointer to the next free block. malloc walks list looking 
for a big enough block, splits if too big, and returns payload. free walks the list,
inserts returned block in the right place, and coalesces it with neighbors if they are
also free. */

typedef long Align;
union header {
    struct {
        union header *ptr;   // next block on free list 
        uint32_t size;       // size of this block in units 
    } s;
    Align x;
};
typedef union header Header;

// Static arena: 64 KB in .bss. Already mapped, zero-initialized. 
#define ARENA_SIZE (64 * 1024)
static uint8_t heap_arena[ARENA_SIZE] __attribute__((aligned(16)));

static Header base;
static Header *freep = 0;

void kheap_init(void)
{
    Header *p = (Header *) heap_arena;
    uint32_t units = ARENA_SIZE / sizeof(Header);

    base.s.ptr = freep = p; //block after base is the arena block; 
    						//start seaching for free space at the arena block
    base.s.size = 0;

    p->s.size = units;
    p->s.ptr = &base;

    log_printf("kheap: arena at %x, %d units\n", (uint32_t)heap_arena, units);
}

void *kmalloc(uint32_t nbytes)
{
    Header *p, *prevp;
    uint32_t nunits;

    if (nbytes == 0) return 0;
    if (freep == 0) return 0;   // not initialized 

    // header + payload, rounded up to header units 
    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

    prevp = freep;
    for (p = prevp->s.ptr; ; prevp = p, p = p->s.ptr) {
        if (p->s.size >= nunits) {
            if (p->s.size == nunits) {
                prevp->s.ptr = p->s.ptr;
            } else {
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }
            freep = prevp;
            return (void *)(p + 1);
        }
        if (p == freep) {
            return 0;           // no space left 
        }
    }
}

void kfree(void *ap)
{
    Header *bp, *p;

    if (ap == 0) return;

    bp = (Header *)ap - 1;      // point to block header 

    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
            break;
    }

    if (bp + bp->s.size == p->s.ptr) {
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else {
        bp->s.ptr = p->s.ptr;
    }

    if (p + p->s.size == bp) {
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else {
        p->s.ptr = bp;
    }

    freep = p;
}


