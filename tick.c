/* Timer0 system tick: one compare-match interrupt every 1 ms.
   16 MHz / 64 (prescaler) = 250 kHz -> 4 us per count.
   CTC mode counts 0..OCR0A, so OCR0A = 249 gives 250 counts = 1 ms. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "tick.h"

static volatile uint32_t ms_count = 0;

ISR(TIMER0_COMPA_vect)
{
    ms_count++;
}

void tick_init(void)
{
    TCCR0A = (1 << WGM01);                 /* CTC mode (clear timer on compare match) */
    OCR0A  = 249;                          /* TOP value -> 1 ms period */
    TCCR0B = (1 << CS01) | (1 << CS00);    /* prescaler 64, timer starts */
    TIMSK0 = (1 << OCIE0A);                /* enable compare match A interrupt */
}

uint32_t millis(void)
{
    uint32_t m;
    uint8_t sreg = SREG;                   /* remember interrupt state */
    cli();                                 /* 32-bit read is 4 bytes: stop the ISR changing it mid-read */
    m = ms_count;
    SREG = sreg;                           /* restore interrupt state */
    return m;
}
