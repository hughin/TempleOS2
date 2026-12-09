#include "process.h"
#include "context.h"
#include "vfs.h"
#include "pfa.h"
#include "tss.h"
#include "log.h"
#include "user_enter.h"

#define PROC_PAGE_SIZE  4096u
#define PHYS_TO_VIRT(p) ((void *)((uint32_t)(p) + 0xC0000000u))
#define TIME_SLICE_TICKS 10u            // 10 ticks at 100 Hz = 100 ms
#define USER_TOP 0xC0000000u

static uint32_t slice_left = TIME_SLICE_TICKS;

extern uint32_t boot_page_directory[];

static struct process procs[MAX_PROCS];
static uint8_t kstacks[MAX_PROCS][KSTACK_SIZE] __attribute__((aligned(16)));
static uint32_t next_pid = 1;
static uint32_t scheduler_esp;	   // saved esp of the scheduler, which runs on kmains boot stack
static unsigned int last_run = 0;  // slot of the process that ran last; round robin starts after it
static uint32_t boot_cr3;		   // kernel's own page directory, saved at first start

struct process *current_process = 0;

static inline void load_cr3(uint32_t pd_phys)
{
    __asm__ volatile ("mov %0, %%cr3" : : "r"(pd_phys) : "memory");
}

static inline uint32_t read_cr3(void)
{
    uint32_t v;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(v));
    return v;
}

static void zero_page(uint32_t phys)
{
    uint8_t *p = (uint8_t *)PHYS_TO_VIRT(phys);
    for (uint32_t i = 0; i < PROC_PAGE_SIZE; i++) p[i] = 0;
}

/*Free the frames of every dead process and release its slot.
 must only run on a live context (never on a dead process's own stack/cr3). 
 called in scheduler*/
static void reap_dead(void)
{
    for (unsigned int i = 0; i < MAX_PROCS; i++) {
        struct process *p = &procs[i];
        if (p->state != PROC_DEAD) continue;

        for (unsigned int f = 0; f < PROC_FRAMES; f++) {
            if (p->frames[f]) {
                pfa_free_page(p->frames[f]);
                p->frames[f] = 0;
            }
        }
        log_printf("\nreaped process %d (free pages: %d)\n",
                   (int)p->pid, (int)pfa_free_count());

        p->pid   = 0;
        p->state = PROC_UNUSED;           /* the slot can be reused now */
    }
}

/* Is [addr, addr+len) entirely mapped, user-accessible (and writable if
 * need_write) in the CURRENT process's address space? */
int process_user_range_ok(uint32_t addr, uint32_t len, int need_write)
{
    if (!current_process) return 0;
    if (addr >= USER_TOP) return 0;
    if (len > USER_TOP - addr) return 0;
    if (len == 0) return 1;

    uint32_t *pd = (uint32_t *)PHYS_TO_VIRT(current_process->pd_phys);
    uint32_t first = addr & ~0xFFFu;
    uint32_t last  = (addr + len - 1) & ~0xFFFu;

    for (uint32_t pg = first; ; pg += 0x1000) {
        uint32_t pde = pd[pg >> 22];
        if (!(pde & 1) || !(pde & 4) || (pde & 0x80)) return 0;   // present, user, not a 4 MB page

        uint32_t *pt = (uint32_t *)PHYS_TO_VIRT(pde & ~0xFFFu);
        uint32_t pte = pt[(pg >> 12) & 0x3FF];
        if (!(pte & 1) || !(pte & 4)) return 0;                   // present and user-accessible
        if (need_write && !(pte & 2)) return 0;                   // writable 

        if (pg == last) break;
    }
    return 1;
}

unsigned char process_color(void)
{
    static const unsigned char colors[] = { 10, 11, 12, 14, 13, 9 };
    if (!current_process) return 6;                               // kernel context: orange
    return colors[(current_process->pid - 1) % (sizeof colors / sizeof colors[0])];
}

/* The first thing a new process runs, in kernel mode, on its own kernel stack.
 * switch_context "returns" here the first time the process is scheduled. */
static void process_entry(void)
{
    enter_user_mode(current_process->user_eip,
                    current_process->user_esp,
                    current_process->pd_phys);
    for (;;) { }                   // never reached 
}

