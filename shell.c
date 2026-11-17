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
    print("  help            show this list\n");
    print("  ls              list files (* = program)\n");
    print("  cat <file>      print a file\n");
    print("  run <program>   start a program (add & to run in background)\n");
    print("  exit            leave the shell\n");

    print("\nThere are demos for multitasking (counter), protection (crash),\n");
    print("and syscall validation (badptr)\n");
}

/* true if every byte is printable ASCII, newline or tab */
static int is_text(const char *b, int n)
{
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)b[i];
        if (c == '\n' || c == '\t') continue;
        if (c < ' ' || c > '~') return 0;
    }
    return 1;
}

static void cmd_cat(const char *name) {
    char path[LINE_MAX + 2];
    char buf[64];

    if (make_path(path, sizeof path, name) != 0) {
        print("cat: name too long\n");
        return;
    }
    int fd = sys_open(path);
    if (fd < 0) {
        print("cat: cannot open ");
        print(path);
        print("\n");
        return;
    }

    char last = '\n';
    int n;
    while ((n = sys_read(fd, buf, sizeof buf)) > 0) {
    	if (!is_text(buf, n)) {
            print("cat: ");
            print(path);
            print(" is a binary file\n");
            sys_close(fd);
            return;
        }

        sys_write(1, buf, (unsigned int)n);
        last = buf[n - 1];
    }
    if (last != '\n') print("\n");                  /* keep the prompt on its own line */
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
    	background = 1; len--; 
    }
    while (len > 0 && arg[len - 1] == ' ') {
    	len--;
    }
    arg[len] = '\0';

    if (len == 0) {
        print("usage: run <program> [&]\n");
        return;
    }
    if (make_path(path, sizeof path, arg) != 0) {
        print("run: name too long\n");
        return;
    }

    int pid = sys_spawn(path);
    if (pid < 0) {
        print("run: cannot start ");
        print(path);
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

int main(void)
{                                                                                          
    print("templeOS 2.0 shell - type 'help'\n");

    for (;;) {
        print("> ");
        read_line();

        char *cmd = line;
        while (*cmd == ' ') cmd++;
        if (*cmd == '\0') continue;

        char *arg = split_command(cmd);

        if (u_streq(cmd, "help")) {
            cmd_help();
        } else if (u_streq(cmd, "ls")) {
            cmd_cat("/");                          /* reading "/" gives the file list (step 7) */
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
        } else {
            print("unknown command: ");
            print(cmd);
            print("\n");
        }
    }
}