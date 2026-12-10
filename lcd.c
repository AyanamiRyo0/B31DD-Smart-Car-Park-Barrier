/* 1602 LCD driver, HD44780 4-bit interface, register-level (no libraries).
   Each byte is sent as two nibbles on PD4..PD7; a high pulse on E latches each nibble.
   RW is wired to GND, so we never read the busy flag and wait fixed times instead
   (most commands need 37 us, clear/home need 1.52 ms, per the HD44780 datasheet). */
#include <avr/io.h>
#include <util/delay.h>
#include "lcd.h"

#define RS_PIN  PB0     /* D8  */
#define E_PIN   PB2     /* D10 */

static void pulse_e(void)
{
    PORTB |= (1 << E_PIN);
    _delay_us(1);                           /* E high at least 450 ns */
    PORTB &= ~(1 << E_PIN);
    _delay_us(1);
}

static void write_nibble(uint8_t n)
{
    /* only touch PD4..PD7: PD0/PD1 are the UART, PD2/PD3 are Echo and button 1 */
    PORTD = (PORTD & 0x0F) | (uint8_t)(n << 4);
    pulse_e();
}

static void write_byte(uint8_t b, uint8_t is_data)
{
    if (is_data) PORTB |= (1 << RS_PIN);    /* RS = 1: character data */
    else         PORTB &= ~(1 << RS_PIN);   /* RS = 0: command */
    write_nibble(b >> 4);                   /* high nibble first */
    write_nibble(b & 0x0F);
    _delay_us(50);                          /* > 37 us execution time */
}

static void command(uint8_t c)
{
    write_byte(c, 0);
}

void lcd_init(void)
{
    DDRB |= (1 << RS_PIN) | (1 << E_PIN);
    DDRD |= 0xF0;                           /* PD4..PD7 outputs */
    PORTB &= ~((1 << RS_PIN) | (1 << E_PIN));

    _delay_ms(50);                          /* wait > 40 ms after power-up */

    /* datasheet "initialising by instruction" sequence: three times 8-bit mode,
       then switch to 4-bit. Only the high nibble is sent in this phase. */
    write_nibble(0x03); _delay_ms(5);
    write_nibble(0x03); _delay_us(150);
    write_nibble(0x03); _delay_us(150);
    write_nibble(0x02); _delay_us(150);     /* now in 4-bit mode */

    command(0x28);                          /* function set: 4-bit, 2 lines, 5x8 font */
    command(0x08);                          /* display off */
    lcd_clear();
    command(0x06);                          /* entry mode: cursor moves right, no shift */
    command(0x0C);                          /* display on, cursor off, blink off */
}

void lcd_clear(void)
{
    command(0x01);
    _delay_ms(2);                           /* clear takes 1.52 ms */
}

void lcd_goto(uint8_t row, uint8_t col)
{
    /* DDRAM address: line 1 starts at 0x00, line 2 at 0x40 */
    command((uint8_t)(0x80 | ((row ? 0x40 : 0x00) + col)));
}

void lcd_putc(char c)
{
    write_byte((uint8_t)c, 1);
}

void lcd_puts(const char *s)
{
    while (*s) lcd_putc(*s++);
}

void lcd_putu(uint32_t n)
{
    char buf[11];
    uint8_t i = 0;
    do { buf[i++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (i) lcd_putc(buf[--i]);
}
