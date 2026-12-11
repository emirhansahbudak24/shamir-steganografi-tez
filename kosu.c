#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aes.h"
#include "hibrit.h"
#include "stego.h"
#include "gurultu.h"
#include "psnr.h"
#include "deney.h"
#include "bellek.h"
#include "kosu.h"

// şu anki zaman, milisaniye (CLOCK_MONOTONIC: sistem saati değişse de geri gitmez)
static double simdi_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

int kosu_yap(int yontem, int tohum, const unsigned char* gizli, long bayt, int esik_degeri, int pay_sayisi,
             double sigma, unsigned char** havuz, KosuSonucu* s) {
    int k = esik_degeri, n = pay_sayisi;
    memset(s, 0, sizeof *s);

    // 1) taşıyıcı başlangıcı ve pay seçimi: yalnızca tohuma bağlı, iki yöntemde AYNI
    srand(tohum);
    s->ilk_tasiyici = 1 + rand() % (HAVUZ_ADEDI - EN_COK_TASIYICI + 1);
    if (pay_sec(n, k, s->secim) != 0) return -1;
    int ilk = s->ilk_tasiyici;

    // 2) taşıyıcı düzeni: kaç taşıyıcı, her birine kaç bayt
    long veri_bayt = (yontem == YONTEM_DOGRUDAN) ? bayt : NONCE_BOYUTU + bayt;   // pay ya da paket
    int adet = gereken_tasiyici(veri_bayt);                                       // bir pay / paket için
    s->tasiyici_sayisi = (yontem == YONTEM_DOGRUDAN) ? n * adet : adet + n;
    if (s->tasiyici_sayisi > EN_COK_TASIYICI) return -1;

    for (int c = 0; c < s->tasiyici_sayisi; c++) {
        s->tas_no[c] = ilk + c;
        if (yontem == YONTEM_DOGRUDAN) {
            int j = c % adet;                                      // payın kaçıncı parçası
            s->tas_rol[c] = ROL_PAY;
            s->tas_bayt[c] = veri_bayt - (long)j * TASIYICI_KAPASITE;
        } else if (c < adet) {
            s->tas_rol[c] = ROL_PAKET;
            s->tas_bayt[c] = veri_bayt - (long)c * TASIYICI_KAPASITE;
        } else {
            s->tas_rol[c] = ROL_ANAHTAR;
            s->tas_bayt[c] = ANAHTAR_PAY_BOYUTU;
        }
        if (s->tas_bayt[c] > TASIYICI_KAPASITE) s->tas_bayt[c] = TASIYICI_KAPASITE;
    }

    // bellek
    unsigned char* stego = malloc((long)s->tasiyici_sayisi * TASIYICI_BAYT);
    unsigned char* veri  = malloc((yontem == YONTEM_DOGRUDAN) ? (long)n * bayt : veri_bayt);  // paylar ya da paket
    unsigned char* geri_veri = malloc((yontem == YONTEM_DOGRUDAN) ? (long)k * bayt : veri_bayt);
    unsigned char* geri  = malloc(bayt);
    unsigned char anahtar_paylari[255 * ANAHTAR_PAY_BOYUTU], secili_anahtar[8 * ANAHTAR_PAY_BOYUTU];
    int sonuc = -1;
    if (!stego || !veri || !geri_veri || !geri) goto bitir;

    // 3) gömme: aynı tohum (süre ölçümü burada başlar)
    srand(tohum);
    double t0 = simdi_ms();
    if (yontem == YONTEM_DOGRUDAN) {
        if (dogrudan_paylastir(gizli, bayt, k, n, veri) != 0) goto bitir;
        for (int i = 0; i < n; i++)
            if (bellek_gom(veri + (long)i * bayt, bayt, havuz, ilk + i * adet,
                           stego + (long)i * adet * TASIYICI_BAYT) < 0) goto bitir;
    } else {
        if (hibrit_paketle(gizli, bayt, k, n, veri, anahtar_paylari) != 0) goto bitir;
        if (bellek_gom(veri, veri_bayt, havuz, ilk, stego) < 0) goto bitir;
        for (int i = 0; i < n; i++)
            if (bellek_gom(anahtar_paylari + i * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU, havuz, ilk + adet + i,
                           stego + (long)(adet + i) * TASIYICI_BAYT) < 0) goto bitir;
    }
    s->gomme_ms = simdi_ms() - t0;

    // 4) gömme maliyeti: her stego taşıyıcı, havuzdaki orijinaliyle (gürültüden önce)
    for (int c = 0; c < s->tasiyici_sayisi; c++) {
        unsigned char* st = stego + (long)c * TASIYICI_BAYT;
        unsigned char* ts = havuz[s->tas_no[c]];
        long d = 0;
        for (long p = 0; p < TASIYICI_BAYT; p++) if (st[p] != ts[p]) d++;
        s->tas_degisen[c] = d;
        s->tas_psnr[c] = psnr_hesapla(ts, st, TASIYICI_BAYT);
        s->tas_mse[c]  = mse(ts, st, TASIYICI_BAYT);
    }

    // 5) gürültü: bütün stego taşıyıcılar dosya sırasıyla (doğrudan: pay 1 parça 1..; hibrit: paket, sonra anahtar payları)
    srand(tohum + GURULTU_TOHUM_FARKI);
    s->gurultu_degisen = gurultu_ekle(stego, (long)s->tasiyici_sayisi * TASIYICI_BAYT, sigma);

    // 6) kurtarma: seçilen k pay (süre ölçümü)
    double t1 = simdi_ms();
    if (yontem == YONTEM_DOGRUDAN) {
        for (int j = 0; j < k; j++)
            bellek_cikar(stego + (long)(s->secim[j] - 1) * adet * TASIYICI_BAYT, bayt, geri_veri + (long)j * bayt);
        if (dogrudan_birlestir(geri_veri, s->secim, k, bayt, geri) != 0) goto bitir;
    } else {
        bellek_cikar(stego, veri_bayt, geri_veri);
        for (int j = 0; j < k; j++)
            bellek_cikar(stego + (long)(adet + s->secim[j] - 1) * TASIYICI_BAYT, ANAHTAR_PAY_BOYUTU,
                         secili_anahtar + j * ANAHTAR_PAY_BOYUTU);
        if (hibrit_coz(geri_veri, bayt, secili_anahtar, s->secim, k, geri) != 0) goto bitir;
    }
    s->cikarma_ms = simdi_ms() - t1;

    // 7) ölçüm
    s->farkli_bayt = 0;
    for (long b = 0; b < bayt; b++) if (gizli[b] != geri[b]) s->farkli_bayt++;
    s->ber = ber_hesapla(gizli, geri, bayt);
    s->kurtarilan_psnr = psnr_hesapla((unsigned char*)gizli, geri, bayt);
    unsigned char o1[OZET_BOYUTU], o2[OZET_BOYUTU];
    sha256_hesapla(gizli, bayt, o1);
    sha256_hesapla(geri, bayt, o2);
    s->sha_esit = memcmp(o1, o2, OZET_BOYUTU) == 0;
    sonuc = 0;

bitir:
    free(stego); free(veri); free(geri_veri); free(geri);
    return sonuc;
}