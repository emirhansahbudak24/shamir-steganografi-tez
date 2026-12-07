/* Adım 2.1 testi — aes_ctr ve sha256_hesapla fonksiyonlarını sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/aes_test testler/aes_test.c aes.c -lcrypto
 *   ./testler/aes_test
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

static void hex_oku(const char* hex, unsigned char* cikti) {
    for (size_t i = 0; i < strlen(hex) / 2; i++) sscanf(hex + 2 * i, "%2hhx", &cikti[i]);
}

int main(void) {
    /* 1) NIST SP 800-38A, F.5.5 CTR-AES256.Encrypt resmi test vektörü */
    unsigned char anahtar[32], nonce[16], acik[64], beklenen[64], sifreli[64], cozulmus[64];
    hex_oku("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4", anahtar);
    hex_oku("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff", nonce);
    hex_oku("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51"
            "30c81c46a35ce411e5fbc1191a0a52eff69f2445df4f9b17ad2b417be66c3710", acik);
    hex_oku("601ec313775789a5b7a7f504bbf3d228f443e3ca4d62b59aca84e990cacaf5c5"
            "2b0930daa23de94ce87017ba2d84988ddfc9c58db67aada613c2dd08457941a6", beklenen);

    int d = aes_ctr(anahtar, nonce, acik, 64, sifreli);
    kontrol("NIST SP 800-38A F.5.5: sifreli metin resmi test vektoruyle ayni", d == 0 && memcmp(sifreli, beklenen, 64) == 0);
    aes_ctr(anahtar, nonce, sifreli, 64, cozulmus);
    kontrol("NIST SP 800-38A F.5.5: ayni anahtar ve nonce ile cozme acik metni veriyor", memcmp(cozulmus, acik, 64) == 0);

    /* 2) 320x320 gizli görsel büyüklüğünde veri (102.400 bayt) */
    const long N = 102400;
    unsigned char* veri = malloc(N), *s = malloc(N), *c = malloc(N);
    srand(2026);
    for (long i = 0; i < N; i++) veri[i] = (unsigned char)(rand() % 256);
    unsigned char k2[32], n2[16];
    for (int i = 0; i < 32; i++) k2[i] = (unsigned char)(rand() % 256);
    for (int i = 0; i < 16; i++) n2[i] = (unsigned char)(rand() % 256);

    aes_ctr(k2, n2, veri, N, s);
    aes_ctr(k2, n2, s, N, c);
    kontrol("102.400 bayt: sifrele -> coz, veri birebir geri geliyor", memcmp(c, veri, N) == 0);

    long ayni = 0;
    for (long i = 0; i < N; i++) if (s[i] == veri[i]) ayni++;
    char ad[200];
    snprintf(ad, sizeof ad, "102.400 bayt: sifreli veri acik veriye benzemiyor (ayni bayt orani %%%.2f, sans duzeyi ~%%0,39)", 100.0 * ayni / N);
    kontrol(ad, ayni < N / 100);

    unsigned char yanlis[32]; memcpy(yanlis, k2, 32); yanlis[31] ^= 1;          /* anahtarın tek biti farklı */
    aes_ctr(yanlis, n2, s, N, c);
    ayni = 0;
    for (long i = 0; i < N; i++) if (c[i] == veri[i]) ayni++;
    snprintf(ad, sizeof ad, "anahtarin TEK biti yanlis: cozulen verinin yalnizca %%%.2f'i tutuyor (gurultu)", 100.0 * ayni / N);
    kontrol(ad, ayni < N / 100);

    /* CTR'nin önemli özelliği: şifreli veride 1 bit bozulursa çözülen veride de yalnızca o bit bozulur */
    aes_ctr(k2, n2, veri, N, s);
    s[5000] ^= 0x01;
    aes_ctr(k2, n2, s, N, c);
    long farkli = 0;
    for (long i = 0; i < N; i++) if (c[i] != veri[i]) farkli++;
    kontrol("CTR: sifreli veride 1 bit bozulunca cozulen veride yalnizca 1 bayt (ayni bit) bozuluyor",
            farkli == 1 && (c[5000] ^ veri[5000]) == 0x01);

    /* 3) SHA-256 */
    unsigned char ozet[32], beklenen_ozet[32];
    hex_oku("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", beklenen_ozet);
    d = sha256_hesapla((const unsigned char*)"abc", 3, ozet);
    kontrol("SHA-256(\"abc\") resmi test vektoruyle ayni (FIPS 180-2)", d == 0 && memcmp(ozet, beklenen_ozet, 32) == 0);

    unsigned char o1[32], o2[32];
    sha256_hesapla(veri, N, o1);
    veri[777] ^= 0x01;
    sha256_hesapla(veri, N, o2);
    kontrol("SHA-256: 102.400 baytta tek bit degisince ozet tamamen degisiyor", memcmp(o1, o2, 32) != 0);

    free(veri); free(s); free(c);
    printf("\n%s\n", kalan ? "BAZI TESTLER KALDI" : "ADIM 2.1 TAMAM");
    return kalan ? 1 : 0;
}
