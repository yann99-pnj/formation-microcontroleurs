/* Leçon ADC : mesurer sa propre alimentation grace a la reference interne de 1,1 V. */
#include "uart.h"

static uint16_t lire(uint8_t canal) {
    ADMUX = (1 << REFS0) | canal;               /* reference : AVCC */
    for (volatile uint16_t i = 0; i < 2000; i++) {}   /* laisser la tension s'etablir */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {}
    return ADC;
}

int main(void) {
    uart_init();
    ADCSRA = (1 << ADEN) | 7;                   /* 16 MHz / 128 = 125 kHz : entre 50 et 200 kHz */
    TCCR1B = (1 << CS10);
    uint16_t v = lire(14);                      /* canal 14 : les 1,1 V internes */
    printf("lecture %u sur 1023, donc AVCC = %lu mV\n", v, 1100UL * 1023 / v);
    TCNT1 = 0; ADCSRA |= (1 << ADSC); while (ADCSRA & (1 << ADSC)) {}
    uint16_t c = TCNT1;
    printf("une conversion : %u cycles, soit %u us\n", c, c / 16);
    return 0;
}
