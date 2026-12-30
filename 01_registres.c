/* Leçon Registres : piloter des broches sans bibliothèque. */
#include "uart.h"

#define LED   PB5                       /* broche 13 de l'Uno */
#define BOUTON PB0                      /* broche 8 */

int main(void) {
    uart_init();
    printf("au depart     DDRB=%02x PORTB=%02x\n", DDRB, PORTB);

    DDRB  |=  (1 << LED);               /* LED en sortie, les autres bits intacts */
    DDRB  &= ~(1 << BOUTON);            /* bouton en entree */
    PORTB |=  (1 << BOUTON);            /* resistance de tirage interne activee */
    printf("configure     DDRB=%02x PORTB=%02x\n", DDRB, PORTB);

    PORTB |= (1 << LED);                /* allumer */
    printf("LED allumee   PORTB=%02x\n", PORTB);
    PORTB ^= (1 << LED);                /* inverser */
    printf("LED inversee  PORTB=%02x\n", PORTB);

    if (PINB & (1 << BOUTON)) printf("bouton lu a 1 : relache (le bouton relie a GND)\n");
    else                      printf("bouton lu a 0 : appuye\n");

    PORTB = (1 << LED);                 /* ERREUR classique : = au lieu de |= */
    printf("apres un =    PORTB=%02x : le tirage du bouton a disparu\n", PORTB);
    return 0;
}
