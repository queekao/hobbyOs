#ifndef BOARD_PI5_H
#define BOARD_PI5_H

#define BOARD_NAME "Raspberry Pi 5"
#define BOARD_UART0_BASE 0x1F00030000ULL
#define BOARD_GICD_BASE 0x107FFF9000ULL
#define BOARD_GICC_BASE 0x107FFFA000ULL
#define BOARD_HAS_GICV2 1

// Interrupt ID 30: For the Non-secure Physical Timer (CNTPNS_EL0)
#define BOARD_TIMER_IRQ 30U

#endif
