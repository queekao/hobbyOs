#include "stdint.h"
#include "print.h"
#include "exception.h"

void handler(uint64_t numid, uint64_t esr, uint64_t elr)
{
    switch (numid)
    {
    case SYNCHRONOUS_EXCEPTION:
        /* code */
        printk("sync error at %x: %x\r\n", elr, esr);
        while (1)
        {
        }

    default:
        printk("unknown exception\r\n");
        while (1)
        {
        }
    }
}