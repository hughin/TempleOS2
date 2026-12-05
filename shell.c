#include "ulib.h"

#define LINE_MAX 64

static char line[LINE_MAX];

static void print(const char *s) {
    sys_write(1, s, u_strlen(s));
}

// Read a line from stdin: echo it, handle backspace, strip trailing spaces. 
static void read_line(void) {
    unsigned int len = 0;

    for (;;) {
        char c;
        if (sys_read(0, &c, 1) != 1) continue;     // blocks until a key is pressed

        if (c == '\n') {
            sys_write(1, "\n", 1);
            break;
        }
        if (c == '\b') {
            if (len > 0) { len--; sys_write(1, "\b", 1); }
            continue;
        }
        if (c < ' ') continue;                     // ignore tab, escape, ... 

        if (len < LINE_MAX - 1) {
            line[len++] = c;
            sys_write(1, &c, 1);                   // echo 
        }
    }

    while (len > 0 && line[len - 1] == ' ') len--;
    line[len] = '\0';
}

// Split "cmd arg" at the first space: terminates cmd, returns a pointer to arg.
static char *split_command(char *s) {
    while (*s && *s != ' ') s++;
    if (*s == ' ') {
        *s++ = '\0';
        while (*s == ' ') s++;
    }
    return s;
}

// "hello.txt" -> "/hello.txt"; names that already start with '/' are kept.
static int make_path(char *dst, unsigned int max, const char *name) {
    unsigned int n = 0;
    if (name[0] != '/') dst[n++] = '/';
    while (*name) {
        if (n >= max - 1) return -1;
        dst[n++] = *name++;
    }
    dst[n] = '\0';
    return 0;
}

static void cmd_help(void) {
    print("commands:\n");
    print("  help                      show this list\n");
    print("  ls [dir]                  list files (default: current)\n");
    print("  cd [dir]                  change directory (default goes to /)\n");
    print("  pwd                       show the current directory\n");
    print("  cat <file>                print a file\n");
    print("  echo <text> [> <path>]    print text, or write to a file\n");
    print("  mkdir <path>              make a directory (only in /tmp)\n");
    print("  rm <path>                 delete a file (only in /tmp)\n");
    print("  rmdir <path>              delete an empty directory\n");
    print("  run <path><program>       start a program (add & to run in background)\n");
    print("  exit                      leave the shell\n");
    print("\nThere are demos for multitasking (counter), protection (crash),\n");
    print("and syscall validation (badptr)\n");
}

/* true if every byte is printable ASCII, newline or tab */
/*
static int is_text(const char *b, int n)
{
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)b[i];
        if (c == '\n' || c == '\t') continue;
        if (c < ' ' || c > '~') return 0;
    }
    return 1;
}*/

static void cmd_cat(const char *name) {
    char buf[64];

    int fd = sys_open(name);
    if(fd < 0) {
    	print("cat: cannot open ");
    	print(name);
    	print("\n");
    	return;
    }

    char last = '\n';
    int n;

    while ((n = sys_read(fd, buf, sizeof buf)) > 0) {
        sys_write(1, buf, (unsigned int)n);
        last = buf[n - 1];
    }
    if (last != '\n') {
    	print("\n");
    	}                  // keep prompt on own line 
    sys_close(fd);
}

static void cmd_run(char *arg)
{
    char path[LINE_MAX + 2];
    int background = 0;

    /* strip trailing spaces, an optional '&', then spaces again */
    unsigned int len = u_strlen(arg);
    while (len > 0 && arg[len - 1] == ' '){
    	len--;
    }
    if (len > 0 && arg[len - 1] == '&') {
    	background = 1; 
    	len--; 
    }
    while (len > 0 && arg[len - 1] == ' ') {
    	len--;
    }
    arg[len] = '\0';

    if(len == 0){
    	print("usage: run <program> [&]\n");
    	return;
    }

    // bare name is looked up in "/", name containing '/' is used as typed
    int has_slash = 0;
    for(unsigned int i = 0; arg[i]; i++){
    	if(arg[i] == '/'){
    		has_slash = 1;
    	}
    }

    const char *target = arg;
    if(!has_slash){
    	if(make_path(path, sizeof path, arg) != 0){
    		print("run: name too long\n");
    		return;
    	}
    	target = path;
    }

    int pid = sys_spawn(target);
    if (pid < 0) {
        print("run: cannot start ");
        print(target);
        print("\n");
        return;
    }

    if (background) {
        char msg[40];
        unsigned int n = 0;
        n = u_put_str(msg, n, "[started pid ");
        n = u_put_uint(msg, n, (unsigned int)pid);
        n = u_put_str(msg, n, "]\n");
        sys_write(1, msg, n);
    } else {
        sys_wait(pid);
    }
}

