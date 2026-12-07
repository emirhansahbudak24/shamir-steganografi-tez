/* Adım 2.4a testi — hibrit_veri_gom fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/hibrit_gom_test testler/hibrit_gom_test.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/hibrit_gom_test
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

/* testin kendi çıkarıcısı: kaydedilen stego dosyalarından veriyi geri okur */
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

int main(void) {
    srand(5);

    /* 1) 320x320 gizli görselin şifreli paketi: 16 bayt nonce + 102.400 bayt = 102.416 bayt */
    const long N = 102416;
    unsigned char* veri = malloc(N), *geri = malloc(N);
    for (long i = 0; i < N; i++) veri[i] = (unsigned char)(rand() % 256);
    unsigned char* kopya = malloc(N); memcpy(kopya, veri, N);

    int adet = hibrit_veri_gom(veri, N, 1, "test_sifreli");
    char ad[200];
    snprintf(ad, sizeof ad, "102.416 bayt -> %d tasiyici (A3 Tablo 2: 4)", adet);
    kontrol(ad, adet == 4);
    kontrol("gomulen dizi degismedi (veri const olmali)", memcmp(veri, kopya, N) == 0);
    kontrol("4 stego dosyasindan geri okunan veri birebir ayni",
            adet == 4 && geri_oku("test_sifreli", 4, geri, N) == 0 && memcmp(geri, veri, N) == 0);

    /* 2) bir anahtar payı: 33 bayt -> 1 taşıyıcı */
    unsigned char pay[ANAHTAR_PAY_BOYUTU], pay_geri[ANAHTAR_PAY_BOYUTU];
    for (int i = 0; i < ANAHTAR_PAY_BOYUTU; i++) pay[i] = (unsigned char)(rand() % 256);
    int a2 = hibrit_veri_gom(pay, ANAHTAR_PAY_BOYUTU, 5, "test_anahtar_pay");
    kontrol("33 baytlik anahtar payi -> 1 tasiyici (tasiyici 5)", a2 == 1);
    kontrol("anahtar payi stego dosyasindan birebir geri okunuyor",
            a2 == 1 && geri_oku("test_anahtar_pay", 1, pay_geri, ANAHTAR_PAY_BOYUTU) == 0 &&
            memcmp(pay_geri, pay, ANAHTAR_PAY_BOYUTU) == 0);

    /* 3) olmayan taşıyıcı -> -1 */
    int a3 = hibrit_veri_gom(pay, ANAHTAR_PAY_BOYUTU, 999, "test_yok");
    kontrol("olmayan tasiyici numarasi (999) -> -1", a3 == -1);

    free(veri); free(geri); free(kopya);
    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 2.4a TAMAM");
    return kalan ? 1 : 0;
}