struct process *process_create(const char *path)
{
    // 1. find a free slot 
    unsigned int slot = MAX_PROCS;
    for (unsigned int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].state == PROC_UNUSED) {
        	slot = i;
        	break; 
        }
    }
    if (slot == MAX_PROCS) {
    	return 0;
    }
    struct process *p = &procs[slot];

    // 2. find the program 
    struct vfs_node *prog = vfs_lookup(path);
    if (!prog || !prog->ops || !prog->ops->read) {
    	return 0;
    }
    if (prog->type != VFS_EXEC){ // data files can't be run
    	return 0;
    }          
    if (prog->size > PROC_PAGE_SIZE){ // only one code page for now 
    	return 0;
    }      

    // 3. allocate all the physical pages up front 
    uint32_t pages[PROC_FRAMES];
    unsigned int n;
    for (n = 0; n < PROC_FRAMES; n++) {
        pages[n] = pfa_alloc_page();
        if (pages[n] == 0) break;                   // 0 = out of memory 
    }
    if (n < PROC_FRAMES) {
        for (unsigned int i = 0; i < n; i++) pfa_free_page(pages[i]);
        return 0;
    }
    uint32_t code_phys    = pages[0];
    uint32_t stack_phys   = pages[1];
    uint32_t pd_phys      = pages[2];
    uint32_t pt_code_phys = pages[3];
    uint32_t pt_stack_phys = pages[4];

    for (unsigned int i = 0; i < PROC_FRAMES; i++){
    	zero_page(pages[i]);
    }

    // 4. copy the program into its code page 
    prog->ops->read(prog, 0, PHYS_TO_VIRT(code_phys), prog->size);

    //uint8_t *c = (uint8_t *)PHYS_TO_VIRT(code_phys);
    //log_printf("%s: size=%d first bytes: %x %x %x %x\n",
    //			path, (int)prog->size, c[0], c[1], c[2], c[3]);

    // 5. build the address space 
    uint32_t *pd       = (uint32_t *)PHYS_TO_VIRT(pd_phys);
    uint32_t *pt_code  = (uint32_t *)PHYS_TO_VIRT(pt_code_phys);
    uint32_t *pt_stack = (uint32_t *)PHYS_TO_VIRT(pt_stack_phys);

    for (int i = 768; i < 1024; i++){
    	pd[i] = boot_page_directory[i];   // kernel half 
    }

    pt_code[0]    = code_phys | 0x7;                // user code at virtual 0x0 
    pd[0]         = pt_code_phys | 0x7;

    pt_stack[1023] = stack_phys | 0x7;              // user stack page at 0xBFFFF000 
    pd[767]        = pt_stack_phys | 0x7;

    // 6. fill in the process structure 
    p->pid        = next_pid++;
    p->state      = PROC_READY;
    p->chan		  = 0;
    p->pd_phys    = pd_phys;
    p->kstack_top = (uint32_t)&kstacks[slot][KSTACK_SIZE];
    p->user_eip   = 0x00000000;
    p->user_esp   = 0xBFFFFFF0;
    for (unsigned int i = 0; i < PROC_FRAMES; i++){
    	p->frames[i] = pages[i];
    }

    //file descriptors: 0 = stdin, 1 = stdout, 2 - stderr, all the console
    for(int i = 0; i < MAX_FDS; i++){
    	p->fds[i].node = 0;
    	p->fds[i].offset = 0;
    }

    p->cwd[0] = '/';							//every processs starts at the root
    p->cwd[1] = '\0';

    struct vfs_node *con = vfs_lookup("/dev/console");
    if(con) {
    	p->fds[0].node = con;
    	p->fds[1].node = con;
    	p->fds[2].node = con;
    }

    /* 7. fake a saved context on the new kernel stack, so the first
     *    switch_context into this process "returns" into process_entry.
     *    Layout, low address to high:  edi esi ebx ebp | ret | (fake caller) */
    uint32_t *sp = (uint32_t *)p->kstack_top;
    *--sp = 0;                             // fake return address for process_entry
    *--sp = (uint32_t)process_entry;       // consumed by switch_context's ret      
    *--sp = 0;                             // ebp
    *--sp = 0;                             // ebx
    *--sp = 0;                             // esi
    *--sp = 0;                             // edi
    p->saved_esp = (uint32_t)sp;

    return p;
}

// SCHEDULING
/*
processes never switch directly to each other. process gives up CPU
sets its own state (READY, SLEEPING, DEAD) and calls sched(), which
switches to the scheduler. the scheduler picks next process.
*/

//give up the CPU. the caller must already have set its own state, with interrupts off

static void sched(void){
	switch_context(&current_process->saved_esp, scheduler_esp);
	//we are so back; scheduler chose us again
}

//round robin. the first READY process after the one that ran last. 
static struct process *pick_next(void){
	for(unsigned int i = 1; i <= MAX_PROCS; i++){
		struct process *p = &procs[(last_run+i) % MAX_PROCS];
		if(p->state == PROC_READY){
			return p;
		}
	}

