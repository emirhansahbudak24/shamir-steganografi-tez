/* Aşama 5 — asıl deney sürücüsü (A3 3.3, pilot sonrası kararlarla).
 *
 * Tasarım: 2 yöntem x 3 boyut x 2 eşik = 12 senaryo; her senaryo 4 gürültü düzeyi x 30 tekrar -> 1.440 koşu.
 *   gürültü düzeyleri pilot sonrası {0; 0,10; 0,15; 0,20} (A3'teki {0; 0,5; 1; 2} yerine, danışman yorumu 24)
 *   tekrar t (1..30): tohum = TOHUM_TABANI + t, gizli görsel gizli<t>_<boyut>.png
 *   aynı tohumla doğrudan ve hibrit koşular aynı taşıyıcı başlangıcını, aynı pay seçimini ve aynı gürültü
 *   dizisini kullanır -> eşleşmiş karşılaştırma (Wilcoxon) için çiftler.
 *   Tohumlar pilottakilerden (1..10) farklıdır: pilot, tasarım kararları için kullanıldı; asıl deney ondan bağımsızdır.
 * Bir koşu: kosu_yap() (kosu.c), tamamen bellekte; dosya tabanlı kodla aynı sonucu verdiği 5.3'te gösterildi.
 *
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -Wno-unused-result -D_POSIX_C_SOURCE=199309L -I. -o araclar/deney_surucu araclar/deney_surucu.c kosu.c bellek.c hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c gurultu.c deney.c -lcrypto -lm
 * Çalıştırma (bilgisayar prizde, başka ağır program açık değilken; süreler ölçülüyor):
 *   ./araclar/deney_surucu 30
 * Çıktılar:
 *   sonuclar/deney.csv           her koşu bir satır (A3 Adım 8 alanları + taşıyıcı sayısı, değişen piksel)
 *   sonuclar/deney_tasiyici.csv  sigma = 0 koşularında her stego taşıyıcı bir satır (doluluk, PSNR, MSE)
 *   sonuclar/deney_ozet.txt      senaryo başına özet (ekranda da yazılır)
 * Tepe bellek (Valgrind Massif) bu programla değil, Adım 5.5'te ayrı koşularla ölçülür (danışman yorumu 20). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include "stb_image.h"
#include "stego.h"
#include "bellek.h"
#include "psnr.h"
#include "kosu.h"

#define GIZLI_SAYISI 30
#define TOHUM_TABANI 1000           /* tohum = 1001..1030; gürültü tohumu 1001001..1001030 */
static const int BOYUTLAR[3] = {32, 100, 320};
static const int ESIKLER[2][2] = {{3, 5}, {5, 8}};
static const double SIGMALAR[] = {0.0, 0.10, 0.15, 0.20};
#define S_SAYISI 4
static const char* YONTEM_ADI[2] = {"dogrudan", "hibrit"};
static const char* ROL_ADI[3] = {"pay", "paket", "anahtar"};

/* özet için saklanan değerler: [tekrar][boyut][eşik][sigma][yöntem] */
typedef struct { double gomme_ms, cikarma_ms, ort_psnr, ber, kpsnr; long degisen; int tasiyici, sha; } Ozet;
static Ozet R[GIZLI_SAYISI][3][2][S_SAYISI][2];

