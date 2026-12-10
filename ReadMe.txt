B31DD Embedded Systems - Mini-Project: Smart Car-Park Barrier
=============================================================

A smart car-park barrier on an ATmega328P, written in register-level C without Arduino
libraries: an ultrasonic sensor detects cars, a servo barrier opens after a 2 s stop when a
space is free, and the LCD, LEDs and a UART log show the status.

Demo video: https://youtu.be/U3fVVkitNSE
Video file on GitHub: https://github.com/AyanamiRyo0/B31DD-Smart-Car-Park-Barrier/blob/main/video/B31DD_demo_v4.mp4

Techniques used (7 of 7): Digital I/O, Timers, Interrupts, ADC, PWM + servo, Serial UART, LCD.

Files
-----
main.c                    state machine, distance filtering, LCD/UART output, PC commands
uart.c / uart.h           USART0 9600 8N1, transmit by polling, receive interrupt + ring buffer
tick.c / tick.h           Timer0 CTC 1 ms system tick, millis()
leds.c / leds.h           green / yellow / red status LEDs
buttons.c / buttons.h     button 1 (INT1) and button 2 (PCINT4), 30 ms debounce
lcd.c / lcd.h             HD44780 16x2 LCD driver, 4-bit mode
adc.c / adc.h             ADC0 threshold potentiometer, mapped to 5-50 cm
servo.c / servo.h         SG90 servo, Timer1 fast PWM mode 14, 50 Hz
ultrasonic.c / .h         HC-SR04, echo timed with INT0 and the Timer1 counter
parking_gate.atsln/.cproj Atmel Studio 7 project
parking_gate.hex          compiled firmware
AI_STATEMENT.txt          statement on the use of AI tools

Build and upload
----------------
Open parking_gate.atsln in Atmel Studio 7 (ATmega328P, F_CPU = 16 MHz) and build, or:
  avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o parking_gate.elf *.c
  avr-objcopy -O ihex -R .eeprom parking_gate.elf parking_gate.hex
  avrdude -c arduino -p m328p -P COMx -b 115200 -U flash:w:parking_gate.hex:i
Serial monitor: 9600 baud. Commands: o = open, c = close, s = status, r = reset spaces, h = help.

Pin map
-------
D2 (PD2, INT0)    HC-SR04 Echo          A5 (PC5)          HC-SR04 Trig
D3 (PD3, INT1)    button 1 (manual open) D12 (PB4, PCINT4) button 2 (car exit)
D9 (PB1, OC1A)    SG90 servo signal     A0 (PC0, ADC0)    threshold potentiometer
A1 / A2 / A3      green / yellow / red LED
D8 (PB0) LCD RS,  D10 (PB2) LCD E,  D4-D7 (PD4-PD7) LCD D4-D7,  LCD RW to GND
D0 / D1           USB serial (UART)

AI assistance: see AI_STATEMENT.txt
