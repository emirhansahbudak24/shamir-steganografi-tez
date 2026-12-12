/* Tek koşu gösterimi — deneydeki bir koşunun bütün ölçümlerini ekrana basar ve görsellerini kaydeder.
 *
 * Deney sürücüsüyle aynı koşu (kosu_yap, aynı tohum = 1000 + tekrar, gizli görsel gizli<tekrar>), ama tek koşu:
 * taşıyıcılar, doluluk, değişen piksel, PSNR/MSE, süreler, gürültü, BER, kurtarılan PSNR, SHA-256 ve teorik
 * beklentiler ekranda görünür. Koşu ayrıca adım adım yeniden yapılıp görselleri output_resim/ altına kaydedilir:
 *   tek_gizli.png        gizli görsel (orijinal)
 *   tek_kurtarilan.png   gürültüden sonra kurtarılan görsel
 *   tek_tasiyici.png     ilk taşıyıcının orijinali
 *   tek_stego.png        ilk taşıyıcının stego hâli (gürültüden önce)
 *   tek_fark.png         ilk taşıyıcıda değişen pikseller (beyaz = değişti)
 * Yeniden yapılan koşunun BER'i kosu_yap'ınkiyle karşılaştırılır (aynı olmalı).
 *
 * Kullanım:  ./araclar/tek_kosu <dogrudan|hibrit> <boyut 32|100|320> <k> <n> <tekrar 1..30> <sigma>
 * Örnek:     ./araclar/tek_kosu hibrit 320 3 5 1 0.15
 * Derleme:   make tek_kosu   (ya da Makefile'daki araclar/tek_kosu kuralı) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "aes.h"
#include "hibrit.h"
#include "stego.h"
#include "gurultu.h"
#include "psnr.h"
#include "deney.h"
#include "bellek.h"
#include "kosu.h"

#define TOHUM_TABANI 1000   /* deney_surucu.c ile aynı */

static const char* ROL_ADI[3] = {"pay", "paket", "anahtar"};

/* yuvarlanmış gürültü tek sayıysa LSB çevrilir: p = Σ_{m tek} P(m−½ ≤ |σz| < m+½) */
static double bit_hata_olasiligi(double sigma) {
    if (sigma <= 0) return 0.0;
    double p = 0.0;
    for (int m = 1; m < 40; m += 2)
        p += erfc((m - 0.5) / (sigma * sqrt(2.0))) - erfc((m + 0.5) / (sigma * sqrt(2.0)));
    return p;
}

