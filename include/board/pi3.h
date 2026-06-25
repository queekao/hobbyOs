#ifndef BOARD_PI3_H
#define BOARD_PI3_H

#define BOARD_NAME "Raspberry Pi 3"
// Pi 3 UART0 follows the older “peripheral base + offset” pattern: Pi 3 : UART0 = 0x3F000000 + 0x201000 = 0x3F201000
#define BOARD_MMIO_BASE 0x3F000000ULL
#define BOARD_UART0_BASE (BOARD_MMIO_BASE + 0x201000)

#define BOARD_CNTP_IRQ_CTRL 0x40000040U
#define BOARD_CNTP_IRQ_STATUS 0x40000060U

#if defined(BOARD_PI3_REAL)
#define BOARD_PI3_USES_SYSTEM_TIMER 1
#else
#define BOARD_PI3_USES_SYSTEM_TIMER 0
#endif

#endif
