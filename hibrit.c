#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include "stb_image.h"
#include "stb_image_write.h"
#include "sss.h"
#include "stego.h"
#include "psnr.h" 
#include "aes.h"
#include "hibrit.h"

void anahtar_paylastir(const unsigned char* anahtar, int esik_degeri, int pay_sayisi, unsigned char* anahtar_paylari) {

    for (int i = 0; i < pay_sayisi; i++) {
        anahtar_paylari[i * ANAHTAR_PAY_BOYUTU] = (unsigned char)(i + 1);
    }

    for (int byte = 0; byte < ANAHTAR_BOYUTU; byte++) {
        int* polinom = sss_polinom_uretme(anahtar[byte], esik_degeri);
        
        for (int pay = 1; pay <= pay_sayisi; pay++) {
            anahtar_paylari[(pay - 1) * ANAHTAR_PAY_BOYUTU + 1 + byte] = (unsigned char)sss_polinom(polinom, esik_degeri, pay); 
        }
        free(polinom);
    }
}

int anahtar_birlestir(unsigned char** secilen_paylar, int esik_degeri, unsigned char* anahtar) {
    int xler[255], yler[255];

    for (int i = 0; i < esik_degeri; i++) {
        xler[i] = secilen_paylar[i][0];
        for (int j = 0; j < i; j++) {
            if (xler[j] == xler[i]) return -1;
        }
    }

    for (int byte = 0; byte < ANAHTAR_BOYUTU; byte++) {
        for (int i = 0; i < esik_degeri; i++) {
            yler[i] = secilen_paylar[i][1 + byte];
        }
        anahtar[byte] = (unsigned char)lagrange_interpolasyon(xler, yler, esik_degeri);
    }
    
    return 0;
}

int hibrit_veri_gom(const unsigned char* gizli_veri, long gizli_veri_byte, int ilk_tasiyici_no, const char* dosya_on_eki) {
    int genislik, yukseklik, kanal;

    long long int kalan = gizli_veri_byte;

    long long int konum = 0;

    int tasiyici_adedi = 0;

    while (kalan > 0) {
        char tasiyici_yol[100];
        sprintf(tasiyici_yol, tasiyici_bicimi, ilk_tasiyici_no + tasiyici_adedi);  

        unsigned char* tasiyici_gorsel = stbi_load(tasiyici_yol, &genislik, &yukseklik, &kanal, 1);

        if (!tasiyici_gorsel) {
            printf("taşıyıcı görsel yüklenmedi: %s\n", tasiyici_yol);
            return -1;
        }

        long long int tasiyici_gorsel_byte = (long long int)genislik * yukseklik;

        long long int kapasite = tasiyici_gorsel_byte / 8;

        long long int parca = (kalan < kapasite) ? kalan : kapasite;

        unsigned char* orijinal_tasiyici = malloc(tasiyici_gorsel_byte);

        if (!orijinal_tasiyici) {
            printf("bellek ayrılmadı\n");
            stbi_image_free(tasiyici_gorsel);
            return -1;
        }

        memcpy(orijinal_tasiyici, tasiyici_gorsel, tasiyici_gorsel_byte);

        long long int degisen = stego_gomme(tasiyici_gorsel, tasiyici_gorsel_byte, &gizli_veri[konum], parca);

        double doluluk = (8.0 * parca) / tasiyici_gorsel_byte;

        double olculen = psnr_hesapla(orijinal_tasiyici, tasiyici_gorsel, tasiyici_gorsel_byte);

        double beklenen = beklenen_psnr(doluluk);

        free(orijinal_tasiyici);

        char stego_yol[150];
        sprintf(stego_yol, "ara_resim/%s_%d.png", dosya_on_eki, tasiyici_adedi + 1);
        if (!stbi_write_png(stego_yol, genislik, yukseklik, 1, tasiyici_gorsel, genislik)) {
            printf("kaydedilemedi: %s\n", stego_yol);
            stbi_image_free(tasiyici_gorsel);
            return -1;
        }

        printf("%s, parça %d: %lld bayt -> %s (değişen piksel: %lld, doluluk %.3f, PSNR %.2f dB / beklenen %.2f dB)\n",
               dosya_on_eki, tasiyici_adedi + 1, parca, tasiyici_yol, degisen, doluluk, olculen, beklenen);

        stbi_image_free(tasiyici_gorsel);

        konum += parca;
        kalan -= parca;
        tasiyici_adedi++;
    }
    return tasiyici_adedi;
}

