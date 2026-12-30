/* Projet 2 : chauffage regule. Thermistance sur A0, chauffage en PWM sur la broche 6. */
#include <avr/interrupt.h>
#include <math.h>
#include "uart.h"

#define CONSIGNE 60.0f
#define TMAX     80.0f                          /* securite */
volatile uint8_t tic;                           /* passe a 1 toutes les 100 ms */
ISR(TIMER1_COMPA_vect) { tic = 1; }

static uint16_t adc_moyen(void) {               /* 16 mesures : moins de bruit */
    uint16_t s = 0;
    for (uint8_t i = 0; i < 16; i++) {
        ADCSRA |= (1 << ADSC); while (ADCSRA & (1 << ADSC)) {}
        s += ADC;
    }
    return s / 16;
}

static float temperature(uint16_t n) {          /* NTC 10k, B=3950, avec 10k vers 5 V */
    float r = 10000.0f * n / (1023.0f - n);
    return 1.0f / (1.0f / 298.15f + log(r / 10000.0f) / 3950.0f) - 273.15f;
}

int main(void) {
    uart_init();
    ADMUX = (1 << REFS0); ADCSRA = (1 << ADEN) | 7;
    DDRD |= (1 << PD6);
    TCCR0A = (1 << COM0A1) | (1 << WGM01) | (1 << WGM00); TCCR0B = (1 << CS01) | (1 << CS00);
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10); OCR1A = 24999; TIMSK1 = (1 << OCIE1A);
    sei();
    float integrale = 0;
    uint16_t k = 0;
    uint8_t defaut = 0;
    for (;;) {
        while (!tic) {}
        tic = 0;
        uint16_t n = adc_moyen();
        if (n < 20 || n > 1003) defaut = 1;                 /* fil coupe ou court-circuit */
        float T = defaut ? 0 : temperature(n);
        if (T > TMAX) defaut = 2;
        float e = CONSIGNE - T, u = 12.0f * e + integrale;
        float s = u < 0 ? 0 : u > 255 ? 255 : u;
        if (s == u || e * u < 0) integrale += 0.03f * e;    /* anti-windup */
        OCR0A = defaut ? 0 : (uint8_t)s;                    /* defaut : chauffage coupe, definitivement */
        if (k++ % 100 == 0)
            printf("t=%3u s  T=%d.%d  chauffage %3u/255  defaut %u\n", k / 10, (int)T, (int)(T * 10) % 10, OCR0A, defaut);
    }
}
