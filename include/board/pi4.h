#ifndef BOARD_PI4_H
#define BOARD_PI4_H

#define BOARD_NAME "Raspberry Pi 4"
// Pi 4 UART0 follows the older “peripheral base + offset” pattern: Pi 4: UART0 = 0xFE000000 + 0x201000 = 0xFE201000
#define BOARD_MMIO_BASE 0xFE000000ULL
#define BOARD_UART0_BASE (BOARD_MMIO_BASE + 0x201000)

#define BOARD_HAS_LEGACY_LOCAL_TIMER 0

#endif