	return 0;
}

//is any process still READY, RUNNING, SLEEPING?
static int any_alive(void){
	for(unsigned int i = 0; i < MAX_PROCS; i++){
		enum proc_state s = procs[i].state;
		if(s == PROC_READY || s == PROC_RUNNING || s == PROC_SLEEPING){
			return 1;
		}
	}
	return 0;
}

//run on kmain's boot stack. return when no process is left.
static void scheduler(void){
	for(;;){
		struct process *next = pick_next();

		if(next){
			last_run = (unsigned int)(next - procs);
			next->state = PROC_RUNNING;
			current_process = next;
			slice_left = TIME_SLICE_TICKS;

			tss_set_kernel_stack(next->kstack_top);		// its next trap lands on its own kernel stack
			load_cr3(next->pd_phys);					//its address space
			switch_context(&scheduler_esp, next->saved_esp);

			//process gave up CPU (yielded, went to sleep, or exited)
			load_cr3(boot_cr3);
			current_process = 0;
			reap_dead();
		} else if(any_alive()){
			//everyone is asleep: enable interruptsd and halt until one arrives.
			//"sti: hlt" is safe: no interrupt is taken between the two instructions
			__asm__ volatile ("sti; hlt; cli");
		} else{
			return;
		}
	}
}

void process_yield(void){
	if(!current_process){
		return;
	}
	current_process->state = PROC_READY;
	sched();
}

/*
block calling process until someone calls process_wakeup(chan).
call it in a loop that re-checks the condition, and only with interrupts off.
everything inside a sys call is: "check the condition, then sleep"
atomic, so a wakeup cant slip between and be lost
*/
void process_sleep(void *chan){
	current_process->chan = chan;
	current_process->state = PROC_SLEEPING;
	sched();
}

//make every process sleeping on chan READY. safe to call from interrupt handler
void process_wakeup(void *chan){
	for(unsigned int i = 0; i < MAX_PROCS; i++){
		if(procs[i].state == PROC_SLEEPING && procs[i].chan == chan){
			procs[i].state = PROC_READY;
			procs[i].chan = 0;
		}
	}
}

//like process_wakeup. but only for sleepers whose wake_tick is "now" or earlier.
//the timer uses it, so a process sleeping for 200 ticks is woken once, not 200 times
void process_wakeup_due(void *chan, uint32_t now){
	for(unsigned int i = 0; i < MAX_PROCS; i++){
		struct process *p = &procs[i];
		if(p->state == PROC_SLEEPING && p->chan == chan && (int)(now - p->wake_tick) >= 0){
			p->state = PROC_READY;
			p->chan = 0;
		}
	}
}


//block until process "pid" has finished
int process_wait(uint32_t pid){
	if(current_process && current_process->pid == pid){
		return -1; 								//cant wait for yourself
	}

	for(;;){
		struct process *target = 0;
		for(unsigned int i = 0; i < MAX_PROCS; i++){
			enum proc_state s = procs[i].state;
			if(procs[i].pid == pid && 
				(s == PROC_READY || s == PROC_RUNNING || s == PROC_SLEEPING)){
				target = &procs[i];
			}
		}
		if(!target){
			return 0;				//finished, already reaped, or never existed
		}

		process_sleep(target);		//process_exit wakes everyone sleeping on process
	}
}

void process_timer_tick(void){
	if(!current_process){
		return; 					//scheduler is idling
	}

	if(slice_left > 1){
		slice_left--;
		return;
	}
	slice_left = TIME_SLICE_TICKS;
	process_yield();
}

void process_start(struct process *first){
	boot_cr3 = read_cr3();

	last_run = ((unsigned int)(first - procs) + MAX_PROCS - 1) % MAX_PROCS; //so "first" runs first

	scheduler();					//returns whene every process is finished

	log_printf("all processes finished. free pages: %d\n", (int)pfa_free_count());
}

void process_exit(int code){
	log_printf("process %d exited with code %d\n", (int)current_process->pid, code);
	current_process->state = PROC_DEAD;
	process_wakeup(current_process);	//wake anyone waiting for us
	sched();							//never returns. scheduler reaps this
	for(;;){}
}

void process_dump(void){
	static const char *names[] = {"unused", "ready", "running", "sleeping", "dead"};
	log_printf("pid state \n");
	for(unsigned int i = 0; i < MAX_PROCS; i++){
		if(procs[i].state == PROC_UNUSED){
			continue;
		}
		log_printf("%d    %s\n", (int)procs[i].pid, names[procs[i].state]);
	}
}