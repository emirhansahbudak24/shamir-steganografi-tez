/* Adım 1.2 testi — senin sss_polinom.c, lagrange.c ve moduler_aritmetik.c dosyalarını sınar.
 * Derleme (eski kod klasöründe):
 *   gcc -std=c11 -Wall -o sss_test sss_test.c sss_polinom.c lagrange.c moduler_aritmetik.c stb_impl.c -lm
 *   ./sss_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "stb_image.h"
#include "sss.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

/* (k, n) için: 0..255 arasındaki HER bayt değeri, her biri 'tekrar' kez paylaştırılır;
 * payların 0..255 içinde kaldığı ve n paydan seçilen HER k'lı grubun sırrı verdiği kontrol edilir. */
static void esik_testi(int k, int n, int tekrar) {
    int aralik_disi = 0, yanlis = 0, deneme = 0;
    int ilk_hata_sir = -1, ilk_hata_sonuc = -1;
    int y[8];

    for (int s = 0; s < 256; s++) {
        for (int t = 0; t < tekrar; t++) {
            int* polinom = sss_polinom_uretme(s, k);
            for (int x = 1; x <= n; x++) {
                long long v = sss_polinom(polinom, k, x);
                if (v < 0 || v > 255) aralik_disi++;
                y[x - 1] = (int)v;
            }
            free(polinom);

            /* n elemandan k'lı tüm alt kümeler */
            int secim[8];
            for (int i = 0; i < k; i++) secim[i] = i;
            while (1) {
                int xs[8], ys[8];
                for (int i = 0; i < k; i++) { xs[i] = secim[i] + 1; ys[i] = y[secim[i]]; }
                int sonuc = lagrange_interpolasyon(xs, ys, k);
                deneme++;
                if (sonuc != s) { if (ilk_hata_sir < 0) { ilk_hata_sir = s; ilk_hata_sonuc = sonuc; } yanlis++; }
                int i = k - 1;
                while (i >= 0 && secim[i] == n - k + i) i--;
                if (i < 0) break;
                secim[i]++;
                for (int j = i + 1; j < k; j++) secim[j] = secim[j - 1] + 1;
            }
        }
    }
    char ad[200];
    snprintf(ad, sizeof ad, "(%d,%d): tum pay degerleri 0..255 araliginda", k, n);
    kontrol(ad, aralik_disi == 0);
    snprintf(ad, sizeof ad, "(%d,%d): 256 bayt degeri x %d tekrar x her %d'li pay grubu = %d deneme, hepsi sirri birebir veriyor",
             k, n, tekrar, k, deneme);
    kontrol(ad, yanlis == 0);
    if (yanlis) printf("   %d yanlis; ilk hata: sir=%d, bulunan=%d\n", yanlis, ilk_hata_sir, ilk_hata_sonuc);
}

int main(void) {
    srand(12345);

    /* 1) 251..255 değerleri: eski kodun kaybettiği değerler */
    int ozel[5] = { 251, 252, 253, 254, 255 }, hepsi = 1;
    for (int i = 0; i < 5; i++) {
        int* p = sss_polinom_uretme(ozel[i], 3);
        int xs[3] = { 1, 3, 5 }, ys[3];
        for (int j = 0; j < 3; j++) ys[j] = (int)sss_polinom(p, 3, xs[j]);
        free(p);
        if (lagrange_interpolasyon(xs, ys, 3) != ozel[i]) hepsi = 0;
    }
    kontrol("251, 252, 253, 254, 255 degerleri kayipsiz geri geliyor", hepsi);

    /* 2) Rastgele katsayılar 0..255 aralığında mı? */
    int disarida = 0;
    for (int t = 0; t < 10000; t++) {
        int* p = sss_polinom_uretme(7, 5);
        for (int i = 1; i < 5; i++) if (p[i] < 0 || p[i] > 255) disarida++;
        free(p);
    }
    kontrol("rastgele katsayilar 0..255 araliginda (40.000 katsayi)", disarida == 0);

    /* 3) Tüm bayt değerleri, tüm pay grupları */
    esik_testi(3, 5, 20);
    esik_testi(5, 8, 5);

    /* 4) Eşik altı: k-1 payla sır çoğunlukla bulunamamalı */
    int tutan = 0;
    for (int t = 0; t < 25600; t++) {
        int s = t % 256;
        int* p = sss_polinom_uretme(s, 3);
        int xs[2] = { 1, 2 }, ys[2] = { (int)sss_polinom(p, 3, 1), (int)sss_polinom(p, 3, 2) };
        free(p);
        if (lagrange_interpolasyon(xs, ys, 2) == s) tutan++;
    }
    char ad[200];
    snprintf(ad, sizeof ad, "(3,5) esik alti: 2 payla sirrin tuttugu oran %%%.2f (sans duzeyi ~%%0,39)", 100.0 * tutan / 25600);
    kontrol(ad, tutan < 25600 / 50);

    /* 5) Mona Lisa: gri görselin her baytı, 1, 3 ve 5. paylarla */
    int g, h, kanal;
    unsigned char* mona = stbi_load("input_resim/mona_lisa.jpg", &g, &h, &kanal, 1);
    if (!mona) {
        kontrol("input_resim/mona_lisa.jpg yuklenemedi (testi eski kod klasorunde calistir)", 0);
    } else {
        long long n = (long long)g * h, farkli = 0, buyuk = 0;
        for (long long i = 0; i < n; i++) {
            if (mona[i] > 250) buyuk++;
            int* p = sss_polinom_uretme(mona[i], 3);
            int xs[3] = { 1, 3, 5 }, ys[3];
            for (int j = 0; j < 3; j++) ys[j] = (int)sss_polinom(p, 3, xs[j]);
            free(p);
            if (lagrange_interpolasyon(xs, ys, 3) != mona[i]) farkli++;
        }
        snprintf(ad, sizeof ad, "Mona Lisa (%dx%d gri, %lld bayt, 250'den buyuk %lld piksel): farkli bayt = %lld",
                 g, h, n, buyuk, farkli);
        kontrol(ad, farkli == 0);
        stbi_image_free(mona);
    }

    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 1.2 (SSS) TAMAM");
    return kalan ? 1 : 0;
}
