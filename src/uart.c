#include "uart.h"
#include "lib.h"
void write_char(unsigned char c)
{
    while (in_word(UART0_FR) & (1 << 5))
    {
        /* wait until transmit FIFO full */
    }

    out_word(UART0_DR, c);
}
unsigned char read_char(void)
{
    while (in_word(UART0_FR) & (1 << 4))
    {
        /* wait until transmit FIFO empty */
    }
    return (unsigned char)in_word(UART0_DR);
}
void write_string(const char *string)
{
    for (int i = 0; string[i] != '\0'; i++)
    {
        // write the string until the end
        write_char(string[i]);
    }
}
void init_uart(void)
{
    out_word(UART0_CR, 0);
    out_word(UART0_IBRD, 26);
    out_word(UART0_FBRD, 3);
    out_word(UART0_LCRH, (1 << 4) | (1 << 5) | (1 << 6)); // enable bit 4-6 in line register
    out_word(UART0_IMSC, 0);                              // disable interrupt register
    out_word(UART0_CR, (1 << 0) | (1 << 8) | (1 << 9));   // bit 0 enable uart, bit 8-9 enable receive and transmit
}
