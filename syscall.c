#include "syscall.h"
#include "fb.h"
#include "serial.h"
#include "process.h"
#include "vfs.h"

#define USER_SPACE_TOP 0xC0000000u 
#define NUM_PID_COLORS (sizeof(pid_colors) / sizeof(pid_colors[0]))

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

static int sys_write(const char *buf, uint32_t len)
{
    if (!process_user_range_ok((uint32_t)buf, len, 0)) {
    	return -1;
    }

    fb_write_color((char *)buf, len, process_color());
    serial_write(SERIAL_COM1_BASE, (char *)buf, len);
    return (int)len;
}

static int sys_open(const char *upath)
{
    char path[64];
    if (copy_user_string(path, upath, sizeof path) != 0) {
    	return -1;
    }
    struct vfs_node *n = vfs_lookup(path);
    if (!n) {
    	return -1;
    }

    for (int fd = 0; fd < MAX_FDS; fd++) {
        if (!current_process->fds[fd].node) {
            current_process->fds[fd].node   = n;
            current_process->fds[fd].offset = 0;
            return fd;
        }
    }

    return -1;                                   // table full 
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
    if (copy_user_string(path, upath, sizeof path) != 0){
    	return -1;
    }

    struct process *p = process_create(path);
    if (!p) {
    	return -1;                   // no such file, too big, or no free slot/memory
    }
    return (int)p->pid;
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
        r->eax = (uint32_t)sys_open((const char *)r->ebx);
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
    default:
        r->eax = (uint32_t)-1;        // unknown syscall
    }
}