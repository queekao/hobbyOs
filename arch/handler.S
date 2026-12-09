.section .text
.global vector_table
.global enable_timer
.global read_timer_freq
.global read_timer_status
.global set_timer_interval
.global enable_irq
.global pstart
.global swap
.global trap_return

.balign 0x800 // forces the compiler to align the memory address

.macro kernel_entry
    sub sp, sp, #(36*8)// allocate storage for saving register
    stp x0, x1, [sp]// store general purpose register to the stack
    stp x2, x3, [sp, #(16*1)]
    stp x4, x5, [sp, #(16*2)]
    stp x6, x7, [sp, #(16*3)]
    stp x8, x9, [sp, #(16*4)]
    stp x10, x11, [sp, #(16*5)]
    stp x12, x13, [sp, #(16*6)]
    stp x14, x15, [sp, #(16*7)]
    stp x16, x17, [sp, #(16*8)]
    stp x18, x19, [sp, #(16*9)]
    stp x20, x21, [sp, #(16*10)]
    stp x22, x23, [sp, #(16*11)]
    stp x24, x25, [sp, #(16*12)]
    stp x26, x27, [sp, #(16*13)]
    stp x28, x29, [sp, #(16*14)]
    mrs x0, sp_el0
    stp x30, x0, [sp, #(16*15)]
.endm

.macro kernel_exit
    // value in the trap frame will be loaded into this register
    // restore reigister
    ldp x30, x0, [sp, #(16*15)]
    msr sp_el0, x0 // save the value into sp register
    ldp x0, x1, [sp]
    ldp x2, x3, [sp, #(16*1)]
    ldp x4, x5, [sp, #(16*2)]
    ldp x6, x7, [sp, #(16*3)]
    ldp x8, x9, [sp, #(16*4)]
    ldp x10, x11, [sp, #(16*5)]
    ldp x12, x13, [sp, #(16*6)]
    ldp x14, x15, [sp, #(16*7)]
    ldp x16, x17, [sp, #(16*8)]
    ldp x18, x19, [sp, #(16*9)]
    ldp x20, x21, [sp, #(16*10)]
    ldp x22, x23, [sp, #(16*11)]
    ldp x24, x25, [sp, #(16*12)]
    ldp x26, x27, [sp, #(16*13)]
    ldp x28, x29, [sp, #(16*14)]

    add sp, sp, #(36*8)// releases the stack frame by moving the stack pointer back to its previous position.
    eret
.endm

.macro handler_entry
    // saves the CPU's exception state onto the TrapFrame
    mov x2, x0
    mrs x0, elr_el1
    mrs x1, spsr_el1
    stp x0, x1, [sp, #(16*16)]
    mrs x1, esr_el1 // Exception Syndrome Register
    stp x2, x1, [sp, #(16*17)]
    
    mov x0, sp
.endm

vector_table:
current_el_sp0_sync:
    b error

.balign 0x80
current_el_sp0_irq:
    b error

.balign 0x80
current_el_sp0_fiq:
    b error

.balign 0x80 // 0x80 -> 128
current_el_sp0_serror:
    b error

// Handler fire for the EL1
.balign 0x80
current_el_spn_sync:
    b sync_handler

.balign 0x80
current_el_spn_irq:
    b irq_handler

.balign 0x80
current_el_spn_fiq:
    b error

.balign 0x80
current_el_spn_serror:
    b error
//

// When execute svc instruction, it will branch to sync_handler
.balign 0x80
lower_el_aarch64_sync:
    b sync_handler

.balign 0x80
lower_el_aarch64_irq:
    b irq_handler

.balign 0x80
lower_el_aarch64_fiq:
    b error

.balign 0x80
lower_el_aarch64_serror:
    b error

.balign 0x80
lower_el_aarch32_sync:
    b error

.balign 0x80
lower_el_aarch32_irq:
    b error

.balign 0x80
lower_el_aarch32_fiq:
    b error

.balign 0x80
lower_el_aarch32_serror:
    b error

pstart:
    mov sp, x0
    
trap_return:
    // restore elr,spsr register
    // ELR_EL1 and SPSR_EL1 follow x0-x30 and SP_EL0 at offsets 256 and 264.
    ldp x0, x1, [sp, #(16 * 16)]
    msr elr_el1, x0
    msr spsr_el1, x1
    kernel_exit

sync_handler:
    kernel_entry
    // handler(numid, esr, elr): 1 = sync fault, 2 = IRQ, 3 = AArch64 SVC.
    // Utilize the ESR(Exception Syndrome Register) to tell which exception occurs
    mrs x0, esr_el1
    lsr x1, x0, #26
    cmp x1, #0b010101 // check if any exception
    mov x2, #1
    mov x3, #3
    csel x0, x2, x3, ne
    // mov x0, #1 // numid
    handler_entry
    bl handler
    b trap_return


irq_handler:
    kernel_entry
    // handler(numid, esr, elr): 1 = sync fault, 2 = IRQ, 3 = AArch64 SVC.
    mov x0, #2 // numid
    handler_entry
    bl handler
    b trap_return

error:
    kernel_entry
    mov x0, #0 // numid
    handler_entry
    bl handler
    b trap_return

read_timer_freq:
    mrs x0, CNTFRQ_EL0
    ret

set_timer_interval:
    // ARM Generic Timer
    //
    // Clock Source
    //      ↓
    // CNTPCT_EL0 (System Counter)
    //      ↓
    // Comparator
    //      ↑
    // CNTP_TVAL_EL0 (Relative Timeout)
    //      ↓
    // Timer IRQ Generated
    //
    // x0 = countdown ticks
    msr CNTP_TVAL_EL0, x0 // CNTP_TVAL_EL0 <- x0
    ret

enable_timer:
    // Run in EL1
    stp x29, x30, [sp, #-16]! // sp = sp - 16 then store x29 and x30 onto the stack after decreasing.
    // Determine the interval
    bl read_timer_freq
    mov x1, #100
    udiv x0, x0, x1 // x0 = x0 / x1
    bl set_timer_interval

    // 2(status),1(mask),0(enable) <- write the bit to the control register to fire timer interrupt
    mov x0, #1
    msr CNTP_CTL_EL0, x0

    ldp x29, x30, [sp], #16
    ret

read_timer_status:
    mrs x0, CNTP_CTL_EL0
    ret

enable_irq:
    // mask irq bit in the pstate, #1 = clear FIQ mask, #2 = clear IRQ mask, #4 = clear SError mask, #8 = clear Debug mask
    msr daifclr, #2
    ret

swap:
    sub sp, sp, #(12 * 8)
    stp x19, x20, [sp, #(16 * 0)]
    stp x21, x22, [sp, #(16 * 1)]
    stp x23, x24, [sp, #(16 * 2)]
    stp x25, x26, [sp, #(16 * 3)]
    stp x27, x28, [sp, #(16 * 4)]
    stp x29, x30, [sp, #(16 * 5)]

    // Change the kernel stack pointer from one process to another
    mov x2, sp
    str x2, [x0]
    mov sp, x1

    ldp x19, x20, [sp, #(16 * 0)]
    ldp x21, x22, [sp, #(16 * 1)]
    ldp x23, x24, [sp, #(16 * 2)]
    ldp x25, x26, [sp, #(16 * 3)]
    ldp x27, x28, [sp, #(16 * 4)]
    ldp x29, x30, [sp, #(16 * 5)]
    add sp, sp, #(12 * 8)

    ret

