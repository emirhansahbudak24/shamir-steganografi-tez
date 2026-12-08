/* Adım 3.4d testi — gürültülü kurtarma: doğrudan ve hibrit yöntemin karşılaştırması.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/gurultulu_kurtarma_test testler/gurultulu_kurtarma_test.c deney.c gurultu.c hibrit.c aes.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/gurultulu_kurtarma_test | grep -v "parça"
 * (grep, gömme sırasında yazılan "parça" satırlarını gizler.)
 * Bu dosyayı değiştirmene gerek yok. ara_resim ve output_resim klasörleri var olmalı.
 *
 * Her koşunun sırası (tekrarlanabilirlik, A3 3.3):
 *   srand(tohum) -> pay_sec          : seçilen paylar yalnızca tohuma bağlı; iki yöntemde ve her sigma'da AYNI
 *   srand(tohum) -> gömme            : polinom katsayıları / AES anahtarı ve nonce
 *   (aynı diziden devam) -> gürültü  : yöntemin BÜTÜN stego dosyalarına
 *   kurtarma (seçilen k pay) -> ölçüm (BER, PSNR, farklı bayt)                                          */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "sss.h"
#include "stego.h"
#include "hibrit.h"
#include "gurultu.h"
#include "psnr.h"
#include "deney.h"

#define GIZLI "input_resim/mona_320.png"
#define TOHUM 2026
#define K 3
#define N 5

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

typedef struct { double ber, psnr; long farkli, gurultu; } Sonuc;

static int dogrudan_kos(double sigma, const int* secim, Sonuc* s) {
    srand(TOHUM);
    if (sss_encode(GIZLI, K, N) != 0) return -1;

    int g = 0, y = 0, sonraki = 1, adet = 0;
    for (int i = 1; i <= N; i++) {
        char yol[64]; sprintf(yol, "ara_resim/pay%d.png", i);
        adet = stego_encode(yol, i, sonraki, &g, &y);
        if (adet < 0) return -1;
        sonraki += adet;
    }

    s->gurultu = dogrudan_gurultu_ekle(N, adet, sigma);
    if (s->gurultu < 0) return -1;

    for (int j = 0; j < K; j++)
        if (stego_decode(secim[j], adet, g, y) != 0) return -1;

    if (sss_birlestir(secim, K, "output_resim", "output_resim/dogrudan_kurtarilan.png") != 0) return -1;
    return kurtarma_olc(GIZLI, "output_resim/dogrudan_kurtarilan.png", &s->ber, &s->psnr, &s->farkli);
}

static int hibrit_kos(double sigma, const int* secim, Sonuc* s) {
    int g = 0, y = 0, adet = 0;
    srand(TOHUM);
    if (hibrit_encode(GIZLI, K, N, 1, &g, &y, &adet) < 0) return -1;

    s->gurultu = hibrit_gurultu_ekle(N, adet, sigma);
    if (s->gurultu < 0) return -1;

    if (hibrit_decode(secim, K, g, y, "output_resim/hibrit_kurtarilan.png") != 0) return -1;
    return kurtarma_olc(GIZLI, "output_resim/hibrit_kurtarilan.png", &s->ber, &s->psnr, &s->farkli);
}

/* dogrudan yontemde bir gizli bayt, k payin 8k bitinden biri bozulursa yanlis cikar: 1 - (1 - p)^(8k) */
static double teorik_yanlis_bayt(double sigma) {
    double p = erfc(0.5 / (sigma * sqrt(2.0)));      /* bir bitin bozulma olasiligi (3.3) */
    return 1.0 - pow(1.0 - p, 8.0 * K);
}

static void psnr_yaz(char* b, double p) { if (isinf(p)) sprintf(b, "sonsuz"); else sprintf(b, "%.2f dB", p); }

int main(void) {
    double sigmalar[] = {0.0, 0.10, 0.15, 0.20, 0.30};
    int S = 5;
    Sonuc d[5], h[5];
    char ad[220];

    /* pay seçimi yalnızca tohuma bağlı: iki yöntem ve her sigma aynı paylarla karşılaştırılır */
    int secim[K];
    srand(TOHUM); pay_sec(N, K, secim);
    printf("tohum %d, (%d,%d), secilen paylar: {%d, %d, %d}\n", TOHUM, K, N, secim[0], secim[1], secim[2]);

    for (int i = 0; i < S; i++) {
        printf("\n=== sigma %.2f: dogrudan ===\n", sigmalar[i]);
        if (dogrudan_kos(sigmalar[i], secim, &d[i]) != 0) { printf("dogrudan kosu basarisiz\n"); return 1; }
        printf("=== sigma %.2f: hibrit ===\n", sigmalar[i]);
        if (hibrit_kos(sigmalar[i], secim, &h[i]) != 0) { printf("hibrit kosu basarisiz\n"); return 1; }
    }

    printf("\n%-6s | %-34s | %-34s\n", "", "DOGRUDAN (20 tasiyici)", "HIBRIT (9 tasiyici)");
    printf("%-6s | %8s %9s %14s | %8s %9s %14s\n", "sigma", "BER", "PSNR", "farkli bayt", "BER", "PSNR", "farkli bayt");
    printf("-------+------------------------------------+------------------------------------\n");
    for (int i = 0; i < S; i++) {
        char p1[20], p2[20]; psnr_yaz(p1, d[i].psnr); psnr_yaz(p2, h[i].psnr);
        printf("%-6.2f | %7.3f%% %9s %7ld/102400 | %7.3f%% %9s %7ld/102400\n",
               sigmalar[i], 100 * d[i].ber, p1, d[i].farkli, 100 * h[i].ber, p2, h[i].farkli);
    }
    printf("\n");

    kontrol("sigma 0: iki yontem de birebir (farkli bayt 0, PSNR sonsuz)", d[0].farkli == 0 && h[0].farkli == 0);
    kontrol("sigma 0: gurultu hicbir pikseli degistirmedi", d[0].gurultu == 0 && h[0].gurultu == 0);
    snprintf(ad, sizeof ad, "sigma 0.10: iki yontem de neredeyse kusursuz (BER %%%.4f / %%%.4f)", 100 * d[1].ber, 100 * h[1].ber);
    kontrol(ad, d[1].ber < 0.001 && h[1].ber < 0.001);
    for (int i = 2; i <= 3; i++) {
        double t = teorik_yanlis_bayt(sigmalar[i]), o = d[i].farkli / 102400.0;
        snprintf(ad, sizeof ad, "sigma %.2f: dogrudan yanlis bayt %%%.2f (teorik 1-(1-p)^(8k) = %%%.2f)", sigmalar[i], 100 * o, 100 * t);
        kontrol(ad, fabs(o - t) < 0.01);
    }
    snprintf(ad, sizeof ad, "sigma 0.20: hibrit tamamen coktu (BER %%%.1f ~ %%50: anahtar ya da nonce bozuk)", 100 * h[3].ber);
    kontrol(ad, h[3].ber > 0.45);
    snprintf(ad, sizeof ad, "sigma 0.30: iki yontem de agir bozuk (dogrudan %%%.1f, hibrit %%%.1f)", 100 * d[4].ber, 100 * h[4].ber);
    kontrol(ad, d[4].ber > 0.30 && h[4].ber > 0.45);
    kontrol("dogrudan: sigma arttikca BER artiyor", d[0].ber <= d[1].ber && d[1].ber <= d[2].ber && d[2].ber <= d[3].ber && d[3].ber <= d[4].ber);

    printf("\n%s\n", kalan == 0 ? "ADIM 3.4d TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
