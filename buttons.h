#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

#define BTN1_EVENT 0x01     /* button 1 on D3 (PD3, INT1)   */
#define BTN2_EVENT 0x02     /* button 2 on D12 (PB4, PCINT4) */

void buttons_init(void);
uint8_t buttons_get_events(void);   /* call often from the main loop; returns new presses */

#endif
