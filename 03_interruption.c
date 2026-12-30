/* Leçon Interruptions : latence, et panne causee par l'oubli de volatile ou de protection. */
#include <avr/interrupt.h>
#include "uart.h"

volatile uint16_t instant;
ISR(INT0_vect) { instant = TCNT1; }

volatile uint32_t compteur;                      /* modifie par l'interruption */
ISR(TIMER2_COMPA_vect) { compteur += 0x00010001UL; }   /* les deux moities restent toujours egales */

int main(void) {
    uart_init();
    TCCR1B = (1 << CS10);
    EICRA = (1 << ISC01) | (1 << ISC00);         /* INT0 sur front montant */
    EIMSK = (1 << INT0);
    DDRD |= (1 << PD2);                          /* astuce : en sortie, la broche declenche INT0 */
    sei();
    TCNT1 = 0;
    PORTD |= (1 << PD2);
    while (!instant) {}
    printf("latence jusqu'a la premiere ligne utile : %u cycles, soit %u ns\n", instant, (unsigned)(instant * 125UL / 2));

    TCCR2A = (1 << WGM21); OCR2A = 19; TIMSK2 = (1 << OCIE2A); TCCR2B = (1 << CS21);   /* 100 kHz */
    uint16_t casses = 0, bons = 0;
    for (uint16_t i = 0; i < 20000; i++) {
        uint32_t v = compteur;                   /* lecture en 4 fois : peut etre coupee au milieu */
        if ((uint16_t)v != (uint16_t)(v >> 16)) casses++;
    }
    for (uint16_t i = 0; i < 20000; i++) {
        cli(); uint32_t v = compteur; sei();
        if ((uint16_t)v != (uint16_t)(v >> 16)) bons++;
    }
    printf("lectures fausses sur 20000 : sans protection %u, avec protection %u\n", casses, bons);
    cli();
    return 0;
}
