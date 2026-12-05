#include "vfs.h"
#include "fb.h"
#include "serial.h"
#include "keyboard.h"
#include "process.h"

#define DEVFS_MAX 4
static struct vfs_node devs[DEVFS_MAX];
static unsigned int ndevs = 0;
static struct vfs_node devfs_root;

static int console_write(struct vfs_node *n, unsigned int off, const void *buf, unsigned int len)
{
    (void)n; (void)off;                  /* devices have no offset */
    fb_write_color((char *)buf, len, process_color());
    serial_write(SERIAL_COM1_BASE, (char *)buf, len);
    return (int)len;
}

// Blocks until at least one key is available, then returns as many as are ready (up to len). 
static int console_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len)
{
    (void)n; (void)off;
    if (len == 0) return 0;

    char *out = (char *)buf;
    int c;

    while ((c = kbd_read_char()) < 0) {
        process_yield();                          // let other processes run 
        __asm__ volatile ("sti; hlt; cli");       // nothing to do: sleep until an interrupt 
    }
    out[0] = (char)c;

    unsigned int got = 1;
    while (got < len) {
        c = kbd_read_char();
        if (c < 0) break;
        out[got++] = (char)c;
    }
    return (int)got;
}

static const struct vfs_ops console_ops  = { console_read, console_write, 0, 0, 0, 0 };
static const struct vfs_ops keyboard_ops = { console_read, 0, 0, 0, 0, 0 };     // read-only 

static void devfs_add(const char *name, const struct vfs_ops *ops)
{
    if (ndevs >= DEVFS_MAX) return;
    struct vfs_node *n = &devs[ndevs++];
    vfs_name_copy(n->name, name, VFS_NAME_MAX);
    n->type = VFS_DEV;
    n->size = 0;
    n->ops  = ops;
    n->priv = 0;
}

static struct vfs_node *devfs_lookup(struct vfs_node *dir, const char *name)
{
    (void)dir;
    for (unsigned int i = 0; i < ndevs; i++)
        if (vfs_name_eq(devs[i].name, name)) return &devs[i];
    return 0;
}

static const struct vfs_ops devfs_dir_ops = { 0, 0, devfs_lookup, 0, 0, 0 };

void devfs_init(void)
{
    devfs_add("console",  &console_ops);
    devfs_add("keyboard", &keyboard_ops);

    vfs_name_copy(devfs_root.name, "dev", VFS_NAME_MAX);
    devfs_root.type = VFS_DIR;
    devfs_root.size = 0;
    devfs_root.ops  = &devfs_dir_ops;
    devfs_root.priv = 0;
    vfs_mount("/dev", &devfs_root);
}