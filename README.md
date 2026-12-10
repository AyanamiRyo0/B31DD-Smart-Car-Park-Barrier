# Smart Car-Park Barrier — B31DD Embedded Systems Mini-Project

A smart car-park entrance barrier on an **ATmega328P**, written in **register-level C** (avr-gcc / Atmel Studio 7) without the Arduino IDE or Arduino libraries.
An ultrasonic sensor detects a car at the gate; if the car waits 2 s and a space is free, a servo lifts the barrier, and it closes 3 s after the car leaves.
The LCD, three LEDs and a time-stamped UART log show the free spaces and the system state.

**Demo video:** https://youtu.be/U3fVVkitNSE

## Features
- Ultrasonic distance measurement (HC-SR04) with median-of-3 filtering and 2 cm hysteresis
- LEDs: green = clear, yellow = approaching (threshold to 2 × threshold), red = at the gate
- Automatic entry after a 2 s stop if a space is free (capacity 5); automatic close 3 s after the car leaves
- Car park full: LCD shows `FULL`, red LED flashes, barrier stays closed
- Potentiometer sets the stopping distance (5–50 cm)
- Button 1 = manual open, button 2 = car exit (frees a space)
- UART log at 9600 baud, plus PC commands: `o` open, `c` close, `s` status, `r` reset spaces, `h` help

## Techniques (7 of 7)
| Technique | Used for | Key registers |
|---|---|---|
| Digital I/O | LEDs, buttons (internal pull-ups), LCD data, sensor trigger | DDRx / PORTx / PINx |
| Timer | Timer0 CTC 1 ms system tick (2 s hold, 3 s auto-close) | TCCR0A/B, OCR0A = 249, TIMSK0 |
| Interrupts | INT0 echo timing, INT1 button 1, PCINT4 button 2, USART RX, Timer0 compare | EICRA, EIMSK, PCICR, PCMSK0 |
| ADC | Threshold potentiometer on ADC0 | ADMUX (AVcc), ADCSRA (÷128) |
| PWM + servo | SG90 barrier, Timer1 fast PWM mode 14, 50 Hz, 1 ms closed / 2 ms open | TCCR1A/B, ICR1 = 39999, OCR1A |
| Serial (UART) | Event log and PC commands, RX ring buffer | UBRR0 = 103, UCSR0B |
| LCD | 16×2 HD44780 in 4-bit mode | PORTD 4–7, PB0 RS, PB2 E |

## Pin map
| Pin | Connection |
|---|---|
| D2 (PD2, INT0) | HC-SR04 Echo |
| A5 (PC5) | HC-SR04 Trig |
| D3 (PD3, INT1) | Button 1 — manual open |
| D12 (PB4, PCINT4) | Button 2 — car exit |
| D9 (PB1, OC1A) | SG90 servo signal |
| A0 (PC0, ADC0) | Threshold potentiometer |
| A1 / A2 / A3 | Green / yellow / red LED |
| D8, D10, D4–D7 | LCD RS, E, D4–D7 (RW to GND) |

## Files
`main.c` state machine · `uart` serial · `tick` 1 ms tick · `leds` · `buttons` · `lcd` · `adc` · `servo` · `ultrasonic` · `parking_gate.atsln/.cproj` Atmel Studio project · `upload.ps1` / `serial_terminal.ps1` PC helper scripts · `serial_log_*.txt` recorded test logs · `02_photos/` build photos

## Build and upload
```
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o parking_gate.elf *.c
avr-objcopy -O ihex -R .eeprom parking_gate.elf parking_gate.hex
avrdude -c arduino -p m328p -P COMx -b 115200 -U flash:w:parking_gate.hex:i
```
Flash 4622 B (14 %), RAM 493 B (24 %).

## AI assistance
See [AI_STATEMENT.txt](AI_STATEMENT.txt).
