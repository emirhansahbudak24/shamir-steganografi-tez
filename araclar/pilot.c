/* Aşama 4 — pilot (ön deneme): A3 geri bildirimi "seçtiğin gürültü düzeylerinde iki yöntem de büyük olasılıkla
 * hiç kurtarma yapamaz; kodu bitirmeden küçük bir ön denemeyle gör" önerisi için.
 *
 * Derleme (kod klasöründe):
 *   gcc -std=c11 -Wall -O2 -Wno-unused-result -I. -o araclar/pilot araclar/pilot.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c aes.c hibrit.c gurultu.c deney.c -lcrypto -lm
 * Çalıştırma (sonuclar/ klasörü var olmalı: mkdir -p sonuclar):
 *   ./araclar/pilot 10 > /dev/null
 *   (10: tekrar sayısı. Kütüphane fonksiyonlarının "parça" satırları stdout'a gider ve atılır;
 *    pilotun ilerleme ve özet çıktısı stderr'e yazılır, özet ayrıca sonuclar/pilot_ozet.txt dosyasına da yazılır.)
 *
 * Tasarım: 3 boyut x 2 eşik x 6 sigma x 2 yöntem x T tekrar.
 * Bir koşunun sırası (tekrarlanabilirlik, A3 3.3):
 *   srand(tohum)            -> taşıyıcı başlangıcı (havuzdan) ve pay_sec: yalnızca tohuma bağlı, iki yöntemde AYNI
 *   srand(tohum)            -> gömme (polinom katsayıları / AES anahtarı ve nonce)
 *   srand(tohum + 1000000)  -> gürültü: "tekrarın tohumundan türetilen tohum" (A3 3.3 Adım 6); iki yöntem ve
 *                              her sigma aynı gürültü dizisini (z değerlerini) kullanır, yalnızca sigma ile ölçeklenir
 *   kurtarma (seçilen k pay) -> ölçüm: farklı bayt, BER, kurtarılan PSNR, SHA-256 eşleşmesi
 * Tekrar t, gizli görsel olarak gizli<t>_<boyut>.png kullanır (her tekrarın kendi gizli görseli, A3 3.3).
 * sigma = 0 koşusunda her stego görselin doluluk oranı, PSNR'ı, beklenen PSNR'ı ve değişen piksel sayısı da
 * sonuclar/pilot_tasiyici.csv dosyasına yazılır (A3 geri bildirimi: PSNR doluluk oranıyla raporlanır). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stb_image.h"
#include "sss.h"
#include "stego.h"
#include "hibrit.h"
#include "aes.h"
#include "gurultu.h"
#include "psnr.h"
#include "deney.h"

#define HAVUZ 100                    /* BOSSbase taşıyıcı havuzu */
#define EN_COK_TASIYICI 32           /* en büyük ihtiyaç: doğrudan, (5,8), 320x320 = 8 x 4 */
#define GURULTU_TOHUM_FARKI 1000000
#define GIZLI_SAYISI 30
#define TASIYICI_PIKSEL (512L * 512L)
#define TASIYICI_KAPASITE (TASIYICI_PIKSEL / 8)

static const int BOYUTLAR[3] = {32, 100, 320};
static const int ESIKLER[2][2] = {{3, 5}, {5, 8}};
static const double SIGMALAR[] = {0.0, 0.10, 0.15, 0.20, 0.30, 0.50};
#define S_SAYISI 6
static const char* YONTEM_ADI[2] = {"dogrudan", "hibrit"};

typedef struct {
    double ber, kpsnr;
    long farkli, gurultu_degisen, gomme_degisen;
    int sha_esit, tasiyici, gecerli;
    double dolu_psnr_toplam; int dolu_adet;    /* doluluk = 1 olan taşıyıcıların PSNR ortalaması için */
} Sonuc;

/* iki görselin SHA-256 özetleri aynı mı (1/0, okunamazsa -1) */
static int sha_esit(const char* a, const char* b) {
    int g1, y1, k1, g2, y2, k2;
    unsigned char* p = stbi_load(a, &g1, &y1, &k1, 1), *q = stbi_load(b, &g2, &y2, &k2, 1);
    int sonuc = -1;
    if (p && q && g1 == g2 && y1 == y2) {
        unsigned char o1[OZET_BOYUTU], o2[OZET_BOYUTU];
        sha256_hesapla(p, (long)g1 * y1, o1);
        sha256_hesapla(q, (long)g2 * y2, o2);
        sonuc = memcmp(o1, o2, OZET_BOYUTU) == 0;
    }
    if (p) stbi_image_free(p);
    if (q) stbi_image_free(q);
    return sonuc;
}