static int karsilastir(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static double medyan(double* d, int m) {
    qsort(d, m, sizeof(double), karsilastir);
    if (m % 2) return d[m / 2];
    if (isinf(d[m / 2 - 1]) || isinf(d[m / 2])) return d[m / 2];
    return 0.5 * (d[m / 2 - 1] + d[m / 2]);
}

static FILE* ozet_dosya;
static void yaz(const char* bicim, ...) {
    va_list a; va_start(a, bicim); vfprintf(stderr, bicim, a); va_end(a);
    if (ozet_dosya) { va_start(a, bicim); vfprintf(ozet_dosya, bicim, a); va_end(a); }
}

int main(int argc, char** argv) {
    int T = (argc > 1) ? atoi(argv[1]) : 30;
    if (T < 1 || T > GIZLI_SAYISI) { fprintf(stderr, "tekrar sayisi 1..%d olmali\n", GIZLI_SAYISI); return 1; }

    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";
    unsigned char* havuz[HAVUZ_ADEDI + 1];
    if (havuz_yukle(HAVUZ_ADEDI, havuz) != 0) { fprintf(stderr, "havuz yuklenemedi\n"); return 1; }

    /* 30 tekrarın gizli görselleri, 3 boyut: hepsi bir kez yüklenir (döngüde dosya okunmaz) */
    static unsigned char* gizli[GIZLI_SAYISI][3];
    static long bayt[3];
    for (int t = 0; t < T; t++)
        for (int b = 0; b < 3; b++) {
            char yol[100]; int g, y, c;
            sprintf(yol, "input_resim/bossbase/gizli/gizli%d_%d.png", t + 1, BOYUTLAR[b]);
            gizli[t][b] = stbi_load(yol, &g, &y, &c, 1);
            if (!gizli[t][b] || g != BOYUTLAR[b] || y != BOYUTLAR[b]) { fprintf(stderr, "yuklenemedi: %s\n", yol); return 1; }
            bayt[b] = (long)g * y;
        }

    FILE* csv = fopen("sonuclar/deney.csv", "w");
    FILE* tas = fopen("sonuclar/deney_tasiyici.csv", "w");
    ozet_dosya = fopen("sonuclar/deney_ozet.txt", "w");
    if (!csv || !tas || !ozet_dosya) { fprintf(stderr, "sonuclar/ klasoru yok: mkdir -p sonuclar\n"); return 1; }
    fprintf(csv, "tekrar,tohum,yontem,boyut,gizli_bayt,k,n,sigma,ilk_tasiyici,son_tasiyici,secilen_paylar,"
                 "tasiyici_sayisi,degisen_piksel,ort_psnr,ort_mse,gomme_ms,cikarma_ms,"
                 "gurultu_degisen_piksel,farkli_bayt,ber,kurtarilan_psnr,sha256_esit\n");
    fprintf(tas, "tekrar,tohum,yontem,boyut,k,n,rol,tasiyici_no,gomulen_bayt,doluluk,psnr,beklenen_psnr,mse,degisen_piksel\n");

    /* ısınma: önbellekler ve OpenSSL ilk çağrısı ölçümü bozmasın (kaydedilmez) */
    KosuSonucu s;
    for (int m = 0; m < 2; m++) kosu_yap(m, 1, gizli[0][2], bayt[2], 5, 8, 0.0, havuz, &s);

    struct timespec b0, b1;
    clock_gettime(CLOCK_MONOTONIC, &b0);
    int toplam_kosu = T * 3 * 2 * S_SAYISI * 2, yapilan = 0;

    for (int t = 1; t <= T; t++)
        for (int b = 0; b < 3; b++)
            for (int e = 0; e < 2; e++)
                for (int si = 0; si < S_SAYISI; si++)
                    for (int m = 0; m < 2; m++) {
                        int k = ESIKLER[e][0], n = ESIKLER[e][1], tohum = TOHUM_TABANI + t;
                        if (kosu_yap(m, tohum, gizli[t - 1][b], bayt[b], k, n, SIGMALAR[si], havuz, &s) != 0) {
                            fprintf(stderr, "\nKOSU BASARISIZ: tekrar %d %s %d (%d,%d) sigma %.2f\n",
                                    t, YONTEM_ADI[m], BOYUTLAR[b], k, n, SIGMALAR[si]);
                            return 1;
                        }
                        yapilan++;

                        /* koşu düzeyinde gömme kalitesi: o koşudaki bütün stego görsellerin ortalaması (A3 3.5, H1a) */
                        double ps = 0, ms = 0; long deg = 0;
                        for (int c = 0; c < s.tasiyici_sayisi; c++) { ps += s.tas_psnr[c]; ms += s.tas_mse[c]; deg += s.tas_degisen[c]; }
                        ps /= s.tasiyici_sayisi; ms /= s.tasiyici_sayisi;

                        char secim_s[40] = "";
                        for (int j = 0; j < k; j++) { char x[8]; sprintf(x, j ? "-%d" : "%d", s.secim[j]); strcat(secim_s, x); }
                        char kp[20]; if (isinf(s.kurtarilan_psnr)) strcpy(kp, "inf"); else sprintf(kp, "%.4f", s.kurtarilan_psnr);
                        fprintf(csv, "%d,%d,%s,%d,%ld,%d,%d,%.2f,%d,%d,%s,%d,%ld,%.4f,%.8f,%.6f,%.6f,%ld,%ld,%.8f,%s,%d\n",
                                t, tohum, YONTEM_ADI[m], BOYUTLAR[b], bayt[b], k, n, SIGMALAR[si],
                                s.ilk_tasiyici, s.ilk_tasiyici + s.tasiyici_sayisi - 1, secim_s, s.tasiyici_sayisi,
                                deg, ps, ms, s.gomme_ms, s.cikarma_ms,
                                s.gurultu_degisen, s.farkli_bayt, s.ber, kp, s.sha_esit);

                        /* gömme sigma'dan bağımsızdır (gürültü sonra eklenir): taşıyıcı satırları yalnızca sigma = 0'da */
                        if (si == 0)
                            for (int c = 0; c < s.tasiyici_sayisi; c++) {
                                double doluluk = 8.0 * s.tas_bayt[c] / TASIYICI_BAYT;
                                fprintf(tas, "%d,%d,%s,%d,%d,%d,%s,%d,%ld,%.6f,%.4f,%.4f,%.8f,%ld\n", t, tohum, YONTEM_ADI[m],
                                        BOYUTLAR[b], k, n, ROL_ADI[s.tas_rol[c]], s.tas_no[c], s.tas_bayt[c], doluluk,
                                        s.tas_psnr[c], beklenen_psnr(doluluk), s.tas_mse[c], s.tas_degisen[c]);
                            }

                        Ozet* o = &R[t - 1][b][e][si][m];
                        o->gomme_ms = s.gomme_ms; o->cikarma_ms = s.cikarma_ms; o->ort_psnr = ps; o->degisen = deg;
                        o->tasiyici = s.tasiyici_sayisi; o->ber = s.ber; o->kpsnr = s.kurtarilan_psnr; o->sha = s.sha_esit;

                        if (yapilan % 24 == 0 || yapilan == toplam_kosu) fprintf(stderr, "\r%d / %d kosu", yapilan, toplam_kosu);
                    }
    clock_gettime(CLOCK_MONOTONIC, &b1);
    fclose(csv); fclose(tas);
    double sure = (b1.tv_sec - b0.tv_sec) + (b1.tv_nsec - b0.tv_nsec) / 1e9;
    fprintf(stderr, "\n\n");

    /* ----- özet 1: gömme maliyeti ve gecikme (sigma = 0) ----- */
    yaz("DENEY OZETI: %d tekrar, %d kosu, %.1f s; tohum %d..%d\n\n", T, toplam_kosu, sure, TOHUM_TABANI + 1, TOHUM_TABANI + T);
    yaz("1) GOMME (sigma = 0): tasiyici sayisi, medyan degisen piksel, medyan ort. PSNR, medyan gomme / cikarma suresi\n");
    yaz("%-14s | %-48s | %-48s\n", "", "DOGRUDAN", "HIBRIT");
    for (int b = 0; b < 3; b++)
        for (int e = 0; e < 2; e++) {
            char h[2][80];
            for (int m = 0; m < 2; m++) {
                double d[GIZLI_SAYISI], p[GIZLI_SAYISI], g[GIZLI_SAYISI], c[GIZLI_SAYISI];
                for (int t = 0; t < T; t++) {
                    Ozet* o = &R[t][b][e][0][m];
                    d[t] = o->degisen; p[t] = o->ort_psnr; g[t] = o->gomme_ms; c[t] = o->cikarma_ms;
                }
                sprintf(h[m], "%2d tas %8.0f pk %6.2f dB %8.3f / %7.3f ms", R[0][b][e][0][m].tasiyici,
                        medyan(d, T), medyan(p, T), medyan(g, T), medyan(c, T));
            }
            yaz("%3dx%-3d (%d,%d) | %-48s | %-48s\n", BOYUTLAR[b], BOYUTLAR[b], ESIKLER[e][0], ESIKLER[e][1], h[0], h[1]);
        }

    /* ----- özet 2: kurtarılabilirlik ----- */
    yaz("\n2) KURTARILABILIRLIK: medyan BER, medyan kurtarilan PSNR, SHA-256 eslesme sayisi\n");
    for (int b = 0; b < 3; b++)
        for (int e = 0; e < 2; e++) {
            yaz("\n%dx%d, (%d,%d)\n", BOYUTLAR[b], BOYUTLAR[b], ESIKLER[e][0], ESIKLER[e][1]);
            yaz("  sigma | DOGRUDAN  BER       PSNR    SHA   | HIBRIT    BER       PSNR    SHA\n");
            for (int si = 0; si < S_SAYISI; si++) {
                char p[2][20]; double bm[2]; int sha[2] = {0, 0};
                for (int m = 0; m < 2; m++) {
                    double be[GIZLI_SAYISI], ps[GIZLI_SAYISI];
                    for (int t = 0; t < T; t++) { Ozet* o = &R[t][b][e][si][m]; be[t] = o->ber; ps[t] = o->kpsnr; sha[m] += o->sha; }
                    bm[m] = medyan(be, T);
                    double pm = medyan(ps, T);
                    if (isinf(pm)) strcpy(p[m], "sonsuz"); else sprintf(p[m], "%.2f", pm);
                }
                yaz("  %.2f  |        %7.3f%% %8s  %2d/%-2d |        %7.3f%% %8s  %2d/%-2d\n",
                    SIGMALAR[si], 100 * bm[0], p[0], sha[0], T, 100 * bm[1], p[1], sha[1], T);
            }
        }
    yaz("\nham veriler: sonuclar/deney.csv (%d satir), sonuclar/deney_tasiyici.csv\n", toplam_kosu);
    fclose(ozet_dosya);

    for (int t = 0; t < T; t++) for (int b = 0; b < 3; b++) stbi_image_free(gizli[t][b]);
    havuz_birak(HAVUZ_ADEDI, havuz);
    return 0;
}
