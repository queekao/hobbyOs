#include "board/board.h"

// Raspberry Pi 5 uses peripheral physical addresses above 4 GiB:
//   BCM2712/GIC: 0x10_7fe0_0000 - 0x10_8000_0000
//   RP1:         0x1f_0000_0000 - 0x1f_0020_0000
// A separate level-2 table is required for each 1 GiB PUD window.

.equ MAIR_ATTR,       (0x44 << 8) // AttrIdx 0: Device, AttrIdx 1: Normal NC
.equ TCR_T0SZ,        16
.equ TCR_T1SZ,        (16 << 16)
.equ TCR_TG0_4K,      (0 << 14)
.equ TCR_TG1_4K,      (2 << 30)
.equ TCR_IPS_40BIT,   (2 << 32)
.equ TCR_VALUE,       (TCR_T0SZ | TCR_T1SZ | TCR_TG0_4K | TCR_TG1_4K | TCR_IPS_40BIT)

.equ BLOCK_SIZE,         (2 * 1024 * 1024)
.equ NORMAL_BLOCK_FLAGS, ((1 << 10) | (1 << 2) | 1) // AF, AttrIdx 1, valid
.equ DEVICE_BLOCK_FLAGS, ((1 << 10) | 1)            // AF, AttrIdx 0, valid

// Attach a level-2 table at PUD[(physical_address >> 30) & 0x1ff].
.macro install_pmd physical_address, table
    adr x0, pud_ttbr1
    ldr x1, =\physical_address
    lsr x1, x1, #30
    and x1, x1, #0x1ff
    adr x2, \table
    orr x2, x2, #3
    str x2, [x0, x1, lsl #3]
.endm

// Fill 2 MiB block descriptors for a range contained in one PUD window.
.macro map_block_range start, end, table, flags
    ldr x0, =\start
    ldr x2, =\end
    adr x1, \table
    lsr x3, x0, #18
    and x3, x3, #0xff8 // ((start >> 21) & 0x1ff) * 8
    add x1, x1, x3
    mov x4, #\flags
    orr x0, x0, x4
.Lmap_blocks_\@:
    str x0, [x1], #8
    add x0, x0, #BLOCK_SIZE
    cmp x0, x2
    blo .Lmap_blocks_\@
.endm

.global enable_mmu
.global setup_vm

enable_mmu:
    adr x0, pgd_ttbr1
    msr ttbr1_el1, x0
    adr x0, pgd_ttbr0
    msr ttbr0_el1, x0

    ldr x0, =MAIR_ATTR
    msr mair_el1, x0
    ldr x0, =TCR_VALUE
    msr tcr_el1, x0

    dsb ishst
    tlbi vmalle1
    dsb ish
    isb

    mrs x0, sctlr_el1
    orr x0, x0, #1
    msr sctlr_el1, x0
    isb
    ret

setup_vm:
    // Higher-half root: virtual KERNEL_BASE + PA maps back to the same PA.
    adr x0, pgd_ttbr1
    adr x1, pud_ttbr1
    orr x1, x1, #3
    str x1, [x0]

    install_pmd 0, pmd_ram_ttbr1
    map_block_range 0, BOARD_MMU_RAM_END, pmd_ram_ttbr1, NORMAL_BLOCK_FLAGS

    install_pmd BOARD_MMU_MMIO0_START, pmd_gic_ttbr1
    map_block_range BOARD_MMU_MMIO0_START, BOARD_MMU_MMIO0_END, pmd_gic_ttbr1, DEVICE_BLOCK_FLAGS

    install_pmd BOARD_MMU_MMIO1_START, pmd_rp1_ttbr1
    map_block_range BOARD_MMU_MMIO1_START, BOARD_MMU_MMIO1_END, pmd_rp1_ttbr1, DEVICE_BLOCK_FLAGS

    // Minimal low identity map used immediately after enabling the MMU.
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
    ret

.balign 4096
pgd_ttbr1:
    .space 4096
pud_ttbr1:
    .space 4096
pmd_ram_ttbr1:
    .space 4096
pmd_gic_ttbr1:
    .space 4096
pmd_rp1_ttbr1:
    .space 4096

pgd_ttbr0:
    .space 4096
pud_ttbr0:
    .space 4096
pmd_ttbr0:
    .space 4096
