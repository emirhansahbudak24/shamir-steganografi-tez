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

    int pay_genislik = 0, pay_yukseklik = 0, pay_basina_tasiyici = 0;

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
                int sonraki_tasiyici = 1;
                
                for (int indeks = 0; indeks < pay_sayisi; indeks++) {

                    sprintf(gizli_parca_resim_yol, "ara_resim/pay%d.png", indeks + 1);

                    int kullanilan = stego_encode(gizli_parca_resim_yol, indeks + 1, sonraki_tasiyici, &pay_genislik, &pay_yukseklik);

                    if (kullanilan < 0) break;

                    pay_basina_tasiyici = kullanilan;
                    sonraki_tasiyici += kullanilan;
                }
                printf("toplam kullanılan taşıyıcı: %d\n", sonraki_tasiyici - 1);
                break;
        
            case 3:

                if (pay_sayisi == 0) {
                    printf("önce 1.adımı çalıştırınız\n");
                    break;
                }

                if (pay_basina_tasiyici == 0) {
                    printf("önce 2.adımı çalıştırınız\n");
                    break;
                }

                for (int indeks = 0; indeks < pay_sayisi; indeks++) {
                    stego_decode(indeks + 1, pay_basina_tasiyici, pay_genislik, pay_yukseklik);
                }
                break;
        
            case 4:

                if (esik_degeri == 0) {
                    printf("önce 1.adımı çalıştırınız\n");
                    break;
                }

                sss_decode(esik_degeri);
                break;

            case 5: {
                char yol1[100], yol2[100];
                printf("1.görselin yolunu giriniz (örn. taşıyıcı görsel ya da orijinal gizli görsel): ");
                scanf("%s", yol1);
                printf("2.görselin yolunu giriniz (örn. stego ya da kurtarılan görsel): ");
                scanf("%s", yol2);
                psnr(yol1, yol2);
                break;
            }
            
            default: printf("geçersiz seçim lütfen tekrar deneyin\n"); break;
    }
    }
}


