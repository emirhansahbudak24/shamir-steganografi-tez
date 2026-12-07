/* Adım 2.3 testi — anahtar_paylastir ve anahtar_birlestir fonksiyonlarını sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/hibrit_test testler/hibrit_test.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c -lcrypto
 *   ./testler/hibrit_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hibrit.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* n paydan k'lı tüm grupları dener; her grubun anahtarı birebir verip vermediğine bakar */
static int tum_gruplar(unsigned char* paylar, int k, int n, const unsigned char* anahtar, int* deneme) {
    int secim[8], hepsi = 1;
    for (int i = 0; i < k; i++) secim[i] = i;
    *deneme = 0;
    while (1) {
        unsigned char* secilen[8];
        for (int i = 0; i < k; i++) secilen[i] = paylar + secim[i] * ANAHTAR_PAY_BOYUTU;
        unsigned char geri[ANAHTAR_BOYUTU];
        if (anahtar_birlestir(secilen, k, geri) != 0 || memcmp(geri, anahtar, ANAHTAR_BOYUTU) != 0) hepsi = 0;
        (*deneme)++;
        int i = k - 1;
        while (i >= 0 && secim[i] == n - k + i) i--;
        if (i < 0) break;
        secim[i]++;
        for (int j = i + 1; j < k; j++) secim[j] = secim[j - 1] + 1;
    }
    return hepsi;
}

int main(void) {
    unsigned char anahtar[ANAHTAR_BOYUTU], nonce[NONCE_BOYUTU];
    srand(2026);
    anahtar_nonce_uret(anahtar, nonce);
    anahtar[0] = 0; anahtar[1] = 251; anahtar[2] = 255;   /* uç değerler de içinde olsun */

    kontrol("anahtar payi 33 bayt (1 bayt numara + 32 bayt deger, A3 3.2)", ANAHTAR_PAY_BOYUTU == 33);

    int esikler[2][2] = { {3, 5}, {5, 8} };
    for (int e = 0; e < 2; e++) {
        int k = esikler[e][0], n = esikler[e][1];
        unsigned char* paylar = malloc((size_t)n * ANAHTAR_PAY_BOYUTU);
        anahtar_paylastir(anahtar, k, n, paylar);

        int numara_dogru = 1;
        for (int i = 0; i < n; i++) if (paylar[i * ANAHTAR_PAY_BOYUTU] != i + 1) numara_dogru = 0;
        char ad[200];
        snprintf(ad, sizeof ad, "(%d,%d): her payin ilk bayti pay numarasi (1..%d)", k, n, n);
        kontrol(ad, numara_dogru);

        int deneme;
        int ok = tum_gruplar(paylar, k, n, anahtar, &deneme);
        snprintf(ad, sizeof ad, "(%d,%d): %d farkli %d'li pay grubunun hepsi 32 baytlik anahtari birebir veriyor", k, n, deneme, k);
        kontrol(ad, ok);

        /* eşik altı: k-1 payla 'birleştirme' anahtarı vermemeli */
        unsigned char* secilen[8];
        for (int i = 0; i < k - 1; i++) secilen[i] = paylar + i * ANAHTAR_PAY_BOYUTU;
        unsigned char geri[ANAHTAR_BOYUTU];
        anahtar_birlestir(secilen, k - 1, geri);
        snprintf(ad, sizeof ad, "(%d,%d): yalnizca %d payla anahtar bulunamiyor", k, n, k - 1);
        kontrol(ad, memcmp(geri, anahtar, ANAHTAR_BOYUTU) != 0);

        /* tek bir pay anahtarın kendisini içermemeli */
        int kopya = 0;
        for (int i = 0; i < n; i++) if (memcmp(paylar + i * ANAHTAR_PAY_BOYUTU + 1, anahtar, ANAHTAR_BOYUTU) == 0) kopya = 1;
        snprintf(ad, sizeof ad, "(%d,%d): hicbir pay anahtarin kendisi degil", k, n);
        kontrol(ad, !kopya);
        free(paylar);
    }

    /* aynı pay iki kez verilirse reddedilmeli */
    unsigned char paylar[5 * ANAHTAR_PAY_BOYUTU], geri[ANAHTAR_BOYUTU];
    anahtar_paylastir(anahtar, 3, 5, paylar);
    unsigned char* ayni[3] = { paylar, paylar, paylar + 2 * ANAHTAR_PAY_BOYUTU };
    kontrol("ayni pay (numara 1) iki kez verilirse -1 donuyor", anahtar_birlestir(ayni, 3, geri) == -1);

    /* uçtan uca: anahtar paylaştır → 3 payla geri bul → şifreli veriyi çöz */
    unsigned char veri[10000], sifreli[10000], cozulen[10000];
    for (int i = 0; i < 10000; i++) veri[i] = (unsigned char)(rand() % 256);
    aes_ctr(anahtar, nonce, veri, 10000, sifreli);
    unsigned char* uc[3] = { paylar + 1 * ANAHTAR_PAY_BOYUTU, paylar + 3 * ANAHTAR_PAY_BOYUTU, paylar + 4 * ANAHTAR_PAY_BOYUTU };
    anahtar_birlestir(uc, 3, geri);
    aes_ctr(geri, nonce, sifreli, 10000, cozulen);
    kontrol("uctan uca: 2, 4, 5. paylardan bulunan anahtarla sifreli veri birebir cozuluyor", memcmp(cozulen, veri, 10000) == 0);

    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 2.3 TAMAM");
    return kalan ? 1 : 0;
}
