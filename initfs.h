#ifndef INITFS_H
#define INITFS_H

#include "vfs.h"
#include "fs.h"

static int initfs_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len);
static struct vfs_node *initfs_lookup(struct vfs_node *dir, const char *name);

void initfs_init(void);

#endif