/* Adım 3.4a testi — gurultu_dosyaya_ekle fonksiyonunu sınar.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -I. -o testler/gurultu_dosya_test testler/gurultu_dosya_test.c gurultu.c psnr.c stego_encode.c stego_decode.c -lm
 *   ./testler/gurultu_dosya_test
 * Bu dosyayı değiştirmene gerek yok. ara_resim klasörü var olmalı (make klasorler). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "gurultu.h"
#include "psnr.h"
#include "stego.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    printf("[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

#define YOL "ara_resim/test_gurultu.png"

int main(void) {
    char ad[220];
    int g, y, k;
    long T = 512L * 512L, V = T / 8;
    unsigned char* duz = malloc(T);

    /* 1) duz gri (128) bir dosya: sigma 0.3 -> piksellerin ~%9,56'si degismeli */
    memset(duz, 128, T);
    stbi_write_png(YOL, 512, 512, 1, duz, 512);
    srand(2026);
    long d = gurultu_dosyaya_ekle(YOL, 0.3);
    unsigned char* okunan = stbi_load(YOL, &g, &y, &k, 1);
    long sayilan = 0;
    for (long i = 0; i < T; i++) if (okunan[i] != 128) sayilan++;
    snprintf(ad, sizeof ad, "sigma 0.3: dosyadan okunan degisen %ld = donen %ld (%%%.2f, teorik %%9.56)", sayilan, d, 100.0 * d / T);
    kontrol(ad, okunan && d == sayilan && fabs(100.0 * d / T - 9.56) < 0.3);
    kontrol("boyut korundu (512x512, gri)", g == 512 && y == 512);
    stbi_image_free(okunan);

    /* 2) ayni tohum -> ayni dosya (bellekteki gurultu_ekle ile birebir) */
    memset(duz, 128, T);
    srand(2026); gurultu_ekle(duz, T, 0.3);
    okunan = stbi_load(YOL, &g, &y, &k, 1);
    kontrol("dosyaya eklenen gurultu = bellekte ayni tohumla eklenen gurultu", memcmp(okunan, duz, T) == 0);
    stbi_image_free(okunan);

    /* 3) sigma 0 -> dosyaya dokunulmaz */
    unsigned char* once = stbi_load(YOL, &g, &y, &k, 1);
    srand(1); d = gurultu_dosyaya_ekle(YOL, 0.0); int r = rand(); srand(1);
    unsigned char* sonra = stbi_load(YOL, &g, &y, &k, 1);
    kontrol("sigma 0: donus 0, dosya aynen kaldi, rand() cagrilmadi", d == 0 && memcmp(once, sonra, T) == 0 && r == rand());
    stbi_image_free(once); stbi_image_free(sonra);

    /* 4) olmayan dosya -> -1 */
    printf("(beklenen hata mesaji:) ");
    kontrol("olmayan dosya -> -1", gurultu_dosyaya_ekle("ara_resim/yok_boyle.png", 0.3) == -1);

    /* 5) gercek tasiyici: gom -> dosyaya kaydet -> dosyaya gurultu -> oku -> cikar -> BER */
    unsigned char* t = stbi_load("input_resim/tasiyici512/tasiyici_gorsel1.png", &g, &y, &k, 1);
    if (!t) { printf("tasiyici_gorsel1.png bulunamadi\n"); return 1; }
    unsigned char* veri = malloc(V), *cikan = malloc(V);
    srand(7); for (long i = 0; i < V; i++) veri[i] = rand() & 0xFF;
    stego_gomme(t, T, veri, V);
    stbi_write_png(YOL, 512, 512, 1, t, 512);
    stbi_image_free(t);
    srand(2026);
    d = gurultu_dosyaya_ekle(YOL, 0.3);
    unsigned char* s = stbi_load(YOL, &g, &y, &k, 1);
    stego_cikarma(s, T, cikan, V);
    double ber = ber_hesapla(veri, cikan, V);
    snprintf(ad, sizeof ad, "gercek stego + sigma 0.3: degisen %%%.2f, BER %%%.2f (teorik %%9.56)", 100.0 * d / T, 100.0 * ber);
    kontrol(ad, fabs(100.0 * ber - 9.56) < 0.4);
    stbi_image_free(s);

    remove(YOL);
    free(duz); free(veri); free(cikan);
    printf("\n%s\n", kalan == 0 ? "ADIM 3.4a TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
