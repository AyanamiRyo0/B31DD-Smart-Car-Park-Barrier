#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init(void);            /* 9600 8N1, receive interrupt on */
void uart_putc(char c);
void uart_puts(const char *s);
void uart_putu(uint32_t n);      /* print an unsigned number in decimal */
int16_t uart_getc(void);         /* next received byte, or -1 if none (non-blocking) */

#endif
