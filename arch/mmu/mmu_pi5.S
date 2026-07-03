#include "board/board.h"

.section .text
.global setup_board_mappings

setup_board_mappings:
    stp x29, x30, [sp, #-16]!
    mov x29, sp

    mov x0, #0
    adr x1, pmd_ram_ttbr1
    bl mmu_install_pmd

    mov x0, #0
    ldr x1, =BOARD_MMU_RAM_END
    adr x2, pmd_ram_ttbr1
    bl mmu_map_normal_blocks

    // BCM2712/GIC is in PUD slot 0x41.
    ldr x0, =BOARD_MMU_MMIO0_START
    adr x1, pmd_mmio0_ttbr1
    bl mmu_install_pmd

    ldr x0, =BOARD_MMU_MMIO0_START
    ldr x1, =BOARD_MMU_MMIO0_END
    adr x2, pmd_mmio0_ttbr1
    bl mmu_map_device_blocks

    // RP1 peripherals, including UART0, are in PUD slot 0x7c.
    ldr x0, =BOARD_MMU_MMIO1_START
    adr x1, pmd_mmio1_ttbr1
    bl mmu_install_pmd

    ldr x0, =BOARD_MMU_MMIO1_START
    ldr x1, =BOARD_MMU_MMIO1_END
    adr x2, pmd_mmio1_ttbr1
    bl mmu_map_device_blocks

    ldp x29, x30, [sp], #16
    ret
