#include "board/board.h"

.section .text
.global setup_board_mappings

setup_board_mappings:
    stp x29, x30, [sp, #-16]!
    mov x29, sp

    // RAM and the main 0x3f000000 peripheral window share PUD slot 0.
    mov x0, #0
    adr x1, pmd_ram_ttbr1
    bl mmu_install_pmd

    mov x0, #0
    ldr x1, =BOARD_MMU_RAM_END
    adr x2, pmd_ram_ttbr1
    bl mmu_map_normal_blocks

    ldr x0, =BOARD_MMU_MMIO0_START
    ldr x1, =BOARD_MMU_MMIO0_END
    adr x2, pmd_ram_ttbr1
    bl mmu_map_device_blocks

#if !BOARD_PI3_USES_SYSTEM_TIMER
    // QEMU's generic-timer path accesses core-local registers in PUD slot 1.
    ldr x0, =BOARD_MMU_MMIO1_START
    adr x1, pmd_mmio1_ttbr1
    bl mmu_install_pmd

    ldr x0, =BOARD_MMU_MMIO1_START
    ldr x1, =BOARD_MMU_MMIO1_END
    adr x2, pmd_mmio1_ttbr1
    bl mmu_map_device_blocks
#endif

    ldp x29, x30, [sp], #16
    ret
