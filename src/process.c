#include "process.h"
#include "handler.h"
#include "memory_management.h"
#include "debug.h"
#include "stddef.h"
#include "print.h"

static struct Process process_table[NUM_PROC];
static int pid_num = 1;
void pstart(struct TrapFrame *tf);

static struct Process *find_unused_process(void)
{
    struct Process *process = NULL;
    for (int i = 0; i < NUM_PROC; i++)
    {
        if (process_table[i].state == PROC_UNUSED)
        {
            process = &process_table[i];
            break;
        }
    }
    return process;
}

static void init_idle_process(void)
{
    struct Process *process;
    process = find_unused_process();
    ASSERT(process == &process_table[0]);
    process->state = PROC_RUNNING;
    process->pid = 0;
    process->page_map = P2V(read_pgd());
}

static struct Process *alloc_new_process(void)
{
    struct Process *process;

    process = find_unused_process();
    ASSERT(process == &process_table[1]);

    process->stack = (uint64_t)kalloc();
    ASSERT(process->stack != 0);
    memset((void *)process->stack, 0, PAGE_SIZE);

    process->state = PROC_INIT;
    process->pid = pid_num++;

    // Running in the el0
    process->tf = (struct TrapFrame *)(process->stack + PAGE_SIZE - sizeof(struct TrapFrame)); // set the trap frame at top of the stack for user space
    process->tf->elr = 0x400000;
    process->tf->sp_el0 = 0x800000;
    process->tf->spsr = 0;

    process->page_map = (uint64_t)kalloc();
    ASSERT(process->page_map != 0);
    memset((void *)process->page_map, 0, PAGE_SIZE);
    return process;
}

static bool init_user_process(void)
{
    struct Process *process;
    void *code_page;
    void *user_stack_page;

    process = alloc_new_process();
    ASSERT(process != NULL);

    // Load the user executable from the FAT16 root directory.
    code_page = kalloc();
    user_stack_page = kalloc();
    ASSERT(code_page != NULL);
    ASSERT(user_stack_page != NULL);

    memset(code_page, 0, PAGE_SIZE);
    memset(user_stack_page, 0, PAGE_SIZE);
    if (load_file("INIT.BIN", (uint64_t)code_page) != 0)
    {
        printk("Cannot load INIT.BIN (missing, unreadable, or larger than 2 MiB)\r\n");
        kfree((uint64_t)code_page);
        kfree((uint64_t)user_stack_page);
        kfree(process->page_map);
        kfree(process->stack);
        memset(process, 0, sizeof(*process));
        return false;
    }

    if (!map_page(process->page_map, 0x400000, V2P(code_page),
                  ENTRY_V | USER | NORMAL_MEMORY | ENTRY_ACCESSED) ||
        !map_page(process->page_map, 0x600000, V2P(user_stack_page),
                  ENTRY_V | USER | NORMAL_MEMORY | ENTRY_ACCESSED))
    {
        printk("Cannot map INIT.BIN or its user stack\r\n");
        return false;
    }

    process->tf->elr = 0x400000;
    process->tf->sp_el0 = 0x800000;
    process->state = PROC_READY;
    return true;
}

void launch(void)
{
    switch_vm(process_table[1].page_map);
    pstart(process_table[1].tf);
}

void init_process(void)
{
    init_idle_process();
    if (!init_user_process())
    {
        return;
    }
    launch();
}
