/* Adım 3.4b testi — pay_sec fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/pay_sec_test testler/pay_sec_test.c deney.c -lm
 *   ./testler/pay_sec_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "deney.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

static long komb(int n, int k) { long r = 1; for (int i = 1; i <= k; i++) r = r * (n - k + i) / i; return r; }

/* her secimi bir bit maskesine cevirip sayar; hepsi farkli, sirali ve 1..n icinde mi bakar */
static void dagilim_dene(int n, int k, long deneme) {
    char ad[220];
    long sayac[256] = {0};
    int gecerli = 1;
    srand(2026);
    for (long t = 0; t < deneme; t++) {
        int s[255];
        if (pay_sec(n, k, s) != 0) { gecerli = 0; break; }
        int maske = 0;
        for (int i = 0; i < k; i++) {
            if (s[i] < 1 || s[i] > n) gecerli = 0;
            if (i > 0 && s[i] <= s[i - 1]) gecerli = 0;   /* sirali ve farkli */
            maske |= 1 << (s[i] - 1);
        }
        sayac[maske]++;
    }
    snprintf(ad, sizeof ad, "(%d,%d): %ld secimin hepsi %d farkli numara, 1..%d icinde, kucukten buyuge sirali", k, n, deneme, k, n);
    kontrol(ad, gecerli);

    /* her k'li grup esit siklikta mi? (ki-kare) */
    long C = komb(n, k), goren = 0;
    double beklenen = (double)deneme / C, ki = 0, enaz = 1e9, encok = 0;
    for (int m = 0; m < 256; m++) if (sayac[m]) {
        goren++;
        ki += (sayac[m] - beklenen) * (sayac[m] - beklenen) / beklenen;
        if (sayac[m] < enaz) enaz = sayac[m];
        if (sayac[m] > encok) encok = sayac[m];
    }
    /* serbestlik derecesi C-1; %99.9 ust sinir yaklasik: df + 3.1*sqrt(2 df) + 5 */
    double sinir = (C - 1) + 3.1 * sqrt(2.0 * (C - 1)) + 5;
    snprintf(ad, sizeof ad, "(%d,%d): %ld farkli grubun hepsi cikti (%ld), her biri %%%.2f-%%%.2f (beklenen %%%.2f), ki-kare %.1f < %.1f",
             k, n, C, goren, 100.0 * enaz / deneme, 100.0 * encok / deneme, 100.0 / C, ki, sinir);
    kontrol(ad, goren == C && ki < sinir);
}

int main(void) {
    int s[255], s2[255];

    dagilim_dene(5, 3, 200000);
    dagilim_dene(8, 5, 200000);

    srand(42); pay_sec(5, 3, s);
    srand(42); pay_sec(5, 3, s2);
    printf("   tohum 42 ile (3,5) secimi: {%d, %d, %d}\n", s[0], s[1], s[2]);
    kontrol("ayni tohum -> ayni secim (tekrarlanabilirlik)", s[0] == s2[0] && s[1] == s2[1] && s[2] == s2[2]);

    srand(1); pay_sec(5, 5, s);
    kontrol("k = n -> tum paylar {1,2,3,4,5}", s[0] == 1 && s[1] == 2 && s[2] == 3 && s[3] == 4 && s[4] == 5);

    kontrol("k > n -> -1", pay_sec(3, 5, s) == -1);
    kontrol("k = 0 -> -1", pay_sec(5, 0, s) == -1);
    kontrol("n > 255 -> -1", pay_sec(300, 3, s) == -1);

    printf("\n%s\n", kalan == 0 ? "ADIM 3.4b TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
