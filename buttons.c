/* Two push buttons wired to GND, using the internal pull-ups (pressed = 0).
   Button 1: D3  = PD3 = INT1   (external interrupt, falling edge)
   Button 2: D12 = PB4 = PCINT4 (pin-change interrupt)
   The ISRs only note "something happened" and when; the main loop confirms
   the press after 30 ms (debouncing), outside the interrupt. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "buttons.h"
#include "tick.h"

#define DEBOUNCE_MS 30

static volatile uint8_t  pending1 = 0, pending2 = 0;
static volatile uint32_t t1 = 0, t2 = 0;
static uint8_t held1 = 0, held2 = 0;

ISR(INT1_vect)                       /* falling edge on D3 */
{
    if (!pending1) { pending1 = 1; t1 = millis(); }
}

ISR(PCINT0_vect)                     /* any change on PB4 */
{
    if (!(PINB & (1 << PB4)) && !pending2) { pending2 = 1; t2 = millis(); }
}

void buttons_init(void)
{
    DDRD  &= ~(1 << PD3);            /* D3 input  */
    PORTD |=  (1 << PD3);            /* pull-up on */
    DDRB  &= ~(1 << PB4);            /* D12 input */
    PORTB |=  (1 << PB4);            /* pull-up on */

    EICRA |= (1 << ISC11);           /* INT1 on falling edge (ISC11=1, ISC10=0) */
    EICRA &= ~(1 << ISC10);
    EIMSK |= (1 << INT1);            /* enable INT1 */

    PCICR  |= (1 << PCIE0);          /* enable pin-change group 0 (PB0..PB7) */
    PCMSK0 |= (1 << PCINT4);         /* only watch PB4 */
}

uint8_t buttons_get_events(void)
{
    uint8_t events = 0;
    uint32_t now = millis();
    uint8_t p1, p2;
    uint32_t s1, s2;

    cli();                            /* take a consistent copy of the ISR data */
    p1 = pending1; s1 = t1;
    p2 = pending2; s2 = t2;
    sei();

    /* button 1 */
    if (PIND & (1 << PD3)) held1 = 0;                     /* released */
    if (p1 && (now - s1) >= DEBOUNCE_MS) {
        if (!(PIND & (1 << PD3)) && !held1) { events |= BTN1_EVENT; held1 = 1; }
        pending1 = 0;
    }

    /* button 2 */
    if (PINB & (1 << PB4)) held2 = 0;
    if (p2 && (now - s2) >= DEBOUNCE_MS) {
        if (!(PINB & (1 << PB4)) && !held2) { events |= BTN2_EVENT; held2 = 1; }
        pending2 = 0;
    }

    return events;
}
