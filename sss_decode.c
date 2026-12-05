#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "sss.h"

// esik_degeri kadar pay resmini okuyup Lagrange interpolasyonu ile gizli resmi geri oluşturur
int sss_decode(int esik_degeri) {
    int genislik, yukseklik, kanal;

    char dosya_adi[100];   // pay resimlerinin yolu bu değişkene okunur

    // 1. payın yolu alınır ve resim yüklenir
    printf("1.pay görselin yolunu giriniz: ");
    scanf("%s",dosya_adi);

    unsigned char* pay = stbi_load(dosya_adi, &genislik, &yukseklik, &kanal, 1);

    if (!pay) { printf("pay görseli açılamadı: %s\n", dosya_adi); return 1; }

    kanal = 1;

    long long int toplam_byte = genislik * yukseklik * kanal;   // bir resimdeki toplam bayt sayısı

    // tüm payların baytları art arda burada tutulur (her pay toplam_byte uzunluğunda)
    unsigned char* girdi_gorseller = (unsigned char*)malloc(esik_degeri * toplam_byte);  

    unsigned char* sonuc_gorsel = (unsigned char*)malloc(toplam_byte);  // birleştirilen gizli resmin baytları burada tutulur
    
    // 1. payın baytları girdi_gorseller'in başına kopyalanır
    for (long long int byte = 0; byte < toplam_byte; byte++) {
        girdi_gorseller[0 * toplam_byte + byte] = pay[byte];
    }

    stbi_image_free(pay);

    // kalan paylar için de yol alınıp aynı şekilde girdi_gorseller'e kopyalanır
    for (int pay_indeks = 1; pay_indeks < esik_degeri; pay_indeks++) {

        printf("%d.pay görselin yolunu giriniz: ",pay_indeks + 1);
        scanf("%s",dosya_adi);

        pay = stbi_load(dosya_adi, &genislik, &yukseklik, &kanal, 1);

        if (!pay) {                                              
            printf("pay görseli açılamadı: %s\n", dosya_adi);    
            free(girdi_gorseller);                               
            free(sonuc_gorsel);                                  
            return 1;                                            
        }  

        for (long long int byte = 0; byte < toplam_byte; byte++) {
            girdi_gorseller[pay_indeks * toplam_byte + byte] = pay[byte];
        }
        stbi_image_free(pay);
    }

    // hedef_bytler: aynı bayt konumunun her paydaki değeri (y)
    // pay_numaralari: payların numaraları (x)
    int hedef_bytler[esik_degeri];

    int pay_numaralari[esik_degeri];

    int pay_no;


    // kullanılan her payın numarası kullanıcıdan alınır
    for (int indeks = 0; indeks < esik_degeri; indeks++) {
        
        printf("birleşmesini istediğiniz görselin numarasını giriniz: ");
        scanf("%d",&pay_no);

        pay_numaralari[indeks] = pay_no; 
    }

    // her bayt konumu için paylardaki değerler toplanıp Lagrange ile gizli bayt bulunur
    for (long long int byte = 0; byte < toplam_byte; byte++) {

        // bu bayt konumunun her paydaki değeri alınır
        for (int pay = 0; pay < esik_degeri; pay++) {
            hedef_bytler[pay] = girdi_gorseller[pay * toplam_byte + byte];
        }
        sonuc_gorsel[byte] = lagrange_interpolasyon(pay_numaralari, hedef_bytler, esik_degeri); // gizli bayt hesaplanıp sonuç resmine yazılır
    }

    // birleştirilen resim PNG olarak kaydedilir
    stbi_write_png("output_resim/sss_decode_image.png", genislik, yukseklik, kanal, sonuc_gorsel, genislik * kanal);

    // ayrılan bellek serbest bırakılır
    free(sonuc_gorsel);  
    free(girdi_gorseller);

    return 0;
}