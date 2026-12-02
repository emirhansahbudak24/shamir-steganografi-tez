#include <stdio.h>
#include <stdlib.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "psnr.h"
#include <math.h>

// orijinal resim ile sss_decode sonucu resmi karşılaştırıp PSNR değerini hesaplar
int psnr() {
    // 1 ile biten değişkenler orijinal resmin, 2 ile bitenler stego_resim'in bilgileri
    int genislik1, yukseklik1, kanal1;
    int genislik2, yukseklik2, kanal2;
    double psnr_degeri;

    // orijinal resim yüklenir
    unsigned char* orijinal_resim = stbi_load("input_resim/mona_lisa.jpg", &genislik1, &yukseklik1, &kanal1, 0);

    // karşılaştırılacak resim (sss_decode çıktısı) yüklenir
    unsigned char* stego_resim = stbi_load("output_resim/sss_decode_image.png", &genislik2, &yukseklik2, &kanal2, 0);

    // resimlerden biri yüklenemediyse çıkılır
    if(!orijinal_resim || !stego_resim) {
        printf("resimler yüklenmedi\n");
        return 1;
    }

    // genişlik, yükseklik veya kanal sayısı farklıysa karşılaştırma yapılamaz
    if(genislik1 != genislik2 || yukseklik1 != yukseklik2 || kanal1 != kanal2) {
        printf("resimler aynı boyutta değil\n");
        return 1;
    }

    long int toplam_byte = genislik1 * yukseklik1 * kanal1;  // resimdeki toplam bayt sayısı

    psnr_degeri = 10 * log10((255.0 * 255.0) / mse(orijinal_resim, stego_resim, toplam_byte));   // PSNR = 10 * log10(255^2 / MSE)

    printf("PSNR = %f\n", psnr_degeri);

    return 0;
}

// iki resim arasındaki ortalama kare hatasını (MSE) hesaplar
double mse(unsigned char* orijinal_resim, unsigned char* stego_resim, long int toplam_byte) {
    long int i;
    double sonuc, fark, toplam = 0.0;

    // her baytın farkının karesi toplama eklenir
    for(i = 0; i < toplam_byte; i++) {
        fark = (double)orijinal_resim[i] - (double)stego_resim[i];
        toplam += fark * fark;
    }

    sonuc = toplam / toplam_byte;   // toplam, bayt sayısına bölünerek ortalama alınır
    return sonuc;
}


