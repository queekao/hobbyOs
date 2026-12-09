#ifndef EXCEPTION_H
#define EXCEPTION_H

typedef enum
{
    SYNCHRONOUS_EXCEPTION = 1,
    IRQ_EXCEPTION = 2,
    SYSTEM_CALL_EXCEPTION = 3,
    FIQ_EXCEPTION = 4,
    SERROR_EXCEPTION = 5
} ExceptionType;

#endif
