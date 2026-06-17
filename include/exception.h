#ifndef EXCEPTION_H
#define EXCEPTION_H

typedef enum
{
    SYNCHRONOUS_EXCEPTION = 1,
    IRQ_EXCEPTION = 2,
    FIQ_EXCEPTION = 3,
    SERROR_EXCEPTION = 4
} ExceptionType;

#endif