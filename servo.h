#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

/* SG90 on D9 (OC1A), Timer1 Fast PWM mode 14, 50 Hz. */
#define SERVO_CLOSED_US  1000      /* barrier down  (about 0 deg)  - calibrate */
#define SERVO_OPEN_US    2000      /* barrier up    (about 90 deg) - calibrate */

void servo_init(void);
void servo_write_us(uint16_t us);  /* pulse width 500..2500 us */

#endif
