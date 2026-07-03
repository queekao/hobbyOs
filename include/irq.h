#ifndef _IRQ_H
#define _IRQ_H

//NOTE: memory map register(record hardware peripheral) for timer interrupt

#include "board/board.h"
#include "memory_management.h"

#if defined(BOARD_PI3)
#define CNTP_EL0             P2V(BOARD_CNTP_IRQ_CTRL)
#define CNTP_STATUS_EL0      P2V(BOARD_CNTP_IRQ_STATUS)
#define BASE_ADDR            P2V(BOARD_MMIO_BASE)

#define IRQ_BASIC_PENDING   (BASE_ADDR + 0xB200)
#define ENABLE_IRQS_1       (BASE_ADDR + 0xB210) // irq 0-31       
#define ENABLE_IRQS_2       (BASE_ADDR + 0xB214) // irq 32-63
#define ENABLE_BASIC_IRQS   (BASE_ADDR + 0xB218)
#define DISABLE_IRQS_1      (BASE_ADDR + 0xB21C)
#define DISABLE_IRQS_2      (BASE_ADDR + 0xB220)
#define DISABLE_BASIC_IRQS  (BASE_ADDR + 0xB224)

// For real pi3 specifically
#define TIMER_LOAD          (BASE_ADDR + 0xB400)
#define TIMER_CTL           (BASE_ADDR + 0xB408)
#define TIMER_ACK           (BASE_ADDR + 0xB40C)
#define TIMER_MSKIRQ        (BASE_ADDR + 0xB414)
#define TIMER_PREDIV        (BASE_ADDR + 0xB41c)
#endif

#if defined(BOARD_PI5)
#define GICD_BASE P2V(BOARD_GICD_BASE)
#define GICC_BASE P2V(BOARD_GICC_BASE)
#define TIMER_IRQ BOARD_TIMER_IRQ

#define GICD_CTLR       (GICD_BASE + 0x000)
#define GICD_ISENABLER0 (GICD_BASE + 0x100)
#define GICD_IPRIORITYR (GICD_BASE + 0x400)

#define GICC_CTLR       (GICC_BASE + 0x000)
#define GICC_PMR        (GICC_BASE + 0x004)
#define GICC_IAR        (GICC_BASE + 0x00C)
#define GICC_EOIR       (GICC_BASE + 0x010)
#endif

#endif
