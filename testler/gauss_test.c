/* Adım 3.1 testi — gauss_uret (Box-Muller) fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/gauss_test testler/gauss_test.c gurultu.c -lm
 *   ./testler/gauss_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "gurultu.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

int main(void) {
    const long N = 1000000;
    char ad[200];

    srand(2026);
    double toplam = 0, kare_toplam = 0;
    long bir = 0, iki = 0, uc = 0, gecersiz = 0;
    double en_kucuk = 1e9, en_buyuk = -1e9;
    for (long i = 0; i < N; i++) {
        double z = gauss_uret();
        if (!isfinite(z)) { gecersiz++; continue; }
        toplam += z; kare_toplam += z * z;
        if (fabs(z) <= 1) bir++;
        if (fabs(z) <= 2) iki++;
        if (fabs(z) <= 3) uc++;
        if (z < en_kucuk) en_kucuk = z;
        if (z > en_buyuk) en_buyuk = z;
    }
    double ort = toplam / N;
    double ss = sqrt(kare_toplam / N - ort * ort);

    snprintf(ad, sizeof ad, "1.000.000 sayinin hepsi gecerli (NaN/sonsuz yok: %ld)", gecersiz);
    kontrol(ad, gecersiz == 0);
    snprintf(ad, sizeof ad, "ortalama %.4f (0 olmali)", ort);
    kontrol(ad, fabs(ort) < 0.005);
    snprintf(ad, sizeof ad, "standart sapma %.4f (1 olmali)", ss);
    kontrol(ad, fabs(ss - 1.0) < 0.005);
    snprintf(ad, sizeof ad, "|z| <= 1 orani %%%.2f (normal dagilim: %%68,27)", 100.0 * bir / N);
    kontrol(ad, fabs(100.0 * bir / N - 68.27) < 0.3);
    snprintf(ad, sizeof ad, "|z| <= 2 orani %%%.2f (normal dagilim: %%95,45)", 100.0 * iki / N);
    kontrol(ad, fabs(100.0 * iki / N - 95.45) < 0.2);
    snprintf(ad, sizeof ad, "|z| <= 3 orani %%%.3f (normal dagilim: %%99,73)", 100.0 * uc / N);
    kontrol(ad, fabs(100.0 * uc / N - 99.73) < 0.05);
    snprintf(ad, sizeof ad, "en kucuk %.2f, en buyuk %.2f (her iki yone yayiliyor)", en_kucuk, en_buyuk);
    kontrol(ad, en_kucuk < -4 && en_buyuk > 4);

    /* tekrarlanabilirlik: ayni tohum -> ayni dizi */
    double a[5], b[5];
    srand(42); for (int i = 0; i < 5; i++) a[i] = gauss_uret();
    srand(42); for (int i = 0; i < 5; i++) b[i] = gauss_uret();
    int ayni = 1; for (int i = 0; i < 5; i++) if (a[i] != b[i]) ayni = 0;
    printf("   tohum 42 ile ilk 5 sayi: %.4f %.4f %.4f %.4f %.4f\n", a[0], a[1], a[2], a[3], a[4]);
    kontrol("ayni tohum -> ayni sayilar (tekrarlanabilirlik)", ayni);

    /* sigma ile olcekleme: sigma * z -> standart sapma sigma */
    srand(7);
    double s = 0.3, kt = 0; long M = 200000;
    for (long i = 0; i < M; i++) { double z = s * gauss_uret(); kt += z * z; }
    snprintf(ad, sizeof ad, "0.3 * gauss_uret(): standart sapma %.4f (0.3 olmali)", sqrt(kt / M));
    kontrol(ad, fabs(sqrt(kt / M) - 0.3) < 0.003);

    printf("\n%s\n", kalan == 0 ? "ADIM 3.1 TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
