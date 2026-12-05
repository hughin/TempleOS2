#include "vfs.h"

#define BLOCK_SIZE      512u
#define NBLOCKS         256u
#define NINODES         32u
#define NDIRECT         12u
#define MAX_FILE        (NDIRECT * BLOCK_SIZE)
#define RAMFS_NAME_MAX  28u

/* 
An inode describes 1 file or directory: type, size, 
which blocks hold its data. does not contain file's name.
*/
struct inode {
    unsigned int type;                 // 0 = free, VFS_FILE or VFS_DIR
    unsigned int size;                 // num of bytes 
    unsigned int blocks[NDIRECT];      // block numbers. 0 = not allocated
};

//directory entry: data is an array of these: name -> inode number.
struct dirent {
    unsigned int inode;                // 0 = unused slot 
    char name[RAMFS_NAME_MAX];
};

static unsigned char   storage[NBLOCKS][BLOCK_SIZE];   // the "disk"
static unsigned char   block_used[NBLOCKS];            // block bitmap. one byte per block
static struct inode    inodes[NINODES];                // inode table
static struct vfs_node vnodes[NINODES];                // VFS nodes. one per inode

static void zero(void *p, unsigned int n)
{
    unsigned char *b = (unsigned char *)p;
    for (unsigned int i = 0; i < n; i++) b[i] = 0;
}

static unsigned int str_len(const char *s)
{
    unsigned int n = 0;
    while (s[n]) n++;
    return n;
}

// ---------- blocks ---------- 

static unsigned int block_alloc(void)
{
    for (unsigned int b = 1; b < NBLOCKS; b++) {        // block 0 means "none"
        if (!block_used[b]) {
            block_used[b] = 1;
            zero(storage[b], BLOCK_SIZE);
            return b;
        }
    }
    return 0;                                           // out of space
}

static void block_free(unsigned int b)
{
    if (b) {
    	block_used[b] = 0;
    }
}

// ---------- inodes ----------

static unsigned int inode_alloc(unsigned int type)
{
    for (unsigned int i = 1; i < NINODES; i++) {        // inode 0 means "none"
        if (inodes[i].type == 0) {
            zero(&inodes[i], sizeof inodes[i]);
            inodes[i].type = type;
            return i;
        }
    }
    return 0;
}

static void inode_free_blocks(struct inode *ino)
{
    for (unsigned int i = 0; i < NDIRECT; i++) {
        if (ino->blocks[i]) {
            block_free(ino->blocks[i]);
            ino->blocks[i] = 0;
        }
    }
    ino->size = 0;
}

static void inode_release(unsigned int inum)
{
    inode_free_blocks(&inodes[inum]);
    inodes[inum].type = 0;
}

static int inode_read(struct inode *ino, unsigned int off, void *buf, unsigned int len)
{
    if (off >= ino->size) {
    	return 0;					 			// end of file
    	}                    
    if (len > ino->size - off) {
    	len = ino->size - off;
    }

    unsigned char *out = (unsigned char *)buf;
    unsigned int done = 0;
    while (done < len) {
        unsigned int pos   = off + done;
        unsigned int bi    = pos / BLOCK_SIZE;          // which block of the file; index
        unsigned int bo    = pos % BLOCK_SIZE;          // where inside that block; offset
        unsigned int chunk = BLOCK_SIZE - bo;
        if (chunk > len - done) {
        	chunk = len - done;
        }

        unsigned int blk = ino->blocks[bi];
        for (unsigned int i = 0; i < chunk; i++) {
            out[done + i] = blk ? storage[blk][bo + i] : 0;
        }
        done += chunk;
    }
    return (int)done;
}

static int inode_write(struct inode *ino, unsigned int off, const void *buf, unsigned int len)
{
    if (off > MAX_FILE) return -1;
    if (len > MAX_FILE - off) {
    	len = MAX_FILE - off;			// files have a maximum size
    }    
    if (len == 0) return 0;

    const unsigned char *in = (const unsigned char *)buf;
    unsigned int done = 0;
    while (done < len) {
        unsigned int pos   = off + done;
        unsigned int bi    = pos / BLOCK_SIZE;
        unsigned int bo    = pos % BLOCK_SIZE;
        unsigned int chunk = BLOCK_SIZE - bo;
        if (chunk > len - done) {
        	chunk = len - done;
        }

        if (ino->blocks[bi] == 0) {                     // grow the file: take a free block
            unsigned int b = block_alloc();
            if (!b) {									// "disk" full: short write
            	break;
            }                             
            ino->blocks[bi] = b;
        }
        for (unsigned int i = 0; i < chunk; i++){
            storage[ino->blocks[bi]][bo + i] = in[done + i];
        }
        done += chunk;
    }
    if (off + done > ino->size) {
    	ino->size = off + done;
    }
    return done ? (int)done : -1;
}

// ---------- the directory (a file full of dirents) ---------- 

static unsigned int dir_find(struct inode *d, const char *name)          // inode number, or 0
{
    struct dirent de;
    for (unsigned int off = 0; off < d->size; off += sizeof de) {
        inode_read(d, off, &de, sizeof de);
        if (de.inode && vfs_name_eq(de.name, name)) return de.inode;
    }
    return 0;
}

