// 1. Process do not send the Interrupt to register directly
// Step 1: Process → configures timer register
// Step 2: Timer hardware → sends interrupt to CPU
#include "uart.h"
#include "print.h"
#include "debug.h"
#include "lib.h"
#include "handler.h"
#include "board/board.h"
#include "memory_management.h"

void KMain(void)
{
    uint64_t value = 0x1234567890ABCDEF;
    init_uart();
    init_memory();
    write_string("Hello this is from ");
    write_string(BOARD_NAME);
    write_string("\r\n");
    printk("Test Number %d\r\n", value);
    printk("Test Number %x\r\n", value);
    printk("We are at EL %u\r\n", (uint64_t)get_el());
    init_timer();
    init_interrupt_controller();
    enable_irq();
    /// USE FOR TESTING SYNC ERROR ///
    // char *p = (char *)0xffff000000000000; // define address is considered to be char.
    // *p = 1;
    // printk("This message shouldn't be printed.\r\n");

    // ASSERT(0);
    while (1)
    {
        ;
    }
}
