#include "uart.h"
#include "lib.h"
void write_char(unsigned char c)
{
    while (in_word(UART0_FR) & (1 << 3))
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
void uart_handler(void)
{
    uint32_t status = in_word(UART0_IMSC);
    if (status & (1 << 4))
    {
        char ch = read_char();
        if (ch == '\r')
        {
            // Enter key give new line to console
            write_string("\r\n");
        }
        else
        {
            write_char(ch); // send char to the console
        }
        out_word(UART0_LCRH, (1 << 4));
    }
}
void init_uart(void)
{
    out_word(UART0_CR, 0);
    out_word(UART0_IBRD, 26);
    out_word(UART0_FBRD, 3);
    // (1 << 4) FIFO buffer for LCRH -> for One interrupt per character
    out_word(UART0_LCRH, (1 << 5) | (1 << 6));          // enable bit 4-6 in line register
    out_word(UART0_IMSC, (1 << 4));                     // (1 << 4) receving interrupt mask
    out_word(UART0_CR, (1 << 0) | (1 << 8) | (1 << 9)); // bit 0 enable uart, bit 8-9 enable receive and transmit
}
