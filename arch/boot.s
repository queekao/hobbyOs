.section .text
.global start

start:
    mrs x0, mpidr_el1
    and x0, x0, #3
    cmp x0, #0
    beq kernel_entry

end:
    b end

kernel_entry:
    // check if system register si EL2
    mrs x0, currentel // this currentel specific for AArch64
    lsr x0, x0, #2
    cmp x0, #2
    bne end

    msr sctlr_el1, xzr // xzr: Zero Register, control MMU(memory management unit)
    mov x0, #(1<<31)   // set bit31 to 1
    msr hcr_el2, x0 // Copy the value in x0 into the HCR_EL2 system register.

    mov x0, #0b1111000101 // Change to EL1
    msr spsr_el2, x0 // move to pstate

    adr x0, el1_entry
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
    b end
