/* Adım 2.4b testi — hibrit_encode fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/hibrit_encode_test testler/hibrit_encode_test.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/hibrit_encode_test
 * Bu dosyayı değiştirmene gerek yok. ara_resim klasörü var olmalı (make klasorler). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "stego.h"
#include "hibrit.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* testin kendi çıkarıcısı (2.5'te bunu sen yazacaksın) */
static int geri_oku(const char* on_ek, int adet, unsigned char* veri, long veri_byte) {
    long kalan_b = veri_byte, konum = 0;
    for (int p = 1; p <= adet; p++) {
        char yol[150]; int g, y, k;
        snprintf(yol, sizeof yol, "ara_resim/%s_%d.png", on_ek, p);
        unsigned char* s = stbi_load(yol, &g, &y, &k, 1);
        if (!s) { printf("   bulunamadi: %s\n", yol); return -1; }
        long kap = (long)g * y / 8, parca = kalan_b < kap ? kalan_b : kap;
        stego_cikarma(s, (long)g * y, &veri[konum], parca);
        stbi_image_free(s);
        konum += parca; kalan_b -= parca;
    }
    return 0;
}

static void hibrit_dene(int k, int n, int beklenen_toplam, int secim[3]) {
    int g = 0, y = 0, sifreli_adet = 0;
    printf("\n--- hibrit_encode(mona_320.png, (%d,%d)) ---\n", k, n);
    srand(2026);
    int toplam = hibrit_encode("input_resim/mona_320.png", k, n, 1, &g, &y, &sifreli_adet);

    char ad[200];
    snprintf(ad, sizeof ad, "(%d,%d): gizli gorsel boyutu %dx%d (320x320 olmali)", k, n, g, y);
    kontrol(ad, g == 320 && y == 320);
    snprintf(ad, sizeof ad, "(%d,%d): sifreli paket %d tasiyici (102.416 bayt -> 4)", k, n, sifreli_adet);
    kontrol(ad, sifreli_adet == 4);
    snprintf(ad, sizeof ad, "(%d,%d): toplam %d tasiyici (A3 Tablo 2: %d)", k, n, toplam, beklenen_toplam);
    kontrol(ad, toplam == beklenen_toplam);
    if (toplam != beklenen_toplam) return;

    /* stego dosyalarından paketi ve anahtar paylarını geri oku, anahtarı bul, çöz */
    long gizli_byte = (long)g * y, paket_byte = NONCE_BOYUTU + gizli_byte;
    unsigned char* paket = malloc(paket_byte), *cozulen = malloc(gizli_byte);
    int ok = geri_oku("hibrit_sifreli", sifreli_adet, paket, paket_byte) == 0;

    unsigned char paylar[8][ANAHTAR_PAY_BOYUTU];
    for (int i = 0; i < n && ok; i++) {
        char on_ek[64]; snprintf(on_ek, sizeof on_ek, "hibrit_anahtar_pay%d", i + 1);
        if (geri_oku(on_ek, 1, paylar[i], ANAHTAR_PAY_BOYUTU) != 0) ok = 0;
    }
    snprintf(ad, sizeof ad, "(%d,%d): paket ve %d anahtar payi dosyalari bulundu", k, n, n);
    kontrol(ad, ok);
    if (!ok) { free(paket); free(cozulen); return; }

    unsigned char* secilen[8];
    for (int i = 0; i < k; i++) secilen[i] = paylar[secim[i] - 1];
    unsigned char anahtar[ANAHTAR_BOYUTU];
    anahtar_birlestir(secilen, k, anahtar);
    aes_ctr(anahtar, paket, paket + NONCE_BOYUTU, gizli_byte, cozulen);   /* ilk 16 bayt nonce */

    int gg, yy, kk;
    unsigned char* orijinal = stbi_load("input_resim/mona_320.png", &gg, &yy, &kk, 1);
    long farkli = 0;
    for (long i = 0; i < gizli_byte; i++) if (cozulen[i] != orijinal[i]) farkli++;
    unsigned char o1[OZET_BOYUTU], o2[OZET_BOYUTU];
    sha256_hesapla(orijinal, gizli_byte, o1);
    sha256_hesapla(cozulen, gizli_byte, o2);
    snprintf(ad, sizeof ad, "(%d,%d): secilen anahtar paylariyla cozulen gorsel orijinalle birebir (farkli bayt %ld, SHA-256 %s)",
             k, n, farkli, memcmp(o1, o2, OZET_BOYUTU) == 0 ? "ayni" : "FARKLI");
    kontrol(ad, farkli == 0 && memcmp(o1, o2, OZET_BOYUTU) == 0);

    /* şifreli paket gizli görsele benzememeli */
    long ayni = 0;
    for (long i = 0; i < gizli_byte; i++) if (paket[NONCE_BOYUTU + i] == orijinal[i]) ayni++;
    snprintf(ad, sizeof ad, "(%d,%d): gomulen paket gizli gorsele benzemiyor (ayni bayt %%%.2f)", k, n, 100.0 * ayni / gizli_byte);
    kontrol(ad, ayni < gizli_byte / 100);

    stbi_image_free(orijinal); free(paket); free(cozulen);
}

int main(void) {
    int s1[3] = { 1, 3, 5 };
    hibrit_dene(3, 5, 9, s1);
    int s2[5] = { 2, 3, 5, 7, 8 };
    hibrit_dene(5, 8, 12, s2);

    int g, y, a;
    printf("\n");
    kontrol("olmayan gizli gorsel -> -1", hibrit_encode("input_resim/yok.png", 3, 5, 1, &g, &y, &a) == -1);

    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 2.4b TAMAM");
    return kalan ? 1 : 0;
}
