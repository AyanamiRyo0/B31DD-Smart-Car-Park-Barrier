/* Servo PWM with Timer1, register level.
   Prescaler 8: 16 MHz / 8 = 2 MHz -> 0.5 us per count.
   Mode 14 (Fast PWM, TOP = ICR1): ICR1 = 39999 -> 40000 counts = 20 ms = 50 Hz.
   Non-inverting on OC1A: pin goes high at 0, low when TCNT1 reaches OCR1A,
   so pulse width (us) = OCR1A / 2. 1000 us -> 2000, 2000 us -> 4000. */
#include <avr/io.h>
#include "servo.h"

void servo_init(void)
{
    DDRB  |= (1 << PB1);                                   /* D9 / OC1A output */
    ICR1   = 39999;                                        /* 20 ms period */
    OCR1A  = SERVO_CLOSED_US * 2;                          /* start closed */
    TCCR1A = (1 << COM1A1) | (1 << WGM11);                 /* clear OC1A on match; WGM 11:10 = 10 */
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);    /* WGM 13:12 = 11 -> mode 14; prescaler 8 */
}

void servo_write_us(uint16_t us)
{
    if (us < 500)  us = 500;                               /* keep inside the SG90's safe range */
    if (us > 2500) us = 2500;
    OCR1A = us * 2;                                        /* 16-bit write, compiler does high byte first */
}
