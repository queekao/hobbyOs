#ifndef _IRQ_H
#define _IRQ_H

#include "board/board.h"

#if BOARD_HAS_LEGACY_LOCAL_TIMER
#define CNTP_EL0 BOARD_CNTP_IRQ_CTRL
#define CNTP_STATUS_EL0 BOARD_CNTP_IRQ_STATUS
#endif

#endif
