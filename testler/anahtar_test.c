/* Adım 2.2 testi — anahtar_nonce_uret fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/anahtar_test testler/anahtar_test.c aes.c -lcrypto
 *   ./testler/anahtar_test
 * Bu dosyayı değiştirmene gerek yok. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aes.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

static void hex_yaz(const char* ad, const unsigned char* v, int n) {
    printf("   %-8s: ", ad);
    for (int i = 0; i < n; i++) printf("%02x", v[i]);
    printf("\n");
}

int main(void) {
    unsigned char a1[ANAHTAR_BOYUTU], n1[NONCE_BOYUTU];
    unsigned char a2[ANAHTAR_BOYUTU], n2[NONCE_BOYUTU];
    unsigned char a3[ANAHTAR_BOYUTU], n3[NONCE_BOYUTU];

    /* 1) Aynı tohum → aynı anahtar ve nonce (tekrarlanabilirlik, A3 3.3) */
    srand(42);
    anahtar_nonce_uret(a1, n1);
    srand(42);
    anahtar_nonce_uret(a2, n2);
    hex_yaz("anahtar", a1, ANAHTAR_BOYUTU);
    hex_yaz("nonce", n1, NONCE_BOYUTU);
    kontrol("ayni tohum (42) iki kez -> anahtar ve nonce birebir ayni", memcmp(a1, a2, 32) == 0 && memcmp(n1, n2, 16) == 0);

    /* 2) Farklı tohum → farklı anahtar ve nonce */
    srand(43);
    anahtar_nonce_uret(a3, n3);
    kontrol("farkli tohum (43) -> farkli anahtar ve farkli nonce", memcmp(a1, a3, 32) != 0 && memcmp(n1, n3, 16) != 0);

    /* 3) Aynı tohumla art arda iki çağrı → ikinci şifreleme için yeni anahtar ve nonce */
    srand(42);
    anahtar_nonce_uret(a2, n2);
    anahtar_nonce_uret(a3, n3);
    kontrol("art arda iki cagri -> her sifreleme icin YENI anahtar ve nonce", memcmp(a2, a3, 32) != 0 && memcmp(n2, n3, 16) != 0);

    /* 4) Anahtar ve nonce birbirinden farklı (aynı baytları kopyalamıyor) */
    kontrol("nonce, anahtarin ilk 16 baytinin kopyasi degil", memcmp(a1, n1, 16) != 0);

    /* 5) Baytlar 0..255 aralığına dağılıyor mu? (10.000 anahtar = 320.000 bayt) */
    long sayac[256] = {0};
    srand(7);
    for (int t = 0; t < 10000; t++) {
        anahtar_nonce_uret(a1, n1);
        for (int i = 0; i < 32; i++) sayac[a1[i]]++;
    }
    int bos = 0; double ki = 0, beklenen = 320000.0 / 256;
    for (int v = 0; v < 256; v++) { if (!sayac[v]) bos++; ki += (sayac[v] - beklenen) * (sayac[v] - beklenen) / beklenen; }
    char ad[200];
    snprintf(ad, sizeof ad, "anahtar baytlari 0..255'e esit dagiliyor (hic cikmayan deger: %d, ki-kare %.1f, ust sinir 330)", bos, ki);
    kontrol(ad, bos == 0 && ki < 330);

    /* 6) Üretilen anahtarla şifreleme çalışıyor */
    unsigned char veri[1024], s[1024], c[1024];
    for (int i = 0; i < 1024; i++) veri[i] = (unsigned char)i;
    srand(1);
    anahtar_nonce_uret(a1, n1);
    int d1 = aes_ctr(a1, n1, veri, 1024, s);
    int d2 = aes_ctr(a1, n1, s, 1024, c);
    kontrol("uretilen anahtar ve nonce ile sifrele -> coz birebir", d1 == 0 && d2 == 0 && memcmp(c, veri, 1024) == 0);

    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 2.2 TAMAM");
    return kalan ? 1 : 0;
}
