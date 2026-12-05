/*
 * lagrange.c
 *
 * Shamir Secret Sharing'in geri birleştirme (decode) adımı.
 *
 * Kodlama sırasında her gizli bayt s için şu polinom kurulmuştu:
 *     f(x) = s + a1*x + a2*x^2 + ... + a(K-1)*x^(K-1)   (mod 251)
 * ve i. pay, polinomun x = i noktasındaki değeri olarak saklanmıştı.
 *
 * Gizli değer s = f(0) olduğundan, elimizde K adet (x, y) noktası varsa
 * Lagrange interpolasyonu ile f(0) bulunabilir:
 *
 *     f(0) = SUM_i  y_i * L_i(0)
 *     L_i(0) = PRODUCT_{j != i}  (0 - x_j) / (x_i - x_j)
 *
 * Tüm işlemler 251 asal sayısı üzerinde (mod 251) yapılır.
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
 * Dönüş değeri: kurtarılan gizli bayt (0..250)
 *
 * Not: x değerleri birbirinden farklı ve 251'in katı olmamalıdır.
 *      Aksi halde payda 0 olur ve sonuç yanlış çıkar.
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
                // (0 - x_j) mod 251: x = 0 noktasında değerlendirdiğimiz için
                pay =  moduler_carpma(pay, moduler_cikarma(0, xler[yardımcı_indeks]));
                // (x_i - x_j) mod 251
                payda = moduler_carpma(payda, moduler_cikarma(xler[hedef_indeks], xler[yardımcı_indeks]));
            }
        }

        // Mod 251'de bölme yoktur, bölmek yerine modüler tersle çarpılır.
        // Ters, Fermat küçük teoremiyle (payda^249 mod 251) bulunur.
        int payda_ters = moduler_ters(payda, 256);

        // L_i(0) = pay / payda  (mod 251)
        sonuc = moduler_carpma(pay, payda_ters);

        // Bu noktanın katkısı: y_i * L_i(0)
        toplam = moduler_toplama(toplam, moduler_carpma(yler[hedef_indeks], sonuc));
    }

    // Toplam, en sonda bir kez mod 251'e indirgenir; sonuç gizli bayttır (f(0))
    sır = toplam;

    return sır;
} 

