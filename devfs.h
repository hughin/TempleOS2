#ifndef DEVFS_H
#define DEVFS_H

#include "vfs.h"
#include "fb.h"
#include "serial.h"
#include "keyboard.h"


static int console_write(struct vfs_node *n, unsigned int off, const void *buf, unsigned int len);
static int console_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len);
static void devfs_add(const char *name, const struct vfs_ops *ops);
static struct vfs_node *devfs_lookup(struct vfs_node *dir, const char *name);
static const struct vfs_ops devfs_dir_ops = { 0, 0, devfs_lookup };
void devfs_init(void);

#endif