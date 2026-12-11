#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stb_image.h"
#include "stego.h"
#include "sss.h"
#include "aes.h"
#include "hibrit.h"
#include "bellek.h"

int havuz_yukle(int adet, unsigned char** havuz) {
    havuz[0] = NULL;

    for (int i = 1; i <= adet; i++) {
        char yol[150];
        sprintf(yol, tasiyici_bicimi, i);

        int g, y, k;
        havuz[i] = stbi_load(yol, &g, &y, &k, 1);

        if (!havuz[i] || g != TASIYICI_KENAR || y != TASIYICI_KENAR) {
            printf("taşıyıcı yüklenmedi ya da 512x512 değil: %s\n", yol);
            if (havuz[i]) stbi_image_free(havuz[i]);
            havuz_birak(i - 1, havuz);
            return -1;
        }
    }
    return 0;
}

void havuz_birak(int adet, unsigned char** havuz) {
    for (int i = 1; i <= adet; i++) {
        stbi_image_free(havuz[i]);
        havuz[i] = NULL;
    }
}

int gereken_tasiyici(long bayt) {
    return (int)((bayt + TASIYICI_KAPASITE - 1) / TASIYICI_KAPASITE);
}

long bellek_gom(const unsigned char* veri, long bayt, unsigned char** havuz, int ilk_tasiyici, unsigned char* stego) {
    long kalan = bayt, konum = 0, degisen = 0;

    int j = 0;

    while (kalan > 0) {
        unsigned char* hedef = stego + (long)j * TASIYICI_BAYT;

        // 1) taşıyıcının kopyası (havuz bozulmasın)
        memcpy(hedef, havuz[ilk_tasiyici + j], TASIYICI_BAYT);

        // 2) bu taşıyıcıya düşen parça
        long parca = (kalan < TASIYICI_KAPASITE) ? kalan : TASIYICI_KAPASITE;

        // 3) göm ve değişen pikselleri say
        long d = stego_gomme(hedef, TASIYICI_BAYT, &veri[konum], parca);
        if (d < 0) return -1;
        degisen += d;

        konum += parca;
        kalan -= parca;
        j++;
    }
    return degisen;
}

void bellek_cikar(const unsigned char* stego, long bayt, unsigned char* veri) {
    long kalan = bayt, konum = 0;

    int j = 0;

    while (kalan > 0) {
        long parca = (kalan < TASIYICI_KAPASITE) ? kalan : TASIYICI_KAPASITE;

        stego_cikarma((unsigned char*)(stego + (long)j * TASIYICI_BAYT), TASIYICI_BAYT, &veri[konum], parca);

        konum += parca;
        kalan -= parca;
        j++;
    }
}

int dogrudan_paylastir(const unsigned char* gizli, long bayt, int esik_degeri, int pay_sayisi, unsigned char* paylar) {
    if (esik_degeri < 1 || esik_degeri > pay_sayisi || pay_sayisi > 255) return -1;

    for (long b = 0; b < bayt; b++) {
        // 1) bu bayt için rastgele polinom: f(0) = gizli bayt, diğer k-1 katsayı rand()
        int* polinom = sss_polinom_uretme(gizli[b], esik_degeri);

        // 2) polinom her pay için x = 1..n noktasında hesaplanır
        for (int j = 0; j < pay_sayisi; j++) {
            paylar[(long)j * bayt + b] = (unsigned char)sss_polinom(polinom, esik_degeri, j + 1);
        }
        free(polinom);
    }
    return 0;
}

int dogrudan_birlestir(const unsigned char* secili_paylar, const int* secim, int esik_degeri, long bayt, unsigned char* gizli) {
    // 1) Lagrange katsayıları bir kez (5.1); aynı pay iki kez ise -1
    int katsayilar[255];
    if (lagrange_katsayilari(secim, esik_degeri, katsayilar) != 0) return -1;

    // 2) her bayt: k paydaki değerler katsayılarla birleştirilir
    int yler[255];
    for (long b = 0; b < bayt; b++) {
        for (int j = 0; j < esik_degeri; j++) {
            yler[j] = secili_paylar[(long)j * bayt + b]; 
        }
        gizli[b] = (unsigned char)lagrange_birlestir(yler, katsayilar, esik_degeri);
    }
    return 0;
}

int hibrit_paketle(const unsigned char* gizli, long bayt, int esik_degeri, int pay_sayisi,
                unsigned char* paket, unsigned char* anahtar_paylari) {
    
    if (esik_degeri < 1 || esik_degeri > pay_sayisi || pay_sayisi > 255) return -1;

    // 1) anahtar ve nonce (48 kez rand(); srand çağıran kodda)
    unsigned char anahtar[ANAHTAR_BOYUTU], nonce[NONCE_BOYUTU];
    anahtar_nonce_uret(anahtar, nonce);

    // 2) paket = [nonce | şifreli görsel]
    memcpy(paket, nonce, NONCE_BOYUTU);
    if (aes_ctr(anahtar, nonce, gizli, bayt, paket + NONCE_BOYUTU) != 0) return -1;

    // 3) anahtar n paya (32 * (k-1) kez rand())
    anahtar_paylastir(anahtar, esik_degeri, pay_sayisi, anahtar_paylari);

    return 0;
}

int hibrit_coz(const unsigned char* paket, long bayt, const unsigned char* secili_anahtar_paylari,
                const int* secim, int esik_degeri, unsigned char* gizli) {
    
    if (esik_degeri < 1 || esik_degeri > 255) return -1;

    // 1) payları yerel kopyaya al, x baytını bilinen numarayla değiştir (x-düzeltmesi)
    unsigned char paylar[255][ANAHTAR_PAY_BOYUTU];
    unsigned char* secilen_paylar[255];

    for (int j = 0; j < esik_degeri; j++) {
        memcpy(paylar[j], secili_anahtar_paylari + (long)j * ANAHTAR_PAY_BOYUTU, ANAHTAR_PAY_BOYUTU);
        paylar[j][0] = (unsigned char)secim[j];
        secilen_paylar[j] = paylar[j];
    }

    // 2) anahtar Lagrange ile
    unsigned char anahtar[ANAHTAR_BOYUTU];
    if (anahtar_birlestir(secilen_paylar, esik_degeri, anahtar) != 0) return -1;

    // 3) çöz: nonce paketin ilk 16 baytı, şifreli görsel ondan sonra
    if (aes_ctr(anahtar, paket, paket + NONCE_BOYUTU, bayt, gizli) != 0) return -1;

    return 0;
}
