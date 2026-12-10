/* Status LEDs on PORTC: green PC1 (A1), yellow PC2 (A2), red PC3 (A3), active high. */
#include <avr/io.h>
#include "leds.h"

#define LED_MASK ((1 << LED_GREEN) | (1 << LED_YELLOW) | (1 << LED_RED))

void leds_init(void)
{
    DDRC  |= LED_MASK;      /* PC1..PC3 as outputs */
    PORTC &= ~LED_MASK;     /* start with all LEDs off */
}

void led_on(uint8_t led)  { PORTC |=  (1 << led); }
void led_off(uint8_t led) { PORTC &= ~(1 << led); }
void leds_all_off(void)   { PORTC &= ~LED_MASK; }
