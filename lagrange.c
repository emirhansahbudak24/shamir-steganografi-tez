/*
 * lagrange.c
 *
 * Shamir Secret Sharing'in geri birleştirme (decode) adımı.
 *
 * Kodlama sırasında her gizli bayt s için şu polinom kurulmuştu:
 *     f(x) = s + a1*x + ... (GF(2^8) üzerinde)
 * ve i. pay, polinomun x = i noktasındaki değeri olarak saklanmıştı.
 *
 * Gizli değer s = f(0) olduğundan, elimizde K adet (x, y) noktası varsa
 * Lagrange interpolasyonu ile f(0) bulunabilir:
 *
 *     f(0) = SUM_i  y_i * L_i(0)
 *     L_i(0) = PRODUCT_{j != i}  (0 - x_j) / (x_i - x_j)
 *
 * Tüm işlemler GF(2^8) üzerinde yapılır (indirgeme polinomu 0x11B; toplama/çıkarma XOR).
 */

#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"
#include "stb_image_write.h"
#include "sss.h"

/*
 * Verilen K noktadan gizli değeri (f(0)) hesaplar.
 *
 *   xler        : kullanılan payların numaraları (x değerleri, 1..N)
 *   yler        : bu paylardaki bayt değerleri (y değerleri)
 *   esik_degeri : kullanılan nokta sayısı (K)
 *
 * Dönüş değeri: kurtarılan gizli bayt (0..255)
 *
 * Not: x değerleri birbirinden farklı ve 1..255 arasında olmalıdır.
 */

int lagrange_interpolasyon(int* xler, int* yler, int esik_degeri) {
    int sır;

    int toplam = 0; // SUM_i y_i * L_i(0) toplamı burada birikir

    // Her nokta için o noktanın Lagrange katsayısı L_i(0) hesaplanır
    for (int hedef_indeks = 0; hedef_indeks < esik_degeri; hedef_indeks++) {
        

        // pay   = PRODUCT (0 - x_j)
        // payda = PRODUCT (x_i - x_j)
        int pay = 1, payda = 1, sonuc = 0;

        // Hedef noktası dışındaki tüm noktalarla çarpım yapılır (j != i)
        for (int yardımcı_indeks = 0; yardımcı_indeks < esik_degeri; yardımcı_indeks++) {

            if (hedef_indeks != yardımcı_indeks) {
                // (0 - x_j): GF(2^8)'de çıkarma XOR olduğundan sonuç x_j'dir
                pay =  moduler_carpma(pay, moduler_cikarma(0, xler[yardımcı_indeks]));
                // (x_i - x_j) = x_i XOR x_j
                payda = moduler_carpma(payda, moduler_cikarma(xler[hedef_indeks], xler[yardımcı_indeks]));
            }
        }

        // GF(2^8)'de bölme yoktur, bölmek yerine çarpımsal tersle çarpılır.
        // Ters, Fermat ile bulunur: payda^254 (GF(2^8)'de a^255 = 1).
        int payda_ters = moduler_ters(payda, 256);

        // L_i(0) = pay / payda  (GF(2^8))
        sonuc = moduler_carpma(pay, payda_ters);

        // Bu noktanın katkısı: y_i * L_i(0)
        toplam = moduler_toplama(toplam, moduler_carpma(yler[hedef_indeks], sonuc));
    }

    // Toplam GF(2^8)'de biriktiği için ayrıca indirgeme gerekmez; sonuç gizli bayttır (f(0))
    sır = toplam;

    return sır;
} 

int lagrange_katsayilari(const int* xler, int esik_degeri, int* katsayilar) {
    for (int i = 0; i < esik_degeri; i++) {
        int pay = 1, payda = 1;

        for (int j = 0; j < esik_degeri; j++) {
            if (i == j) continue;
            if (xler[i] == xler[j]) return -1;

            pay = moduler_carpma(pay, moduler_cikarma(0, xler[j]));              // (0 - x_j)
            payda = moduler_carpma(payda, moduler_cikarma(xler[i], xler[j]));    // (x_i - x_j)
        }

        katsayilar[i] = moduler_carpma(pay, moduler_ters(payda, 256));           // pay / payda
    }
    return 0;
}

int lagrange_birlestir(const int* yler, const int* katsayilar, int esik_degeri) {
    int toplam = 0;
    for (int i = 0; i < esik_degeri; i++) {
        toplam = moduler_toplama(toplam, moduler_carpma(yler[i], katsayilar[i]));
    }
    return toplam;
}

