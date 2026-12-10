/* ADC on channel 0 (A0) reading the threshold pot.
   Reference = AVcc (5 V), so 0 V -> 0 and 5 V -> 1023.
   ADC clock must be 50..200 kHz for full 10-bit accuracy: 16 MHz / 128 = 125 kHz. */
#include <avr/io.h>
#include "adc.h"

void adc_init(void)
{
    ADMUX  = (1 << REFS0);                       /* AVcc reference, right-adjusted, MUX = 0 (ADC0) */
    ADCSRA = (1 << ADEN)                         /* ADC on */
           | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);   /* prescaler 128 */
    DIDR0  = (1 << ADC0D);                       /* turn off the digital input buffer on A0 */
}

uint16_t adc_read(void)
{
    ADCSRA |= (1 << ADSC);                       /* start one conversion */
    while (ADCSRA & (1 << ADSC)) { }             /* ~104 us: 13 ADC clocks at 125 kHz */
    return ADC;                                  /* reads ADCL then ADCH */
}

uint8_t threshold_cm(uint16_t raw)
{
    /* linear map: 0 -> 5 cm, 1023 -> 50 cm */
    return (uint8_t)(5 + ((uint32_t)raw * 45 + 511) / 1023);
}
