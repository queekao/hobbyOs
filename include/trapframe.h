#ifndef _TRAPFRAME_H
#define _TRAPFRAME_H

#include <stdint.h>

struct TrapFrame
{
    uint64_t x[31];
    uint64_t sp_el0;
    uint64_t elr;
    uint64_t spsr;
    uint64_t trapno;
    uint64_t esr;
};

#endif
