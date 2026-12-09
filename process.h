#ifndef PROCESS_H
#define PROCESS_H

#include "stdint.h"
#include "vfs.h"

#define MAX_PROCS   8
#define KSTACK_SIZE 4096
#define PROC_FRAMES 5      // code, stack, page dir, code PT, stack PT 
#define MAX_FDS 8

enum proc_state {
    PROC_UNUSED = 0,
    PROC_READY,
    PROC_RUNNING,
    PROC_SLEEPING,
    PROC_DEAD
};

void process_yield(void);	// give up the CPU; returns when rescheduled 
void process_timer_tick(void);   // called every timer tick; may switch process 

struct open_file{
	struct vfs_node *node; // 0 = this fd is free
	uint32_t offset; //current r/w position
};

struct process {
    uint32_t        pid;
    enum proc_state state;
    void *chan; 					  // wait channel; matches sleep() w wakeup()
    uint32_t wake_tick;				  // for clock sleepers. the tick at which to wake up
    
    uint32_t pd_phys;                 //  physical address of the page directory (goes in cr3)

    uint32_t kstack_top;              //  top of this process's kernel stack (goes in tss.esp0)
    uint32_t saved_esp;               //  kernel esp saved at a context switch (used in step 2)

    uint32_t user_eip;                //  where user mode starts
    uint32_t user_esp;                //  initial user stack pointer

    uint32_t frames[PROC_FRAMES];     // every physical page this process owns, so exit can free them
    char cwd[64];					  // current working directory
    struct open_file fds[MAX_FDS];
};

extern struct process *current_process;

struct process *process_create(const char *path);   // load program, build address space; 0 on failure
void process_start(struct process *p);   			//enter user mode in p
void process_exit(int code) __attribute__((noreturn));
int process_user_range_ok(uint32_t addr, uint32_t len, int need_write);
unsigned char process_color(void);					// VGA color for the current process's output 
int process_wait(uint32_t pid);      				// block until process `pid` has finished 

void process_sleep(void *chan);						// block until process_wakeup(chan)
void process_wakeup(void *chan);					// make every process asleep on chan READY
void process_wakeup_due(void *chan, uint32_t now);	// like process_wakeup, but only sleepers whose wake_tick has come
void process_dump(void);							// print process table

#endif