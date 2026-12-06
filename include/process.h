#ifndef _PROCESS_H
#define _PROCESS_H

#include "handler.h"
#include "file.h"
#include "lib.h"

// Layout expected by arch/handler.S: x0-x30, SP_EL0, ELR_EL1, SPSR_EL1,
// followed by padding so the initial frame is 16-byte aligned and 288 bytes.
struct TrapFrame
{
    uint64_t x[31];
    uint64_t sp_el0;
    uint64_t elr;
    uint64_t spsr;
    uint64_t reserved[2];
};

struct Process
{
    int pid;
    int state;
    uint64_t page_map; // Store in global directory table which is read by ttbr0 register (user space)
    uint64_t stack; // The stack memory holds function data (e.g. local variables, saved registers.)
    struct TrapFrame *tf; // trap frame: save context when get from el0 to el1. (CPU stack from the exception)
};

#define STACK_SIZE (2 * 1024 * 1024)
#define NUM_PROC 10
#define PROC_UNUSED 0
#define PROC_INIT 1
#define PROC_RUNNING 2
#define PROC_READY 3

void init_process(void);

#endif
