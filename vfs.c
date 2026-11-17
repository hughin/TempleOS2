//virtual file system
#include "vfs.h"

#define VFS_MAX_MOUNTS 8
#define VFS_PATH_MAX   32

struct mount {
    char             path[VFS_PATH_MAX];
    struct vfs_node *root;
};

static struct mount mounts[VFS_MAX_MOUNTS];
static unsigned int nmounts = 0;

int vfs_name_eq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

void vfs_name_copy(char *dst, const char *src, unsigned int max)
{
    unsigned int i = 0;
    while (i < max - 1 && src[i]) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static int str_len(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

int vfs_mount(const char *path, struct vfs_node *root)
{
    if (nmounts >= VFS_MAX_MOUNTS) return -1;
    vfs_name_copy(mounts[nmounts].path, path, VFS_PATH_MAX);
    mounts[nmounts].root = root;
    nmounts++;
    return 0;
}

/* If `path` lies under mount point `mnt`, return the length of the matched
 * prefix; otherwise -1.  "/" matches everything. */
static int prefix_match(const char *mnt, const char *path)
{
    int n = str_len(mnt);
    if (n == 1 && mnt[0] == '/') return 1;
    for (int i = 0; i < n; i++)
        if (mnt[i] != path[i]) return -1;
    if (path[n] != '\0' && path[n] != '/') return -1;   /* "/devices" is not under "/dev" */
    return n;
}

struct vfs_node *vfs_lookup(const char *path)
{
    if (!path || path[0] != '/') return 0;

    //pick longest matching mount point
    int best = -1, best_len = -1;
    for (unsigned int i = 0; i < nmounts; i++) {
        int m = prefix_match(mounts[i].path, path);
        if (m > best_len) { best = (int)i; best_len = m; }
    }
    if (best < 0) return 0;

    struct vfs_node *cur = mounts[best].root;
    const char *p = path + best_len;
    char comp[VFS_NAME_MAX];

    // walk remaining path components 
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;

        unsigned int n = 0;
        while (*p && *p != '/') {
            if (n >= VFS_NAME_MAX - 1) return 0;     /* name too long */
            comp[n++] = *p++;
        }
        comp[n] = 0;

        if (cur->type != VFS_DIR || !cur->ops || !cur->ops->lookup) return 0;
        cur = cur->ops->lookup(cur, comp);
        if (!cur) return 0;
    }
    return cur;
}