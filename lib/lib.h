#ifndef _LIB_H
#define _LIB_H

#include "stdint.h"

int printf(const char *format, ...);
int writeu(const char *buffer, int size);
void sleepu(uint64_t ticks);

#endif