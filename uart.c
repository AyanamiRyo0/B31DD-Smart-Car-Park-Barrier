/* USART0, 9600 baud 8N1. Transmit by polling, receive by interrupt into a small ring buffer
   so a command typed on the PC is never lost while the main loop is busy. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "uart.h"

#define BAUD 9600
#define UBRR_VALUE ((F_CPU / 16UL / BAUD) - 1)   /* 16000000/16/9600 - 1 = 103 */
#define RX_SIZE 16                               /* power of two */

static volatile char    rx_buf[RX_SIZE];
static volatile uint8_t rx_head = 0, rx_tail = 0;

ISR(USART_RX_vect)
{
    char c = UDR0;                               /* reading UDR0 clears the interrupt flag */
    uint8_t next = (uint8_t)((rx_head + 1) & (RX_SIZE - 1));
    if (next != rx_tail) {                       /* drop the byte if the buffer is full */
        rx_buf[rx_head] = c;
        rx_head = next;
    }
}

void uart_init(void)
{
    UBRR0H = (unsigned char)(UBRR_VALUE >> 8);   /* baud rate register, high byte */
    UBRR0L = (unsigned char)UBRR_VALUE;          /* low byte */
    UCSR0B = (1 << RXEN0) | (1 << TXEN0)         /* enable receiver and transmitter */
           | (1 << RXCIE0);                      /* interrupt on each received byte */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);      /* 8 data bits, no parity, 1 stop bit */
}

void uart_putc(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));            /* wait until transmit buffer is empty */
    UDR0 = c;                                    /* writing UDR0 starts transmission */
}

void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}

void uart_putu(uint32_t n)
{
    char buf[11];                                /* max 4294967295 = 10 digits + '\0' */
    int8_t i = 0;
    do {
        buf[i++] = (char)('0' + (n % 10));       /* take digits from the right */
        n /= 10;
    } while (n > 0);
    while (i > 0) uart_putc(buf[--i]);           /* print them in the right order */
}

int16_t uart_getc(void)
{
    if (rx_head == rx_tail) return -1;           /* nothing received */
    char c = rx_buf[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1) & (RX_SIZE - 1));
    return (uint8_t)c;
}
