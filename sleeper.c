#include "ulib.h"

#define NAPS		5u
#define NAP_TICKS	200u 		//200 ticks at 100 Hz = 2 sec

int main(void){
	unsigned int pid = (unsigned int)sys_getpid();

	for(unsigned int i = 1; i <= NAPS; i++){
		sys_sleep(NAP_TICKS);		//Process asleep, not spinning

		char line[64];
		unsigned int n = 0;

		n = u_put_str(line, n, "sleeper (pid ");
		n = u_put_uint(line, n, pid);
		n = u_put_str(line, n, "): woke up ");
		n = u_put_uint(line, n, i);
		n = u_put_str(line, n, " of ");
		n = u_put_uint(line, n, NAPS);
		n = u_put_str(line, n, "\n");
		sys_write(1, line, n);
	}

	return 0;
}