/* bir stego görseli taşıyıcısıyla karşılaştırır ve pilot_tasiyici.csv'ye bir satır yazar */
static void tasiyici_olc(FILE* f, int tohum, int yontem, int boyut, int k, int n, const char* rol,
                         int tasiyici_no, const char* stego_yol, long gomulen_bayt, Sonuc* s) {
    char tas_yol[150];
    sprintf(tas_yol, tasiyici_bicimi, tasiyici_no);
    double ber, ps; long degisen;
    if (kurtarma_olc(tas_yol, stego_yol, &ber, &ps, &degisen) != 0) return;
    double doluluk = 8.0 * gomulen_bayt / TASIYICI_PIKSEL;
    fprintf(f, "%d,%s,%d,%d,%d,%s,%d,%.6f,%.4f,%.4f,%ld\n", tohum, YONTEM_ADI[yontem], boyut, k, n, rol,
            tasiyici_no, doluluk, ps, beklenen_psnr(doluluk), degisen);
    s->gomme_degisen += degisen;
    if (gomulen_bayt == TASIYICI_KAPASITE) { s->dolu_psnr_toplam += ps; s->dolu_adet++; }
}

static int kos(int yontem, int tohum, int boyut, int k, int n, double sigma, FILE* tas_csv,
               Sonuc* s, int* ilk_out, int* secim) {
    memset(s, 0, sizeof *s);
    char gizli_yol[100], cikis[100];
    sprintf(gizli_yol, "input_resim/bossbase/gizli/gizli%d_%d.png", (tohum - 1) % GIZLI_SAYISI + 1, boyut);
    sprintf(cikis, "output_resim/pilot_%s.png", YONTEM_ADI[yontem]);

    /* 1) taşıyıcı başlangıcı ve pay seçimi: yalnızca tohuma bağlı */
    srand(tohum);
    int ilk = 1 + rand() % (HAVUZ - EN_COK_TASIYICI + 1);
    pay_sec(n, k, secim);
    *ilk_out = ilk;

    /* 2) gömme */
    int g = 0, y = 0, adet = 0;
    srand(tohum);
    if (yontem == 0) {
        if (sss_encode(gizli_yol, k, n) != 0) return -1;
        int sonraki = ilk;
        for (int i = 1; i <= n; i++) {
            char yol[64]; sprintf(yol, "ara_resim/pay%d.png", i);
            adet = stego_encode(yol, i, sonraki, &g, &y);
            if (adet < 0) return -1;
            sonraki += adet;
        }
        s->tasiyici = n * adet;
    } else {
        int toplam = hibrit_encode(gizli_yol, k, n, ilk, &g, &y, &adet);
        if (toplam < 0) return -1;
        s->tasiyici = toplam;
    }

    /* 2b) sigma = 0: gömme maliyeti ve PSNR (doluluk oranıyla) */
    if (tas_csv) {
        long gizli_bayt = (long)g * y;
        if (yontem == 0) {
            for (int i = 1; i <= n; i++) {
                long kalan = gizli_bayt;
                for (int j = 1; j <= adet; j++) {
                    long parca = kalan < TASIYICI_KAPASITE ? kalan : TASIYICI_KAPASITE;
                    char st[100]; sprintf(st, "ara_resim/stego_pay%d_%d.png", i, j);
                    tasiyici_olc(tas_csv, tohum, yontem, boyut, k, n, "pay", ilk + (i - 1) * adet + (j - 1), st, parca, s);
                    kalan -= parca;
                }
            }
        } else {
            long kalan = NONCE_BOYUTU + gizli_bayt;
            for (int j = 1; j <= adet; j++) {
                long parca = kalan < TASIYICI_KAPASITE ? kalan : TASIYICI_KAPASITE;
                char st[100]; sprintf(st, "ara_resim/hibrit_sifreli_%d.png", j);
                tasiyici_olc(tas_csv, tohum, yontem, boyut, k, n, "paket", ilk + (j - 1), st, parca, s);
                kalan -= parca;
            }
            for (int i = 1; i <= n; i++) {
                char st[100]; sprintf(st, "ara_resim/hibrit_anahtar_pay%d_1.png", i);
                tasiyici_olc(tas_csv, tohum, yontem, boyut, k, n, "anahtar", ilk + adet + (i - 1), st, ANAHTAR_PAY_BOYUTU, s);
            }
        }
    }

    /* 3) gürültü: tekrarın tohumundan türetilen tohum */
    srand(tohum + GURULTU_TOHUM_FARKI);
    s->gurultu_degisen = (yontem == 0) ? dogrudan_gurultu_ekle(n, adet, sigma)
                                       : hibrit_gurultu_ekle(n, adet, sigma);
    if (s->gurultu_degisen < 0) return -1;

    /* 4) kurtarma: seçilen k pay */
    if (yontem == 0) {
        for (int j = 0; j < k; j++)
            if (stego_decode(secim[j], adet, g, y) != 0) return -1;
        if (sss_birlestir(secim, k, "output_resim", cikis) != 0) return -1;
    } else {
        if (hibrit_decode(secim, k, g, y, cikis) != 0) return -1;
    }

    /* 5) ölçüm */
    if (kurtarma_olc(gizli_yol, cikis, &s->ber, &s->kpsnr, &s->farkli) != 0) return -1;
    s->sha_esit = sha_esit(gizli_yol, cikis);
    s->gecerli = 1;
    return 0;
}

