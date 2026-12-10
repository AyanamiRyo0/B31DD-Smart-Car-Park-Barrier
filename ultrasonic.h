#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <stdint.h>

/* HC-SR04: Trig = A5 (PC5), Echo = D2 (PD2, INT0).
   Uses Timer1's counter (already running for the servo, 0.5 us per count). */
#define US_NO_ECHO  0xFFFF

void ultrasonic_init(void);
void ultrasonic_trigger(void);        /* start one measurement (needs >= 60 ms between calls) */
uint8_t ultrasonic_ready(void);       /* 1 when a new result is available */
uint16_t ultrasonic_cm(void);         /* last distance in cm, or US_NO_ECHO */

#endif
