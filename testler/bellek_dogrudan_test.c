/* Adım 5.2b testi — dogrudan_paylastir ve dogrudan_birlestir (bellekte).
 * Bellekteki paylar, dosya tabanlı sss_encode'un ürettiği pay PNG'leriyle BİREBİR aynı olmalıdır
 * (aynı tohum -> aynı rand() sırası -> aynı polinomlar).
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -Wno-unused-result -I. -o testler/bellek_dogrudan_test testler/bellek_dogrudan_test.c bellek.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lm
 *   ./testler/bellek_dogrudan_test > /dev/null
 * BOSSbase havuzu hazır olmalı (araclar/bossbase_hazirla.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "sss.h"
#include "stego.h"
#include "bellek.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    fprintf(stderr, "[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

static void dene(int boyut, int k, int n, unsigned char** havuz) {
    char ad[240], yol[100];
    int g, y, c;
    sprintf(yol, "input_resim/bossbase/gizli/gizli1_%d.png", boyut);
    unsigned char* gizli = stbi_load(yol, &g, &y, &c, 1);
    if (!gizli) { kontrol("gizli gorsel yuklenemedi", 0); return; }
    long B = (long)g * y;
    unsigned char* paylar = malloc(n * B);

    /* 1) dosya tabanlı ve bellekteki paylaştırma aynı tohumla */
    srand(2026); sss_encode(yol, k, n); int r_dosya = rand();
    srand(2026); int donus = dogrudan_paylastir(gizli, B, k, n, paylar); int r_bellek = rand();
    long farkli = 0;
    for (int j = 1; j <= n; j++) {
        char py[64]; sprintf(py, "ara_resim/pay%d.png", j);
        int pg, pyy, pk; unsigned char* p = stbi_load(py, &pg, &pyy, &pk, 1);
        for (long b = 0; b < B; b++) if (!p || p[b] != paylar[(j - 1) * B + b]) farkli++;
        stbi_image_free(p);
    }
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): bellekteki %d pay = sss_encode PNG paylari (farkli bayt %ld), rand() dizisi ayni yerde",
             boyut, boyut, k, n, n, farkli);
    kontrol(ad, donus == 0 && farkli == 0 && r_dosya == r_bellek);

    /* 2) her k'li grup birebir */
    long grup = 0, hatali = 0;
    unsigned char* secili = malloc(k * B), *geri = malloc(B);
    for (int m = 0; m < (1 << n); m++) {
        if (__builtin_popcount(m) != k) continue;
        int secim[8], c2 = 0;
        for (int b = 0; b < n; b++) if (m & (1 << b)) secim[c2++] = b + 1;
        for (int j = 0; j < k; j++) memcpy(secili + j * B, paylar + (secim[j] - 1) * B, B);
        if (dogrudan_birlestir(secili, secim, k, B, geri) != 0 || memcmp(geri, gizli, B) != 0) hatali++;
        grup++;
    }
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): %ld k'li grubun hepsi gizli gorseli birebir veriyor (hatali %ld)", boyut, boyut, k, n, grup, hatali);
    kontrol(ad, hatali == 0);

    /* 3) tam zincir bellekte: paylar -> taşıyıcılara göm -> seçilen payları çıkar -> birleştir */
    int adet = gereken_tasiyici(B), ilk = 11;
    unsigned char* stego = malloc((long)n * adet * TASIYICI_BAYT);
    long degisen = 0;
    for (int j = 0; j < n; j++)
        degisen += bellek_gom(paylar + j * B, B, havuz, ilk + j * adet, stego + (long)j * adet * TASIYICI_BAYT);
    int secim[8]; for (int j = 0; j < k; j++) secim[j] = n - j;        /* son k pay: n, n-1, ... */
    for (int j = 0; j < k; j++)
        bellek_cikar(stego + (long)(secim[j] - 1) * adet * TASIYICI_BAYT, B, secili + j * B);
    int r = dogrudan_birlestir(secili, secim, k, B, geri);
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): bellekte tam zincir (%d tasiyici, %ld degisen piksel) -> birebir", boyut, boyut, k, n, n * adet, degisen);
    kontrol(ad, r == 0 && memcmp(geri, gizli, B) == 0);

    free(stego); free(secili); free(geri); free(paylar); stbi_image_free(gizli);
}

int main(void) {
    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";
    unsigned char* havuz[101];
    if (havuz_yukle(100, havuz) != 0) { fprintf(stderr, "havuz yuklenemedi\n"); return 1; }

    dene(32, 3, 5, havuz);
    dene(320, 3, 5, havuz);
    dene(100, 5, 8, havuz);

    /* hata durumları */
    unsigned char a[4] = {1, 2, 3, 4}, p[64], g[4];
    kontrol("dogrudan_paylastir: k > n -> -1", dogrudan_paylastir(a, 4, 5, 3, p) == -1);
    int ayni[3] = {1, 1, 3};
    kontrol("dogrudan_birlestir: ayni pay iki kez -> -1", dogrudan_birlestir(p, ayni, 3, 4, g) == -1);

    havuz_birak(100, havuz);
    fprintf(stderr, "\n%s\n", kalan == 0 ? "ADIM 5.2b TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
