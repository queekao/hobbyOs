#include "../lib/lib.h"
int main(void)
{
    uint64_t counter = 0;
    char *p = (char *)0xffff000000000000; // define address is considered to be char.
    *p = 1;

    // while (1)
    // {
    // if (counter % 10000000 == 0)
    // {

    printf("User process %u\r\n", counter);
    sleepu(100);
    // }
    // counter++;
    // }

    return 0;
}