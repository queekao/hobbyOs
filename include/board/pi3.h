#ifndef BOARD_PI3_H
#define BOARD_PI3_H

#define BOARD_NAME "Raspberry Pi 3"
// Pi 3 UART0 follows the older “peripheral base + offset” pattern: Pi 3 : UART0 = 0x3F000000 + 0x201000 = 0x3F201000
#define BOARD_MMIO_BASE 0x3F000000ULL
#define BOARD_UART0_BASE (BOARD_MMIO_BASE + 0x201000)

#define BOARD_HAS_LEGACY_LOCAL_TIMER 1
#define BOARD_CNTP_IRQ_CTRL 0x40000040U
#define BOARD_CNTP_IRQ_STATUS 0x40000060U

#endif
