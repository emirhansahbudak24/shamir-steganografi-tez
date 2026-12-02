#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "stego.h"

// stego resmin baytlarındaki en düşük 2 bitlerden gizli resmi (payı) çıkarır
// ve output_resim/ klasörüne PNG olarak kaydeder
int stego_decode(const char* sonuc_resim, int indeks) {
    int genislik, yukseklik, kanal;

    // içine veri gizlenmiş resim yüklenir
    unsigned char* decode_resim = stbi_load(sonuc_resim, &genislik, &yukseklik, &kanal, 0);

    // gizli resmin genişlik ve yüksekliği resmin başındaki baytlardan okunacak
    int resim_genislik = 0;
    int resim_yukseklik = 0;

    // resim yüklenemediyse çıkılır
    if(!decode_resim) {
        printf("resim yüklenmedi\n");
        return 1;
    }

    // ilk 6 baytın en düşük 2 bitleri gizli resmin genişliğini verir (sondan başa doğru okunur)
    for(int buyuk_resim_indeks = 5; buyuk_resim_indeks >= 0; buyuk_resim_indeks--) {
        stego_genislik_bulma(&decode_resim[buyuk_resim_indeks], &resim_genislik);
    }

    // sonraki 6 baytın en düşük 2 bitleri gizli resmin yüksekliğini verir
    for(int buyuk_resim_indeks = 11; buyuk_resim_indeks >= 6; buyuk_resim_indeks--) {
        stego_yukseklik_bulma(&decode_resim[buyuk_resim_indeks], &resim_yukseklik);
    }

    int buyuk_resim_indeks = 12;  // ilk 12 bayt boyut bilgisidir, gizli resmin baytları indeks 12'den itibaren okunur

    long int gizli_resim_toplam_byte = resim_genislik * resim_yukseklik * 3;  // gizli resmin toplam bayt sayısı (3 kanal)

    long int decode_resim_toplam_byte = genislik * yukseklik * 3;  // stego resmin toplam bayt sayısı

    unsigned char* gizli_resim = (unsigned char*)malloc(gizli_resim_toplam_byte);  // çıkarılan gizli resmin baytları burada tutulur

    // bellek ayrılamadıysa çıkılır
    if(!gizli_resim) {
        printf("malloc oluşturma başarısız\n");
        return 1;
    }

    // gizli resmin her baytı, stego resmin 4 baytından okunan 2'şer bitle oluşturulur
    for(int gizli_resim_indeks = 0; gizli_resim_indeks < gizli_resim_toplam_byte; gizli_resim_indeks++) {

        gizli_resim[gizli_resim_indeks] = 0;

        // 4 okuma x 2 bit = 1 bayt
        for(int i = 0; i < 4; i++) {
            if(buyuk_resim_indeks < decode_resim_toplam_byte) {
                stego_gizli_resim_bulma(&decode_resim[buyuk_resim_indeks], &gizli_resim[gizli_resim_indeks], i);
                buyuk_resim_indeks++;
            }else {
                return 1;  // stego resimde okunacak yeterli bayt kalmadıysa çıkılır
            }
        }
    }

    // çıkarılan resim output_resim/pay<indeks>.png olarak kaydedilir
    char sonuc_yol[100];
    sprintf(sonuc_yol, "output_resim/pay%d.png", indeks);
    stbi_write_png(sonuc_yol, resim_genislik, resim_yukseklik, 3, gizli_resim, resim_genislik * 3);

    // ayrılan bellekler serbest bırakılır
    free(gizli_resim);
    stbi_image_free(decode_resim);

    return 0;
}

// baytın en düşük 2 bitini genişliğe ekler (genişlik 2 bit sola kaydırılıp 2 bit eklenir)
void stego_genislik_bulma(unsigned char* decode_resim, int* resim_genislik) {
    int iki_bit = *decode_resim & 3;
    *resim_genislik = *resim_genislik << 2;
    *resim_genislik = *resim_genislik | iki_bit;
}

// baytın en düşük 2 bitini yüksekliğe ekler (yükseklik 2 bit sola kaydırılıp 2 bit eklenir)
void stego_yukseklik_bulma(unsigned char* decode_resim, int* resim_yukseklik) {
    int iki_bit = *decode_resim & 3;
    *resim_yukseklik = *resim_yukseklik << 2;
    *resim_yukseklik = *resim_yukseklik | iki_bit;
}

// baytın en düşük 2 bitini okuma_sirasi'na göre gizli baytın ilgili konumuna yazar
void stego_gizli_resim_bulma(unsigned char* decode_resim, unsigned char* gizli_resim, int okuma_sirasi) {
    int iki_bit = *decode_resim & 3;  
    *gizli_resim |= (iki_bit << (okuma_sirasi * 2)); // 2 bit, okuma_sirasi * 2 kadar sola kaydırılıp gizli baytın ilgili bitlerine eklenir
}


