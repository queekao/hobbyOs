#include "process.h"
#include "handler.h"
#include "memory_management.h"
#include "debug.h"
#include "stddef.h"
#include "print.h"
#include "lib.h"

static struct Process process_table[NUM_PROC];
static int pid_num = 1;
static struct ProcessControl pc;
void pstart(struct TrapFrame *tf);

struct ProcessControl *get_pc()
{
    return &pc;
}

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
    struct ProcessControl *process_control;
    process = find_unused_process();
    ASSERT(process == &process_table[0]);
    process->state = PROC_RUNNING;
    process->pid = 0;
    process->page_map = P2V(read_pgd());

    process_control = get_pc();
    process_control->current_process = process;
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

    process->context = process->stack + PAGE_SIZE - sizeof(struct TrapFrame) - 12 * 8; // place the trapFrame at the stack's top
    *(uint64_t *)(process->context + 11 * 8) = (uint64_t)trap_return; // trap_return loaded into x30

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

// Put the init.bin process into ready_list of the processes
static bool init_user_process(void)
{
    struct Process *process;
    struct ProcessControl *process_control;
    struct HeadList *list;

    void *code_page;
    void *user_stack_page;

    process = alloc_new_process();
    process_control = get_pc();
    ASSERT(process != NULL);
    ASSERT(process_control != NULL);
    list = &process_control->ready_list;
    process->state = PROC_READY;
    append_list_tail(list, (struct List *)process);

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

// void launch(void)
// {
//     switch_vm(process_table[1].page_map);
//     pstart(process_table[1].tf); // switch stack pointer to process 1's trapframe
// }

void init_process(void)
{
    init_idle_process();
    if (!init_user_process())
    {
        return;
    }
    // launch();
}

static void switch_process(struct Process *prev, struct Process *current)
{
    switch_vm(current->page_map); // switch to process 1's page
    swap(&prev->context, current->context);
}

static void schedule(void)
{
    struct Process *prev_proc;
    struct Process *current_proc;
    struct ProcessControl *process_control;
    struct HeadList *list;

    process_control = get_pc();
    list = &process_control->ready_list;
    prev_proc = process_control->current_process;

    if (is_list_empty(list))
    {
        current_proc = &process_table[0];
    }
    else
    {
        current_proc = (struct Process *)remove_list_head(list);
    }
    current_proc->state = PROC_RUNNING;
    process_control->current_process = current_proc;

    switch_process(prev_proc, current_proc);
}

void yield()
{
    struct Process *process;
    struct ProcessControl *process_control;
    struct HeadList *list;

    process_control = get_pc();
    list = &process_control->ready_list;

    if (is_list_empty(list))
    {
        return;
    }

    process = process_control->current_process;
    process->state = PROC_READY;

    if (process->pid != 0)
    {
        append_list_tail(list, (struct List *)process);
    }

    schedule();
}

void sleep(int wait)
{
    struct Process *process;
    struct ProcessControl *process_control;

    process_control = get_pc();
    process = process_control->current_process;
    process->state = PROC_SLEEP;
    process->wait = wait;

    append_list_tail(&process_control->wait_list, (struct List *)process);
    schedule();
}

void wake_up(int wait)
{
    struct Process *process;
    struct ProcessControl *process_control;
    struct HeadList *ready_list;
    struct HeadList *wait_list;

    process_control = get_pc();
    ready_list = &process_control->ready_list;
    wait_list = &process_control->wait_list;

    process = (struct Process*)remove_list(wait_list, wait);
    
    while (process != NULL)
    {
        process->state = PROC_READY;
        append_list_tail(ready_list, (struct List*)process);
        process = (struct Process *)remove_list(wait_list, wait);
    }
}

void exit(void)
{
    struct Process *process;
    struct ProcessControl *process_control;

    process_control = get_pc();
    process = process_control->current_process;
    process->state = PROC_KILLED;
    process->wait = process->pid;

    append_list_tail(&process_control->kill_list, (struct List *)process);

    wake_up(-3);
    schedule();
}

void wait(int pid) {
    struct Process *process;
    struct ProcessControl *process_control;
    struct HeadList *list;

    process_control = get_pc();
    list = &process_control->kill_list;

    while (1)
    {
        if(!is_list_empty(list)) {
            process = (struct Process *)remove_list(list, pid);
            if (process != NULL) {
                // Clear up the process
                ASSERT(process->state == PROC_KILLED);
                kfree(process->stack);
                free_vm(process->page_map);
                memset(process, 0, sizeof(struct Process));
                break;
            }
        }
        sleep(-3);
    }
}