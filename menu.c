#include <stdio.h>
#include <stdlib.h>
#include "stb_image_write.h"
#include "stb_image.h"
#include "stego.h"
#include "sss.h"
#include "psnr.h"
#include "menu.h"

void menu() {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║                   SHADOWWEAVER v1.0                        ║\n");
    printf("║            Steganografi & Sır Paylaşım Sistemi             ║\n");
    printf("║                                                            ║\n");
    printf("║                                                            ║\n");
    printf("║                                                            ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");

    printf("(1) Secret Sharing Encryption\n");
    printf("(2) Stegonografi Encryption\n");
    printf("(3) Stegonografi Decryption\n");
    printf("(4) Secret Sharing Decryption\n");
    printf("(5) PSNR\n");
    printf("(6) Exit\n");

    int secim;

    int esik_degeri = 0, pay_sayisi = 0;

    while (1) {

        printf("Bir seçim yapınız: ");
        scanf("%d",&secim);

        if (secim == 6) {
            printf("çıkış yapılıyor...\n");
            break;
        }

        switch(secim) {
            case 1:
                char gizli_resim_yol[100];
                printf("parçalara bölmek istediğiniz gizli resmin yolunu giriniz: ");
                scanf("%s",gizli_resim_yol);
            
                printf("bu resmi kaç parçaya ayırmak istiyorsunuz: ");
                scanf("%d",&pay_sayisi);

                printf("bu parçlardan kaç tanesi bir araya gelince tekrar ana resim oluşsun: ");
                scanf("%d",&esik_degeri);

                sss_encode(gizli_resim_yol, esik_degeri, pay_sayisi);

                break;
        
            case 2:

                if (pay_sayisi == 0) {
                    printf("önce 1.adımı çalıştırınız\n");
                    break;
                }

                char gizli_parca_resim_yol[100];
                char buyuk_resim_yol[100];
            
                for (int indeks = 0; indeks < pay_sayisi; indeks++) {
                
                    sprintf(gizli_parca_resim_yol, "ara_resim/pay%d.png", indeks + 1);
                    sprintf(buyuk_resim_yol, "input_resim/doga%d.jpg", indeks + 1);

                    stego_encode(gizli_parca_resim_yol, buyuk_resim_yol, indeks + 1);
                }
                break;
        
            case 3:

                if (pay_sayisi == 0) {
                    printf("önce 1.adımı çalıştırınız\n");
                    break;
                }

                char sifreli_gorsel_yol[100];

                for (int indeks = 0; indeks < pay_sayisi; indeks++) {
                    sprintf(sifreli_gorsel_yol, "ara_resim/sifrelenmis_gorsel%d.png", indeks + 1);
                    stego_decode(sifreli_gorsel_yol, indeks + 1);
                }
                break;
        
            case 4:

                if (esik_degeri == 0) {
                    printf("önce 1.adımı çalıştırınız\n");
                    break;
                }

                sss_decode(esik_degeri);
                break;

            case 5:
                psnr();
                break;
            
            default: printf("geçersiz seçim lütfen tekrar deneyin\n"); break;
    }
    }
}


