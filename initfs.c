#include "vfs.h"
#include "fs.h"
#include "fs_kernel.h"


#define INITFS_MAX_NODES 16
static struct vfs_node pool[INITFS_MAX_NODES];
static unsigned int pool_used = 0;
static struct vfs_node initfs_root;

static int initfs_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len)
{
    if (off >= n->size) return 0;                    // end of file 
    if (len > n->size - off) len = n->size - off;
    const unsigned char *src = (const unsigned char *)n->priv;
    unsigned char *dst = (unsigned char *)buf;
    for (unsigned int i = 0; i < len; i++) dst[i] = src[off + i];
    return (int)len;
}

// Reading "/" produces "name\n" for each file: "name\n", or "name*\n" for programs. 
static int initfs_dir_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len)
{
    (void)n;
    char *out = (char *)buf;
    unsigned int pos = 0, got = 0;

    for (unsigned int i = 0; ; i++) {
        const char *name = fs_name_at(i);
        if (!name) {
        	break;
        }

        unsigned int nlen = 0;
        while (name[nlen]){
        	nlen++;
        }
        unsigned int exec  = (fs_flags_at(i) & FS_FLAG_EXEC) ? 1 : 0;
        unsigned int total = nlen + exec + 1;

        for (unsigned int k = 0; k < total; k++) {
            char ch = (k < nlen) ? name[k] : ((exec && k == nlen) ? '*' : '\n');
            if (pos >= off && got < len) {
            	out[got++] = ch;
            }

            pos++;

        }
        if (got == len) {
        	break;
        }
    }
    return (int)got;
}

static const struct vfs_ops initfs_file_ops = { initfs_read, 0, 0 };   // write = 0: read-only 

static struct vfs_node *initfs_lookup(struct vfs_node *dir, const char *name)
{
    (void)dir;
    unsigned int size, flags;
    const void *body = fs_find(name, &size, &flags);
    if (!body) {
    	return 0;
    }
    /* reuse the node if we've already handed it out */
    for (unsigned int i = 0; i < pool_used; i++)
        if (vfs_name_eq(pool[i].name, name)) return &pool[i];

    if (pool_used >= INITFS_MAX_NODES) return 0;
    struct vfs_node *n = &pool[pool_used++];
    vfs_name_copy(n->name, name, VFS_NAME_MAX);
    n->type = (flags & FS_FLAG_EXEC) ? VFS_EXEC : VFS_FILE;
    n->size = size;
    n->ops  = &initfs_file_ops;
    n->priv = (void *)body;
    return n;
}

static const struct vfs_ops initfs_dir_ops = { initfs_dir_read, 0, initfs_lookup };

void initfs_init(void)
{
    vfs_name_copy(initfs_root.name, "/", VFS_NAME_MAX);
    initfs_root.type = VFS_DIR;
    initfs_root.size = 0;
    initfs_root.ops  = &initfs_dir_ops;
    initfs_root.priv = 0;
    vfs_mount("/", &initfs_root);
}