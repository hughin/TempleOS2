//virtual file system
#ifndef VFS_H
#define VFS_H

#define VFS_FILE     1
#define VFS_DIR      2
#define VFS_DEV      3
#define VFS_EXEC	 4
#define VFS_NAME_MAX 32
#define O_CREATE	 1 			// Create file if it doesn't exist
#define O_TRUNC		 2			// throw away existing contents

void ramfs_init(void);

struct vfs_node;

struct vfs_ops {
    int (*read) (struct vfs_node *n, unsigned int off, void *buf, unsigned int len);
    int (*write)(struct vfs_node *n, unsigned int off, const void *buf, unsigned int len);
    struct vfs_node *(*lookup)(struct vfs_node *dir, const char *name);
    struct vfs_node *(*create)(struct vfs_node *dir, const char *name, unsigned int type); //type is VFS_FILE or VFS_DIR
    int (*unlink)(struct vfs_node *dir, const char *name, unsigned int type); // type is whats expected to be removed
    int (*truncate)(struct vfs_node *n);
};

struct vfs_node {
    char                  name[VFS_NAME_MAX];
    unsigned int          type;
    unsigned int          size;
    const struct vfs_ops *ops;
    void                 *priv;   // file-system-specific data 
};

int              vfs_mount(const char *path, struct vfs_node *root);
struct vfs_node *vfs_lookup(const char *path);

/* small string helpers (no libc) */
int  vfs_name_eq(const char *a, const char *b);
void vfs_name_copy(char *dst, const char *src, unsigned int max);

// the two file systems
void initfs_init(void);   // read-only image, mounted at "/"  
void devfs_init(void);    // devices, mounted at "/dev"       

#endif