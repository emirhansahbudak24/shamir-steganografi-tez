#include <stdio.h>
#include <stdlib.h>
#include "sss.h"

// iki sayının toplamının mod 251 değerini döndürür
int moduler_toplama(int sayi1, int sayi2) {
    return (sayi1 + sayi2) % 251;
}

// sayi1 - sayi2 işleminin mod 251 değerini döndürür
int moduler_cikarma(int sayi1, int sayi2) {
    int sonuc;

    sonuc = (sayi1 - sayi2);

    // fark negatifse 251 eklenerek 0-250 aralığına getirilir
    if (sonuc < 0) {
        return sonuc + 251;
    }

    return sonuc % 251;
}
 
// iki sayının çarpımının mod 251 değerini döndürür
long long int moduler_carpma(int sayi1, int sayi2) {
    long long int sonuc;
 
    sonuc = ((long long int)sayi1 * sayi2);   // çarpım taşmasın diye long long int olarak hesaplanır

    return sonuc % 251;
}

// sayi'nın mod asal_sayi'ya göre modüler tersini bulur.
// Fermat küçük teoremi: sayi^(asal_sayi - 2) mod asal_sayi
int moduler_ters(long long int sayi, int asal_sayi) {

    long long int sonuc = 1;

    int us_number = asal_sayi - 2;   // üs: asal_sayi - 2

    sayi = sayi % asal_sayi;  // taban önce mod asal_sayi'ya indirgenir

    // hızlı üs alma: üs her adımda yarıya indirili
    while (us_number > 0) {

        // üssün o anki biti 1 ise sonuc, tabanla çarpılır
        if (us_number % 2 == 1) {
            sonuc = (sonuc * (long long int)sayi) % asal_sayi;
        }

        // taban her adımda karesi alınarak güncellenir
        sayi = (sayi * (long long int)sayi) % asal_sayi;
        us_number = us_number / 2;

    }

    return sonuc; // sonuc: sayi'nın modüler tersi
}