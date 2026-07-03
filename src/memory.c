#include "memory_management.h"
#include "print.h"
#include "debug.h"

static struct Page free_memory;
extern char kernel_end;

static void free_region(uint64_t virtual_address, uint64_t memory_end)
{
    for (uint64_t start = PA_UP(virtual_address); start + PAGE_SIZE <= memory_end; start += PAGE_SIZE)
    {
        if (start + PAGE_SIZE <= MEMORY_END)
        {
            kfree(start);
        }
    }
}

void kfree(uint64_t virtual_address)
{
    ASSERT(virtual_address % PAGE_SIZE == 0);
    ASSERT(virtual_address >= (uint64_t)&kernel_end);
    ASSERT(virtual_address + PAGE_SIZE <= MEMORY_END);

    // Collect the range within linked list
    struct Page *page_address = (struct Page *)virtual_address;
    page_address->next = free_memory.next;
    free_memory.next = page_address;
}

void *kalloc(void)
{
    struct Page *page_address = free_memory.next;
    if (page_address != NULL)
    {
        ASSERT((uint64_t)page_address % PAGE_SIZE == 0);
        ASSERT((uint64_t)page_address >= (uint64_t)&kernel_end);
        ASSERT((uint64_t)page_address + PAGE_SIZE <= MEMORY_END);

        free_memory.next = page_address->next;
    }
    return page_address;
}

void checkmm(void)
{
    struct Page *virtual_address = free_memory.next;
    uint64_t size = 0;
    uint64_t idx = 0;
    while (virtual_address != NULL)
    {
        size += PAGE_SIZE;
        printk("%d base is %x \r\n", idx++, virtual_address);
        virtual_address = virtual_address->next;
    };
    printk("memory size %u \r\n", size/1024/1024);
}

void init_memory(void)
{
    free_region((uint64_t)&kernel_end, MEMORY_END);
    checkmm(); // check memory setup successfully
}
