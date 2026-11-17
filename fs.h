#ifndef FS_H
#define FS_H

#define FS_MAGIC 0x46534D31u
#define FS_NAME_MAX 32
#define FS_FLAG_EXEC 1u

struct fs_super {
	unsigned int magic;
	unsigned int nfiles;
}__attribute__((packed));

// in front of every file; body follows, padded to a multiple of 4 bytes
struct fs_header {
	unsigned int magic;
	char 		 names[FS_NAME_MAX];
	unsigned int size;					// body size in bytes, before padding
	unsigned int flags;
}__attribute__((packed));


int fs_init(void *image);

#endif