static int karsilastir_double(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static double medyan(double* d, int m) {
    qsort(d, m, sizeof(double), karsilastir_double);
    return (m % 2) ? d[m / 2] : (isinf(d[m / 2 - 1]) || isinf(d[m / 2]) ? d[m / 2] : 0.5 * (d[m / 2 - 1] + d[m / 2]));
}
static void psnr_yaz(char* b, double p) { if (isinf(p)) sprintf(b, "sonsuz"); else sprintf(b, "%.2f", p); }

/* özet hem ekrana (stderr) hem dosyaya */
static FILE* ozet_dosya;
static void yaz(const char* bicim, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void yaz(const char* bicim, ...) {
    va_list a; va_start(a, bicim); vfprintf(stderr, bicim, a); va_end(a);
    if (ozet_dosya) { va_start(a, bicim); vfprintf(ozet_dosya, bicim, a); va_end(a); }
}

int main(int argc, char** argv) {
    int T = (argc > 1) ? atoi(argv[1]) : 10;
    if (T < 1 || T > GIZLI_SAYISI) { fprintf(stderr, "tekrar sayisi 1..%d olmali\n", GIZLI_SAYISI); return 1; }

    tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";

    FILE* csv = fopen("sonuclar/pilot.csv", "w");
    FILE* tas = fopen("sonuclar/pilot_tasiyici.csv", "w");
    ozet_dosya = fopen("sonuclar/pilot_ozet.txt", "w");
    if (!csv || !tas || !ozet_dosya) { fprintf(stderr, "sonuclar/ klasoru yok: mkdir -p sonuclar\n"); return 1; }
    fprintf(csv, "tohum,yontem,boyut,k,n,sigma,ilk_tasiyici,secilen_paylar,tasiyici_sayisi,gurultu_degisen_piksel,farkli_bayt,ber,kurtarilan_psnr,sha256_esit\n");
    fprintf(tas, "tohum,yontem,boyut,k,n,rol,tasiyici_no,doluluk,psnr,beklenen_psnr,degisen_piksel\n");

    /* sonuclar[t][b][e][s][yontem] */
    static Sonuc R[GIZLI_SAYISI][3][2][S_SAYISI][2];
    int toplam_kosu = T * 3 * 2 * S_SAYISI * 2, yapilan = 0;

    for (int t = 1; t <= T; t++)
        for (int b = 0; b < 3; b++)
            for (int e = 0; e < 2; e++)
                for (int si = 0; si < S_SAYISI; si++)
                    for (int m = 0; m < 2; m++) {
                        int k = ESIKLER[e][0], n = ESIKLER[e][1], ilk, secim[8];
                        Sonuc* s = &R[t - 1][b][e][si][m];
                        int r = kos(m, t, BOYUTLAR[b], k, n, SIGMALAR[si], si == 0 ? tas : NULL, s, &ilk, secim);
                        yapilan++;
                        if (r != 0) { fprintf(stderr, "KOSU BASARISIZ: tohum %d %s %d (%d,%d) sigma %.2f\n",
                                              t, YONTEM_ADI[m], BOYUTLAR[b], k, n, SIGMALAR[si]); return 1; }
                        char secim_s[40] = "";
                        for (int j = 0; j < k; j++) { char x[8]; sprintf(x, j ? "-%d" : "%d", secim[j]); strcat(secim_s, x); }
                        char kp[20]; if (isinf(s->kpsnr)) strcpy(kp, "inf"); else sprintf(kp, "%.4f", s->kpsnr);
                        fprintf(csv, "%d,%s,%d,%d,%d,%.2f,%d,%s,%d,%ld,%ld,%.8f,%s,%d\n", t, YONTEM_ADI[m], BOYUTLAR[b],
                                k, n, SIGMALAR[si], ilk, secim_s, s->tasiyici, s->gurultu_degisen, s->farkli, s->ber, kp, s->sha_esit);
                        fflush(csv);
                        if (yapilan % 24 == 0 || yapilan == toplam_kosu)
                            fprintf(stderr, "\r%d / %d kosu", yapilan, toplam_kosu);
                    }
    fprintf(stderr, "\n\n");
    fclose(csv); fclose(tas);

    /* ----- özet 1: gömme (sigma = 0) ----- */
    yaz("PILOT OZETI (%d tekrar, BOSSbase havuzu %d tasiyici)\n\n", T, HAVUZ);
    yaz("1) GOMME (sigma = 0): tasiyici sayisi, toplam degisen piksel, tam dolu tasiyicilarin PSNR'i (analitik 51.14 dB)\n");
    yaz("%-8s %-6s | %-34s | %-34s\n", "boyut", "(k,n)", "DOGRUDAN", "HIBRIT");
    for (int b = 0; b < 3; b++)
        for (int e = 0; e < 2; e++) {
            char h[2][60];
            for (int m = 0; m < 2; m++) {
                double deg = 0, pt = 0; int pa = 0;
                for (int t = 0; t < T; t++) { Sonuc* s = &R[t][b][e][0][m]; deg += s->gomme_degisen; pt += s->dolu_psnr_toplam; pa += s->dolu_adet; }
                char p[20]; if (pa) sprintf(p, "%.2f dB", pt / pa); else strcpy(p, "(dolu yok)");
                sprintf(h[m], "%2d tas., %8.0f piksel, %s", R[0][b][e][0][m].tasiyici, deg / T, p);
            }
            yaz("%3dx%-4d (%d,%d)  | %-34s | %-34s\n", BOYUTLAR[b], BOYUTLAR[b], ESIKLER[e][0], ESIKLER[e][1], h[0], h[1]);
        }

    /* ----- özet 2: kurtarılabilirlik ----- */
    yaz("\n2) KURTARILABILIRLIK: medyan BER, medyan kurtarilan PSNR, SHA-256 eslesme orani; hibritte cokme orani (BER > %%40)\n");
    for (int b = 0; b < 3; b++)
        for (int e = 0; e < 2; e++) {
            yaz("\n%dx%d, (%d,%d)\n", BOYUTLAR[b], BOYUTLAR[b], ESIKLER[e][0], ESIKLER[e][1]);
            yaz("  sigma | DOGRUDAN  BER       PSNR    SHA   | HIBRIT    BER       PSNR    SHA   cokme\n");
            for (int si = 0; si < S_SAYISI; si++) {
                double ber[2][GIZLI_SAYISI], ps[2][GIZLI_SAYISI]; int sha[2] = {0, 0}, cok = 0;
                for (int m = 0; m < 2; m++)
                    for (int t = 0; t < T; t++) {
                        Sonuc* s = &R[t][b][e][si][m];
                        ber[m][t] = s->ber; ps[m][t] = s->kpsnr; sha[m] += (s->sha_esit == 1);
                        if (m == 1 && s->ber > 0.40) cok++;
                    }
                char p0[20], p1[20];
                psnr_yaz(p0, medyan(ps[0], T)); psnr_yaz(p1, medyan(ps[1], T));
                double b0 = medyan(ber[0], T), b1 = medyan(ber[1], T);
                yaz("  %.2f  |        %7.3f%% %8s  %2d/%-2d |        %7.3f%% %8s  %2d/%-2d %2d/%-2d\n",
                    SIGMALAR[si], 100 * b0, p0, sha[0], T, 100 * b1, p1, sha[1], T, cok, T);
            }
        }
    yaz("\nham veriler: sonuclar/pilot.csv (%d satir), sonuclar/pilot_tasiyici.csv\n", toplam_kosu);
    fclose(ozet_dosya);
    return 0;
}
