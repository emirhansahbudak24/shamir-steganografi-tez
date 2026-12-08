/* Adım 3.4c testi — sss_encode'un tohumu çağırandan alması ve sss_birlestir fonksiyonu.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/sss_birlestir_test testler/sss_birlestir_test.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lm
 *   ./testler/sss_birlestir_test
 * Bu dosyayı değiştirmene gerek yok. ara_resim ve output_resim klasörleri var olmalı. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "sss.h"
#include "stego.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

#define GIZLI "input_resim/mona_320.png"

/* iki görselin kaç baytı farklı (-1: okunamadı / boyut farklı) */
static long farkli_bayt(const char* a, const char* b) {
    int g1, y1, k1, g2, y2, k2;
    unsigned char* p = stbi_load(a, &g1, &y1, &k1, 1), *q = stbi_load(b, &g2, &y2, &k2, 1);
    long f = -1;
    if (p && q && g1 == g2 && y1 == y2) { f = 0; for (long i = 0; i < (long)g1 * y1; i++) if (p[i] != q[i]) f++; }
    stbi_image_free(p); stbi_image_free(q);
    return f;
}

static unsigned char* oku(const char* yol, long* n) {
    int g, y, k; unsigned char* p = stbi_load(yol, &g, &y, &k, 1);
    *n = p ? (long)g * y : 0; return p;
}

static void dene(const int* s, int k, const char* klasor, const char* cikis, const char* etiket) {
    char ad[200];
    int r = sss_birlestir(s, k, klasor, cikis);
    long f = (r == 0) ? farkli_bayt(GIZLI, cikis) : -1;
    snprintf(ad, sizeof ad, "%s: donus %d, farkli bayt %ld", etiket, r, f);
    kontrol(ad, r == 0 && f == 0);
}

int main(void) {
    char ad[200];
    long n1, n2;

    /* 1) tohum artik cagiran kodda: ayni tohum -> ayni pay, farkli tohum -> farkli pay */
    srand(2026); sss_encode(GIZLI, 3, 5);
    unsigned char* a = oku("ara_resim/pay1.png", &n1);
    srand(2027); sss_encode(GIZLI, 3, 5);
    unsigned char* b = oku("ara_resim/pay1.png", &n2);
    srand(2026); sss_encode(GIZLI, 3, 5);
    unsigned char* c = oku("ara_resim/pay1.png", &n2);
    kontrol("sss_encode: ayni tohum (2026) iki kez -> pay1 birebir ayni", a && c && memcmp(a, c, n1) == 0);
    kontrol("sss_encode: farkli tohum (2027) -> pay1 farkli (srand(time(NULL)) kaldirildi)", a && b && memcmp(a, b, n1) != 0);
    stbi_image_free(a); stbi_image_free(b); stbi_image_free(c);

    /* 2) gurultusuz, dogrudan ara_resim'deki paylardan birlestirme */
    printf("\n--- sss_birlestir (ara_resim/pay*.png, (3,5)) ---\n");
    int s1[] = {1, 3, 5}, s2[] = {2, 4, 5}, s3[] = {5, 1, 2};
    dene(s1, 3, "ara_resim", "output_resim/sss_birlestir_135.png", "paylar {1,3,5}");
    dene(s2, 3, "ara_resim", "output_resim/sss_birlestir_245.png", "paylar {2,4,5}");
    dene(s3, 3, "ara_resim", "output_resim/sss_birlestir_512.png", "paylar {5,1,2} (sira farkli)");

    int eksik[] = {1, 3};
    int r = sss_birlestir(eksik, 2, "ara_resim", "output_resim/sss_birlestir_eksik.png");
    long f = (r == 0) ? farkli_bayt(GIZLI, "output_resim/sss_birlestir_eksik.png") : -1;
    snprintf(ad, sizeof ad, "k-1 = 2 pay {1,3}: gorsel cozulmedi (farkli bayt %ld / 102400)", f);
    kontrol(ad, r == 0 && f > 90000);

    int ayni[] = {1, 1, 3}, yok[] = {1, 3, 9};
    printf("(beklenen hata mesaji:) ");
    kontrol("ayni pay iki kez {1,1,3} -> -1", sss_birlestir(ayni, 3, "ara_resim", "output_resim/x.png") == -1);
    printf("(beklenen hata mesaji:) ");
    kontrol("olmayan pay {1,3,9} -> -1", sss_birlestir(yok, 3, "ara_resim", "output_resim/x.png") == -1);

    /* 3) tam zincir: sss_encode -> stego_encode -> stego_decode -> sss_birlestir (output_resim) */
    printf("\n--- tam zincir, (3,5): paylar -> 20 tasiyici -> geri cikar -> birlestir ---\n");
    int pg = 0, py = 0, sonraki = 1, adet = 0;
    for (int i = 1; i <= 5; i++) {
        char yol[64]; sprintf(yol, "ara_resim/pay%d.png", i);
        adet = stego_encode(yol, i, sonraki, &pg, &py);
        sonraki += adet;
    }
    snprintf(ad, sizeof ad, "5 pay -> %d tasiyici (20 olmali)", sonraki - 1);
    kontrol(ad, sonraki - 1 == 20);
    for (int i = 1; i <= 5; i++) stego_decode(i, adet, pg, py);
    int s4[] = {2, 3, 5};
    dene(s4, 3, "output_resim", "output_resim/sss_birlestir_zincir.png", "stegolardan cikarilan paylar {2,3,5}");

    printf("\n%s\n", kalan == 0 ? "ADIM 3.4c TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
