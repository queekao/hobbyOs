#include "stdint.h"
#include "print.h"
#include "exception.h"
#include "irq.h"
#include "lib.h"
#include "uart.h"
void enable_timer(void);
uint32_t read_timer_status(void);
void set_timer_interval(uint32_t value);
uint32_t read_timer_freq(void);
static uint32_t timer_interval = 0;
static uint64_t ticks = 0;

void init_interrupt_controller(void)
{
    out_word(DISABLE_BASIC_IRQS, 0xffffffff);
    out_word(DISABLE_IRQS_1, 0xffffffff);
    out_word(DISABLE_IRQS_2, 0xffffffff);
    out_word(ENABLE_IRQS_2, (1 << 25)); // enable interrupt for uart (Bit Position = IRQ Number - Base IRQ of the Register)
    // out_word(ENABLE_IRQS_1, 1); // for real pi3
}

void init_timer(void)
{
#if BOARD_HAS_LEGACY_LOCAL_TIMER
    timer_interval = read_timer_freq() / 100;
    enable_timer();
    out_word(CNTP_EL0, (1 << 1));
    // FOR real pi3
    // out_word(TIMER_PREDIV, 0x7d);
    // out_word(TIMER_LOAD, 19841);
    out_word(TIMER_CTL, 0b10100010);
#else
    timer_interval = 0;
#endif
}
static void time_interrupt_handler(uint64_t spsr)
{
    // FOR real pi3 
    // uint32_t mask = in_word(TIMER_MSKIRQ);
    // if (mask & (1))
    // {
    //     ticks++; // Make sure interrupt is called each 100ms.
    //     if (ticks % 100 == 0)
    //     {
    //         printk("timer %d %x\r\n", ticks, spsr);
    //     }
    //     // set the timer value
    //     set_timer_interval(timer_interval);
    //     out_word(TIMER_ACK, 1);
    // }
    uint32_t status = read_timer_status();
    // If the control register status set.
    if (status & (1 << 2))
    {
        ticks++; // Make sure interrupt is called each 100ms.
        if (ticks % 100 == 0)
        {
            printk("timer %d %x\r\n", ticks, spsr);
        }
        // set the timer value
        set_timer_interval(timer_interval);
    }
}

static uint32_t get_irq_number(void)
{
    return in_word(IRQ_BASIC_PENDING);
}

void handler(uint64_t numid, uint64_t esr, uint64_t elr)
{
    uint32_t irq;
    switch (numid)
    {
    case SYNCHRONOUS_EXCEPTION:
        /* code */
        printk("sync error at %x: %x\r\n", elr, esr);
        while (1)
        {
        }
    case IRQ_EXCEPTION:
#if BOARD_HAS_LEGACY_LOCAL_TIMER
        // Read interrupt source register
        irq = in_word(CNTP_STATUS_EL0);

        // Bit 0 returning value for real pi3
        if (irq & (1))
        {
            time_interrupt_handler(esr);
        }
        else if (irq & (1 << 1))
        {
            time_interrupt_handler(esr);
        }
        else
        {
            irq = get_irq_number();

            if (irq & (1 << 19)) // bit 19 for IQR 57
            {
                // Check if the interrupt is pending register
                uart_handler();
            }
            else
            {
                printk("Unknown irq\r\n");
                while (1)
                {
                }
            }
        }
#else
        (void)irq;
        printk("IRQ is not configured for this board\r\n");
        while (1)
        {
        }
#endif
        break;

    default:
        printk("unknown exception numid=%d esr=%x elr=%x\r\n", numid, esr, elr);
        while (1)
        {
        }
    }
}