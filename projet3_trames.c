/* Projet 3 : commandes serie fiables. Trame : 0xAA, longueur, donnees, CRC-8. */
#include <avr/interrupt.h>
#include "uart.h"

#define TAILLE 32                               /* puissance de 2 */
volatile uint8_t tampon[TAILLE], ecrit;
uint8_t lu;
ISR(USART_RX_vect) {
    uint8_t c = UDR0, suivant = (ecrit + 1) & (TAILLE - 1);
    if (suivant != lu) { tampon[ecrit] = c; ecrit = suivant; }     /* plein : on perd l'octet */
}

static uint8_t crc8(uint8_t crc, uint8_t c) {   /* polynome 0x07 */
    crc ^= c;
    for (uint8_t i = 0; i < 8; i++) crc = crc & 0x80 ? (crc << 1) ^ 0x07 : crc << 1;
    return crc;
}

enum { ATTENTE, LONGUEUR, DONNEES, CONTROLE } etat;
static uint8_t trame[8], longueur, recus, crc;
static uint16_t bonnes, mauvaises;

static void executer(void) {
    if (trame[0] == 'V' && longueur == 3) {     /* V, gauche, droite */
        OCR0A = trame[1]; OCR0B = trame[2];
        printf("vitesses %u %u\n", OCR0A, OCR0B);
    } else if (trame[0] == 'S' && longueur == 1) {
        OCR0A = OCR0B = 0;
        printf("arret\n");
    }
}

static void octet(uint8_t c) {                  /* la machine a etats : un octet a la fois */
    switch (etat) {
    case ATTENTE:  if (c == 0xAA) etat = LONGUEUR; break;
    case LONGUEUR: longueur = c; recus = 0; crc = crc8(0, c);
                   etat = (c >= 1 && c <= sizeof trame) ? DONNEES : ATTENTE; break;
    case DONNEES:  trame[recus++] = c; crc = crc8(crc, c);
                   if (recus == longueur) { etat = CONTROLE; }
                   break;
    case CONTROLE: if (c == crc) { bonnes++; executer(); } else { mauvaises++; printf("trame rejetee\n"); }
                   etat = ATTENTE; break;
    }
}

int main(void) {
    uart_init();
    UCSR0B |= (1 << RXCIE0);
    TCCR1B = (1 << CS12) | (1 << CS10);         /* 15625 Hz : surveillance du silence */
    sei();
    uint8_t arrete = 1;
    for (;;) {
        while (lu != ecrit) { octet(tampon[lu]); lu = (lu + 1) & (TAILLE - 1); TCNT1 = 0; arrete = 0; }
        if (!arrete && TCNT1 > 7812) {          /* 0,5 s sans rien recevoir */
            OCR0A = OCR0B = 0; etat = ATTENTE; arrete = 1;
            printf("silence : moteurs coupes (%u bonnes, %u rejetees)\n", bonnes, mauvaises);
        }
    }
}
