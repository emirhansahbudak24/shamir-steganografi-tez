#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "sss.h"

// gizli resmi her bayt için polinom kurarak pay_sayisi kadar paya böler,
// esik_degeri kadar pay bir araya gelince resim geri elde edilir.
// Paylar ara_resim/ klasörüne PNG olarak kaydedilir.
int sss_encode(const char* sss_resim_yol, int esik_degeri, int pay_sayisi) {
    srand(time(NULL));   // polinomun rastgele katsayıları için rastgele sayı üreteci başlatılır

    int genislik, yukseklik, kanal;
    
    unsigned char* sss_resim = stbi_load(sss_resim_yol, &genislik, &yukseklik, &kanal, 0);  // gizli resim yüklenir
 
    // resim yüklenemediyse çıkılır
    if (!sss_resim) {
        printf("resim yüklenmedi\n");
        return 1;
    }
    
    long long int sss_resim_toplam_byte = genislik * yukseklik * kanal;   // gizli resmin toplam bayt sayısı

    // 250'den büyük bayt değerleri 250 yapılır (değerler 0-250 aralığında kalsın)
    for (int i = 0; i < sss_resim_toplam_byte; i++) {
        if (sss_resim[i] > 250) sss_resim[i] = 250;
    }

    // tüm payların baytları art arda burada tutulur (her pay sss_resim_toplam_byte uzunluğunda)
    unsigned char* pay_resim = (unsigned char*)malloc(pay_sayisi * sss_resim_toplam_byte);

    // tek bir payı PNG olarak yazmak için kullanılan geçici dizi
    unsigned char* pay_resim_kopya = (unsigned char*)malloc(sss_resim_toplam_byte);

    long long int byte_indeks;

    int pay_indeks;

    // bellek ayrılamadıysa çıkılır
    if (!pay_resim || !pay_resim_kopya) {
        printf("bellek ayrılmadı\n");
        stbi_image_free(sss_resim);
        return 1;
    }

    // her bayt için polinom kurulur ve bu baytın her paydaki değeri hesaplanır
    for (byte_indeks = 0; byte_indeks < sss_resim_toplam_byte; byte_indeks++) {
        
        // gizli bayt sabit terim olacak şekilde polinomun katsayıları üretilir
        int* polinom_elemanlari = sss_polinom_uretme(sss_resim[byte_indeks], esik_degeri);

        // polinom, her pay için x = pay_indeks + 1 noktasında hesaplanır (mod 251)
        for (pay_indeks = 0; pay_indeks < pay_sayisi; pay_indeks++) {
            pay_resim[pay_indeks * sss_resim_toplam_byte + byte_indeks] = sss_polinom(polinom_elemanlari, esik_degeri, pay_indeks + 1) % 251;
        }
        
        free(polinom_elemanlari);  // bu baytın polinomu için ayrılan bellek serbest bırakılır
    }


    // her pay ayrı bir PNG dosyası olarak kaydedilir
    for (pay_indeks = 0; pay_indeks < pay_sayisi; pay_indeks++) {

        // bu payın baytları pay_resim_kopya dizisine alınır
        for (byte_indeks = 0; byte_indeks < sss_resim_toplam_byte; byte_indeks++) {
            
            pay_resim_kopya[byte_indeks] =  pay_resim[pay_indeks * sss_resim_toplam_byte + byte_indeks];
            
        }

        char dosya_adi[100];

        sprintf(dosya_adi, "ara_resim/pay%d.png", pay_indeks + 1);  // dosya adı: ara_resim/pay1.png, ara_resim/pay2.png, ...

        stbi_write_png(dosya_adi, genislik, yukseklik, kanal, pay_resim_kopya, genislik * kanal); // pay resmi kaydedilir
    }

    // ayrılan bellekler serbest bırakılır
    stbi_image_free(sss_resim);
    free(pay_resim);
    free(pay_resim_kopya);

    return 0;
}
