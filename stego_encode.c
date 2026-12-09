#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "stego.h"
#include "psnr.h"
#include <string.h>

const char* tasiyici_bicimi = "input_resim/tasiyici512/tasiyici_gorsel%d.png";

int stego_encode(const char* pay_yol, int pay_no, int ilk_tasiyici_no, int* pay_genislik, int* pay_yukseklik) {
    int genislik1, yukseklik1, kanal1;
    int genislik2, yukseklik2, kanal2;
 
    unsigned char* gizli_veri = stbi_load(pay_yol, &genislik1, &yukseklik1, &kanal1, 1); 

    if (!gizli_veri) {
        printf("gizli veri yüklenmedi\n");
        return -1;
    }

    *pay_genislik = genislik1;
    *pay_yukseklik = yukseklik1;

    long long int gizli_veri_byte = (long)genislik1 * yukseklik1;

    long long int kalan = gizli_veri_byte;

    long long int konum = 0;

    int tasiyici_adedi = 0;

    while (kalan > 0) {

        char tasiyici_yol[100];
        sprintf(tasiyici_yol, tasiyici_bicimi, ilk_tasiyici_no + tasiyici_adedi);


        unsigned char* tasiyici_gorsel = stbi_load(tasiyici_yol, &genislik2, &yukseklik2, &kanal2, 1); 

        if (!tasiyici_gorsel) {
            printf("taşıyıcı görsel yüklenmedi: %s\n", tasiyici_yol);
            stbi_image_free(gizli_veri);
            return -1;
        }

        long long int tasiyici_gorsel_byte = (long)genislik2 * yukseklik2;

        long long int kapasite = tasiyici_gorsel_byte / 8;

        long long int parca = (kalan < kapasite) ? kalan : kapasite;

        unsigned char* orijinal_tasiyici = malloc(tasiyici_gorsel_byte);

        if (!orijinal_tasiyici) {
            printf("bellek ayrılmadı\n");
            stbi_image_free(tasiyici_gorsel);
            stbi_image_free(gizli_veri);
            return -1;
        }

        memcpy(orijinal_tasiyici, tasiyici_gorsel, tasiyici_gorsel_byte);

        long long int degisen = stego_gomme(tasiyici_gorsel, tasiyici_gorsel_byte, &gizli_veri[konum], parca);

        double doluluk = (8.0 * parca) / tasiyici_gorsel_byte;

        double olculen = psnr_hesapla(orijinal_tasiyici, tasiyici_gorsel, tasiyici_gorsel_byte);

        double beklenen = beklenen_psnr(doluluk);

        free(orijinal_tasiyici);

        char stego_yol[100];
        sprintf(stego_yol, "ara_resim/stego_pay%d_%d.png", pay_no, tasiyici_adedi + 1);

        if (!stbi_write_png(stego_yol, genislik2, yukseklik2, 1, tasiyici_gorsel, genislik2)) {
            printf("kaydedilemedi: %s\n", stego_yol);
            stbi_image_free(tasiyici_gorsel);
            stbi_image_free(gizli_veri);
            return -1;
        }
        printf("pay %d, parça %d: %lld bayt -> %s (değişen piksel: %lld, doluluk %.3f, PSNR %.2f dB / beklenen %.2f dB)\n",
            pay_no, tasiyici_adedi + 1, parca, tasiyici_yol, degisen, doluluk, olculen, beklenen);   
        
        stbi_image_free(tasiyici_gorsel);

        konum += parca; 
        kalan -= parca;
        tasiyici_adedi++;
    }

    stbi_image_free(gizli_veri);
    return tasiyici_adedi;
}


void stego_resim_gomme(unsigned char* buyuk_resim, unsigned char* kucuk_resim) {
    int bitler = *kucuk_resim & BIT_MASKESI;
    *buyuk_resim = *buyuk_resim & (255 - BIT_MASKESI);
    *buyuk_resim = *buyuk_resim | bitler;
    *kucuk_resim >>= BIT_SAYISI;
}

long stego_gomme(unsigned char* tasiyici_gorsel, long tasiyici_byte, const unsigned char* gizli_veri, long gizli_byte) {
    long long int kapasite = tasiyici_byte / 8;

    long long int tasiyici_gorsel_indeks = 0;

    long int degisen = 0;
    
    if (gizli_byte > kapasite) return -1;

    for (long int i = 0; i < gizli_byte; i++) {
        unsigned char kopya_gizli_veri = gizli_veri[i];
        for (int j = 1; j <= 8; j++) {
            unsigned char eski = tasiyici_gorsel[tasiyici_gorsel_indeks];
            
            stego_resim_gomme(&tasiyici_gorsel[tasiyici_gorsel_indeks], &kopya_gizli_veri);

            if (tasiyici_gorsel[tasiyici_gorsel_indeks] != eski) {
                degisen++;
            }
            tasiyici_gorsel_indeks++;
        }
    }

    return degisen;
}


