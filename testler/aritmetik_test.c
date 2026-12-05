/* Adım 1.1 testi — moduler_aritmetik.c'nin GF(256) sürümünü sınar.
 * Derleme:  gcc -std=c11 -Wall -o aritmetik_test aritmetik_test.c moduler_aritmetik.c
 * Bu dosyayı değiştirmene gerek yok. Fonksiyon adları senin sss.h'indeki adlarla aynıdır. */
#include <stdio.h>
#include "sss.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

int main(void) {
    kontrol("toplama: 0x57 + 0x83 = 0xD4", moduler_toplama(0x57, 0x83) == 0xD4);
    kontrol("toplama: a + a = 0", moduler_toplama(0xAB, 0xAB) == 0);
    kontrol("cikarma: toplamayla ayni (0x57 - 0x83 = 0xD4)", moduler_cikarma(0x57, 0x83) == 0xD4);
    kontrol("cikarma: 0 - x = x (Lagrange'daki pay icin)", moduler_cikarma(0, 5) == 5);

    kontrol("carpma: 0x57 * 0x02 = 0xAE", moduler_carpma(0x57, 0x02) == 0xAE);
    kontrol("carpma: 0x80 * 0x02 = 0x1B (tasma + indirgeme)", moduler_carpma(0x80, 0x02) == 0x1B);
    kontrol("carpma: 0x57 * 0x13 = 0xFE (FIPS-197)", moduler_carpma(0x57, 0x13) == 0xFE);
    kontrol("carpma: 0x57 * 0x83 = 0xC1 (FIPS-197)", moduler_carpma(0x57, 0x83) == 0xC1);
    kontrol("carpma: 0 * 0x57 = 0", moduler_carpma(0, 0x57) == 0);

    int aralik = 1, degisme = 1;
    for (int a = 0; a < 256; a++)
        for (int b = 0; b < 256; b++) {
            long long c = moduler_carpma(a, b);
            if (c < 0 || c > 255) aralik = 0;
            if (c != moduler_carpma(b, a)) degisme = 0;
        }
    kontrol("carpma: 65.536 ciftin hepsinde sonuc 0..255 araliginda", aralik);
    kontrol("carpma: a * b = b * a, tum ciftler", degisme);

    kontrol("ters: 0x53^-1 = 0xCA (AES ornegi)", moduler_ters(0x53, 256) == 0xCA);
    int hepsi = 1;
    for (int a = 1; a < 256; a++)
        if (moduler_carpma(a, moduler_ters(a, 256)) != 1) {
            if (hepsi) printf("   ilk hata: a=0x%02X  ters=0x%02X\n", a, moduler_ters(a, 256));
            hepsi = 0;
        }
    kontrol("ters: 255 elemanin hepsinde a * a^-1 = 1", hepsi);

    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 1.1 TAMAM");
    return kalan ? 1 : 0;
}
