/* Banc d'essai sur PC : fait tourner le vrai binaire AVR dans simavr et simule ce qui est branche dessus.
   gcc banc_essai.c -lsimavr -lelf -lm -o banc && ./banc tachymetre projet1.elf 4 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/avr_adc.h>
#include <simavr/avr_uart.h>

static avr_t *avr;
static void sortie(struct avr_irq_t *i, uint32_t v, void *p) { (void)i; (void)p; putchar(v); }

/* moteur : 1500 tr/min, puis 3000, puis arret ; 2 impulsions par tour */
static avr_irq_t *pd2;
static avr_cycle_count_t impulsion(avr_t *a, avr_cycle_count_t quand, void *p) {
    (void)a;
    static int niveau; (void)p;
    double t = quand / 16e6, f = t < 1.5 ? 50 : t < 3 ? 100 : 0;
    if (!f) return 0;
    avr_raise_irq(pd2, niveau ^= 1);
    return quand + (avr_cycle_count_t)(16e6 / f / 2);
}

/* piece chauffee : 60 W, 0,8 degre par watt, 40 s de constante de temps */
static double T = 20; static int coupure;
static avr_cycle_count_t thermique(avr_t *a, avr_cycle_count_t quand, void *p) {
    (void)p;
    double t = quand / 16e6, P = 60.0 * a->data[0x47] / 255, dt = 0.01;         /* 0x47 : OCR0A */
    T += dt * (20 + 1.5 * P * (t > 100 ? 0.7 : 1) - T) / 40;                    /* courant d'air a 100 s */
    double r = 10000 * exp(3950 * (1 / (T + 273.15) - 1 / 298.15)), v = 5000 * r / (r + 10000);
    if (coupure && t > coupure) v = 5000;                                       /* fil arrache */
    avr_raise_irq(avr_io_getirq(a, AVR_IOCTL_ADC_GETIRQ, 0), (int)(v + 4.0 * rand() / RAND_MAX - 2));
    return quand + 160000;
}

/* trames : bonne, bruit, abimee, bonne, arret */
static const unsigned char flux[] = {0xAA,3,'V',120,130,0, 7,99,0xFF, 0xAA,3,'V',200,200,0, 0xAA,3,'V',80,90,0, 0xAA,1,'S',0};
static unsigned char tx[sizeof flux];
static unsigned char crc(const unsigned char *d, int n) {
    unsigned char c = 0;
    while (n--) { c ^= *d++; for (int i = 0; i < 8; i++) c = c & 0x80 ? (c << 1) ^ 7 : c << 1; }
    return c;
}
static avr_cycle_count_t emettre(avr_t *a, avr_cycle_count_t quand, void *p) {
    static unsigned n; (void)p;
    avr_raise_irq(avr_io_getirq(a, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT), tx[n++]);
    return n < sizeof tx ? quand + 16000 : 0;
}

int main(int c, char **v) {
    elf_firmware_t f; memset(&f, 0, sizeof f);
    if (c < 4 || elf_read_firmware(v[2], &f)) return 1;
    avr = avr_make_mcu_by_name("atmega328p"); avr_init(avr); avr_load_firmware(avr, &f);
    avr->frequency = 16000000; avr->avcc = avr->aref = avr->vcc = 5000;
    uint32_t fl = 0; avr_ioctl(avr, AVR_IOCTL_UART_SET_FLAGS('0'), &fl);
    avr_irq_register_notify(avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT), sortie, NULL);
    if (!strcmp(v[1], "tachymetre")) {
        pd2 = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 2);
        avr_cycle_timer_register(avr, 16000, impulsion, NULL);
    } else if (!strcmp(v[1], "thermostat")) {
        coupure = c > 4 ? atoi(v[4]) : 0;
        avr_cycle_timer_register(avr, 1000, thermique, NULL);
    } else if (!strcmp(v[1], "trames")) {
        memcpy(tx, flux, sizeof tx);
        tx[5] = crc(tx + 1, 4); tx[14] = crc(tx + 10, 4) ^ 0x10; tx[20] = crc(tx + 16, 4); tx[24] = crc(tx + 22, 2);
        avr_cycle_timer_register(avr, 160000, emettre, NULL);
    }
    while (avr->cycle < atof(v[3]) * 16e6) { int s = avr_run(avr); if (s == cpu_Done || s == cpu_Crashed) break; }
    return 0;
}
