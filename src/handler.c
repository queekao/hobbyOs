#include "stdint.h"
#include "print.h"
#include "exception.h"
#include "irq.h"
#include "lib.h"
#include "uart.h"
#include "handler.h"
#include "syscall.h"
#include "process.h"
void enable_timer(void);
uint32_t read_timer_status(void);
void set_timer_interval(uint32_t value);
uint32_t read_timer_freq(void);
static uint32_t timer_interval = 0;
static uint64_t ticks = 0;

void init_interrupt_controller(void)
{
#if defined(BOARD_PI3)
    out_word(DISABLE_BASIC_IRQS, 0xffffffff);
    out_word(DISABLE_IRQS_1, 0xffffffff);
    out_word(DISABLE_IRQS_2, 0xffffffff);
#if BOARD_PI3_USES_SYSTEM_TIMER
    out_word(ENABLE_IRQS_1, 1);
#endif
    out_word(ENABLE_IRQS_2, (1 << 25)); // enable interrupt for uart (Bit Position = IRQ Number - Base IRQ of the Register)
#elif defined(BOARD_PI5)
    out_word(GICD_CTLR, 0);
    out_word(GICD_IPRIORITYR + ((TIMER_IRQ / 4) * 4), 0x80808080);
    out_word(GICD_ISENABLER0, (1U << TIMER_IRQ));
    out_word(GICD_CTLR, 1);

    out_word(GICC_PMR, 0xff);
    out_word(GICC_CTLR, 1);
#endif
}

void init_timer(void)
{
#if defined(BOARD_PI3)
    timer_interval = read_timer_freq() / 100;
    enable_timer();
#if BOARD_PI3_USES_SYSTEM_TIMER
    out_word(TIMER_PREDIV, 0x7d);
    out_word(TIMER_LOAD, 19841);
    out_word(TIMER_CTL, 0b10100010);
#else
    out_word(CNTP_EL0, (1 << 1));
    out_word(TIMER_CTL, 0b10100010);
#endif
#elif defined(BOARD_PI5)
    timer_interval = read_timer_freq() / 100;
    enable_timer();
#else
    timer_interval = 0;
#endif
}
static void time_interrupt_handler(uint64_t esr)
{
#if defined(BOARD_PI3) && BOARD_PI3_USES_SYSTEM_TIMER
    uint32_t mask = in_word(TIMER_MSKIRQ);
    if (mask & 1)
    {
        ticks++;
        wake_up(-1);
        if (ticks % 100 == 0)
        {
            printk("timer %d %x\r\n", ticks, esr);
        }
        out_word(TIMER_ACK, 1);
    }
#else
    uint32_t status = read_timer_status();
    // If the control register status set.
    if (status & (1 << 2))
    {
        ticks++; // Make sure interrupt is called each 100ms.
        wake_up(-1);
        if (ticks % 100 == 0)
        {
            // printk("timer %d %x\r\n", ticks, esr);
        }
        // set the timer value
        set_timer_interval(timer_interval);
    }
#endif
}

static uint32_t get_irq_number(void)
{
#if defined(BOARD_PI3)
    return in_word(IRQ_BASIC_PENDING);
#elif defined(BOARD_PI5)
    return in_word(GICC_IAR);
#else
    return 0;
#endif
}

uint64_t get_ticks(void)
{
    return ticks;
}

void handler(struct TrapFrame *tf)
{
    uint32_t irq;
    int schedule = 0;
    struct ProcessControl *process_control;
    switch (tf->trapno)
    {
    case SYNCHRONOUS_EXCEPTION:
        if ((tf->spsr & 0xf) == 0)
        {
            process_control = get_pc();
            printk("sync error occurs in process %d\r\n", (int64_t)process_control->current_process->pid);
            exit();
        }
        else
        {
            printk("sync error at %x: %x\r\n", tf->elr, tf->esr);
            while (1)
            {
            }
        }
        break;
    case IRQ_EXCEPTION:
#if defined(BOARD_PI3)
#if BOARD_PI3_USES_SYSTEM_TIMER
        irq = get_irq_number();
        if (irq & 1)
        {
            time_interrupt_handler(tf->esr);
        }
        else if (irq & (1 << 19))
        {
            uart_handler();
        }
        else
        {
            printk("Unknown irq\r\n");
            while (1)
            {
            }
        }
#else
        // Read interrupt source register
        irq = in_word(CNTP_STATUS_EL0);

        // Bit 0 returning value for real pi3
        if (irq & (1) || irq & (1 << 1))
        {
            time_interrupt_handler(tf->esr);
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
#endif
#elif defined(BOARD_PI5)
        irq = get_irq_number();
        // interrupt ID 1023
        if ((irq & 0x3ff) == TIMER_IRQ)
        {
            time_interrupt_handler(tf->esr);
            schedule = 1;
        }
        else
        {
            printk("Unknown irq %d\r\n", irq & 0x3ff);
            while (1)
            {
            }
        }
        out_word(GICC_EOIR, irq);
#else
        (void)irq;
        printk("IRQ is not configured for this board\r\n");
        while (1)
        {
        }
#endif
        break;
    case SYSTEM_CALL_EXCEPTION:
#if defined(BOARD_PI5)
        // numid 3: AArch64 SVC (system-call) exception.
        system_call(tf);
        // printk("Pi 5 system call: esr=%x elr=%x\r\n", tf->esr, tf->elr);
        break;
#else
        // For the later pi3 and pi4 usage
        printk("system call exception: esr=%x elr=%x\r\n", tf->esr, tf->elr);
        break;
#endif

    default:
        printk("unknown exception numid=%d esr=%x elr=%x\r\n", tf->trapno, tf->esr, tf->elr);
        while (1)
        {
        }
    }
    if (schedule == 1)
    {
        yield();
    }
}