int main(int argc, char** argv) {
    if (argc != 7) {
        fprintf(stderr, "kullanim: %s <dogrudan|hibrit> <boyut 32|100|320> <k> <n> <tekrar 1..30> <sigma>\n"
                        "ornek:    %s hibrit 320 3 5 1 0.15\n", argv[0], argv[0]);
        return 1;
    }
    int yontem = strcmp(argv[1], "hibrit") == 0 ? YONTEM_HIBRIT : YONTEM_DOGRUDAN;
    int boyut = atoi(argv[2]), k = atoi(argv[3]), n = atoi(argv[4]), t = atoi(argv[5]);
    double sigma = atof(argv[6]);
    int tohum = TOHUM_TABANI + t;
    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";

    unsigned char* havuz[HAVUZ_ADEDI + 1];
    if (havuz_yukle(HAVUZ_ADEDI, havuz) != 0) { fprintf(stderr, "havuz yuklenemedi\n"); return 1; }
    char yol[150]; int g, y, c;
    sprintf(yol, "input_resim/bossbase/gizli/gizli%d_%d.png", t, boyut);
    unsigned char* gizli = stbi_load(yol, &g, &y, &c, 1);
    if (!gizli) { fprintf(stderr, "yuklenemedi: %s\n", yol); return 1; }
    long bayt = (long)g * y;

    /* ---------------- 1) resmi ölçüm: deneydeki kosu_yap ---------------- */
    KosuSonucu s;
    if (kosu_yap(yontem, tohum, gizli, bayt, k, n, sigma, havuz, &s) != 0) { fprintf(stderr, "KOSU BASARISIZ\n"); return 1; }

    printf("\n=== %s yöntem, gizli görsel %s (%dx%d = %ld bayt), (k,n) = (%d,%d), tekrar %d, tohum %d, sigma %.2f ===\n\n",
           yontem == YONTEM_HIBRIT ? "HİBRİT" : "DOĞRUDAN", yol, g, y, bayt, k, n, t, tohum, sigma);
    printf("Taşıyıcı başlangıcı: %d (havuzdan, tohumla)   seçilen %d pay: {", s.ilk_tasiyici, k);
    for (int j = 0; j < k; j++) printf(j ? ", %d" : "%d", s.secim[j]);
    printf("}\n\n");

    printf("GÖMME (gürültüden önce), %d taşıyıcı:\n", s.tasiyici_sayisi);
    printf("  %-4s %-8s %-9s %9s %9s %14s %10s %10s %9s\n", "no", "rol", "taşıyıcı", "bayt", "doluluk", "değişen piksel",
           "PSNR dB", "analitik", "MSE");
    long toplam_bayt = 0, toplam_degisen = 0; double ps_top = 0;
    for (int i = 0; i < s.tasiyici_sayisi; i++) {
        double phi = 8.0 * s.tas_bayt[i] / TASIYICI_BAYT;
        printf("  %-4d %-8s %-9d %9ld %9.4f %14ld %10.2f %10.2f %9.5f\n", i + 1, ROL_ADI[s.tas_rol[i]], s.tas_no[i],
               s.tas_bayt[i], phi, s.tas_degisen[i], s.tas_psnr[i], beklenen_psnr(phi), s.tas_mse[i]);
        toplam_bayt += s.tas_bayt[i]; toplam_degisen += s.tas_degisen[i]; ps_top += s.tas_psnr[i];
    }
    printf("  toplam gömülen %ld bayt = %ld bit; değişen piksel %ld (gömülen bitlerin %%%.1f'i; beklenen ~%%50)\n",
           toplam_bayt, 8 * toplam_bayt, toplam_degisen, 100.0 * toplam_degisen / (8.0 * toplam_bayt));
    printf("  koşu ortalaması PSNR %.2f dB\n\n", ps_top / s.tasiyici_sayisi);

    printf("SÜRE:  gömme %.3f ms   çıkarma %.3f ms\n\n", s.gomme_ms, s.cikarma_ms);

    double p = bit_hata_olasiligi(sigma);
    printf("GÜRÜLTÜ: sigma %.2f -> %ld piksel değişti; bir LSB'nin çevrilme olasılığı p = %.3g\n", sigma, s.gurultu_degisen, p);
    if (yontem == YONTEM_DOGRUDAN) {
        printf("  teorik: bir gizli bayt, %d payın %d bitinden biri çevrilirse bozulur -> yanlış bayt oranı 1-(1-p)^(8k) = %%%.3f\n\n",
               k, 8 * k, 100 * (1 - pow(1 - p, 8.0 * k)));
    } else {
        printf("  teorik: %d anahtar payının %d biti + nonce'un 128 biti -> anahtar/nonce bozulma olasılığı 1-(1-p)^(256k+128) = %%%.1f\n",
               k, 256 * k, 100 * (1 - pow(1 - p, 256.0 * k + 128)));
        printf("          anahtar sağlamsa görselde beklenen BER ~ p = %%%.4f (CTR hatayı yaymaz)\n\n", 100 * p);
    }

    printf("KURTARMA: farklı bayt %ld / %ld (%%%.3f)   BER %%%.4f   kurtarılan PSNR ", s.farkli_bayt, bayt,
           100.0 * s.farkli_bayt / bayt, 100 * s.ber);
    if (isinf(s.kurtarilan_psnr)) printf("sonsuz"); else printf("%.2f dB", s.kurtarilan_psnr);
    printf("   SHA-256 %s\n", s.sha_esit ? "AYNI (birebir kurtarma)" : "FARKLI");
    if (yontem == YONTEM_HIBRIT && s.ber > 0.40) printf("  -> ÇÖKME: anahtar ya da nonce bozuldu, görselin tamamı rastgele (BER ~ %%50)\n");

    /* ---------------- 2) aynı koşu adım adım: görselleri kaydetmek için ---------------- */
    srand(tohum);
    int ilk = 1 + rand() % (HAVUZ_ADEDI - EN_COK_TASIYICI + 1);
    int secim[8]; pay_sec(n, k, secim);
    long veri_bayt = (yontem == YONTEM_DOGRUDAN) ? bayt : NONCE_BOYUTU + bayt;
    int adet = gereken_tasiyici(veri_bayt);
    int sayi = (yontem == YONTEM_DOGRUDAN) ? n * adet : adet + n;
    unsigned char* stego = malloc((long)sayi * TASIYICI_BAYT);
    unsigned char* veri = malloc((yontem == YONTEM_DOGRUDAN) ? (long)n * bayt : veri_bayt);
    unsigned char* geri_veri = malloc((yontem == YONTEM_DOGRUDAN) ? (long)k * bayt : veri_bayt);
    unsigned char* geri = malloc(bayt);
    unsigned char apay[255 * ANAHTAR_PAY_BOYUTU], sec_apay[8 * ANAHTAR_PAY_BOYUTU];

    srand(tohum);
    if (yontem == YONTEM_DOGRUDAN) {
        dogrudan_paylastir(gizli, bayt, k, n, veri);
        for (int i = 0; i < n; i++)
            bellek_gom(veri + (long)i * bayt, bayt, havuz, ilk + i * adet, stego + (long)i * adet * TASIYICI_BAYT);
    } else {
        hibrit_paketle(gizli, bayt, k, n, veri, apay);
        bellek_gom(veri, veri_bayt, havuz, ilk, stego);
        for (int i = 0; i < n; i++)
            bellek_gom(apay + i * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU, havuz, ilk + adet + i, stego + (long)(adet + i) * TASIYICI_BAYT);
    }
    unsigned char* fark = malloc(TASIYICI_BAYT);
    for (long i = 0; i < TASIYICI_BAYT; i++) fark[i] = (stego[i] != havuz[ilk][i]) ? 255 : 0;
    stbi_write_png("output_resim/tek_tasiyici.png", TASIYICI_KENAR, TASIYICI_KENAR, 1, havuz[ilk], TASIYICI_KENAR);
    stbi_write_png("output_resim/tek_stego.png", TASIYICI_KENAR, TASIYICI_KENAR, 1, stego, TASIYICI_KENAR);
    stbi_write_png("output_resim/tek_fark.png", TASIYICI_KENAR, TASIYICI_KENAR, 1, fark, TASIYICI_KENAR);

    srand(tohum + GURULTU_TOHUM_FARKI);
    gurultu_ekle(stego, (long)sayi * TASIYICI_BAYT, sigma);
    int durum;
    if (yontem == YONTEM_DOGRUDAN) {
        for (int j = 0; j < k; j++)
            bellek_cikar(stego + (long)(secim[j] - 1) * adet * TASIYICI_BAYT, bayt, geri_veri + (long)j * bayt);
        durum = dogrudan_birlestir(geri_veri, secim, k, bayt, geri);
    } else {
        bellek_cikar(stego, veri_bayt, geri_veri);
        for (int j = 0; j < k; j++)
            bellek_cikar(stego + (long)(adet + secim[j] - 1) * TASIYICI_BAYT, ANAHTAR_PAY_BOYUTU, sec_apay + j * ANAHTAR_PAY_BOYUTU);
        durum = hibrit_coz(geri_veri, bayt, sec_apay, secim, k, geri);
    }
    stbi_write_png("output_resim/tek_gizli.png", g, y, 1, gizli, g);
    stbi_write_png("output_resim/tek_kurtarilan.png", g, y, 1, geri, g);
    double ber2 = ber_hesapla(gizli, geri, bayt);
    printf("\nGörseller: output_resim/tek_gizli.png, tek_kurtarilan.png, tek_tasiyici.png, tek_stego.png, tek_fark.png\n");
    printf("Kontrol: adım adım yeniden yapılan koşunun BER'i %s kosu_yap ile (%s)\n\n",
           (durum == 0 && ber2 == s.ber) ? "AYNI" : "FARKLI", durum == 0 ? "çözme başarılı" : "çözme hatası");

    free(stego); free(veri); free(geri_veri); free(geri); free(fark);
    stbi_image_free(gizli);
    havuz_birak(HAVUZ_ADEDI, havuz);
    return 0;
}
