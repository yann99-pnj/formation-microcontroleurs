/* Leçon Boutons : un vrai bouton rebondit. Compteur naif contre filtre, sur le meme signal. */
#include "uart.h"

/* Etat du contact chaque milliseconde : deux appuis, avec rebonds, et un parasite */
static const char signal[] =
    "0000001011010111111111111111111111111111110100101000000000000000"
    "0000000000010000000000000000101101111111111111111111111010010000000000000000";

/* Le bouton ne change d'etat qu'apres 8 lectures identiques de suite */
static uint8_t filtre(uint8_t brut) {
    static uint8_t historique = 0, etat = 0;
    historique = (historique << 1) | brut;
    if (historique == 0xFF) etat = 1;
    if (historique == 0x00) etat = 0;
    return etat;
}

int main(void) {
    uart_init();
    uint8_t ancien = 0, ancien_f = 0, naif = 0, propre = 0;
    for (uint16_t t = 0; signal[t]; t++) {
        uint8_t b = signal[t] - '0', f = filtre(b);
        if (b && !ancien) naif++;
        if (f && !ancien_f) { propre++; printf("appui valide a t = %u ms\n", t); }
        ancien = b; ancien_f = f;
    }
    printf("compteur naif : %u appuis, avec filtre : %u\n", naif, propre);
    return 0;
}
