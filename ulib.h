#ifndef ULIB_H
#define ULIB_H

#define SYS_EXIT     2
#define SYS_OPEN     4
#define SYS_READ     5
#define SYS_WRITE_FD 6
#define SYS_CLOSE    7
#define SYS_SPAWN    8
#define SYS_WAIT     9
#define SYS_GETPID   10
#define SYS_UNLINK	 11
#define SYS_MKDIR	 12
#define SYS_RMDIR	 13
#define SYS_CHDIR	 14
#define SYS_GETCWD	 15
#define SYS_SLEEP	 16
#define SYS_PS		 17
#define O_CREATE	 1
#define O_TRUNC		 2

// int 0x80: number in eax, 3 arguments in ebx, ecx, edx, result in eax
static inline int syscall3(int num, int a, int b, int c) {
    int ret;
    __asm__ volatile ("int $0x80"
                      : "=a"(ret)
                      : "a"(num), "b"(a), "c"(b), "d"(c)
                      : "memory");
    return ret;
}

static inline int sys_chdir(const char *path){
	return syscall3(SYS_CHDIR, (int)path, 0, 0);
}

static inline int sys_getcwd(char *buf, unsigned int size) {
	return syscall3(SYS_GETCWD, (int)buf, (int)size, 0);
}

static inline int sys_getpid(void) {
	return syscall3(SYS_GETPID, 0, 0, 0);
}

static inline int sys_open(const char *path) { 
	return syscall3(SYS_OPEN, (int)path, 0, 0); 
}

static inline int sys_openf(const char *path, int flags)
{ return syscall3(SYS_OPEN, (int)path, flags, 0); }

static inline int sys_unlink(const char *path)
{ return syscall3(SYS_UNLINK, (int)path, 0, 0); }

static inline int sys_read(int fd, void *buf, unsigned int len) { 
	return syscall3(SYS_READ, fd, (int)buf, (int)len); 
}

static inline int sys_write(int fd, const void *buf, unsigned int len) { 
	return syscall3(SYS_WRITE_FD, fd, (int)buf, (int)len); 
}

static inline int sys_close(int fd) { 
	return syscall3(SYS_CLOSE, fd, 0, 0); 
}

static inline int sys_spawn(const char *path) { 
	return syscall3(SYS_SPAWN, (int)path, 0, 0); 
}

static inline int sys_wait(int pid) { 
	return syscall3(SYS_WAIT, pid, 0, 0); 
}

static inline int sys_mkdir(const char *path) { 
	return syscall3(SYS_MKDIR, (int)path, 0, 0); 
}

static inline int sys_rmdir(const char *path) { 
	return syscall3(SYS_RMDIR, (int)path, 0, 0); 
}

static inline __attribute__((noreturn)) void sys_exit(int code) {
    syscall3(SYS_EXIT, code, 0, 0);
    for (;;) { }
}

// string helpers (no libc) 
static inline unsigned int u_strlen(const char *s) {
    unsigned int n = 0;
    while (s[n]){
    	n++;
    } 
    return n;
}

static inline int u_streq(const char *a, const char *b) {
    while (*a && *a == *b) { 
    	a++; 
    	b++; 
    }

    return *a == *b;
}

static inline void u_puts(const char *s) {
	sys_write(1, s, u_strlen(s));
}

// Build text in a buffer. Each appends at `pos` and returns the new length. 
static inline unsigned int u_put_str(char *dst, unsigned int pos, const char *s)
{
    while (*s) dst[pos++] = *s++;
    return pos;
}

static inline unsigned int u_put_uint(char *dst, unsigned int pos, unsigned int n)
{
    char tmp[11];
    unsigned int t = 0;
    do {
    	tmp[t++] = (char)('0' + n % 10); n /= 10;
    } while (n);

    while (t) {
    	dst[pos++] = tmp[--t];
    }
    return pos;
}

static inline unsigned int u_put_int(char *dst, unsigned int pos, int v)
{
    if (v < 0) {
    	dst[pos++] = '-'; 
    	return u_put_uint(dst, pos, 0u - (unsigned int)v);
    }
    return u_put_uint(dst, pos, (unsigned int)v);
}

static inline int sys_sleep(unsigned int ticks){
	return syscall3(SYS_SLEEP, (int)ticks, 0, 0);
}

static inline int sys_ps(void){
	return syscall3(SYS_PS, 0, 0, 0);
}

#endif