static int dir_add(struct inode *d, const char *name, unsigned int inum)
{
    struct dirent de;
    unsigned int off;
    for (off = 0; off < d->size; off += sizeof de) { // reuse a free slot if there is one
        inode_read(d, off, &de, sizeof de);
        if (de.inode == 0) {
        	break;
        }
    }
    zero(&de, sizeof de);
    de.inode = inum;
    vfs_name_copy(de.name, name, sizeof de.name);
    return inode_write(d, off, &de, sizeof de) == (int)sizeof de ? 0 : -1;
}

static void dir_remove(struct inode *d, const char *name)        // returns the removed inode, or 0
{
    struct dirent de;
    for (unsigned int off = 0; off < d->size; off += sizeof de) {
        inode_read(d, off, &de, sizeof de);
        if (de.inode && vfs_name_eq(de.name, name)) {
            de.inode = 0;                               // mark the slot free
            inode_write(d, off, &de, sizeof de);
            return;
        }
    }
}

static int dir_is_empty(struct inode *d) {
	struct dirent de;
	for(unsigned int off = 0; off < d->size; off += sizeof de){
		inode_read(d, off, &de, sizeof de);
		if(de.inode){
			return 0;
		}
	}
	return 1;
}

// ---------- VFS operations ----------

static int ramfs_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len)
{
    return inode_read((struct inode *)n->priv, off, buf, len);
}

static int ramfs_write(struct vfs_node *n, unsigned int off, const void *buf, unsigned int len)
{
    struct inode *ino = (struct inode *)n->priv;
    int r = inode_write(ino, off, buf, len);
    n->size = ino->size;
    return r;
}

static int ramfs_truncate(struct vfs_node *n)
{
    inode_free_blocks((struct inode *)n->priv);
    n->size = 0;
    return 0;
}

// Reading the directory gives one line per entry: "name\n", or "name/\n" for a subdirectory.
static int ramfs_dir_read(struct vfs_node *n, unsigned int off, void *buf, unsigned int len)
{
    struct inode *d = (struct inode *)n->priv;
    char *out = (char *)buf;
    unsigned int pos = 0, got = 0;
    struct dirent de;

    for (unsigned int o = 0; o < d->size; o += sizeof de) {
        inode_read(d, o, &de, sizeof de);
        if (!de.inode) {
        	continue;
        }

        unsigned int nlen = str_len(de.name);
        unsigned int isdir = (inodes[de.inode].type == VFS_DIR) ? 1 : 0;
        unsigned int total = nlen + isdir + 1;

        for (unsigned int k = 0; k < total; k++) {
            char ch = (k < nlen) ? de.name[k] : ((isdir && k == nlen) ? '/' : '\n');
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

static struct vfs_node *ramfs_lookup(struct vfs_node *dir, const char *name);
static struct vfs_node *ramfs_create(struct vfs_node *dir, const char *name, unsigned int type);
static int              ramfs_unlink(struct vfs_node *dir, const char *name, unsigned int type);

static const struct vfs_ops ramfs_file_ops = { ramfs_read, ramfs_write, 0, 0, 0, ramfs_truncate };
static const struct vfs_ops ramfs_dir_ops  = { ramfs_dir_read, 0, ramfs_lookup, ramfs_create, ramfs_unlink, 0 };

// Fill in (and return) the VFS node that stands for inode `inum`. 
static struct vfs_node *node_for(unsigned int inum, const char *name)
{
    struct vfs_node *n   = &vnodes[inum];
    struct inode    *ino = &inodes[inum];

    vfs_name_copy(n->name, name, VFS_NAME_MAX);
    n->type = ino->type;
    n->size = ino->size;
    n->ops  = (ino->type == VFS_DIR) ? &ramfs_dir_ops : &ramfs_file_ops;
    n->priv = ino;
    return n;
}

static struct vfs_node *ramfs_lookup(struct vfs_node *dir, const char *name)
{
    unsigned int inum = dir_find((struct inode *)dir->priv, name);
    return inum ? node_for(inum, name) : 0;
}

//type is VFS_FILE (new empty file) or VFS_DIR (new empty dir)
static struct vfs_node *ramfs_create(struct vfs_node *dir, const char *name, unsigned int type)
{
    struct inode *d = (struct inode *)dir->priv;

    if(type != VFS_FILE && type != VFS_DIR){
    	return 0;
    }
    if (name[0] == '\0' || str_len(name) >= RAMFS_NAME_MAX) {
    	return 0;
    }
    if (dir_find(d, name)) {
    	return 0;                       				// already exists
	}
    unsigned int inum = inode_alloc(type);
    if (!inum) return 0;                                // inode table full
    if (dir_add(d, name, inum) != 0) {                     // no room in the directory
        inode_release(inum);
        return 0;
    }
    return node_for(inum, name);
}

//type is what caller expects to remove
static int ramfs_unlink(struct vfs_node *dir, const char *name, unsigned int type)
{
	struct inode *d = (struct inode*)dir->priv;
    unsigned int inum = dir_find(d, name);
    if (!inum) {
    	return -1;
    }
    if(inodes[inum].type != type){ //type mismatch; rm on directory, or rmdir on a file
    	return -1;
    }
    if(type == VFS_DIR && !dir_is_empty(&inodes[inum])){
    	return -1;
    }

    dir_remove(d, name);
    inode_release(inum);                                // free its blocks and the inode
    return 0;
}

void ramfs_init(void)
{
    block_used[0] = 1;                                  // block 0 is reserved
    unsigned int inum = inode_alloc(VFS_DIR);           // the directory mounted at /tmp
    vfs_mount("/tmp", node_for(inum, "tmp"));
}