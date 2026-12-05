#include <stdio.h>
#include <stdlib.h>
#include "sss.h"

// iki sayının toplamının mod 251 değerini döndürür
int moduler_toplama(int sayi1, int sayi2) {
    return (sayi1 ^ sayi2);
}

// sayi1 - sayi2 işleminin mod 251 değerini döndürür
int moduler_cikarma(int sayi1, int sayi2) {
    return (sayi1 ^ sayi2);
}
 
// iki sayının çarpımının mod 251 değerini döndürür
long long int moduler_carpma(int sayi1, int sayi2) {
    
    long long int sonuc = 0;

    while (sayi2 > 0) {

        if (sayi2 & 1) {
            sonuc ^= sayi1;
        }
        sayi1 = sayi1 << 1;

        if (sayi1 & 0x100) {
            sayi1 ^= 0x11B;
        }
        sayi2 = sayi2 >> 1;
    }
    return sonuc;
}

// sayi'nın mod asal_sayi'ya göre modüler tersini bulur.
// Fermat küçük teoremi: sayi^(asal_sayi - 2) mod asal_sayi
int moduler_ters(long long int sayi, int asal_sayi) {

    long long int sonuc = 1;

    int us_number = asal_sayi - 2;   // üs: asal_sayi - 2

    // hızlı üs alma: üs her adımda yarıya indirili
    while (us_number > 0) {

        // üssün o anki biti 1 ise sonuc, tabanla çarpılır
        if (us_number % 2 == 1) {
            sonuc = moduler_carpma(sonuc, sayi);
        }

        // taban her adımda karesi alınarak güncellenir
        sayi = moduler_carpma(sayi, sayi);
        us_number = us_number / 2;

    }

    return sonuc; // sonuc: sayi'nın modüler tersi
}