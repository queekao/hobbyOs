.section .text
.global vector_table
.global enable_timer
.global read_timer_freq
.global read_timer_status
.global set_timer_interval
.global enable_irq
.global pstart

.balign 0x800 // forces the compiler to align the memory address

.macro kernel_exit
    // value in the trap frame will be loaded into this register
    ldp x30, x0, [sp, #(16 * 15)]
    msr sp_el0, x0
    ldp x0, x1, [sp]
    ldp x2, x3, [sp, #(16 * 1)]
    ldp x4, x5, [sp, #(16 * 2)]
    ldp x6, x7, [sp, #(16 * 3)]
    ldp x8, x9, [sp, #(16 * 4)]
    ldp x10, x11, [sp, #(16 * 5)]
    ldp x12, x13, [sp, #(16 * 6)]
    ldp x14, x15, [sp, #(16 * 7)]
    ldp x16, x17, [sp, #(16 * 8)]
    ldp x18, x19, [sp, #(16 * 9)]
    ldp x20, x21, [sp, #(16 * 10)]
    ldp x22, x23, [sp, #(16 * 11)]
    ldp x24, x25, [sp, #(16 * 12)]
    ldp x26, x27, [sp, #(16 * 13)]
    ldp x28, x29, [sp, #(16 * 14)]

    add sp, sp, #(36 * 8)
    eret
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
    sub sp, sp, #(32*8)// allocate storage for saving register
    stp x0, x1, [sp]// store value to the stack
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
    str x30, [sp, #(16*15)]

    mov x0, #1
    mrs x1, esr_el1 //spsr_el1 // Hold the information about current exception
    mrs x2, elr_el1 // Hold the information about return address
    bl handler

    ldp x0, x1, [sp]// restore reigister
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
    ldr x30, [sp, #(16*15)]

    add sp, sp, #(32*8)// releases the stack frame by moving the stack pointer back to its previous position.
    eret

irq_handler:
    sub sp, sp, #(32*8)// allocate storage for saving register
    stp x0, x1, [sp]// store value to the stack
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
    str x30, [sp, #(16*15)]

    mov x0, #2 //NOTE: This is the numid
    mrs x1, esr_el1 //spsr_el1 // Hold the information about current exception
    mrs x2, elr_el1 // Hold the information about return address
    bl handler

    ldp x0, x1, [sp]// restore reigister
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
    ldr x30, [sp, #(16*15)]

    add sp, sp, #(32*8)// releases the stack frame by moving the stack pointer back to its previous position.
    eret

error:
    sub sp, sp, #(32*8)// allocate storage for saving register
    stp x0, x1, [sp]// store value to the stack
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
    str x30, [sp, #(16*15)]

    mov x0, #0
    bl handler // LR: Linker Register

    ldp x0, x1, [sp]// restore reigister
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
    ldr x30, [sp, #(16*15)]

    add sp, sp, #(32*8)

    eret // load spsr to pstate, load value in elr register into program counter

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
