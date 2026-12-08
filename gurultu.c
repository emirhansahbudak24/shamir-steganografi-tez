#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "gurultu.h"

#define PI 3.14159265358979323846

double gauss_uret(void) {

    // 1) iki bağımsız düzgün sayı: (0, 1] aralığında (u1 = 0 olursa log(0) tanımsız)
    double u1 = (rand() + 1.0) / (RAND_MAX + 1.0);
    double u2 = (rand() + 1.0) / (RAND_MAX + 1.0);

    // 2) yarıçap ve açı
    double yaricap = sqrt(-2.0 * log(u1));
    double aci = 2.0 * PI * u2;

    // 3) noktanın x koordinatı standart normal dağılır
    return yaricap * cos(aci);
}

long gurultu_ekle(unsigned char* gorsel, long gorsel_byte, double sigma) {

    if (sigma <= 0) {
        return 0;
    }

    long degisen = 0;

    for (long i = 0; i < gorsel_byte; i++) {
        // 1) gürültülü değer (ondalıklı)
        double yeni = gorsel[i] + sigma * gauss_uret();

        // 2) en yakın tam sayıya yuvarla
        yeni = floor(yeni + 0.5);

        // 3) 0..255 aralığına kırp
        if (yeni < 0) yeni = 0;
        if (yeni > 255) yeni = 255;

        // 4) değiştiyse say, yaz
        if ((unsigned char)yeni != gorsel[i]) degisen++;
        gorsel[i] = (unsigned char)yeni;
    }

    return degisen;
}

long gurultu_dosyaya_ekle(const char* yol, double sigma) {
    if (sigma <= 0) return 0;

    int genislik, yukseklik, kanal;

    // 1) görseli gri yükle
    unsigned char* gorsel = stbi_load(yol, &genislik, &yukseklik, &kanal, 1);
    if (!gorsel) {
        printf("görsel yüklenmedi: %s\n", yol);
        return -1;
    }

    long gorsel_byte = (long)genislik * yukseklik;

    // 2) gürültü ekle (bellekte)
    long degisen = gurultu_ekle(gorsel, gorsel_byte, sigma);

    // 3) aynı yola geri kaydet
    if (!stbi_write_png(yol, genislik, yukseklik, 1, gorsel, genislik)) {
        printf("kaydedilemedi: %s\n", yol);
        stbi_image_free(gorsel);
        return -1;
    }

    stbi_image_free(gorsel);
    return degisen;
}