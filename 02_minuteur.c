/* Leçon Minuteurs : une base de temps d'une milliseconde, puis on compte ce que coute une operation. */
#include <avr/interrupt.h>
#include "uart.h"

volatile uint32_t ms;
ISR(TIMER0_COMPA_vect) { ms++; }

static uint32_t millisecondes(void) {
    uint32_t t;
    uint8_t s = SREG; cli();            /* 4 octets : la lecture ne doit pas etre coupee */
    t = ms;
    SREG = s;
    return t;
}

#define CYCLES(op) ({ TCNT1 = 0; op; uint16_t n = TCNT1; n - vide; })

int main(void) {
    uart_init();
    TCCR0A = (1 << WGM01);              /* mode CTC : remise a zero a OCR0A */
    OCR0A  = 249;                       /* 16 MHz / 64 / (249 + 1) = 1000 Hz */
    TIMSK0 = (1 << OCIE0A);
    TCCR0B = (1 << CS01) | (1 << CS00); /* diviseur 64 */
    TCCR1B = (1 << CS10);               /* minuteur 1 : compte chaque cycle */
    sei();

    uint32_t t0 = millisecondes();
    uint32_t tours = 0;
    while (millisecondes() - t0 < 100) {  /* attente non bloquante : on peut travailler */
        if (TIFR1 & (1 << TOV1)) { TIFR1 = (1 << TOV1); tours++; }
    }
    uint32_t cycles = tours * 65536UL + TCNT1;
    printf("100 ms mesurees : %lu cycles environ (attendu 1600000)\n", cycles);

    cli();
    volatile uint16_t vide = 0; volatile float f = 3.7f, g = 1.3f, r;
    volatile int32_t a = 123456, b = 789, c; volatile uint8_t x = 200, y = 7, z;
    TCNT1 = 0; vide = TCNT1;
    printf("cycles : addition 8 bits %u, ", CYCLES(z = x + y));
    printf("multiplication 32 bits %u, ", CYCLES(c = a * b));
    printf("division 32 bits %u\n", CYCLES(c = a / b));
    printf("         multiplication float %u, ", CYCLES(r = f * g));
    printf("division float %u\n", CYCLES(r = f / g));
    (void)z; (void)c; (void)r;
    return 0;
}
