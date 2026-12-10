#ifndef ADC_H
#define ADC_H

#include <stdint.h>

void adc_init(void);                 /* ADC0 (A0), AVcc reference, 125 kHz ADC clock */
uint16_t adc_read(void);             /* one conversion, 0..1023 */
uint8_t threshold_cm(uint16_t raw);  /* map 0..1023 to 5..50 cm */

#endif