// Hibrit gömme: gizli görseli şifreler, paketi ve anahtar paylarını taşıyıcılara gömer.
// Dönüş: toplam kullanılan taşıyıcı sayısı (hata olursa -1)
int hibrit_encode(const char* gizli_yol, int esik_degeri, int pay_sayisi, int ilk_tasiyici_no, 
                    int* gizli_genislik, int* gizli_yukseklik, int* sifreli_tasiyici_adedi) {
    
    int genislik, yukseklik, kanal;

    // 1) gizli görsel gri yüklenir
    unsigned char* gizli = stbi_load(gizli_yol, &genislik, &yukseklik, &kanal, 1);

    if (!gizli) {
        printf("gizli görsel yüklenmedi: %s\n", gizli_yol);
        return -1;
    }

    *gizli_genislik = genislik;
    *gizli_yukseklik = yukseklik;

    long long int gizli_byte = (long)genislik * yukseklik;

    // 2) anahtar ve nonce üretilir (srand çağıran kodda)
    unsigned char anahtar[ANAHTAR_BOYUTU], nonce[NONCE_BOYUTU];
    anahtar_nonce_uret(anahtar, nonce);

    // 3) paket = [nonce | şifreli görsel]
    long paket_byte = NONCE_BOYUTU + gizli_byte;
    unsigned char* paket = malloc(paket_byte);
    unsigned char* anahtar_paylari = malloc((size_t)pay_sayisi * ANAHTAR_PAY_BOYUTU);

    if (!paket || !anahtar_paylari) {
        printf("bellek ayrılmadı\n");
        free(paket);
        free(anahtar_paylari);
        stbi_image_free(gizli);
        return -1;
    }
    
    memcpy(paket, nonce, NONCE_BOYUTU);
    if (aes_ctr(anahtar, nonce, gizli, gizli_byte, paket + NONCE_BOYUTU) != 0) {
        printf("şifreleme başarısız\n");
        free(paket); free(anahtar_paylari); stbi_image_free(gizli);
        return -1;
    }

    // 4) anahtar n paya bölünür
    anahtar_paylastir(anahtar, esik_degeri, pay_sayisi, anahtar_paylari);

    // 5) paket taşıyıcılara gömülür
    int adet = hibrit_veri_gom(paket, paket_byte, ilk_tasiyici_no, "hibrit_sifreli");
    if (adet < 0) {
        free(paket);
        free(anahtar_paylari);
        stbi_image_free(gizli);
        return -1;
    }

    *sifreli_tasiyici_adedi = adet;
    int sonraki_tasiyici = ilk_tasiyici_no + adet;

    // 6) her anahtar payı ayrı bir taşıyıcıya gömülür
    for (int i = 0; i < pay_sayisi; i++) {
        char on_ek[64];
        sprintf(on_ek, "hibrit_anahtar_pay%d", i + 1);
        int kullanilan = hibrit_veri_gom(&anahtar_paylari[i * ANAHTAR_PAY_BOYUTU], ANAHTAR_PAY_BOYUTU, sonraki_tasiyici, on_ek);

        if (kullanilan < 0) {
            free(paket);
            free(anahtar_paylari);
            stbi_image_free(gizli);
            return -1;
        }
        sonraki_tasiyici += kullanilan;
    }

    // 7) sonuç ve temizlik
    int toplam = sonraki_tasiyici - ilk_tasiyici_no;
    printf("hibrit: şifreli paket %d taşıyıcı + %d anahtar payı = toplam %d taşıyıcı\n", adet, pay_sayisi, toplam);

    free(paket);
    free(anahtar_paylari);
    stbi_image_free(gizli);

    return toplam;
}

