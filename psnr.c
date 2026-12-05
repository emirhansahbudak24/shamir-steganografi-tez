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


