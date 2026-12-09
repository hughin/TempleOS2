#include "syscall.h"
#include "fb.h"
#include "serial.h"
#include "process.h"
#include "vfs.h"
#include "timer.h"

static int copy_user_string(char *dst, const char *usrc, unsigned int max)
{
    for (unsigned int i = 0; i < max; i++) {
        if (!process_user_range_ok((uint32_t)usrc + i, 1, 0)) {
        	return -1;
        }

        dst[i] = usrc[i];
        if (dst[i] == '\0') {
        	return 0;
        }
    }
    return -1;
}

/* Turn `in` into a canonical absolute path in `out`: "." and ".." are resolved and
 * repeated or trailing slashes removed.  ("/a/b/../c//d/." -> "/a/c/d") */
static int normalize(const char *in, char *out, unsigned int max){
	unsigned int len = 1;						//out always starts with '/'
	out[0] = '/';

	const char *p = in;

	while(*p){
		while(*p == '/'){
			p++;
		}
		if(!*p){
			break;
		}

		const char *start = p;

		while(*p && *p != '/'){
			p++;
		}
		unsigned int cLen = (unsigned int)(p-start);

		if(cLen == 1 && start[0] == '.'){ 					 // . stay here
			continue;
		}
		if(cLen == 2 && start[0] == '.' && start[1] == '.'){ // .. drop last name
			while(len > 1 && out[len-1] != '/'){
				len--;
			}

			if(len > 1){
				len--;
			}

			continue;
		}

		if(len > 1){
			if(len+1 >= max){
				return -1;
			}
			out[len++] = '/';
		}
		if(len + cLen >= max){
			return -1;
		}

		for(unsigned int i = 0; i < cLen; i++){
			out[len++] = start[i];
		}
	}

	out[len] = '\0';
	return 0;
}

/* Copy a path from user memory into `out` as a canonical absolute path.
   A relative path starts from the process's current directory. */
static int user_path(char *out, const char *upath, unsigned int max){
	char raw[64];
	if(copy_user_string(raw, upath,sizeof raw) != 0){
		return -1;
	}
	if(raw[0] == '\0'){ 								//empty path
		return -1;
	}

	char joined[128];
	unsigned int n = 0;

	if(raw[0] != '/'){
		const char *c = current_process->cwd;
		while(*c && n < sizeof joined - 2){
			joined[n++] = *c++;
		}
		joined[n++] = '/';
	}
	for(unsigned int i = 0; raw[i] && n < sizeof joined - 1; i++){
		joined[n++] = raw[i];
	}
	joined[n] = '\0';

	return normalize(joined, out, max);
}

static struct open_file *get_file(int fd)
{
    if (fd < 0 || fd >= MAX_FDS) {
    	return 0;
    }
    if (!current_process->fds[fd].node) {
    	return 0;
    }

    return &current_process->fds[fd];
}

/* 
splits /tmp/a.txt into the directory /tmp and the name a.txt.
"/tmp/a.txt" -> dir "/tmp", name "a.txt". 
 Modifies `path`.  Returns -1 if there is no 
 '/' or the name is empty. */
static int split_path(char *path, const char **dir, const char **name)
{
    int last = -1;
    for (int i = 0; path[i]; i++) {
        if (path[i] == '/') {
        	last = i;
        }
    }
    if (last < 0) {
    	return -1;
    }

    if (last == 0) {                     // "/name": the directory is "/"
        *dir  = "/";
        *name = path + 1;
    } else {
        path[last] = '\0';               // cut the path in two at the last '/'
        *dir  = path;
        *name = path + last + 1;
    }
    return (*name)[0] ? 0 : -1;
}

static int sys_write(const char *buf, uint32_t len)
{
    if (!process_user_range_ok((uint32_t)buf, len, 0)) {
    	return -1;
    }

    fb_write_color((char *)buf, len, process_color());
    serial_write(SERIAL_COM1_BASE, (char *)buf, len);
    return (int)len;
}

static int sys_open(const char *upath, int flags)
{
    char path[64];
    if (user_path(path, upath, sizeof path) != 0) {
        return -1;
    }

    struct vfs_node *n = vfs_lookup(path);

    if (!n && (flags & O_CREATE)) {              /* file missing: ask its directory to create it */
        const char *dirpath, *name;
        if (split_path(path, &dirpath, &name) != 0) return -1;

        struct vfs_node *dir = vfs_lookup(dirpath);
        if (!dir || !dir->ops || !dir->ops->create) return -1;     /* e.g. the read-only "/" */
        n = dir->ops->create(dir, name, VFS_FILE);
    }
    if (!n) return -1;

    if (flags & O_TRUNC) {                       /* discard old contents */
        if (!n->ops || !n->ops->truncate) return -1;
        n->ops->truncate(n);
    }

    for (int fd = 0; fd < MAX_FDS; fd++) {
        if (!current_process->fds[fd].node) {
            current_process->fds[fd].node   = n;
            current_process->fds[fd].offset = 0;
            return fd;
        }
    }
    return -1;
}

//remove entry from dir. type is what the caller expects to remove. VFS_FILE for rm, VFS_DIR for rmdir
static int sys_unlink(const char *upath, unsigned int type)
{
    char path[64];
    if (user_path(path, upath, sizeof path) != 0) {
    	return -1;
	}

    const char *dirpath, *name;
    if (split_path(path, &dirpath, &name) != 0) {
    	return -1;
    }

    struct vfs_node *dir = vfs_lookup(dirpath);
    if (!dir || !dir->ops || !dir->ops->unlink) {
    	return -1;
    }
    return dir->ops->unlink(dir, name, type);
}

