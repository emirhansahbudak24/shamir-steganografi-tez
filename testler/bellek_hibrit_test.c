/* Adım 5.2c testi — hibrit_paketle ve hibrit_coz (bellekte).
 * Bellekteki paket, anahtar payları ve stego görseller, dosya tabanlı hibrit_encode'un
 * ürettikleriyle BİREBİR aynı olmalıdır (aynı tohum -> aynı rand() sırası).
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -Wno-unused-result -I. -o testler/bellek_hibrit_test testler/bellek_hibrit_test.c bellek.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/bellek_hibrit_test > /dev/null
 * BOSSbase havuzu hazır olmalı (araclar/bossbase_hazirla.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "aes.h"
#include "hibrit.h"
#include "stego.h"
#include "bellek.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    fprintf(stderr, "[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* ara_resim/<on_ek>.png ile bellekteki stego görselini karşılaştırır: farklı piksel sayısı */
static long png_farki(const char* on_ek, const unsigned char* bellek) {
    char yol[128]; int g, y, c;
    sprintf(yol, "ara_resim/%s.png", on_ek);
    unsigned char* p = stbi_load(yol, &g, &y, &c, 1);
    if (!p) return -1;
    long f = 0;
    for (long i = 0; i < TASIYICI_BAYT; i++) if (p[i] != bellek[i]) f++;
    stbi_image_free(p);
    return f;
}

