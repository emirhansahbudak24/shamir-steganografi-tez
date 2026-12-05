/* Adım 1.3 testi — stego_gomme ve stego_cikarma fonksiyonlarını sınar.
 * Derleme (eski kod klasöründe):
 *   gcc -std=c11 -Wall -o stego_test stego_test.c stego_encode.c stego_decode.c stb_impl.c -lm
 *   ./stego_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stb_image.h"
#include "stego.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* Gerçek bir doğa fotoğrafından ortadaki 512x512 gri parçayı örtü olarak kullanır */
static unsigned char* ortu_hazirla(void) {
    int g, h, k;
    unsigned char* tam = stbi_load("input_resim/doga1.jpg", &g, &h, &k, 1);
    if (!tam || g < 512 || h < 512) return NULL;
    unsigned char* ortu = malloc(512 * 512);
    int x0 = (g - 512) / 2, y0 = (h - 512) / 2;
    for (int y = 0; y < 512; y++) memcpy(ortu + y * 512, tam + (long)(y0 + y) * g + x0, 512);
    stbi_image_free(tam);
    return ortu;
}

int main(void) {
    printf("BIT_SAYISI = %d\n", BIT_SAYISI);
    kontrol("BIT_SAYISI 1 olmali (A3: piksel basina 1 bit)", BIT_SAYISI == 1);

    unsigned char* ortu = ortu_hazirla();
    if (!ortu) { kontrol("input_resim/doga1.jpg yuklenemedi (testi eski kod klasorunde calistir)", 0); return 1; }
    const long P = 512 * 512;

    srand(2026);
    long boyutlar[3] = { 1024, 10000, 32768 };   /* 32x32, 100x100 ve örtünün tam kapasitesi */
    for (int t = 0; t < 3; t++) {
        long n = boyutlar[t];
        unsigned char* veri = malloc(n), *kopya = malloc(n), *geri = malloc(n), *stego = malloc(P);
        for (long i = 0; i < n; i++) veri[i] = (unsigned char)(rand() % 256);
        memcpy(kopya, veri, n);
        memcpy(stego, ortu, P);

        long degisen = stego_gomme(stego, P, veri, n);
        int c = stego_cikarma(stego, P, geri, n);

        int maks = 0; double kare = 0; long sayilan = 0;
        for (long i = 0; i < P; i++) {
            int d = abs((int)stego[i] - (int)ortu[i]);
            if (d > maks) maks = d;
            if (d) sayilan++;
            kare += (double)d * d;
        }
        double mse = kare / P, psnr = 10.0 * log10(255.0 * 255.0 / mse);
        double phi = 8.0 * n / P, beklenen = 10.0 * log10(255.0 * 255.0 / (0.5 * phi));
        char ad[220];

        snprintf(ad, sizeof ad, "%5ld bayt: cikarilan veri gomulenle birebir ayni", n);
        kontrol(ad, c == 0 && memcmp(geri, veri, n) == 0);
        snprintf(ad, sizeof ad, "%5ld bayt: gomulen veri dizisi degismedi (stego_gomme kaynagi bozmamali)", n);
        kontrol(ad, memcmp(veri, kopya, n) == 0);
        snprintf(ad, sizeof ad, "%5ld bayt: en buyuk piksel farki %d (en fazla 1 olmali)", n, maks);
        kontrol(ad, maks <= 1);
        snprintf(ad, sizeof ad, "%5ld bayt: donen degisen piksel %ld = sayilan %ld; gomulen bitlerin %%%.1f'i (beklenen ~%%50)",
                 n, degisen, sayilan, 100.0 * degisen / (8.0 * n));
        kontrol(ad, degisen == sayilan && fabs(100.0 * degisen / (8.0 * n) - 50.0) < 2.0);
        snprintf(ad, sizeof ad, "%5ld bayt: doluluk %.4f, PSNR olculen %.2f dB / analitik %.2f dB", n, phi, psnr, beklenen);
        kontrol(ad, fabs(psnr - beklenen) < 0.2);
        free(veri); free(kopya); free(geri); free(stego);
    }

    unsigned char* fazla = calloc(32769, 1), *stego = malloc(P);
    memcpy(stego, ortu, P);
    kontrol("kapasiteyi 1 bayt asan veri reddediliyor (-1) ve ortuye dokunulmuyor",
            stego_gomme(stego, P, fazla, 32769) == -1 && memcmp(stego, ortu, P) == 0);
    kontrol("kapasiteden fazla cikarma istegi reddediliyor (-1)", stego_cikarma(stego, P, fazla, 32769) == -1);

    free(fazla); free(stego); free(ortu);
    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 1.3 (a+b) TAMAM");
    return kalan ? 1 : 0;
}
