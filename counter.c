#include "ulib.h"

#define STEPS 10u
#define DELAY 6000000u      // busy-wait iterations between lines 

int main(void)
{
    unsigned int pid = (unsigned int)sys_getpid();

    for (unsigned int i = 1; i <= STEPS; i++) {
        for (volatile unsigned int d = 0; d < DELAY; d++) { }

        char line[64];
        unsigned int n = 0;
        n = u_put_str(line, n, "counter (pid ");
        n = u_put_uint(line, n, pid);
        n = u_put_str(line, n, "): step ");
        n = u_put_uint(line, n, i);
        n = u_put_str(line, n, " of ");
        n = u_put_uint(line, n, STEPS);
        n = u_put_str(line, n, "\n");
        sys_write(1, line, n);       // one write per line 
    }
    return 0;
}