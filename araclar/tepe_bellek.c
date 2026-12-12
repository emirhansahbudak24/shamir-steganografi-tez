/* Adım 5.5 — tepe bellek ölçümü için TEK koşu (Valgrind Massif altında çalıştırılır).
 * A3 3.4: tepe bellek yalnızca gömme ve çıkarma aşamalarında ölçülür, gürültüden bağımsızdır -> sigma = 0.
 * Danışman yorumu 20: Massif ayrı koşularla ve --stacks=yes ile (yığın + yığıt birlikte).
 *
 * Deneydeki koşunun aynısı (kosu_yap, aynı tohum), bir farkla: 100 taşıyıcılık havuzun tamamı değil,
 * yalnızca bu koşunun kullandığı taşıyıcılar yüklenir. Böylece ölçülen bellek, yöntemin gerçekten
 * ihtiyaç duyduğu bellektir (deney sürücüsünün 26 MB'lık havuzu ölçüme karışmaz).
 *
 * Kullanım:  ./araclar/tepe_bellek <dogrudan|hibrit> <boyut> <k> <n> <tekrar>
 * Çıktı (stdout): tohum,tasiyici_sayisi   (araclar/tepe_bellek.sh bunu bellek.csv'ye yazar)
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -g -Wno-unused-result -D_POSIX_C_SOURCE=199309L -I. -o araclar/tepe_bellek araclar/tepe_bellek.c kosu.c bellek.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c gurultu.c deney.c -lcrypto -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "aes.h"
#include "stego.h"
#include "bellek.h"
#include "kosu.h"

#define TOHUM_TABANI 1000   /* deney_surucu.c ile aynı */

int main(int argc, char** argv) {
    if (argc != 6) { fprintf(stderr, "kullanim: %s <dogrudan|hibrit> <boyut> <k> <n> <tekrar>\n", argv[0]); return 1; }
    int yontem = strcmp(argv[1], "hibrit") == 0 ? YONTEM_HIBRIT : YONTEM_DOGRUDAN;
    int boyut = atoi(argv[2]), k = atoi(argv[3]), n = atoi(argv[4]), t = atoi(argv[5]);
    int tohum = TOHUM_TABANI + t;
    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";

    /* 1) gizli görsel */
    char yol[150]; int g, y, c;
    sprintf(yol, "input_resim/bossbase/gizli/gizli%d_%d.png", t, boyut);
    unsigned char* gizli = stbi_load(yol, &g, &y, &c, 1);
    if (!gizli) { fprintf(stderr, "yuklenemedi: %s\n", yol); return 1; }
    long bayt = (long)g * y;

    /* 2) bu koşunun taşıyıcıları: kosu_yap ile aynı hesap (ilk taşıyıcı tohumdan, sayı veri boyutundan) */
    srand(tohum);
    int ilk = 1 + rand() % (HAVUZ_ADEDI - EN_COK_TASIYICI + 1);
    long veri_bayt = (yontem == YONTEM_DOGRUDAN) ? bayt : NONCE_BOYUTU + bayt;
    int adet = gereken_tasiyici(veri_bayt);
    int sayi = (yontem == YONTEM_DOGRUDAN) ? n * adet : adet + n;

    unsigned char* havuz[HAVUZ_ADEDI + 1] = {NULL};          /* kullanılmayanlar NULL kalır */
    for (int i = ilk; i < ilk + sayi; i++) {
        sprintf(yol, tasiyici_bicimi, i);
        havuz[i] = stbi_load(yol, &g, &y, &c, 1);
        if (!havuz[i]) { fprintf(stderr, "yuklenemedi: %s\n", yol); return 1; }
    }

    /* 3) koşu: gömme + çıkarma (sigma = 0, gürültü yok) */
    KosuSonucu s;
    if (kosu_yap(yontem, tohum, gizli, bayt, k, n, 0.0, havuz, &s) != 0 || !s.sha_esit || s.tasiyici_sayisi != sayi) {
        fprintf(stderr, "KOSU BASARISIZ\n");
        return 1;
    }
    printf("%d,%d\n", tohum, s.tasiyici_sayisi);   /* bellek.csv sütun sırası: tohum, tasiyici_sayisi */

    for (int i = ilk; i < ilk + sayi; i++) stbi_image_free(havuz[i]);
    stbi_image_free(gizli);
    return 0;
}
