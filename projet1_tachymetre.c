/* Projet 1 : tachymetre. Un capteur donne 2 impulsions par tour sur la broche 2 (INT0). */
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include "uart.h"

#define IMPULSIONS 2
#define TICKS_S 250000UL                        /* minuteur 1 a 16 MHz / 64 : 4 us par tick */

volatile uint16_t debordements;
volatile uint32_t dernier, periode;             /* en ticks */
volatile uint8_t  nouveau, premier = 1;

ISR(TIMER1_OVF_vect) { debordements++; }

ISR(INT0_vect) {
    uint16_t bas = TCNT1, haut = debordements;
    if ((TIFR1 & (1 << TOV1)) && bas < 0x8000) haut++;     /* debordement pas encore compte */
    uint32_t t = ((uint32_t)haut << 16) | bas;
    if (!premier) { periode = t - dernier; nouveau = 1; }
    premier = 0;
    dernier = t;
}

static uint32_t maintenant(void) {
    uint8_t s = SREG; cli();
    uint16_t bas = TCNT1, haut = debordements;
    if ((TIFR1 & (1 << TOV1)) && bas < 0x8000) haut++;
    SREG = s;
    return ((uint32_t)haut << 16) | bas;
}

int main(void) {
    uart_init();
    PORTD |= (1 << PD2);
    EICRA = (1 << ISC01); EIMSK = (1 << INT0);             /* front descendant */
    TCCR1B = (1 << CS11) | (1 << CS10); TIMSK1 = (1 << TOIE1);
    sei();
    uint32_t affiche = 0;
    uint16_t tr_min = 0;
    for (;;) {
        cli(); uint8_t n = nouveau; uint32_t p = periode, d = dernier; nouveau = 0; sei();
        if (n && p) tr_min = 60UL * TICKS_S / IMPULSIONS / p;
        if (maintenant() - d > TICKS_S / 2) { tr_min = 0; premier = 1; }   /* 0,5 s sans impulsion : arret */
        if (maintenant() - affiche >= TICKS_S / 2) {
            affiche += TICKS_S / 2;
            printf("t=%lu ms  %u tr/min\n", affiche / 250, tr_min);
        }
        set_sleep_mode(SLEEP_MODE_IDLE); sleep_mode();      /* dormir jusqu'a la prochaine interruption */
    }
}