static void dene(int boyut, int k, int n, unsigned char** havuz) {
    char ad[260], yol[100];
    int g, y, c;
    sprintf(yol, "input_resim/bossbase/gizli/gizli1_%d.png", boyut);
    unsigned char* gizli = stbi_load(yol, &g, &y, &c, 1);
    if (!gizli) { kontrol("gizli gorsel yuklenemedi", 0); return; }
    long B = (long)g * y, P = NONCE_BOYUTU + B;
    int ilk = 21;

    /* 1) dosya tabanlı hibrit_encode ve bellekteki paketleme, aynı tohumla */
    int gg, yy, adet_dosya;
    srand(2026); hibrit_encode(yol, k, n, ilk, &gg, &yy, &adet_dosya); int r_dosya = rand();

    unsigned char* paket = malloc(P);
    unsigned char* apay = malloc((long)n * ANAHTAR_PAY_BOYUTU);
    srand(2026); int donus = hibrit_paketle(gizli, B, k, n, paket, apay); int r_bellek = rand();

    unsigned char* paket_dosya = malloc(P);
    hibrit_veri_cikar(paket_dosya, P, "hibrit_sifreli");
    long fark_paket = memcmp(paket, paket_dosya, P) != 0;
    long fark_pay = 0;
    for (int i = 1; i <= n; i++) {
        unsigned char tek[ANAHTAR_PAY_BOYUTU]; char on_ek[64];
        sprintf(on_ek, "hibrit_anahtar_pay%d", i);
        hibrit_veri_cikar(tek, ANAHTAR_PAY_BOYUTU, on_ek);
        if (memcmp(tek, apay + (i - 1) * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU) != 0) fark_pay++;
    }
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): bellekteki paket ve %d anahtar payi = hibrit_encode ciktilari (farkli pay %ld), rand() ayni yerde",
             boyut, boyut, k, n, n, fark_pay);
    kontrol(ad, donus == 0 && fark_paket == 0 && fark_pay == 0 && r_dosya == r_bellek);

    /* 2) bellekte gömme: paket ilk..ilk+adet-1, i. anahtar payı ilk+adet+i-1 (hibrit_encode düzeni) */
    int adet = gereken_tasiyici(P);
    unsigned char* stego = malloc((long)(adet + n) * TASIYICI_BAYT);
    long degisen = bellek_gom(paket, P, havuz, ilk, stego);
    for (int i = 0; i < n; i++)
        degisen += bellek_gom(apay + i * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU, havuz, ilk + adet + i,
                              stego + (long)(adet + i) * TASIYICI_BAYT);
    long fark_stego = 0;
    for (int j = 0; j < adet; j++) {
        char on_ek[64]; sprintf(on_ek, "hibrit_sifreli_%d", j + 1);
        long f = png_farki(on_ek, stego + (long)j * TASIYICI_BAYT); fark_stego += (f < 0) ? 1 : f;
    }
    for (int i = 0; i < n; i++) {
        char on_ek[64]; sprintf(on_ek, "hibrit_anahtar_pay%d_1", i + 1);
        long f = png_farki(on_ek, stego + (long)(adet + i) * TASIYICI_BAYT); fark_stego += (f < 0) ? 1 : f;
    }
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): bellekteki %d stego gorsel = hibrit_encode PNG'leri (farkli piksel %ld, tasiyici %d = %d)",
             boyut, boyut, k, n, adet + n, fark_stego, adet + n, adet_dosya + n);
    kontrol(ad, fark_stego == 0 && adet == adet_dosya);

    /* 3) her k'li grup: stego'dan çıkar -> çöz -> birebir */
    long grup = 0, hatali = 0;
    unsigned char* paket_geri = malloc(P), *geri = malloc(B);
    unsigned char secili[8 * ANAHTAR_PAY_BOYUTU];
    bellek_cikar(stego, P, paket_geri);
    for (int m = 0; m < (1 << n); m++) {
        if (__builtin_popcount(m) != k) continue;
        int secim[8], s = 0;
        for (int b = 0; b < n; b++) if (m & (1 << b)) secim[s++] = b + 1;
        for (int j = 0; j < k; j++)
            bellek_cikar(stego + (long)(adet + secim[j] - 1) * TASIYICI_BAYT, ANAHTAR_PAY_BOYUTU, secili + j * ANAHTAR_PAY_BOYUTU);
        if (hibrit_coz(paket_geri, B, secili, secim, k, geri) != 0 || memcmp(geri, gizli, B) != 0) hatali++;
        grup++;
    }
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): tam zincir bellekte, %ld k'li grubun hepsi birebir (hatali %ld, %ld degisen piksel)",
             boyut, boyut, k, n, grup, hatali, degisen);
    kontrol(ad, hatali == 0);

    /* 4) x-düzeltmesi: anahtar payının x baytı bozulsa da bilinen numarayla çözülür */
    int secim[8]; for (int j = 0; j < k; j++) secim[j] = j + 1;
    for (int j = 0; j < k; j++) memcpy(secili + j * ANAHTAR_PAY_BOYUTU, apay + j * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU);
    secili[0] = 2; secili[ANAHTAR_PAY_BOYUTU] = 200;        /* 1. payın x'i 2, 2. payın x'i 200 olmuş */
    int r = hibrit_coz(paket, B, secili, secim, k, geri);
    snprintf(ad, sizeof ad, "%dx%d (%d,%d): x baytlari bozuk paylarla da birebir (x-duzeltmesi)", boyut, boyut, k, n);
    kontrol(ad, r == 0 && memcmp(geri, gizli, B) == 0);

    free(paket); free(apay); free(paket_dosya); free(stego); free(paket_geri); free(geri);
    stbi_image_free(gizli);
}

int main(void) {
    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";
    unsigned char* havuz[101];
    if (havuz_yukle(100, havuz) != 0) { fprintf(stderr, "havuz yuklenemedi\n"); return 1; }

    dene(32, 3, 5, havuz);
    dene(320, 3, 5, havuz);
    dene(100, 5, 8, havuz);

    /* hata durumları */
    unsigned char a[4] = {1, 2, 3, 4}, pk[NONCE_BOYUTU + 4], ap[8 * ANAHTAR_PAY_BOYUTU], g[4];
    kontrol("hibrit_paketle: k > n -> -1", hibrit_paketle(a, 4, 5, 3, pk, ap) == -1);
    srand(1); hibrit_paketle(a, 4, 3, 5, pk, ap);
    int ayni[3] = {1, 1, 3};
    kontrol("hibrit_coz: ayni pay iki kez -> -1", hibrit_coz(pk, 4, ap, ayni, 3, g) == -1);

    havuz_birak(100, havuz);
    fprintf(stderr, "\n%s\n", kalan == 0 ? "ADIM 5.2c TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
