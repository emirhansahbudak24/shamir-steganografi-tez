#include <stdio.h>
#include <stdlib.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "psnr.h"
#include <math.h>

int psnr(const char* yol1, const char* yol2) {
    int genislik1, yukseklik1, kanal1;
    int genislik2, yukseklik2, kanal2;
    
    unsigned char* goruntu1 = stbi_load(yol1, &genislik1, &yukseklik1, &kanal1, 1);

    unsigned char* goruntu2 = stbi_load(yol2, &genislik2, &yukseklik2, &kanal2, 1);

    if (!goruntu1 || !goruntu2) {
        printf("görseller yüklenmedi\n");
        if (goruntu1) stbi_image_free(goruntu1);
        if (goruntu2) stbi_image_free(goruntu2);
        return 1;
    }

    if(genislik1 != genislik2 || yukseklik1 != yukseklik2) {
        printf("görseller aynı boyutta değil\n");
        stbi_image_free(goruntu1);
        stbi_image_free(goruntu2);
        return 1;
    }

    long int toplam_byte = (long int)genislik1 * yukseklik1; 

    double mse_degeri = mse(goruntu1, goruntu2, toplam_byte);

    double psnr_degeri = psnr_hesapla(goruntu1, goruntu2, toplam_byte);

    printf("MSE = %f\n", mse_degeri);

    if (isinf(psnr_degeri)) {
        printf("PSNR = sonsuz (görseller birebir aynı)\n");
    } else {
        printf("PSNR = %.2f dB\n", psnr_degeri);
    }

    stbi_image_free(goruntu1);
    stbi_image_free(goruntu2);

    return 0;
}

double psnr_hesapla(unsigned char* goruntu1, unsigned char* goruntu2, long int byte_sayi) {
    double mse_degeri = mse(goruntu1, goruntu2, byte_sayi);
    if (mse_degeri == 0) return INFINITY;
    return 10 * log10((255.0 * 255.0) / mse_degeri);
}

double beklenen_psnr(double doluluk_orani) {
    return 10 * log10((255.0 * 255.0) / (0.5 * doluluk_orani));
}

double mse(unsigned char* goruntu1, unsigned char* goruntu2, long int toplam_byte) {
    long int i;
    double sonuc, fark, toplam = 0.0;
    
    for(i = 0; i < toplam_byte; i++) {
        fark = (double)goruntu1[i] - (double)goruntu2[i];
        toplam += fark * fark;
    }

    sonuc = toplam / toplam_byte;   
    return sonuc;
}

double ber_hesapla(const unsigned char* orijinal, const unsigned char* gelen, long byte_sayisi) {
    if (byte_sayisi <= 0) return 0.0;    // sıfıra bölmeyi engeller

    long hatali_bit = 0;

    for (long i = 0; i < byte_sayisi; i++) {
        // 1) XOR: iki baytta farklı olan bitler 1 olur
        unsigned char fark = orijinal[i] ^ gelen[i];

        // 2) farktaki 1'leri say
        for (int j = 0; j < 8; j++) {
            if ((fark >> j) & 1) hatali_bit++;
        }
    }

    // 3) oran: hatalı bit / toplam bit
    return (double)hatali_bit / (8.0 * byte_sayisi);
}

int kurtarma_olc(const char* orijinal_yol, const char* kurtarilan_yol, double* ber, double* psnr_db, long* farkli_bayt) {
    int g1, y1, k1, g2, y2, k2;

    unsigned char* orijinal = stbi_load(orijinal_yol, &g1, &y1, &k1, 1);
    unsigned char* kurtarilan = stbi_load(kurtarilan_yol, &g2, &y2, &k2, 1);

    if (!orijinal || !kurtarilan || g1 != g2 || y1 != y2) {
        printf("karşılaştırılamadı: %s / %s\n", orijinal_yol, kurtarilan_yol);
        if (orijinal) stbi_image_free(orijinal);
        if (kurtarilan) stbi_image_free(kurtarilan);
        return -1;
    }

    long toplam_byte = (long)g1 * y1;

    *farkli_bayt = 0;
    for (long i = 0; i < toplam_byte; i++) {
        if (orijinal[i] != kurtarilan[i]) (*farkli_bayt)++;
    }

    *ber = ber_hesapla(orijinal, kurtarilan, toplam_byte);
    *psnr_db = psnr_hesapla(orijinal, kurtarilan, toplam_byte);

    stbi_image_free(orijinal);
    stbi_image_free(kurtarilan);

    return 0;
}