static int sys_mkdir(const char *upath)
{
    char path[64];
    if (user_path(path, upath, sizeof path) != 0) {
    	return -1;
    }

    const char *dirpath, *name;
    if (split_path(path, &dirpath, &name) != 0) {
    	return -1;
    }

    struct vfs_node *dir = vfs_lookup(dirpath);
    if (!dir || !dir->ops || !dir->ops->create) { //read only
    	return -1;
	}  
    return dir->ops->create(dir, name, VFS_DIR) ? 0 : -1;       // fails if the name exists
}

static int sys_read(int fd, void *ubuf, uint32_t len)
{
    struct open_file *f = get_file(fd);
    if (!f || !f->node->ops || !f->node->ops->read){
    	return -1;
    }
    if (!process_user_range_ok((uint32_t)ubuf, len, 1)){
    	return -1;   // kernel will write here

    }
    int n = f->node->ops->read(f->node, f->offset, ubuf, len);
    if (n > 0) {
    	f->offset += (uint32_t)n;
    }
    return n;
}

static int sys_write_fd(int fd, const void *ubuf, uint32_t len)
{
    struct open_file *f = get_file(fd);
    if (!f || !f->node->ops || !f->node->ops->write){
    	return -1;       /* e.g. read-only initfs */
    } 
    if (!process_user_range_ok((uint32_t)ubuf, len, 0)) {
    	return -1;
    }

    int n = f->node->ops->write(f->node, f->offset, ubuf, len);
    if (n > 0) {
    	f->offset += (uint32_t)n;
    }
    return n;
}

static int sys_close(int fd)
{
    struct open_file *f = get_file(fd);
    if (!f) {
    	return -1;
    }
    f->node = 0;
    f->offset = 0;
    return 0;
}

static int sys_spawn(const char *upath)
{
    char path[64];
    if (user_path(path, upath, sizeof path) != 0){
    	return -1;
    }

    struct process *p = process_create(path);
    if (!p) {
    	return -1;                   // no such file, too big, or no free slot/memory
    }
    vfs_name_copy(p->cwd, current_process->cwd, sizeof p->cwd); //child starts where parent is
    return (int)p->pid;
}

// change current dir, path must exist and be a directory
static int sys_chdir(const char *upath){
	char path[64];
	if(user_path(path, upath, sizeof path) != 0){
		return -1;
	}

	struct vfs_node *n = vfs_lookup(path);
	if(!n || n->type != VFS_DIR){
		return -1;
	}

	vfs_name_copy(current_process->cwd, path, sizeof current_process->cwd);
	return 0;
}

// copy the current directory into user's buffer; returns length or -1
static int sys_getcwd(char *ubuf, uint32_t size){
	uint32_t len = 0;
	while(current_process->cwd[len]){
		len++;
	}
	if(len + 1 > size){
		return -1;
	}
	if(!process_user_range_ok((uint32_t)ubuf, len + 1, 1)){
		return -1;
	}

	for(uint32_t i = 0; i <= len; i++){
		ubuf[i] = current_process->cwd[i];
	}

	return (int)len;
}

void syscall_dispatch(struct cpu_state *r)
{
    switch (r->eax) {                 // syscall number in eax 
    case SYS_WRITE:                   // ebx = buffer, ecx = length
        r->eax = sys_write((const char *)r->ebx, r->ecx);
        break;
    case SYS_EXIT:
    	process_exit((int)r->ebx);
    	break;
    case SYS_YIELD:
    	process_yield();
    	r->eax = 0;
    	break;
    case SYS_OPEN:
        r->eax = (uint32_t)sys_open((const char *)r->ebx, (int)r->ecx);
        break;
    case SYS_UNLINK:
        r->eax = (uint32_t)sys_unlink((const char *)r->ebx, VFS_FILE);
        break;
    case SYS_MKDIR:
    	r->eax = (uint32_t)sys_mkdir((const char *)r->ebx);
        break;
    case SYS_RMDIR:
    	 r->eax = (uint32_t)sys_unlink((const char *)r->ebx, VFS_DIR);
    	break;
    case SYS_READ:
        r->eax = (uint32_t)sys_read((int)r->ebx, (void *)r->ecx, r->edx);
        break;
    case SYS_WRITE_FD:
        r->eax = (uint32_t)sys_write_fd((int)r->ebx, (const void *)r->ecx, r->edx);
        break;
    case SYS_CLOSE:
        r->eax = (uint32_t)sys_close((int)r->ebx);
        break;
    case SYS_SPAWN:
        r->eax = (uint32_t)sys_spawn((const char *)r->ebx);
        break;
    case SYS_WAIT:
        r->eax = (uint32_t)process_wait(r->ebx);
        break;
    case SYS_GETPID:
    	r->eax = current_process->pid;
    	break;
    case SYS_CHDIR:
    	r->eax = (uint32_t)sys_chdir((const char *)r->ebx);
    	break;
    case SYS_GETCWD:
    	r->eax = (uint32_t)sys_getcwd((char *)r->ebx, r->ecx);
    	break;
    case SYS_SLEEP:
    	timer_sleep(r->ebx);		  //ebx = number of ticks
    	r->eax = 0;
    	break;
    case SYS_PS:
    	process_dump();
    	r->eax = 0;
    	break;
    default:
        r->eax = (uint32_t)-1;        // unknown syscall
    }
}