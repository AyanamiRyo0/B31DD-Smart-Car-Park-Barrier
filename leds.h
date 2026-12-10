#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

#define LED_GREEN   PC1    /* A1 */
#define LED_YELLOW  PC2    /* A2 */
#define LED_RED     PC3    /* A3 */

void leds_init(void);
void led_on(uint8_t led);
void led_off(uint8_t led);
void leds_all_off(void);

#endif
