#ifndef _HANDLER_H
#define _HANDLER_H

struct TrapFrame;

void handler(struct TrapFrame *tf);
void init_timer(void);
void enable_irq(void);
void init_interrupt_controller(void);

#endif
