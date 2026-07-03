#ifndef _MEMORY_MANAGEMENT_H_
#define _MEMORY_MANAGEMENT_H_
#include "stdint.h"
#include <stddef.h>

struct Page {
    struct Page *next;
};

#define KERNEL_BASE 0xffff000000000000ULL
// Convert physical <-> virtual
#define P2V(p)      ((uint64_t)(p) + KERNEL_BASE)
#define V2P(v)      ((uint64_t)(v) - KERNEL_BASE)

#define MEMORY_END  P2V(0x30000000)
#define PAGE_SIZE   (2*1024*1024)

// align next and previous 2mb page
#define PA_UP(v)    ((((uint64_t)v + PAGE_SIZE - 1) >> 21) << 21) 
#define PA_DOWN(v)  (((uint64_t)v >> 21) << 21)

void *kalloc(void);
void kfree(uint64_t v);
void init_memory(void);

#endif
