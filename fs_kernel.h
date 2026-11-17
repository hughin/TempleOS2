#ifndef FS_KERNEL_H
#define FS_KERNEL_H

int         fs_init(void *image);
const void *fs_find(const char *name, unsigned int *size, unsigned int *flags);
const char *fs_name_at(unsigned int idx);
unsigned int fs_flags_at(unsigned int idx);

#endif