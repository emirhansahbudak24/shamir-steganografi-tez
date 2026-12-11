/* Adım 5.3 — bellek içi boru hattının doğrulanması.
 * Pilotun koşularını (araclar/pilot.c) AYNI tohumlarla kosu_yap() ile yeniden yapar ve sonuçları
 * sonuclar/pilot.csv ve sonuclar/pilot_tasiyici.csv ile satır satır karşılaştırır.
 * Bütün satırlar aynıysa bellek içi kod, dosya tabanlı kodla aynı deneyi yapıyor demektir.
 *
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -Wno-unused-result -D_POSIX_C_SOURCE=199309L -I. -o araclar/dogrula araclar/dogrula.c kosu.c bellek.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c gurultu.c deney.c -lcrypto -lm
 * Çalıştırma (önce pilot çalışmış olmalı; tekrar sayısı pilottakiyle aynı olmalı):
 *   ./araclar/dogrula 10
 * Çıktılar: sonuclar/dogrula.csv, sonuclar/dogrula_tasiyici.csv (pilotla aynı biçim) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "stb_image.h"
#include "stego.h"
#include "bellek.h"
#include "psnr.h"
#include "kosu.h"

#define GIZLI_SAYISI 30
static const int BOYUTLAR[3] = {32, 100, 320};
static const int ESIKLER[2][2] = {{3, 5}, {5, 8}};
static const double SIGMALAR[] = {0.0, 0.10, 0.15, 0.20, 0.30, 0.50};   /* pilotun sigma düzeyleri */
#define S_SAYISI 6
static const char* YONTEM_ADI[2] = {"dogrudan", "hibrit"};
static const char* ROL_ADI[3] = {"pay", "paket", "anahtar"};

/* iki metin dosyasını satır satır karşılaştırır; ilk farklı satırı yazdırır */
static long satir_karsilastir(const char* a, const char* b, long* satir_sayisi) {
    FILE* f = fopen(a, "r"), *g = fopen(b, "r");
    if (!f || !g) { fprintf(stderr, "acilamadi: %s / %s\n", a, b); if (f) fclose(f); if (g) fclose(g); return -1; }
    char s1[512], s2[512];
    long no = 0, farkli = 0;
    while (1) {
        char* r1 = fgets(s1, sizeof s1, f);
        char* r2 = fgets(s2, sizeof s2, g);
        if (!r1 && !r2) break;
        no++;
        if (!r1 || !r2 || strcmp(s1, s2) != 0) {
            if (farkli == 0) fprintf(stderr, "  ilk farkli satir %ld:\n    %s: %s    %s: %s", no, a, r1 ? s1 : "(yok)\n", b, r2 ? s2 : "(yok)\n");
            farkli++;
        }
    }
    fclose(f); fclose(g);
    *satir_sayisi = no;
    return farkli;
}

