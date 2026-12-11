/* Adım 5.2a testi — havuz_yukle, gereken_tasiyici, bellek_gom, bellek_cikar.
 * Bellekteki gömme, dosya tabanlı hibrit_veri_gom'un ürettiği PNG'lerle BİREBİR aynı olmalıdır.
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -I. -o testler/bellek_gom_test testler/bellek_gom_test.c bellek.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c -lcrypto -lm
 *   ./testler/bellek_gom_test > /dev/null      (sonuçlar stderr'e yazılır; "parça" satırları gizlenir)
 * BOSSbase havuzu hazır olmalı (araclar/bossbase_hazirla.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "stego.h"
#include "hibrit.h"
#include "bellek.h"

static int kalan = 0;
static void kontrol(const char* ad, int dogru) {
    fprintf(stderr, "[%s] %s\n", dogru ? "GECTI" : "KALDI", ad);
    if (!dogru) kalan++;
}

static unsigned long ozet(unsigned char** havuz, int adet) {   /* havuz bozuldu mu? basit sağlama toplamı */
    unsigned long s = 0;
    for (int i = 1; i <= adet; i++) for (long p = 0; p < TASIYICI_BAYT; p++) s = s * 31 + havuz[i][p];
    return s;
}

int main(void) {
    char ad[220];
    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";

    unsigned char* havuz[101];
    kontrol("havuz_yukle: 100 BOSSbase tasiyicisi 512x512 yuklendi", havuz_yukle(100, havuz) == 0);
    unsigned long once = ozet(havuz, 100);

    kontrol("gereken_tasiyici: 1024->1, 32768->1, 32769->2, 102400->4, 102416->4, 33->1",
            gereken_tasiyici(1024) == 1 && gereken_tasiyici(32768) == 1 && gereken_tasiyici(32769) == 2 &&
            gereken_tasiyici(102400) == 4 && gereken_tasiyici(102416) == 4 && gereken_tasiyici(33) == 1);

    long boyutlar[] = {33, 1024, 10016, 32768, 32769, 102416};
    int ilkler[]    = {7, 12, 40, 3, 55, 69};
    srand(5);
    for (int t = 0; t < 6; t++) {
        long B = boyutlar[t]; int ilk = ilkler[t], adet = gereken_tasiyici(B);
        unsigned char* veri = malloc(B), *geri = malloc(B), *stego = malloc(adet * TASIYICI_BAYT);
        for (long i = 0; i < B; i++) veri[i] = rand() & 0xFF;

        long d_bellek = bellek_gom(veri, B, havuz, ilk, stego);
        int d_dosya = hibrit_veri_gom(veri, B, ilk, "test_bellek");       /* aynı veri, aynı taşıyıcılar, dosyaya */

        long farkli_piksel = 0; int okunamadi = 0; long d_say = 0;
        for (int j = 0; j < adet; j++) {
            char yol[100]; int g, y, k; sprintf(yol, "ara_resim/test_bellek_%d.png", j + 1);
            unsigned char* p = stbi_load(yol, &g, &y, &k, 1);
            if (!p) { okunamadi = 1; break; }
            for (long q = 0; q < TASIYICI_BAYT; q++) {
                if (p[q] != stego[j * TASIYICI_BAYT + q]) farkli_piksel++;
                if (stego[j * TASIYICI_BAYT + q] != havuz[ilk + j][q]) d_say++;
            }
            stbi_image_free(p);
        }
        bellek_cikar(stego, B, geri);
        snprintf(ad, sizeof ad, "%6ld bayt, tasiyici %d'den: %d tasiyici, bellek = dosya (farkli piksel %ld), degisen %ld = sayilan %ld, cikarilan veri birebir",
                 B, ilk, adet, farkli_piksel, d_bellek, d_say);
        kontrol(ad, !okunamadi && d_dosya == adet && farkli_piksel == 0 && d_bellek == d_say && memcmp(veri, geri, B) == 0);
        free(veri); free(geri); free(stego);
    }

    kontrol("havuz gomme sonrasi degismedi (kopyaya gomuluyor)", ozet(havuz, 100) == once);

    havuz_birak(100, havuz);
    kontrol("havuz_birak: isaretciler NULL", havuz[1] == NULL && havuz[100] == NULL);

    tasiyici_bicimi = "input_resim/bossbase/tasiyici/yok%d.png";
    fprintf(stderr, "(beklenen hata mesaji stdout'ta)\n");
    kontrol("olmayan taşıyıcı -> havuz_yukle -1", havuz_yukle(3, havuz) == -1);

    fprintf(stderr, "\n%s\n", kalan == 0 ? "ADIM 5.2a TAMAM" : "KALAN HATALAR VAR");
    return kalan != 0;
}
