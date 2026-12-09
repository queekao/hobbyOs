// A contract/interface that tells the compiler what functions, variables, or types exist.
#ifndef _LIB_H
#define _LIB_H

#include "stdint.h"
#include "stdbool.h"

struct List
{
    struct List *next;
};

struct HeadList
{
    struct List *next;
    struct List *tail;
};

void append_list_tail(struct HeadList *list, struct List *item);
struct List *remove_list_head(struct HeadList *list);
struct List *remove_list(struct HeadList *list, int wait);
bool is_list_empty(struct HeadList *list);

void delay(uint64_t value);
void out_word(uint64_t addr, uint32_t value);
uint32_t in_word(uint64_t addr);

void memset(void *dst, int value, unsigned int size);
void memcpy(void *dst, void *src, unsigned int size);
void memmove(void *dst, void *src, unsigned int size);
int memcmp(void *src1, void *src2, unsigned int size); // memory compiler
unsigned char get_el(void);

#endif