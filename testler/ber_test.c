/* Adım 3.3 testi — ber_hesapla fonksiyonunu sınar; sonra gürültünün LSB'de bit hatasına dönüşmesini ölçer.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/ber_test testler/ber_test.c psnr.c gurultu.c stego_encode.c stego_decode.c -lm
 *   ./testler/ber_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "psnr.h"
#include "gurultu.h"
#include "stego.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* 1 bit LSB'de teorik bit hatası: yuvarlanmış gürültü TEK sayıysa son bit çevrilir.
 * P(tek) = toplam_{m=1,3,5,...} [ P(|n| >= m-0.5) - P(|n| >= m+0.5) ],  P(|n| >= t) = erfc(t / (sigma*sqrt 2)) */
static double teorik_ber(double s) {
    double p = 0;
    for (int m = 1; m < 50; m += 2)
        p += erfc((m - 0.5) / (s * sqrt(2.0))) - erfc((m + 0.5) / (s * sqrt(2.0)));
    return p;
}

int main(void) {
    char ad[200];
    unsigned char a[4] = {0x00, 0xFF, 0x0F, 0xA5};
    unsigned char b[4] = {0x00, 0xFF, 0x0F, 0xA5};

    kontrol("ayni diziler -> BER 0", ber_hesapla(a, b, 4) == 0.0);

    b[2] = 0x0E;   /* 1 bit farkli */
    snprintf(ad, sizeof ad, "32 bitten 1'i farkli -> BER %.5f (1/32 = 0.03125)", ber_hesapla(a, b, 4));
    kontrol(ad, fabs(ber_hesapla(a, b, 4) - 1.0 / 32) < 1e-12);

    b[2] = 0x0F; b[0] = 0x0F;   /* 0x00 ile 0x0F: 4 bit farkli */
    snprintf(ad, sizeof ad, "0x00 / 0x0F (4 bit farkli) -> BER %.5f (4/32 = 0.125)", ber_hesapla(a, b, 4));
    kontrol(ad, fabs(ber_hesapla(a, b, 4) - 4.0 / 32) < 1e-12);

    for (int i = 0; i < 4; i++) b[i] = (unsigned char)~a[i];   /* her bit ters */
    kontrol("tum bitler ters -> BER 1", ber_hesapla(a, b, 4) == 1.0);

    kontrol("0 bayt -> BER 0 (sifira bolme yok)", ber_hesapla(a, b, 0) == 0.0);

    /* rastgele iki dizi: bitlerin yarisi farkli olmali */
    long N = 100000;
    unsigned char* x = malloc(N), *y = malloc(N);
    srand(3);
    for (long i = 0; i < N; i++) { x[i] = rand() & 0xFF; y[i] = rand() & 0xFF; }
    snprintf(ad, sizeof ad, "iki rastgele dizi -> BER %.4f (0.5 olmali: yazi-tura)", ber_hesapla(x, y, N));
    kontrol(ad, fabs(ber_hesapla(x, y, N) - 0.5) < 0.005);
    free(x); free(y);

    /* gurultu -> bit hatasi: 32.768 bayt 512x512 tasiyiciya gomulur, gurultu eklenir, geri cikarilir */
    printf("\n--- gurultu LSB'de bit hatasina nasil donusuyor? (1 tasiyici, 32.768 bayt) ---\n");
    long T = 512L * 512L, V = T / 8;
    unsigned char* tasiyici = malloc(T), *veri = malloc(V), *cikan = malloc(V);
    double sigmalar[] = {0.0, 0.2, 0.3, 0.5, 1.0};
    for (int s = 0; s < 5; s++) {
        srand(2026);
        for (long i = 0; i < V; i++) veri[i] = rand() & 0xFF;
        memset(tasiyici, 128, T);
        stego_gomme(tasiyici, T, veri, V);
        long degisen = gurultu_ekle(tasiyici, T, sigmalar[s]);
        stego_cikarma(tasiyici, T, cikan, V);
        double ber = ber_hesapla(veri, cikan, V);
        double t = (sigmalar[s] > 0) ? teorik_ber(sigmalar[s]) : 0.0;
        snprintf(ad, sizeof ad, "sigma %.1f: degisen piksel %%%.2f, BER %%%.2f (teorik %%%.2f)",
                 sigmalar[s], 100.0 * degisen / T, 100.0 * ber, 100.0 * t);
        kontrol(ad, fabs(ber - t) < 0.004);
    }
    free(tasiyici); free(veri); free(cikan);

    printf("\n%s\n", kalan == 0 ? "ADIM 3.3 TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
