#include "fs.h"
#include "fs_kernel.h"

static unsigned char *fs_base = 0;

static int name_eq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int fs_init(void *image)
{
    struct fs_super *sb = (struct fs_super *)image;
    if (sb->magic != FS_MAGIC) {
    	return -1;
	}
    fs_base = (unsigned char *)image;
    return 0;
}

// header of the idx-th file (0-based), or 0 
static struct fs_header *header_at(unsigned int idx)
{
    if (!fs_base) {
    	return 0;
    }
    struct fs_super *sb = (struct fs_super *)fs_base;
    unsigned char *p = fs_base + sizeof(struct fs_super);

    for (unsigned int i = 0; i < sb->nfiles; i++) {
        struct fs_header *h = (struct fs_header *)p;
        if (h->magic != FS_MAGIC) { 				// corrupt image 
        	return 0;
        }          
        if (i == idx) {
        	return h;
        }
        //(h->size + 3) & ~3u masks off the lower 2 bits giving h->size rounded up to nearest multiple of 4
        p += sizeof(struct fs_header) + ((h->size + 3) & ~3u);
    }
    return 0;
}

// returns pointer to the file body (or 0), and writes its size and flags
const void *fs_find(const char *name, unsigned int *size, unsigned int *flags)
{
    for (unsigned int i = 0; ; i++) {
        struct fs_header *h = header_at(i);
        if (!h) {
        	return 0;
        }
        if (name_eq(h->names, name)) {
            *size  = h->size;
            *flags = h->flags;
            return (unsigned char *)h + sizeof(struct fs_header);
        }
    }
}

// name of the idx-th file (0-based), or 0 if there is none
const char *fs_name_at(unsigned int idx)
{
    struct fs_header *h = header_at(idx);
    return h ? h->names : 0;
}

unsigned int fs_flags_at(unsigned int idx)
{
    struct fs_header *h = header_at(idx);
    return h ? h->flags : 0;
}