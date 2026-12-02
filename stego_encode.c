#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "stego.h"
#include <string.h>

// küçük resmi (payı) büyük resmin (kapak) baytlarının en düşük 2 bitlerine gömer
// ve ara_resim/ klasörüne PNG olarak kaydeder.
// 1 ile biten değişkenler küçük resmin, 2 ile bitenler büyük resmin bilgileridir
int stego_encode(const char* kucuk_resim_yol, const char* buyuk_resim_yol, int indeks) {
    int genislik1, yukseklik1, kanal1;
    int genislik2, yukseklik2, kanal2;

    int buyuk_resim_indeks = 0;  // büyük resimde şu an yazılan bayt konumu

    // gömülecek küçük resim (pay) yüklenir
    unsigned char* kucuk_resim = stbi_load(kucuk_resim_yol, &genislik1, &yukseklik1, &kanal1, 0); 

    // kapak olarak kullanılacak büyük resim yüklenir
    unsigned char* buyuk_resim = stbi_load(buyuk_resim_yol, &genislik2, &yukseklik2, &kanal2, 0); 

    // gömme sırasında değer kaydırıldığı için genişlik ve yüksekliğin kopyaları kullanılır
    int kopya_genislik = genislik1;
    int kopya_yukseklik = yukseklik1;

    // resimlerden biri yüklenemediyse çıkılır
    if(!kucuk_resim || !buyuk_resim) {
        printf("resimler yüklenmedi\n");
        return 1;
    }

    // iki resim de 3 kanallı (RGB) olmalı
    if(kanal1 != 3 || kanal2 != 3) {
        printf("resimler RBG ye uymuyor\n");
        stbi_image_free(kucuk_resim);
        stbi_image_free(buyuk_resim);
        return 1;
    }

    // küçük resmin toplam bayt sayısı
    long int kucuk_resim_toplam_byte = genislik1 * yukseklik1 * kanal1;

    // kapasite kontrolü: 12 bayt boyut bilgisi + küçük resmin her baytı için 4 bayt gerekir
    if(12 + kucuk_resim_toplam_byte * 4 > genislik2 * yukseklik2 * kanal2) {
        printf("saklanacak resim büyük olamaz\n");
        return 1;
    }

    // genişlik, büyük resmin ilk 6 baytının en düşük 2 bitlerine yazılır (6 x 2 = 12 bit)
    for(int k = 0; k < 6; k++) {
        stego_genislik_gomme(&buyuk_resim[buyuk_resim_indeks], &kopya_genislik);
        buyuk_resim_indeks++;
    }

    // yükseklik de sonraki 6 bayta aynı şekilde yazılır
    for(int k = 0; k < 6; k++) {
        stego_yukseklik_gomme(&buyuk_resim[buyuk_resim_indeks], &kopya_yukseklik);
        buyuk_resim_indeks++;
    }

    // küçük resmin her baytı, büyük resmin 4 baytına 2'şer bit olarak gömülür
    for(int i = 0; i < kucuk_resim_toplam_byte; i++) {
        for(int k = 1; k <= 4; k++) {
            stego_resim_gomme(&buyuk_resim[buyuk_resim_indeks], &kucuk_resim[i]);
            buyuk_resim_indeks++;
        }
    }

    // stego resim ara_resim/sifrelenmis_gorsel<indeks>.png olarak kaydedilir
    char sonuc_yol[100];
    sprintf(sonuc_yol, "ara_resim/sifrelenmis_gorsel%d.png", indeks);
    stbi_write_png(sonuc_yol, genislik2, yukseklik2, kanal2, buyuk_resim, genislik2 * kanal2);

    // ayrılan bellekler serbest bırakılır
    stbi_image_free(kucuk_resim);
    stbi_image_free(buyuk_resim);

    return 0;
}

// küçük resim baytının en düşük 2 bitini büyük resim baytının en düşük 2 bitine yazar
void stego_resim_gomme(unsigned char* buyuk_resim, unsigned char* kucuk_resim) {
    int iki_bit = *kucuk_resim & 3;
    *buyuk_resim = *buyuk_resim & 252;
    *buyuk_resim = *buyuk_resim | iki_bit;
    *kucuk_resim >>= 2;
}

// genişliğin en düşük 2 bitini büyük resim baytının en düşük 2 bitine yazar
void stego_genislik_gomme(unsigned char* buyuk_resim, int* genislik_and) {
    int iki_bit = *genislik_and & 3;
    *buyuk_resim = *buyuk_resim & 4092;  // büyük resim baytının en düşük 2 biti temizlenir
    *buyuk_resim = *buyuk_resim | iki_bit;
    *genislik_and >>= 2; // sıradaki 2 bit için küçük resim baytı 2 bit sağa kaydırılır
}

// yüksekliğin en düşük 2 bitini büyük resim baytının en düşük 2 bitine yazar
void stego_yukseklik_gomme(unsigned char* buyuk_resim, int* yukseklik_and) {
    int iki_bit = *yukseklik_and & 3;
    *buyuk_resim = *buyuk_resim & 4092;
    *buyuk_resim = *buyuk_resim | iki_bit;
    *yukseklik_and >>= 2;
}





