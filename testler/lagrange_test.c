/* Adım 5.1 testi — lagrange_katsayilari ve lagrange_birlestir.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -D_POSIX_C_SOURCE=199309L -I. -o testler/lagrange_test testler/lagrange_test.c lagrange.c sss_polinom.c moduler_aritmetik.c -lm
 *   ./testler/lagrange_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "sss.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

static double simdi(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* n paydan k'lı bütün grupları dener: yeni yöntem eski lagrange_interpolasyon ile her y için aynı mı */
static void tum_gruplar(int k, int n) {
    char ad[200];
    long deneme = 0, farkli = 0, grup = 0;
    int x[8];
    for (int m = 0; m < (1 << n); m++) {
        if (__builtin_popcount(m) != k) continue;
        int c = 0; for (int b = 0; b < n; b++) if (m & (1 << b)) x[c++] = b + 1;
        int L[8];
        if (lagrange_katsayilari(x, k, L) != 0) { farkli++; continue; }
        grup++;
        for (int t = 0; t < 2000; t++) {
            int y[8]; for (int i = 0; i < k; i++) y[i] = rand() % 256;
            if (lagrange_birlestir(y, L, k) != lagrange_interpolasyon(x, y, k)) farkli++;
            deneme++;
        }
    }
    snprintf(ad, sizeof ad, "(%d,%d): %ld grup x 2000 rastgele y = %ld deneme, eski yontemle farkli sonuc %ld", k, n, grup, deneme, farkli);
    kontrol(ad, farkli == 0 && grup > 0);
}

int main(void) {
    char ad[200];
    srand(2026);

    tum_gruplar(3, 5);
    tum_gruplar(5, 8);

    /* Shamir ile uçtan uca: her bayt değeri, her 3'lü grup */
    long hata = 0;
    for (int s = 0; s < 256; s++) {
        int* p = sss_polinom_uretme(s, 3);
        int y[5]; for (int i = 0; i < 5; i++) y[i] = (int)sss_polinom(p, 3, i + 1);
        free(p);
        int x[3] = {1, 3, 5}, yy[3] = {y[0], y[2], y[4]}, L[3];
        lagrange_katsayilari(x, 3, L);
        if (lagrange_birlestir(yy, L, 3) != s) hata++;
    }
    snprintf(ad, sizeof ad, "Shamir (3,5), paylar {1,3,5}: 256 bayt degerinin hepsi geri geliyor (hata %ld)", hata);
    kontrol(ad, hata == 0);

    int ayni[3] = {1, 1, 3}, L[3];
    kontrol("ayni pay iki kez {1,1,3} -> -1", lagrange_katsayilari(ayni, 3, L) == -1);

    /* hız: 102.400 bayt, (5,8) */
    long N = 102400; int k = 5, x[5] = {2, 3, 5, 7, 8};
    int* Y = malloc(N * k * sizeof(int));
    unsigned char* a = malloc(N), *b = malloc(N);
    for (long i = 0; i < N * k; i++) Y[i] = rand() % 256;
    double t0 = simdi();
    for (long i = 0; i < N; i++) a[i] = (unsigned char)lagrange_interpolasyon(x, &Y[i * k], k);
    double t1 = simdi();
    int K[5]; lagrange_katsayilari(x, k, K);
    for (long i = 0; i < N; i++) b[i] = (unsigned char)lagrange_birlestir(&Y[i * k], K, k);
    double t2 = simdi();
    int esit = 1; for (long i = 0; i < N; i++) if (a[i] != b[i]) esit = 0;
    snprintf(ad, sizeof ad, "102.400 bayt, (5,8): eski %.1f ms, yeni %.2f ms (%.0f kat hizli), sonuclar birebir ayni",
             1000 * (t1 - t0), 1000 * (t2 - t1), (t1 - t0) / (t2 - t1));
    kontrol(ad, esit && (t2 - t1) < (t1 - t0));
    free(Y); free(a); free(b);

    printf("\n%s\n", kalan == 0 ? "ADIM 5.1 TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
