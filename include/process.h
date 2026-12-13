#ifndef _PROCESS_H
#define _PROCESS_H

#include "file.h"
#include "lib.h"
#include "trapframe.h"

struct Process
{
    struct List *next;
    int pid;
    int state;
    int wait; // wait key to find out in the wait_list
    uint64_t context;
    uint64_t page_map; // Store in global directory table which is read by ttbr0 register (user space)
    uint64_t stack; // The stack memory holds function data (e.g. local variables, saved registers.)
    struct TrapFrame *tf; // trap frame: save context when get from el0 to el1. (CPU stack from the exception)
};

struct ProcessControl
{
    struct Process *current_process;
    struct HeadList ready_list;
    struct HeadList wait_list;
    struct HeadList kill_list;
};

#define STACK_SIZE (2 * 1024 * 1024)
#define NUM_PROC 10
#define PROC_UNUSED 0
#define PROC_INIT 1
#define PROC_RUNNING 2
#define PROC_READY 3
#define PROC_SLEEP 4
#define PROC_KILLED 5

void init_process(void);
struct ProcessControl *get_pc(void);
void yield(void);
void swap(uint64_t *prev, uint64_t next);
void trap_return(void);
void sleep(int wait);
void wait(int wait);
void exit(void);
void wake_up(int wait);
uint64_t get_ticks(void);

#endif
