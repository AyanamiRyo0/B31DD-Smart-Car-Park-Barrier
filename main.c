/* B31DD mini-project: smart car-park barrier (ATmega328P, register-level C).

   Hardware: HC-SR04 (Trig A5, Echo D2/INT0), SG90 servo (D9/OC1A), 1602 LCD (4-bit),
   threshold pot (A0/ADC0), LEDs green/yellow/red (A1/A2/A3), button 1 (D3/INT1),
   button 2 (D12/PCINT4), USB serial 9600 baud.

   Behaviour (state machine, all timing from the 1 ms Timer0 tick, no blocking delays):
     IDLE      no car near: green LED, barrier down.
     APPROACH  car between threshold and 2x threshold: yellow LED.
     WAITING   car within threshold: red LED; if it stays there 2 s and a space is free,
               the barrier opens and the free-space count goes down by 1.
     OPEN      barrier up, green LED; once the car has gone (distance > threshold)
               for 3 s the barrier closes automatically.
     FULL      no free space: red LED flashes, LCD shows FULL, barrier stays down.
   Button 1 = manual open (attendant). Button 2 = a car left by the exit, free spaces + 1.
   Serial commands from the PC: o = open, c = close, s = status, r = reset spaces, h = help.
   Every entry, exit and command is logged to the PC with a time stamp. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "uart.h"
#include "tick.h"
#include "leds.h"
#include "buttons.h"
#include "lcd.h"
#include "adc.h"
#include "servo.h"
#include "ultrasonic.h"

#define CAPACITY        5
#define STOP_HOLD_MS    2000     /* car must stay within the threshold this long */
#define CLOSE_DELAY_MS  3000     /* barrier closes this long after the car has gone */
#define PING_MS         100      /* ultrasonic measurement interval */
#define LCD_MS          250      /* LCD refresh interval */
#define HYST_CM         2        /* hysteresis on the threshold */

typedef enum { S_IDLE, S_APPROACH, S_WAITING, S_OPEN, S_FULL } state_t;

static const char *const state_name[] = { "IDLE", "APPROACH", "WAITING", "OPEN", "FULL" };

static state_t  state = S_IDLE;
static uint8_t  spaces = CAPACITY;
static uint16_t dist = US_NO_ECHO;
static uint8_t  thr = 20;
static uint32_t t_state = 0;     /* when the current timed condition started */
static uint32_t entries = 0, exits = 0;

/* Ultrasonic readings occasionally drop out (no echo) or jump when the target is at an angle.
   Filter: ignore up to 2 missing echoes in a row (keep the last good value), and take the
   median of the last 3 good readings so one wrong value cannot start or reset a timer. */
static uint16_t filter_distance(uint16_t raw)
{
    static uint16_t h[3] = { US_NO_ECHO, US_NO_ECHO, US_NO_ECHO };
    static uint8_t  misses = 0;

    if (raw == US_NO_ECHO) {
        if (++misses < 3) return dist;          /* short dropout: keep previous value */
        h[0] = h[1] = h[2] = US_NO_ECHO;        /* really nothing there */
        return US_NO_ECHO;
    }
    misses = 0;
    h[0] = h[1]; h[1] = h[2]; h[2] = raw;
    uint16_t a = h[0], b = h[1], c = h[2], t;   /* median of three */
    if (a > b) { t = a; a = b; b = t; }
    if (b > c) { t = b; b = c; c = t; }
    if (a > b) { t = a; a = b; b = t; }
    return b;
}

static void log_time(void)
{
    uint32_t ms = millis();
    uart_puts("[");
    uart_putu(ms / 1000); uart_putc('.');
    uint16_t frac = (uint16_t)(ms % 1000);
    if (frac < 100) uart_putc('0');
    if (frac < 10)  uart_putc('0');
    uart_putu(frac);
    uart_puts(" s] ");
}

static void print_status(void)
{
    log_time();
    uart_puts("state="); uart_puts(state_name[state]);
    uart_puts(" spaces="); uart_putu(spaces); uart_putc('/'); uart_putu(CAPACITY);
    uart_puts(" dist=");
    if (dist == US_NO_ECHO) uart_puts("none"); else { uart_putu(dist); uart_puts("cm"); }
    uart_puts(" thr="); uart_putu(thr); uart_puts("cm");
    uart_puts(" entries="); uart_putu(entries);
    uart_puts(" exits="); uart_putu(exits);
    uart_puts("\r\n");
}

static void set_state(state_t s)
{
    state = s;
    t_state = millis();
    leds_all_off();
    switch (s) {
    case S_IDLE:     servo_write_us(SERVO_CLOSED_US); led_on(LED_GREEN);  break;
    case S_APPROACH: led_on(LED_YELLOW); break;
    case S_WAITING:  led_on(LED_RED);    break;
    case S_OPEN:     servo_write_us(SERVO_OPEN_US);   led_on(LED_GREEN);  break;
    case S_FULL:     led_on(LED_RED);    break;
    }
    log_time(); uart_puts("-> "); uart_puts(state_name[s]); uart_puts("\r\n");
}

static void open_gate(const char *why)
{
    log_time(); uart_puts("OPEN ("); uart_puts(why); uart_puts(")\r\n");
    set_state(S_OPEN);
}

