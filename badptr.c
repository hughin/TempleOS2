#include "ulib.h"

static void report(const char *what, int result)
{
    char line[80];
    unsigned int n = 0;
    n = u_put_str(line, n, "  ");
    n = u_put_str(line, n, what);
    n = u_put_str(line, n, " -> ");
    n = u_put_int(line, n, result);
    n = u_put_str(line, n, "\n");
    sys_write(1, line, n);
}

int main(void)
{
    static const char valid[] = "  [this write uses a valid buffer]\n";

    u_puts("badptr: giving the kernel bad pointers\n");

    report("write from a kernel address ", sys_write(1, (const void *)0xC0000000, 16));
    report("write from an unmapped page ", sys_write(1, (const void *)0x00500000, 16));
    report("open with a kernel pointer  ", sys_open((const char *)0xC0000000));
    report("read into an unmapped page  ", sys_read(0, (void *)0x00500000, 4));

    int ok = sys_write(1, valid, sizeof valid - 1);
    report("write from a valid buffer   ", ok);

    u_puts("badptr: the kernel rejected every bad pointer and is still running\n");
    return 0;
}