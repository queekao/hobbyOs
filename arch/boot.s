.section .text
.global start

start:
    mrs x0, mpidr_el1 // read mpidr_el1( Multiprocessor Affinity Register.) into x0
    and x0, x0, #3
    cmp x0, #0
    beq kernel_entry

end:
    b end

kernel_entry:
    // check if system register is EL2
    mrs x0, currentel // this currentel specific for AArch64
    lsr x0, x0, #2
    cmp x0, #2
    bne end

    msr sctlr_el1, xzr // xzr: Zero Register, control MMU(memory management unit)
    mov x0, #(1<<31)   // set bit31 to 1
    msr hcr_el2, x0 // Copy the value in x0 into the HCR_EL2 system register.

    mov x0, #0b1111000101 // Change to EL1
    msr spsr_el2, x0 // write x0 to spsr_el2

#if defined(BOARD_PI5)
//Allow EL1 to access the physical counter/timer registers.
    mrs x0, cnthctl_el2
    orr x0, x0, #3
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
#endif

    adr x0, el1_entry // Save the address of el1_entry into x0
    msr elr_el2, x0 // hold return address


    eret

el1_entry:
    mov sp, #0x80000
    ldr x0, = bss_start
    ldr x1, = bss_end
    sub x2, x1, x0
    mov x1, #0
    bl memset

    ldr x0, = vector_table
    msr vbar_el1, x0
    bl KMain

// note:
    // If the loop close, it will run to the EL0
    // mov x0, #0b1111000000 // Change to EL0 -> 3C0H = 0x3c0 = 1111000000
    mov x0, #0 // enable timer interrupt
    msr spsr_el1, x0
    adr x0, el0_entry
    msr elr_el1, x0
    eret

    //b end

el0_entry:
    // processor sleep
    // wfi
    b end
