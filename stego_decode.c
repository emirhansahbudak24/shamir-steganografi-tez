#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "stego.h"

int stego_decode(int pay_no, int stego_gorsel_adedi, int pay_genislik, int pay_yukseklik) {
    int genislik, yukseklik, kanal;

    long long int pay_byte = (long long int)pay_yukseklik * pay_genislik;

    unsigned char* pay = (unsigned char*)malloc(pay_byte);

    if (pay == NULL) {
        printf("bellek ayrılmadı\n");
        return -1;
    }

    long long int kalan = pay_byte;

    long long int konum = 0;

    for (int parca_no = 1; parca_no <= stego_gorsel_adedi; parca_no++) {
        
        char stego_yol[100];
        sprintf(stego_yol, "ara_resim/stego_pay%d_%d.png", pay_no, parca_no);

        unsigned char* stego_gorsel = stbi_load(stego_yol, &genislik, &yukseklik, &kanal, 1);

        if (!stego_gorsel) {
            printf("stego görsel yüklenmedi: %s\n", stego_yol);
            free(pay);
            return -1;
        }

        long long int stego_gorsel_byte = (long long int)genislik * yukseklik;

        long long int kapasite = stego_gorsel_byte / 8;

        long long int parca = (kalan < kapasite) ? kalan : kapasite;

        stego_cikarma(stego_gorsel, stego_gorsel_byte, &pay[konum], parca);

        stbi_image_free(stego_gorsel);

        konum += parca;
        kalan -= parca;
    }

    char pay_cikis_yol[100];
    sprintf(pay_cikis_yol, "output_resim/pay%d.png", pay_no);
    if (!stbi_write_png(pay_cikis_yol, pay_genislik, pay_yukseklik, 1, pay, pay_genislik)) {
        printf("kaydedilemedi: %s\n", pay_cikis_yol);
        free(pay);
        return -1;
    }

    free(pay);
    return 0;
}


void stego_gizli_resim_bulma(unsigned char* decode_resim, unsigned char* gizli_resim, int okuma_sirasi) {
    int bitler = *decode_resim & BIT_MASKESI;                     // son 1 biti al
    *gizli_resim |= (bitler << (okuma_sirasi * BIT_SAYISI));      
}

int stego_cikarma(unsigned char* stego_gorsel,long stego_byte, unsigned char* gizli_veri, long gizli_byte) {
    long long int kapasite = stego_byte / 8;

    long long int stego_gorsel_indeks = 0;

    if (gizli_byte > kapasite) return -1;

    for (int i = 0; i < gizli_byte; i++) {

        gizli_veri[i] = 0;

        for (int j = 0; j < 8; j++) {
            stego_gizli_resim_bulma(&stego_gorsel[stego_gorsel_indeks], &gizli_veri[i], j);
            stego_gorsel_indeks++;
        }
    }

    return 0;
}




