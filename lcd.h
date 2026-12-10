#ifndef LCD_H
#define LCD_H

#include <stdint.h>

/* 1602 character LCD (HD44780-compatible), 4-bit mode, write only (RW tied to GND).
   RS = D8 (PB0), E = D10 (PB2), D4..D7 = D4..D7 (PD4..PD7). */
void lcd_init(void);
void lcd_clear(void);
void lcd_goto(uint8_t row, uint8_t col);   /* row 0 or 1, col 0..15 */
void lcd_putc(char c);
void lcd_puts(const char *s);
void lcd_putu(uint32_t n);                 /* unsigned number in decimal */

#endif
