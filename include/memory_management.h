#ifndef _MEMORY_MANAGEMENT_H_
#define _MEMORY_MANAGEMENT_H_
#include "stdint.h"
#include <stddef.h>
#include <stdbool.h>

struct Page {
    struct Page *next;
};

#define KERNEL_BASE 0xffff000000000000ULL
// Convert physical <-> virtual
#define P2V(p)          ((uint64_t)(p) + KERNEL_BASE)
#define V2P(v)          ((uint64_t)(v) - KERNEL_BASE)

#define MEMORY_END      P2V(0x30000000)
#define PAGE_SIZE       (2*1024*1024) // 2 MB block size (2^21 bytes) for PMD block mapping.

// align next and previous 2mb page
#define PA_UP(v)        ((((uint64_t)v + PAGE_SIZE - 1) >> 21) << 21) 
#define PA_DOWN(v)      (((uint64_t)v >> 21) << 21)

// Retrieve the address of next level page(Tell MMU how to map the data)
#define PDE_ADDR(p)     ((uint64_t)p & 0xfffffffff000) // page table entry
#define PTE_ADDR(p)     ((uint64_t)p & 0xffffffe00000) // page direcotry entry

#define ENTRY_V         (1 << 0)
#define TABLE_ENTRY     (1 << 1)
#define BLOCK_ENTRY     (0 << 1)
#define ENTRY_ACCESSED  (1 << 10)
#define USER_ACCESS     (1ULL << 6) // AP[2:1] = 01: EL0 and EL1 read/write
#define USER            USER_ACCESS
#define NORMAL_MEMORY   (1 << 2)
#define DEVICE_MEMORY   (0 << 2)

void *kalloc(void);
void kfree(uint64_t v);
void init_memory(void);
bool map_page(uint64_t map, uint64_t virtual_address, uint64_t page, uint64_t page_attribute);
void switch_vm(uint64_t map);
bool setup_uvm(uint64_t map, char *file_name);
void free_page(uint64_t map, uint64_t vstart);
void free_vm(uint64_t map);
uint64_t read_pgd(void);

#endif
