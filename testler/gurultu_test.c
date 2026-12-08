/* Adım 3.2 testi — gurultu_ekle fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/gurultu_test testler/gurultu_test.c gurultu.c -lm
 *   ./testler/gurultu_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "gurultu.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

#define N (512L * 512L)   /* bir taşıyıcı kadar piksel */

/* teorik değişme olasılığı: P(|sigma*z| >= 0.5) = erfc(0.5 / (sigma*sqrt(2))) */
static double teorik(double sigma) { return erfc(0.5 / (sigma * sqrt(2.0))); }

static void sigma_dene(unsigned char* g, double sigma, unsigned int tohum) {
    char ad[200];
    memset(g, 128, N);
    srand(tohum);
    long d = gurultu_ekle(g, N, sigma);
    long sayilan = 0, enbuyuk = 0; double fark_top = 0;
    for (long i = 0; i < N; i++) {
        int f = (int)g[i] - 128;
        if (f) sayilan++;
        if (labs(f) > enbuyuk) enbuyuk = labs(f);
        fark_top += f;
    }
    double oran = 100.0 * d / N, beklenen = 100.0 * teorik(sigma);
    snprintf(ad, sizeof ad, "sigma %.1f: degisen %%%.2f (teorik %%%.2f), donen %ld = sayilan %ld, en buyuk fark %ld",
             sigma, oran, beklenen, d, sayilan, enbuyuk);
    kontrol(ad, d == sayilan && fabs(oran - beklenen) < 0.4);
    snprintf(ad, sizeof ad, "sigma %.1f: ortalama fark %.4f (0 olmali; gurultu goruntuyu kaydirmiyor)", sigma, fark_top / N);
    kontrol(ad, fabs(fark_top / N) < 0.01);
}

int main(void) {
    unsigned char* g = malloc(N);
    unsigned char* kopya = malloc(N);
    char ad[200];

    /* sigma 0: hiçbir şey değişmemeli */
    for (long i = 0; i < N; i++) g[i] = (unsigned char)(i * 7);
    memcpy(kopya, g, N);
    srand(1);
    long d = gurultu_ekle(g, N, 0.0);
    int r_sonra = rand();
    srand(1);
    kontrol("sigma 0: donus 0, gorsel aynen kaldi", d == 0 && memcmp(g, kopya, N) == 0);
    kontrol("sigma 0: rand() hic cagrilmadi (tohum dizisi kaymadi)", r_sonra == rand());

    /* farkli sigma degerleri: degisen piksel orani teorik degere uymali */
    sigma_dene(g, 0.2, 2026);
    sigma_dene(g, 0.3, 2026);
    sigma_dene(g, 0.5, 2026);
    sigma_dene(g, 1.0, 2026);

    /* kirpma: 0 ve 255 sinirlari asilmamali */
    memset(g, 0, N); srand(5); d = gurultu_ekle(g, N, 1.0);
    snprintf(ad, sizeof ad, "kirpma: tum pikseller 0 iken sigma 1 -> negatif yok, degisen %%%.1f (yalniz yukari: teorik %%%.1f)",
             100.0 * d / N, 50.0 * teorik(1.0));
    kontrol(ad, fabs(100.0 * d / N - 50.0 * teorik(1.0)) < 0.5);
    memset(g, 255, N); srand(5); d = gurultu_ekle(g, N, 1.0);
    long ustte = 0; for (long i = 0; i < N; i++) if (g[i] == 255) ustte++;
    snprintf(ad, sizeof ad, "kirpma: tum pikseller 255 iken sigma 1 -> 255'i asan yok, degisen %%%.1f", 100.0 * d / N);
    kontrol(ad, fabs(100.0 * d / N - 50.0 * teorik(1.0)) < 0.5 && ustte == N - d);

    /* tekrarlanabilirlik */
    memset(g, 100, N); memset(kopya, 100, N);
    srand(99); gurultu_ekle(g, N, 0.3);
    srand(99); gurultu_ekle(kopya, N, 0.3);
    kontrol("ayni tohum -> ayni gurultulu gorsel", memcmp(g, kopya, N) == 0);
    memset(kopya, 100, N); srand(100); gurultu_ekle(kopya, N, 0.3);
    kontrol("farkli tohum -> farkli gurultulu gorsel", memcmp(g, kopya, N) != 0);

    free(g); free(kopya);
    printf("\n%s\n", kalan == 0 ? "ADIM 3.2 TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
