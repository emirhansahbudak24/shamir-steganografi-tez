#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "sss.h"

// gizli baytı (sır_byte) sabit terim yaparak esik_degeri elemanlı polinom katsayı dizisi üretir.
// polinom_elemanlari[0] gizli bayttır, diğer elemanlar rastgele katsayılardır.
int* sss_polinom_uretme(int sır_byte, int esik_degeri) {
    int* polinom_elemanlari = malloc(esik_degeri * sizeof(int));  // katsayılar için esik_degeri kadar yer ayrılır

    // bellek ayrılamadıysa NULL döndürülür
    if (!polinom_elemanlari) {
        printf("dizi için yer ayrılmadı");
        return NULL;
    }

    int eleman_indeks;

    polinom_elemanlari[0] = sır_byte; // sabit terim gizli bayttır

    // diğer katsayılar 1 ile 2000 arasında rastgele seçilir
    for (eleman_indeks = 1; eleman_indeks < esik_degeri; eleman_indeks++) {
        polinom_elemanlari[eleman_indeks] = rand() % 256; 
    }

    return polinom_elemanlari;
}


// polinomu verilen pay (x) değeri için hesaplar:
// polinom_elemanlari[0] + a1*pay + a2*pay^2 + ... (a1, a2, ... diğer katsayılar)
long long int sss_polinom(int* polinom_elemanlari, int esik_degeri, int pay) {
    long long int sifreli_sonuc;

    int dıs_indeks, ic_indeks;

    long long int carpım_sonuc = 1; // pay'ın kuvveti (pay^dıs_indeks) burada hesaplanır

    long long int toplam = 0;  // sabit terim dışındaki terimlerin toplamı

    // dıs_indeks terimin derecesidir, her terim için pay^dıs_indeks bulunur
    for (dıs_indeks = 1; dıs_indeks < esik_degeri; dıs_indeks++) {
        
        // pay % 251 değeri dıs_indeks kez çarpılarak üs alma yapılır
        for (ic_indeks = 0; ic_indeks < dıs_indeks; ic_indeks++) {
            carpım_sonuc = moduler_carpma(carpım_sonuc, pay);
        }
        // katsayı ile pay^dıs_indeks çarpılıp mod 251 alınarak toplama eklenir
        toplam = moduler_toplama(toplam, moduler_carpma(polinom_elemanlari[dıs_indeks], carpım_sonuc));
        carpım_sonuc = 1; // bir sonraki terim için çarpım 1'e sıfırlanır
    }

    sifreli_sonuc = moduler_toplama(polinom_elemanlari[0], toplam); // sabit terim (gizli bayt) ile diğer terimlerin toplamı birleştirilir

    return sifreli_sonuc;  // sonuç mod 251'e indirgenmeden döner (sss_encode'da % 251 uygulanır)
}