int main(int argc, char** argv) {
    int T = (argc > 1) ? atoi(argv[1]) : 10;
    if (T < 1 || T > GIZLI_SAYISI) { fprintf(stderr, "tekrar sayisi 1..%d olmali\n", GIZLI_SAYISI); return 1; }

    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";
    unsigned char* havuz[HAVUZ_ADEDI + 1];
    if (havuz_yukle(HAVUZ_ADEDI, havuz) != 0) { fprintf(stderr, "havuz yuklenemedi\n"); return 1; }

    FILE* csv = fopen("sonuclar/dogrula.csv", "w");
    FILE* tas = fopen("sonuclar/dogrula_tasiyici.csv", "w");
    if (!csv || !tas) { fprintf(stderr, "sonuclar/ klasoru yok: mkdir -p sonuclar\n"); return 1; }
    fprintf(csv, "tohum,yontem,boyut,k,n,sigma,ilk_tasiyici,secilen_paylar,tasiyici_sayisi,gurultu_degisen_piksel,farkli_bayt,ber,kurtarilan_psnr,sha256_esit\n");
    fprintf(tas, "tohum,yontem,boyut,k,n,rol,tasiyici_no,doluluk,psnr,beklenen_psnr,degisen_piksel\n");

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    int toplam_kosu = T * 3 * 2 * S_SAYISI * 2, yapilan = 0;

    for (int t = 1; t <= T; t++)
        for (int b = 0; b < 3; b++) {
            /* tekrar t, gizli<t>_<boyut>.png kullanır (pilotla aynı) */
            char yol[100]; int g, y, c;
            sprintf(yol, "input_resim/bossbase/gizli/gizli%d_%d.png", (t - 1) % GIZLI_SAYISI + 1, BOYUTLAR[b]);
            unsigned char* gizli = stbi_load(yol, &g, &y, &c, 1);
            if (!gizli) { fprintf(stderr, "yuklenemedi: %s\n", yol); return 1; }
            long bayt = (long)g * y;

            for (int e = 0; e < 2; e++)
                for (int si = 0; si < S_SAYISI; si++)
                    for (int m = 0; m < 2; m++) {
                        int k = ESIKLER[e][0], n = ESIKLER[e][1];
                        KosuSonucu s;
                        if (kosu_yap(m, t, gizli, bayt, k, n, SIGMALAR[si], havuz, &s) != 0) {
                            fprintf(stderr, "KOSU BASARISIZ: tohum %d %s %d (%d,%d) sigma %.2f\n",
                                    t, YONTEM_ADI[m], BOYUTLAR[b], k, n, SIGMALAR[si]);
                            return 1;
                        }
                        yapilan++;

                        /* pilot.csv ile aynı biçim */
                        char secim_s[40] = "";
                        for (int j = 0; j < k; j++) { char x[8]; sprintf(x, j ? "-%d" : "%d", s.secim[j]); strcat(secim_s, x); }
                        char kp[20]; if (isinf(s.kurtarilan_psnr)) strcpy(kp, "inf"); else sprintf(kp, "%.4f", s.kurtarilan_psnr);
                        fprintf(csv, "%d,%s,%d,%d,%d,%.2f,%d,%s,%d,%ld,%ld,%.8f,%s,%d\n", t, YONTEM_ADI[m], BOYUTLAR[b],
                                k, n, SIGMALAR[si], s.ilk_tasiyici, secim_s, s.tasiyici_sayisi, s.gurultu_degisen,
                                s.farkli_bayt, s.ber, kp, s.sha_esit);

                        /* sigma = 0: her taşıyıcı (pilot_tasiyici.csv ile aynı biçim) */
                        if (si == 0)
                            for (int c2 = 0; c2 < s.tasiyici_sayisi; c2++) {
                                double doluluk = 8.0 * s.tas_bayt[c2] / TASIYICI_BAYT;
                                fprintf(tas, "%d,%s,%d,%d,%d,%s,%d,%.6f,%.4f,%.4f,%ld\n", t, YONTEM_ADI[m], BOYUTLAR[b], k, n,
                                        ROL_ADI[s.tas_rol[c2]], s.tas_no[c2], doluluk, s.tas_psnr[c2],
                                        beklenen_psnr(doluluk), s.tas_degisen[c2]);
                            }
                        if (yapilan % 24 == 0 || yapilan == toplam_kosu) fprintf(stderr, "\r%d / %d kosu", yapilan, toplam_kosu);
                    }
            stbi_image_free(gizli);
        }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    fclose(csv); fclose(tas);
    havuz_birak(HAVUZ_ADEDI, havuz);
    double sure = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
    fprintf(stderr, "\n%d kosu bellekte %.1f saniyede bitti (kosu basina %.1f ms)\n\n", toplam_kosu, sure, 1000 * sure / toplam_kosu);

    /* karşılaştırma */
    long n1, n2;
    long f1 = satir_karsilastir("sonuclar/pilot.csv", "sonuclar/dogrula.csv", &n1);
    fprintf(stderr, "[%s] pilot.csv ile dogrula.csv: %ld satirdan %ld farkli\n", f1 == 0 ? "GECTI" : "KALDI", n1, f1);
    long f2 = satir_karsilastir("sonuclar/pilot_tasiyici.csv", "sonuclar/dogrula_tasiyici.csv", &n2);
    fprintf(stderr, "[%s] pilot_tasiyici.csv ile dogrula_tasiyici.csv: %ld satirdan %ld farkli\n", f2 == 0 ? "GECTI" : "KALDI", n2, f2);
    fprintf(stderr, "\n%s\n", (f1 == 0 && f2 == 0) ? "ADIM 5.3 TAMAM" : "KALAN HATALAR VAR");
    return !(f1 == 0 && f2 == 0);
}
