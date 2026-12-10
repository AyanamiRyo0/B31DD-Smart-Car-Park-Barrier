#ifndef TICK_H
#define TICK_H

#include <stdint.h>

void tick_init(void);       /* Timer0: 1 ms interrupt */
uint32_t millis(void);      /* milliseconds since start-up */

#endif
