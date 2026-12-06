#include "memory_management.h"
#include "print.h"
#include "debug.h"
#include "lib.h"
#include <stdbool.h>
#include "file.h"

static struct Page free_memory;
extern char kernel_end;
void load_pgd(uint64_t map);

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
    printk("memory size %u \r\n", size / 1024 / 1024);
}

static uint64_t *find_pgd_entry(uint64_t map, uint64_t virtual_address, int alloc, uint64_t page_attribute)
{
    uint64_t *pointer = (uint64_t *)map;
    void *address = NULL;
    unsigned int index = (virtual_address >> 39) & 0x1ff;
    if (pointer[index] & ENTRY_V)
    {
        address = (void *)P2V(PDE_ADDR(pointer[index]));
    }
    else if (alloc == 1)
    {
        address = kalloc();
        if (address != NULL)
        {
            // initialize the page
            memset(address, 0, PAGE_SIZE);
            pointer[index] = (V2P(address) | page_attribute | TABLE_ENTRY);
        }
    }
    return address;
}

static uint64_t *find_pud_entry(uint64_t map, uint64_t virtual_address, int alloc, uint64_t page_attribute)
{
    // alloc is used to tell if we create a page or not
    uint64_t *pointer = NULL;
    void *address = NULL;
    unsigned int index = (virtual_address >> 30) & 0x1ff;
    pointer = find_pgd_entry(map, virtual_address, alloc, page_attribute);
    if (pointer == NULL)
    {
        return NULL;
    }
    if (pointer[index] & ENTRY_V)
    {
        address = (void *)P2V(PDE_ADDR(pointer[index]));
    }
    else if (alloc == 1)
    {
        address = kalloc();
        if (address != NULL)
        {
            memset(address, 0, PAGE_SIZE);
            pointer[index] = (V2P(address) | page_attribute | TABLE_ENTRY);
        }
    }
    return address;
}

bool map_page(uint64_t map, uint64_t virtual_address, uint64_t page, uint64_t page_attribute)
{
    uint64_t vstart = PA_DOWN(virtual_address); // Align to 2mb page
    uint64_t *pointer = NULL;                   // use to set the page directory entry
    ASSERT((vstart & (PAGE_SIZE - 1)) == 0);
    ASSERT((page & (PAGE_SIZE - 1)) == 0);
    ASSERT(page + PAGE_SIZE <= V2P(MEMORY_END));

    pointer = find_pud_entry(map, vstart, 1, page_attribute);
    if (pointer == NULL)
    {
        return false;
    }
    unsigned int index = (vstart >> 21) & 0x1ff; // Use to find middle directory of the table
    ASSERT((pointer[index] & ENTRY_V) == 0);
    pointer[index] = (page | page_attribute | BLOCK_ENTRY);

    return true;
}

void free_page(uint64_t map, uint64_t vstart)
{
    unsigned int index;
    uint64_t *pointer = NULL;

    ASSERT(vstart & PAGE_SIZE == 0); // check vstart aligned to 2MB page boundary
    pointer = find_pud_entry(map, vstart, 0, 0);

    if (pointer != NULL)
    {
        index = (vstart >> 21) & 0x1ff;
        if (pointer[index] & ENTRY_V)
        {
            // Free the target page
            kfree(P2V(PTE_ADDR(pointer[index])));
            pointer[index] = 0;
        }
    }
}

static void free_pmd(uint64_t map)
{
    uint64_t *pgd = (uint64_t *)map;
    uint64_t *pud = NULL;
    // Each table size is 4096 bytes / 8 bytes of each entry = 512 entries
    for (int i = 0; i < 512; i++)
    {
        if (pgd[i] & ENTRY_V)
        {
            pud = (uint64_t *)P2V(PDE_ADDR(pgd[i]));
        }
        for (int j = 0; j < 512; i++)
        {
            if (pud[j] & ENTRY_V)
            {
                kfree(P2V(PDE_ADDR(pud[j])));
                pud[j] = 0;
            }
        }
    }
}

static void free_pud(uint64_t map)
{
    uint64_t *pointer = (uint64_t *)map;
    for (int i = 0; i < 512; i++)
    {
        if (pointer[i] & ENTRY_V)
        {
            (uint64_t *)P2V(PDE_ADDR(pointer[i]));
            pointer[i] = 0;
        }
    }
}

static void free_pgd(uint64_t map)
{
    kfree(map);
}

void free_vm(uint64_t map)
{
    free_page(map, 0x400000);
    // Free the page table from the bottom up (PGD → PUD → PMD → mapped memory).
    free_pmd(map);
    free_pud(map);
    free_pgd(map);
}

bool setup_uvm(uint64_t map, char *file_name)
{
    bool status = false;
    void *page = kalloc();

    if (page != NULL)
    {
        memset(page, 0, PAGE_SIZE);
        status = map_page(map, 0x400000, V2P(page), ENTRY_V | USER | NORMAL_MEMORY | ENTRY_ACCESSED);

        if (status == true)
        {
            if (load_file(file_name, (uint64_t)page) == -1)
            {
                free_vm(map);
                return false;
            }
        }
        else
        {
            kfree((uint64_t)page);
            free_vm(map);
        }
    }
    return status;
}

void switch_vm(uint64_t map)
{
    load_pgd(V2P(map));
}

void init_memory(void)
{
    free_region((uint64_t)&kernel_end, MEMORY_END);
    // checkmm(); // check memory setup successfully
}