// ara_resim/<on_ek>_1.png, _2.png ... dosyalarından gizli_veri_byte kadar bayt okur.
// Dönüş: okunan dosya sayısı, hata olursa -1
int hibrit_veri_cikar(unsigned char* gizli_veri, long gizli_veri_byte, const char* dosya_on_eki) {
    int genislik, yukseklik, kanal;

    long long int kalan = gizli_veri_byte;   // daha kaç bayt okunacak

    long long int konum = 0;   // gizli_veri dizisinde nereye yazacağız

    int parca_no = 1;    // dosya numarası 1'den başlar

    while (kalan > 0) {
        char stego_yol[100];
        sprintf(stego_yol, "ara_resim/%s_%d.png", dosya_on_eki, parca_no);

        unsigned char* stego_gorsel = stbi_load(stego_yol, &genislik, &yukseklik, &kanal, 1);

        if (!stego_gorsel) {
            printf("stego görsel yüklenmedi: %s\n", stego_yol);
            return -1;
        }

        long long int stego_gorsel_byte = (long long int)genislik * yukseklik;

        long long int kapasite = stego_gorsel_byte / 8;    // 1 bit LSB: 8 piksel = 1 bayt

        long long int parca = (kalan < kapasite) ? kalan : kapasite;   // gömmedeki hesabın aynısı

        stego_cikarma(stego_gorsel, stego_gorsel_byte, &gizli_veri[konum], parca);
        stbi_image_free(stego_gorsel);

        konum += parca;
        kalan -= parca;
        parca_no++;
    }
    return parca_no - 1;   // döngü bittiğinde parca_no bir fazla olur
}

// Seçilen k anahtar payından anahtarı bulur, paketi okur, çözer ve cikis_yol'a kaydeder.
// Dönüş: 0 başarılı, -1 hata
int hibrit_decode(const int* secilen_pay_nolari, int esik_degeri, int gizli_genislik, int gizli_yukseklik, const char* cikis_yol) {

    // 0) güvenlik: tablolar 255 satırlık
    if (esik_degeri < 1 || esik_degeri > 255) return -1;

    // 1) seçilen k anahtar payı okunur (her biri 33 bayt, tek görselde)
    unsigned char paylar[255][ANAHTAR_PAY_BOYUTU];   // her satır bir pay: [x | 32 bayt y]
    unsigned char* secilen_paylar[255];          // her satırın adresi (anahtar_birlestir bunu ister)

    for (int j = 0; j < esik_degeri; j++) {
        char on_ek[64];
        sprintf(on_ek, "hibrit_anahtar_pay%d", secilen_pay_nolari[j]);

        if (hibrit_veri_cikar(paylar[j], ANAHTAR_PAY_BOYUTU, on_ek) < 0) return -1;

        // pay numarası kontrolü: uyuşmazsa sadece uyarı (Aşama 3'te gürültü bu baytı bozabilir
        if (paylar[j][0] != secilen_pay_nolari[j]) {
            printf("uyarı: %s içindeki pay numarası %d\n", on_ek, paylar[j][0]);
            paylar[j][0] = (unsigned char)secilen_pay_nolari[j];   // x, payın bilinen numarasıdır
        }

        secilen_paylar[j] = paylar[j];
    }

    // 2) anahtar Lagrange ile geri bulunur (2.3'te yazdığın fonksiyon)
    unsigned char anahtar[ANAHTAR_BOYUTU];
    if (anahtar_birlestir(secilen_paylar, esik_degeri, anahtar) != 0) {
        printf("aynı pay iki kez seçildi\n");
        return -1;
    }

    // 3) şifreli paket okunur: [nonce (16) | şifreli görsel]
    long long int gizli_byte = (long long int)gizli_genislik * gizli_yukseklik;
    long long int paket_byte = NONCE_BOYUTU + gizli_byte;

    unsigned char* paket = malloc(paket_byte);
    unsigned char* gizli = malloc(gizli_byte);

    if (!paket || !gizli) {
        printf("bellek ayrılmadı\n");
        free(paket);
        free(gizli);
        return -1;
    }

    if (hibrit_veri_cikar(paket, paket_byte, "hibrit_sifreli") < 0) {
        free(paket);
        free(gizli);
        return -1;
    }

    // 4) çözme: paket = nonce'un başı, paket + 16 = şifreli görselin başı
    if (aes_ctr(anahtar, paket, paket + NONCE_BOYUTU, gizli_byte, gizli) != 0) {
        printf("şifre çözme başarısız\n");
        free(paket);
        free(gizli);
        return -1;
    }

    // 5) kurtarılan görsel kaydedilir ve bellek bırakılır
    if (!stbi_write_png(cikis_yol, gizli_genislik, gizli_yukseklik, 1, gizli, gizli_genislik)) {
        printf("kaydedilemedi: %s\n", cikis_yol);
        free(paket);
        free(gizli);
        return -1;
    }

    printf("hibrit: %d anahtar payı ile kurtarıldı -> %s\n", esik_degeri, cikis_yol);

    free(paket);
    free(gizli);
    
    return 0;
}


