#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "stb_image_write.h"
#include "stb_image.h"
#include "stego.h"
#include "sss.h"
#include "hibrit.h"
#include "psnr.h"
#include "deney.h" 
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
    printf("(6) Hibrit Encryption (AES-256 + SSS)\n");
    printf("(7) Hibrit Decryption\n");
    printf("(8) Gürültü ekle (stego görsellere Gauss gürültüsü)\n");
    printf("(9) Kurtarma ölçümü (farklı bayt, BER, PSNR)\n");
    printf("(0) Exit\n");

    int secim;

    int esik_degeri = 0, pay_sayisi = 0;

    int pay_genislik = 0, pay_yukseklik = 0, pay_basina_tasiyici = 0;

    int hibrit_esik = 0, hibrit_pay_sayisi = 0;
    int hibrit_genislik = 0, hibrit_yukseklik = 0, hibrit_sifreli_adet = 0;

    while (1) {

        printf("Bir seçim yapınız: ");
        scanf("%d",&secim);

        if (secim == 0) {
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
                
                unsigned int sss_tohum;
                printf("tohum (aynı tohum = aynı paylar): ");
                scanf("%u", &sss_tohum);

                srand(sss_tohum);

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

            case 6: {
                char hibrit_gizli_yol[100];
                int n, k;
                unsigned int tohum; 
                printf("şifrelenecek gizli görselin yolunu giriniz: ");
                scanf("%s", hibrit_gizli_yol);
                printf("anahtar kaç paya bölünsün (n): ");
                scanf("%d", &n);
                printf("kaç pay bir araya gelince anahtar oluşsun (k): ");
                scanf("%d", &k);
                printf("tohum (aynı tohum = aynı anahtar): ");
                scanf("%u", &tohum);

                if (k < 1 || k > n || n > 255) {
                    printf("geçersiz değerler: 1 <= k <= n <= 255 olmalı\n");
                    break;
                }

                srand(tohum);
                
                int toplam = hibrit_encode(hibrit_gizli_yol, k, n, 1, &hibrit_genislik, &hibrit_yukseklik, &hibrit_sifreli_adet);

                if (toplam < 0) {
                    printf("hibrit gömme başarısız\n");
                    hibrit_pay_sayisi = 0;
                    break;
                }

                hibrit_esik = k;
                hibrit_pay_sayisi = n;
                printf("toplam kullanılan taşıyıcı: %d\n", toplam);

                break;
            }

            case 7: {
                if (hibrit_pay_sayisi == 0) {
                    printf("önce 6. adımı çalıştırınız\n");
                    break;
                }

                int adet;
                printf("kaç anahtar payı kullanılacak: (eşik: %d, toplam: %d): ", hibrit_esik, hibrit_pay_sayisi);
                scanf("%d", &adet);

                if (adet < 1 || adet > hibrit_pay_sayisi) {
                    printf("geçersiz sayı: 1 ile %d arasında olmalı\n", hibrit_pay_sayisi);
                    break;
                }

                if (adet < hibrit_esik) {
                    printf("uyarı: eşikten az pay, görsel çözülemeyecek\n");
                }

                int secilen[255];
                int gecerli = 1;

                for (int i = 0; i < adet; i++) {
                    printf("%d.pay numarası (1 - %d): ", i + 1, hibrit_pay_sayisi);
                    scanf("%d", &secilen[i]);
                    if (secilen[i] < 1 || secilen[i] > hibrit_pay_sayisi) {
                        printf("geçersiz pay numarası\n");
                        gecerli = 0;
                        break;
                    }
                }
                if (!gecerli) break;
                hibrit_decode(secilen, adet, hibrit_genislik, hibrit_yukseklik, "output_resim/hibrit_kurtarilan.png");
                
                break;
            }

            case 8: {
                int yontem;
                double sigma;
                unsigned int gurultu_tohum;
                printf("hangi yöntemin stego görsellerine? (1) doğrudan (2) hibrit: ");
                scanf("%d",&yontem);
                printf("gürültü şiddeti sigma (örn. 0.15): ");
                scanf("%lf", &sigma);
                printf("tohum: ");
                scanf("%u",&gurultu_tohum);

                if (sigma < 0) {
                    printf("sigma negatif olamaz\n");
                    break;
                }

                long degisen;
                if (yontem == 1) {
                    if (pay_basina_tasiyici == 0) {
                        printf("önce 2.adımı çalıştırınız\n");
                        break;
                    }
                    srand(gurultu_tohum);
                    degisen = dogrudan_gurultu_ekle(pay_sayisi, pay_basina_tasiyici, sigma);
                } else if (yontem == 2) {
                    if (hibrit_pay_sayisi == 0) {
                        printf("önce 6.adımı çalıştırınız\n");
                        break;
                    }
                    srand(gurultu_tohum);
                    degisen = hibrit_gurultu_ekle(hibrit_pay_sayisi, hibrit_sifreli_adet, sigma);
                } else {
                    printf("geçersiz yöntem\n");
                    break;
                }

                if (degisen < 0) {
                    printf("gürültü eklenmedi\n");
                } else {
                    printf("gürültü eklendi: %ld piksel değişti\n", degisen);
                }
                break;
            }

            case 9: {
                char orijinal_yol[100], kurtarilan_yol[100];
                printf("orijinal gizli görselin yolu: ");
                scanf("%s", orijinal_yol);
                printf("kurtarılan görselin yolu: ");
                scanf("%s", kurtarilan_yol);

                double ber, psnr_db;
                long farkli;
                if (kurtarma_olc(orijinal_yol, kurtarilan_yol, &ber, &psnr_db, &farkli) != 0) break;

                printf("farklı bayt: %ld\n", farkli);
                printf("BER: %%%.4f\n", 100.0 * ber);
                if (isinf(psnr_db)) {
                    printf("PSNR: sonsuz (birebir aynı)\n");
                } else {
                    printf("PSNR: %.2f dB\n", psnr_db);
                }
                break;
            }
            
            default: printf("geçersiz seçim lütfen tekrar deneyin\n"); break;
    }
    }
}


