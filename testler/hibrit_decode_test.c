/* Adım 2.5 testi — hibrit_veri_cikar ve hibrit_decode fonksiyonlarını sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/hibrit_decode_test testler/hibrit_decode_test.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/hibrit_decode_test
 * Bu dosyayı değiştirmene gerek yok. ara_resim ve output_resim klasörleri var olmalı. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "hibrit.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* kurtarılan dosyayı orijinalle karşılaştırır: farklı bayt sayısını döndürür, SHA-256 eşitliğini yazar */
static long karsilastir(const char* yol, int* sha_ayni) {
    int g1, y1, k1, g2, y2, k2;
    unsigned char* a = stbi_load("input_resim/mona_320.png", &g1, &y1, &k1, 1);
    unsigned char* b = stbi_load(yol, &g2, &y2, &k2, 1);
    if (!a || !b || g1 != g2 || y1 != y2) { stbi_image_free(a); stbi_image_free(b); *sha_ayni = 0; return -1; }
    long n = (long)g1 * y1, farkli = 0;
    for (long i = 0; i < n; i++) if (a[i] != b[i]) farkli++;
    unsigned char o1[OZET_BOYUTU], o2[OZET_BOYUTU];
    sha256_hesapla(a, n, o1);
    sha256_hesapla(b, n, o2);
    *sha_ayni = memcmp(o1, o2, OZET_BOYUTU) == 0;
    stbi_image_free(a); stbi_image_free(b);
    return farkli;
}

static void dogru_secim(int k, int n, const int* secim, const char* cikis, int g, int y) {
    char ad[200], liste[64] = "";
    for (int i = 0; i < k; i++) { char t[8]; snprintf(t, sizeof t, i ? ",%d" : "%d", secim[i]); strcat(liste, t); }
    int r = hibrit_decode(secim, k, g, y, cikis);
    int sha = 0; long farkli = (r == 0) ? karsilastir(cikis, &sha) : -1;
    snprintf(ad, sizeof ad, "(%d,%d) paylar {%s}: donus %d, farkli bayt %ld, SHA-256 %s", k, n, liste, r, farkli, sha ? "ayni" : "FARKLI");
    kontrol(ad, r == 0 && farkli == 0 && sha);
}

int main(void) {
    int g = 0, y = 0, sifreli_adet = 0;

    /* ---------- (3,5) ---------- */
    printf("--- hibrit_encode (3,5) ---\n");
    srand(2026);
    if (hibrit_encode("input_resim/mona_320.png", 3, 5, 1, &g, &y, &sifreli_adet) != 9) {
        printf("hibrit_encode (3,5) 9 dondurmedi; once Adim 2.4b testini gecir.\n");
        return 1;
    }

    printf("\n--- hibrit_veri_cikar ---\n");
    long paket_byte = NONCE_BOYUTU + (long)g * y;
    unsigned char* paket = malloc(paket_byte);
    int adet = hibrit_veri_cikar(paket, paket_byte, "hibrit_sifreli");
    char ad[200];
    snprintf(ad, sizeof ad, "paket %ld bayt -> %d tasiyicidan okundu (4 olmali)", paket_byte, adet);
    kontrol(ad, adet == 4);
    free(paket);
    unsigned char pay[ANAHTAR_PAY_BOYUTU];
    adet = hibrit_veri_cikar(pay, ANAHTAR_PAY_BOYUTU, "hibrit_anahtar_pay4");
    snprintf(ad, sizeof ad, "anahtar payi 4: %d tasiyici, ilk bayt (pay no) %d (1 ve 4 olmali)", adet, pay[0]);
    kontrol(ad, adet == 1 && pay[0] == 4);
    adet = hibrit_veri_cikar(pay, ANAHTAR_PAY_BOYUTU, "yok_boyle_dosya");
    kontrol("olmayan dosya -> -1", adet == -1);

    printf("\n--- hibrit_decode (3,5) ---\n");
    int s1[] = {1, 3, 5}, s2[] = {2, 4, 5}, s3[] = {5, 1, 2};
    dogru_secim(3, 5, s1, "output_resim/hibrit_kurtarilan_135.png", g, y);
    dogru_secim(3, 5, s2, "output_resim/hibrit_kurtarilan_245.png", g, y);
    dogru_secim(3, 5, s3, "output_resim/hibrit_kurtarilan_512.png", g, y);

    /* k-1 pay: anahtar yanlış çıkar, görsel çözülmez */
    int eksik[] = {1, 3};
    int r = hibrit_decode(eksik, 2, g, y, "output_resim/hibrit_eksik_pay.png");
    int sha = 0; long farkli = (r == 0) ? karsilastir("output_resim/hibrit_eksik_pay.png", &sha) : -1;
    snprintf(ad, sizeof ad, "k-1 = 2 pay {1,3}: gorsel cozulmedi (farkli bayt %ld / %ld)", farkli, (long)g * y);
    kontrol(ad, r == 0 && farkli > (long)g * y * 9 / 10 && !sha);

    int ayni[] = {1, 1, 3};
    printf("(beklenen hata mesaji:) ");
    kontrol("ayni pay iki kez {1,1,3} -> -1", hibrit_decode(ayni, 3, g, y, "output_resim/hibrit_hata.png") == -1);
    int olmayan[] = {1, 3, 99};
    printf("(beklenen hata mesaji:) ");
    kontrol("olmayan pay {1,3,99} -> -1", hibrit_decode(olmayan, 3, g, y, "output_resim/hibrit_hata.png") == -1);

    /* ---------- (5,8) ---------- */
    printf("\n--- hibrit_encode (5,8) ---\n");
    srand(2026);
    if (hibrit_encode("input_resim/mona_320.png", 5, 8, 1, &g, &y, &sifreli_adet) != 12) {
        printf("hibrit_encode (5,8) 12 dondurmedi.\n");
        return 1;
    }
    printf("\n--- hibrit_decode (5,8) ---\n");
    int s4[] = {2, 3, 5, 7, 8}, s5[] = {8, 6, 4, 2, 1};
    dogru_secim(5, 8, s4, "output_resim/hibrit_kurtarilan_23578.png", g, y);
    dogru_secim(5, 8, s5, "output_resim/hibrit_kurtarilan_86421.png", g, y);
    int eksik2[] = {1, 2, 3, 4};
    r = hibrit_decode(eksik2, 4, g, y, "output_resim/hibrit_eksik_pay.png");
    farkli = (r == 0) ? karsilastir("output_resim/hibrit_eksik_pay.png", &sha) : -1;
    snprintf(ad, sizeof ad, "k-1 = 4 pay {1,2,3,4}: gorsel cozulmedi (farkli bayt %ld / %ld)", farkli, (long)g * y);
    kontrol(ad, r == 0 && farkli > (long)g * y * 9 / 10 && !sha);

    printf("\n%s\n", kalan == 0 ? "ADIM 2.5 TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