static void update_lcd(void)
{
    lcd_goto(0, 0);
    if (state == S_FULL) {
        lcd_puts("FULL  no space  ");
    } else {
        lcd_puts("Free:"); lcd_putu(spaces); lcd_putc('/'); lcd_putu(CAPACITY);
        lcd_putc(' ');
        lcd_puts(state_name[state]);
        lcd_puts("        ");
    }
    lcd_goto(1, 0);
    lcd_puts("D:");
    if (dist == US_NO_ECHO) lcd_puts("---"); else lcd_putu(dist);
    lcd_puts(" T:"); lcd_putu(thr); lcd_puts("cm      ");
}

static void handle_command(char c)
{
    switch (c) {
    case 'o': case 'O': open_gate("PC command"); break;
    case 'c': case 'C':
        log_time(); uart_puts("CLOSE (PC command)\r\n");
        set_state(S_IDLE);
        break;
    case 's': case 'S': print_status(); break;
    case 'r': case 'R':
        spaces = CAPACITY;
        log_time(); uart_puts("spaces reset to "); uart_putu(CAPACITY); uart_puts("\r\n");
        if (state == S_FULL) set_state(S_IDLE);
        break;
    case 'h': case 'H': case '?':
        uart_puts("Commands: o=open  c=close  s=status  r=reset spaces  h=help\r\n");
        break;
    default: break;      /* ignore newlines and anything else */
    }
}

int main(void)
{
    uint32_t last_ping = 0, last_lcd = 0, last_blink = 0;

    uart_init();
    tick_init();
    leds_init();
    buttons_init();
    adc_init();
    servo_init();
    ultrasonic_init();
    sei();

    lcd_init();
    lcd_goto(0, 0); lcd_puts("Smart Car Park");
    lcd_goto(1, 0); lcd_puts("B31DD  starting");

    uart_puts("\r\n=== B31DD smart car-park barrier ===\r\n");
    uart_puts("Commands: o=open  c=close  s=status  r=reset spaces  h=help\r\n");
    set_state(S_IDLE);

    while (1) {
        uint32_t now = millis();

        /* ---- inputs ---- */
        if (now - last_ping >= PING_MS) {
            last_ping = now;
            ultrasonic_trigger();
        }
        uint8_t new_dist = ultrasonic_ready();
        if (new_dist) {
            dist = filter_distance(ultrasonic_cm());
            thr  = threshold_cm(adc_read());
        }
        /* 2 cm hysteresis: once a car counts as "near" it must move 2 cm further out
           before it stops being near, so a car right on the threshold does not flicker */
        uint8_t was_near = (state == S_WAITING || state == S_FULL);
        uint16_t lim = was_near ? (uint16_t)thr + HYST_CM : thr;
        uint8_t near = (dist != US_NO_ECHO) && (dist <= lim);
        uint8_t mid  = (dist != US_NO_ECHO) && !near && (dist <= 2u * thr);

        uint8_t ev = buttons_get_events();
        if (ev & BTN1_EVENT) open_gate("button 1");
        if (ev & BTN2_EVENT) {
            if (spaces < CAPACITY) { spaces++; exits++; }   /* never more exits than entries */
            log_time(); uart_puts("EXIT  spaces="); uart_putu(spaces); uart_puts("\r\n");
            if (state == S_FULL) set_state(S_IDLE);
        }

        int16_t c;
        while ((c = uart_getc()) >= 0) handle_command((char)c);

        /* ---- state machine (re-evaluated on each new distance) ---- */
        if (new_dist) {
            switch (state) {
            case S_IDLE:
            case S_APPROACH:
                if (near)       set_state(spaces ? S_WAITING : S_FULL);
                else if (mid)   { if (state != S_APPROACH) set_state(S_APPROACH); }
                else            { if (state != S_IDLE) set_state(S_IDLE); }
                break;
            case S_WAITING:
                if (!near) {
                    set_state(mid ? S_APPROACH : S_IDLE);     /* car moved away */
                } else if (now - t_state >= STOP_HOLD_MS) {
                    if (spaces) {
                        spaces--;
                        entries++;
                        log_time(); uart_puts("ENTRY  dist="); uart_putu(dist);
                        uart_puts("cm  spaces="); uart_putu(spaces); uart_puts("\r\n");
                        open_gate("car stopped 2 s");
                    } else {
                        set_state(S_FULL);
                    }
                }
                break;
            case S_OPEN:
                if (near) t_state = now;                      /* car still there: restart 3 s */
                else if (now - t_state >= CLOSE_DELAY_MS) {
                    log_time(); uart_puts("CLOSE (car gone 3 s)\r\n");
                    set_state(S_IDLE);
                }
                break;
            case S_FULL:
                if (!near && !mid) set_state(S_IDLE);         /* refused car drove away */
                break;
            }
        }

        /* ---- outputs ---- */
        if (state == S_FULL && now - last_blink >= 250) {    /* flash red when full */
            last_blink = now;
            PORTC ^= (1 << LED_RED);
        }
        if (now - last_lcd >= LCD_MS) {
            last_lcd = now;
            update_lcd();
        }
    }
}
