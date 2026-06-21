#ifndef BOARD_BOARD_H
#define BOARD_BOARD_H

#if defined(BOARD_PI3)
#include "board/pi3.h"
#elif defined(BOARD_PI4)
#include "board/pi4.h"
#elif defined(BOARD_PI5)
#include "board/pi5.h"
#else
#error "Select a board with BOARD=pi3, BOARD=pi4, or BOARD=pi5"
#endif

#endif
