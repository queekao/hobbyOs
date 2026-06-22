#ifndef _IRQ_H
#define _IRQ_H

#include "board/board.h"

#if BOARD_HAS_LEGACY_LOCAL_TIMER
#define CNTP_EL0 BOARD_CNTP_IRQ_CTRL
#define CNTP_STATUS_EL0 BOARD_CNTP_IRQ_STATUS

#define BASE_ADDR BOARD_MMIO_BASE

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

#endif
