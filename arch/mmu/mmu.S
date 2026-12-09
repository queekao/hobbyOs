// https://developer.arm.com/documentation/100235/0004/the-cortex-m33-peripherals/security-attribution-and-memory-protection/mpu-memory-attribute-indirection-registers-0-and-1
// .equ: a symbolic constant.

// 2MB Block Descriptor of TABLE ENTRY:
// 63                   48 47                            21 20         12 11          2 1 0
// +----------------------+--------------------------------+-------------+------------+-+-+
// |  Execute/Permission  | Physical Address (Bits 47:21)  | Reserved/OA | Access Flag|0|1|
// +-----------+----------+--------------------------------+-------------+------------+-+-+
//                                                                                      | |
//                                                           Descriptor Type (0=Block) ---+
//                                                              Valid Descriptor (1)  --+

// tcr_el1 configure: https://developer.arm.com/documentation/ddi0601/2026-03/AArch64-Registers/TCR-EL1--Translation-Control-Register--EL1-?lang=en
#include "board/board.h"

.section .text

// AttrIdx 0: Device-nGnRnE. AttrIdx 1: Normal, outer/inner non-cacheable.
.equ MAIR_ATTR,             (0x44 << 8)
.equ TCR_T0SZ,              16
.equ TCR_T1SZ,              (16 << 16)
.equ TCR_TG0_4K,            (0 << 14)
.equ TCR_TG1_4K,            (2 << 30)
#if defined(BOARD_PI5)
.equ TCR_IPS,               (2 << 32) // 40-bit PA range
#else
.equ TCR_IPS,               (0 << 32) // 32-bit PA range
#endif
.equ TCR_VALUE,             (TCR_T0SZ | TCR_T1SZ | TCR_TG0_4K | TCR_TG1_4K | TCR_IPS)

.equ PAGE_SIZE,             (2 * 1024 * 1024) // 2mb page
.equ NORMAL_BLOCK_FLAGS,    ((1 << 10) | (1 << 2) | 1)
.equ DEVICE_BLOCK_FLAGS,    ((1 << 10) | 1)

.global enable_mmu
.global setup_vm
.global mmu_install_pmd
.global mmu_map_normal_blocks
.global mmu_map_device_blocks

.global pgd_ttbr1
.global pud_ttbr1
.global pmd_ram_ttbr1
.global pmd_mmio0_ttbr1
.global pmd_mmio1_ttbr1
.global load_pgd
.global read_pgd

read_pgd:
    mrs x0, ttbr0_el1
    ret

load_pgd:
    msr ttbr0_el1, x0
    tlbi vmalle1is
    dsb ish
    isb

    ret

enable_mmu:
    adr x0, pgd_ttbr1
    msr ttbr1_el1, x0
    adr x0, pgd_ttbr0
    msr ttbr0_el1, x0

    ldr x0, =MAIR_ATTR
    msr mair_el1, x0
    ldr x0, =TCR_VALUE
    msr tcr_el1, x0

    // Invalidate TLB to apply new page table mappings
    dsb ishst
    tlbi vmalle1
    dsb ish
    isb

    // enable paging
    mrs x0, sctlr_el1
    orr x0, x0, #1
    msr sctlr_el1, x0
    isb

    ret

// Build the hierarchy common to every board. setup_board_mappings is supplied
// by exactly one mmu_pi*.S file selected by the Makefile.
setup_vm:
    stp x29, x30, [sp, #-16]!
    mov x29, sp

    adr x0, pgd_ttbr1
    adr x1, pud_ttbr1
    orr x1, x1, #3
    str x1, [x0]

    bl setup_board_mappings

    // Minimal low identity mapping used immediately after enabling the MMU.
    adr x0, pgd_ttbr0
    adr x1, pud_ttbr0
    orr x1, x1, #3
    str x1, [x0]

    adr x0, pud_ttbr0
    adr x1, pmd_ttbr0
    orr x1, x1, #3
    str x1, [x0]

    adr x1, pmd_ttbr0
    mov x0, #NORMAL_BLOCK_FLAGS
    str x0, [x1]

    ldp x29, x30, [sp], #16
    ret

// x0: physical address selecting the PUD slot
// x1: physical address of the PMD table
mmu_install_pmd:
    adr x2, pud_ttbr1
    lsr x3, x0, #30
    and x3, x3, #0x1ff
    orr x1, x1, #3
    str x1, [x2, x3, lsl #3]
    ret

// x0: inclusive start PA, x1: exclusive end PA, x2: PMD table address
mmu_map_normal_blocks:
    mov x3, #NORMAL_BLOCK_FLAGS
    b mmu_map_blocks

// x0: inclusive start PA, x1: exclusive end PA, x2: PMD table address
mmu_map_device_blocks:
    mov x3, #DEVICE_BLOCK_FLAGS

mmu_map_blocks:
    lsr x4, x0, #18
    and x4, x4, #0xff8 // ((start >> 21) & 0x1ff) * 8
    add x2, x2, x4
1:
    orr x4, x0, x3
    str x4, [x2], #8
    add x0, x0, #PAGE_SIZE
    cmp x0, x1
    blo 1b
    ret

.balign 4096
pgd_ttbr1:
    .space 4096
pud_ttbr1:
    .space 4096
pmd_ram_ttbr1:
    .space 4096
pmd_mmio0_ttbr1:
    .space 4096
pmd_mmio1_ttbr1:
    .space 4096

pgd_ttbr0:
    .space 4096
pud_ttbr0:
    .space 4096
pmd_ttbr0:
    .space 4096
