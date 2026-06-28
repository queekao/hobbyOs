#include "board/board.h"
// https://developer.arm.com/documentation/100235/0004/the-cortex-m33-peripherals/security-attribution-and-memory-protection/mpu-memory-attribute-indirection-registers-0-and-1
// .equ: a symbolic constant.
// 63                   48 47                            21 20         12 11          2 1 0
// +----------------------+--------------------------------+-------------+------------+-+-+
// |      Attributes      | Physical Address (Bits 47:21)  | Reserved/OA | Access Flag|0|1|
// +-----------+----------+--------------------------------+-------------+------------+-+-+
//                                                                                      | |
//                                                           Descriptor Type (0=Block) ---+
//                                                              Valid Descriptor (1)  --+

// tcr_el1 configure: https://developer.arm.com/documentation/ddi0601/2026-03/AArch64-Registers/TCR-EL1--Translation-Control-Register--EL1-?lang=en
.equ MAIR_ATTR,  (0x44 << 8) // AttrIdx1 = Normal memory(0x44) -> non-cacheable, AttrIdx0 = Device Memory(0x00): 0100 0100 0000 0000 
.equ TCR_T0SZ,   (16)
.equ TCR_T1SZ,   (16 << 16)
.equ TCR_TG0,    (0 << 14)
.equ TCR_TG1,    (2 << 30)
.equ TCR_VALUE,  (TCR_T0SZ | TCR_T1SZ | TCR_TG0 | TCR_TG1)

.equ PAGE_SIZE,  (2*1024*1024) // 1 block 2mb
.global enable_mmu
.global setup_vm

enable_mmu:
    adr x0, pgd_ttbr1
    msr ttbr1_el1, x0

    adr x0, pgd_ttbr0
    msr ttbr0_el1, x0

    ldr x0, =MAIR_ATTR
    msr mair_el1, x0 // mair_el1: What do the memory attributes mean?

    ldr x0, =TCR_VALUE
    msr tcr_el1, x0 // tcr_el1: How should I walk those page tables?

    tlbi vmalle1 // Invalidate all cached TLB translations
    dsb ish // Ensure TLB invalidation completes before continuing
    isb // Flush pipeline so new MMU configuration takes effect

    // enable paging
    mrs x0, sctlr_el1
    orr x0, x0, #1
    msr sctlr_el1, x0
    isb
    
    ret

setup_vm:
// Setup Kernel Space Mapping
setup_kvm:
    adr x0, pgd_ttbr1 // loads the address of the label
    adr x1, pud_ttbr1
    orr x1, x1, #3
    str x1, [x0]

    adr x0, pud_ttbr1
    adr x1, pmd_ttbr1
    orr x1, x1, #3
    str x1, [x0]

    ldr x2, =BOARD_MMU_RAM_END
    adr x1, pmd_ttbr1
    mov x0, #(1 << 10 | 1 << 2 | 1 << 0) // Block descriptor, AF = 1, AttrIndx = 1

setup_mmio0_loop:
    str x0, [x1], #8 // x1 increments by 8
    add x0, x0, #PAGE_SIZE
    cmp x0, x2 // compare if x0 less memory end (#0x34000000)
    blo setup_mmio0_loop // keep loop until we find memory end

    ldr x2, =BOARD_MMU_MMIO0_END
    ldr x0, =BOARD_MMU_MMIO0_START

    adr x3, pmd_ttbr1
    lsr x1, x0, #(21-3)
    add x1, x1, x3

    orr x0, x0, #1
    orr x0, x0, #(1 << 10)

#if !BOARD_PI3_USES_SYSTEM_TIMER
setup_mmio1_loop:
    // loop each entry
    str x0, [x1], #8
    add x0, x0, #PAGE_SIZE
    cmp x0, x2
    blo setup_mmio1_loop

    //NOTE: map peripheral area to kernel space
    adr x0, pud_ttbr1
    add x0, x0, #(1*8)
    adr x1, pmd2_ttbr1
    orr x1, x1, #3
    str x1, [x0]

    ldr x2, =BOARD_MMU_MMIO1_END
    ldr x0, =BOARD_MMU_MMIO1_START

    // set the entry in middle diretory table
    adr x1, pmd2_ttbr1
    orr x0, x0, #1
    orr x0, x0, #(1 << 10)
#endif

setup_table_entry:
    str x0, [x1], #8
    add x0, x0, #PAGE_SIZE
    cmp x0, x2
    blo setup_table_entry


// Setup User Space Mapping
setup_uvm:
    // Build TTBR0 page table hierarchy
    adr x0, pgd_ttbr0
    adr x1, pud_ttbr0
    orr x1, x1, #3 // x1 = x1 | 0b11, Set descriptor flags
    str x1, [x0]   // PGD[0] = &PUD 

    adr x0, pud_ttbr0
    adr x1, pmd_ttbr0
    orr x1, x1, #3
    str x1, [x0]

    // Map virtual address 0 to physical address 0
    adr x1, pmd_ttbr0
    mov x0, #(1 << 10 | 1 << 2 | 1 << 0)
    str x0, [x1]

    ret
    

// 4kb table: each entry can allocate 512g memory
.balign 4096
// Kernel Space Table:
pgd_ttbr1:
    .space 4096 
pud_ttbr1:
    .space 4096
// PMD entries map 2 MB physical blocks
pmd_ttbr1:
    .space 4096

pmd2_ttbr1:
    .space 4096

// User Space Table:
pgd_ttbr0:
    .space 4096 
pud_ttbr0:
    .space 4096
pmd_ttbr0:
    .space 4096
