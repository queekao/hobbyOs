#include "syscall.h"
#include "print.h"
#include "stddef.h"
#include <stdbool.h>
#include "handler.h"
#include "process.h"

static SYSTEMCALL system_calls[10];
static uint8_t system_call_arg_counts[10];

#define USER_ADDRESS_START 0x400000ULL
#define USER_ADDRESS_END 0x800000ULL
#define WRITE_BUFFER_SIZE 128

static bool is_user_range(uint64_t address, uint64_t size)
{
    return address >= USER_ADDRESS_START && address <= USER_ADDRESS_END &&
           size <= USER_ADDRESS_END - address;
}

static bool copy_user_u64(uint64_t address, uint64_t *value)
{
    if (!is_user_range(address, sizeof(*value)))
    {
        return false;
    }

    // LDTR uses EL0 access permissions, so EL1 can safely read user memory
    // even when Privileged Access Never (PAN) is active.
    __asm__ volatile("ldtr %0, [%1]" : "=r"(*value) : "r"(address) : "memory");
    return true;
}

static bool copy_user_bytes(uint64_t address, char *buffer, uint64_t size)
{
    if (!is_user_range(address, size))
    {
        return false;
    }

    for (uint64_t i = 0; i < size; i++)
    {
        uint32_t byte;
        uint64_t source = address + i;
        // Load one byte from the user virtual address in source into byte.
        // "memory" is a compiler clobber
        __asm__ volatile("ldtrb %w0, [%1]" : "=r"(byte) : "r"(source) : "memory");
        buffer[i] = (char)byte;
    }
    return true;
}

static int sys_write(int64_t *argptr)
{
    // sys_write we use in the user mode
    uint64_t user_buffer = (uint64_t)argptr[0];
    int64_t length = argptr[1];
    char buffer[WRITE_BUFFER_SIZE];

    if (length < 0 || !is_user_range(user_buffer, (uint64_t)length))
    {
        return -1;
    }

    uint64_t written = 0;
    while (written < (uint64_t)length)
    {
        uint64_t count = (uint64_t)length - written;
        if (count > sizeof(buffer))
        {
            count = sizeof(buffer);
        }

        // Copy user buffer into 128-byte kernel buffer
        if (!copy_user_bytes(user_buffer + written, buffer, count))
        {
            return -1;
        }
        // Print on the UART
        write_console(buffer, (int)count);
        written += count;
    }
    return (int)written;
}

static int sys_sleep(int64_t *argptr)
{
    uint64_t ticks;
    uint64_t old_ticks;
    uint64_t sleep_ticks = argptr[0];

    ticks = get_ticks();
    old_ticks = ticks;

    while (ticks - old_ticks < sleep_ticks)
    {
        sleep(-1); // waiting for ticks
        ticks = get_ticks();
    }
    return 0;
}

static int sys_exit(int64_t *argptr)
{
    exit();
    return 0;
}

static int sys_wait(int64_t *argptr)
{
    wait(argptr[0]);
    return 0;
}

void system_call(struct TrapFrame *tf)
{
    uint64_t index = tf->x[8];
    int64_t param_count = (int64_t)tf->x[0]; // the argument pass from user syscall
    uint64_t user_argptr = tf->x[1];
    uint64_t arg_value;
    int64_t args[2] = {0, 0};

    if (param_count < 0 || index >= sizeof(system_calls) / sizeof(system_calls[0]) ||
        system_calls[index] == NULL ||
        (uint64_t)param_count != system_call_arg_counts[index] ||
        (uint64_t)param_count > sizeof(args) / sizeof(args[0]) ||
        !is_user_range(user_argptr, (uint64_t)param_count * sizeof(args[0])))
    {
        // Reject invalid syscall
        tf->x[0] = (uint64_t)-1;
        return;
    }

    for (int64_t i = 0; i < param_count; i++)
    {
        if (!copy_user_u64(user_argptr + (uint64_t)i * sizeof(args[0]), &arg_value))
        {
            tf->x[0] = (uint64_t)-1;
            return;
        }
        args[i] = (int64_t)arg_value;
    }

    tf->x[0] = (uint64_t)system_calls[index](args);
}

void init_system_call(void)
{
    // Save the system call function the arg is from x0
    system_calls[0] = sys_write;
    system_call_arg_counts[0] = 2; 
    system_calls[1] = sys_sleep;
    system_call_arg_counts[1] = 1;
    system_calls[2] = sys_exit;
    system_call_arg_counts[2] = 0;
    system_calls[3] = sys_wait;
    system_call_arg_counts[3] = 1;
}
