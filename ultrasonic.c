/* HC-SR04 distance measurement with an external interrupt.
   1. Trig (PC5) high for >= 10 us starts a ping.
   2. The sensor raises Echo (PD2) for as long as the sound takes to go out and back.
   3. INT0 fires on both edges: the rising edge stores TCNT1, the falling edge works out the width.
   Timer1 runs the servo PWM (mode 14, TOP = 39999, 0.5 us per count), so ICR1 is busy and
   input capture cannot be used. Instead we read TCNT1 in INT0. The counter wraps every
   20 ms, so the difference is taken modulo 40000. Pulses longer than ~19 ms (> ~3.2 m)
   or no echo at all are reported as US_NO_ECHO.
   Distance: sound travels 343 m/s, there and back -> 58 us per cm, i.e. 116 counts per cm. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "ultrasonic.h"
#include "tick.h"

#define TRIG_PIN PC5
#define PERIOD   40000u                 /* Timer1 counts per 20 ms */

static volatile uint16_t t_rise;
static volatile uint32_t ms_rise;
static volatile uint16_t width;         /* in 0.5 us counts */
static volatile uint8_t  state;         /* 0 idle, 1 waiting rise, 2 waiting fall, 3 done, 4 too long */
static uint16_t last_cm = US_NO_ECHO;
static uint8_t  timed_out = 0;       /* last ping got no echo at all */

ISR(INT0_vect)
{
    uint16_t now = TCNT1;
    if (PIND & (1 << PD2)) {            /* rising edge: echo starts */
        t_rise  = now;
        ms_rise = millis();
        state   = 2;
    } else if (state == 2) {            /* falling edge: echo ends */
        if (millis() - ms_rise >= 19) {
            state = 4;                  /* longer than one timer period: out of range */
        } else {
            width = (uint16_t)(((uint32_t)now + PERIOD - t_rise) % PERIOD);   /* 32-bit: avoid 16-bit overflow */
            state = 3;
        }
    }
}

void ultrasonic_init(void)
{
    DDRC  |= (1 << TRIG_PIN);           /* Trig output, low */
    PORTC &= ~(1 << TRIG_PIN);
    DDRD  &= ~(1 << PD2);               /* Echo input, no pull-up (sensor drives it) */
    PORTD &= ~(1 << PD2);
    EICRA |= (1 << ISC00);              /* INT0 on any logical change (ISC01=0, ISC00=1) */
    EICRA &= ~(1 << ISC01);
    EIMSK |= (1 << INT0);
}

void ultrasonic_trigger(void)
{
    if (state == 1 || state == 2) {     /* previous ping never finished: no echo */
        last_cm = US_NO_ECHO;
        timed_out = 1;
    }
    state = 1;
    PORTC |= (1 << TRIG_PIN);
    _delay_us(12);                      /* >= 10 us trigger pulse */
    PORTC &= ~(1 << TRIG_PIN);
}

uint8_t ultrasonic_ready(void)
{
    uint8_t s = state;
    if (timed_out) {                    /* report "no echo" once */
        timed_out = 0;
        return 1;
    }
    if (s == 3) {
        uint16_t w;
        cli(); w = width; sei();        /* 16-bit value shared with the ISR */
        last_cm = (uint16_t)((w + 58) / 116);
        state = 0;
        return 1;
    }
    if (s == 4) {
        last_cm = US_NO_ECHO;
        state = 0;
        return 1;
    }
    return 0;
}

uint16_t ultrasonic_cm(void)
{
    return last_cm;
}