/* echo text            -> prints it
 * echo text > /path    -> writes it into a file (created/replaced) */
static void cmd_echo(char *arg)
{
    char *gt = arg;
    while (*gt && *gt != '>') gt++;

    if (!*gt) {                          // no redirect: just print the text
        print(arg);
        print("\n");
        return;
    }

    *gt = '\0';                          // split into "text" and "target"
    char *target = gt + 1;
    while (*target == ' ') target++;

    unsigned int len = u_strlen(arg);
    while (len > 0 && arg[len - 1] == ' ') len--;
    arg[len] = '\0';

    int fd = sys_openf(target, O_CREATE | O_TRUNC);
    if (fd < 0) {
        print("echo: cannot write ");
        print(target);
        print("\n");
        return;
    }
    sys_write(fd, arg, len);
    sys_write(fd, "\n", 1);
    sys_close(fd);
}

static void cmd_rm(const char *path)
{
    if (*path == '\0') {
        print("usage: rm <path>\n");
        return;
    }
    if (sys_unlink(path) < 0) {
        print("rm: cannot remove ");
        print(path);
        print("\n");
    }
}

static void cmd_mkdir(const char *path) {
	if(*path == '\0') {
		print("usage: mkdir <path>\n");
		return;
	}
	if(sys_mkdir(path) < 0) {
		print("mkdir: cannot create ");
		print(path);
		print("\n");
	}
}

static void cmd_rmdir(const char *path){
	if(*path == '\0'){
		print("usage: rmdir <path>\n");
		return;
	}
	if(sys_rmdir(path) < 0){
		print("rmdir: cannot remove ");
		print(path);
		print(" (not an empty directory?)\n");
	}
}

static void cmd_cd(const char *path){
	if(*path == '\0'){						//plain "cd" goes to the root
		path = "/";
	}
	if(sys_chdir(path) < 0){
		print("cd: not a directory: ");
		print(path);
		print("\n");
	}
}

static void cmd_pwd(void){
	char cwd[64];
	if(sys_getcwd(cwd, sizeof cwd) < 0){
		print("pwd: failed\n");
		return;
	}
	print(cwd);
	print("\n");
}

static void show_prompt(void){
	char cwd[64];
	if(sys_getcwd(cwd, sizeof cwd) < 0){
		cwd[0] = '?';
		cwd[1] = '\0';
	}
	print(cwd);
	print("> ");
}

int main(void)
{                                                                                          
    print("templeOS 2.0 shell - type 'help'\n");

    for (;;) {
        show_prompt();
        read_line();

        char *cmd = line;
        while (*cmd == ' ') cmd++;
        if (*cmd == '\0') continue;

        char *arg = split_command(cmd);

        if (u_streq(cmd, "help")) {
            cmd_help();
        } else if (u_streq(cmd, "ls")) {
            cmd_cat(*arg ? arg : ".");
        } else if (u_streq(cmd, "cd")) {
            cmd_cd(arg);
        } else if (u_streq(cmd, "pwd")) {
            cmd_pwd();                       
        } else if (u_streq(cmd, "cat")) {
            if (*arg) {
            	cmd_cat(arg);
            } else {
            	print("usage: cat <file>\n");
        	}
        } else if (u_streq(cmd, "run")) {
            cmd_run(arg);
        } else if (u_streq(cmd, "exit")) {
            return 0;
        } else if (u_streq(cmd, "echo")) {
            cmd_echo(arg);
        } else if (u_streq(cmd, "rm")) {
            cmd_rm(arg); 
        } else if (u_streq(cmd, "mkdir")) {
        	cmd_mkdir(arg);
        } else if (u_streq(cmd, "rmdir")) {
        	cmd_rmdir(arg);
        } else {
            print("unknown command: ");
            print(cmd);
            print("\n");
        }
    }
}