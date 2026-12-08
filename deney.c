#include <stdlib.h>
#include <stdio.h>
#include "gurultu.h"
#include "deney.h"

int pay_sec(int pay_sayisi, int esik_degeri, int* secilen) {
    if (esik_degeri < 1 || esik_degeri > pay_sayisi || pay_sayisi > 255) return -1;

    // 1) torba: 1, 2, ..., n
    int torba[255];

    for (int i = 0; i < pay_sayisi; i++) {
        torba[i] = i + 1;
    }

    // 2) kısmi Fisher-Yates: her adımda kalanlardan birini rastgele seç, öne al
    for (int i = 0; i < esik_degeri; i++) {
        int j = i + rand() % (pay_sayisi - i);   // i..n-1 arasından rastgele bir konum

        int gecici = torba[i];   // torba[i] ile torba[j] yer değiştirir
        torba[i] = torba[j];
        torba[j] = gecici;

        secilen[i] = torba[i];
    }

    // 3) küçükten büyüğe sırala (kayıt okunaklı olsun; Lagrange için sıra önemsiz)
    for (int i = 1; i < esik_degeri; i++) {
        int anahtar = secilen[i];
        int j = i - 1;
        while (j >= 0 && secilen[j] > anahtar) {
            secilen[j + 1] = secilen[j];
            j--;
        }
        secilen[j + 1] = anahtar;
    }

    return 0;
} 

long dogrudan_gurultu_ekle(int pay_sayisi, int pay_basina_tasiyici, double sigma) {
    long toplam = 0;

    for (int pay_no = 1; pay_no <= pay_sayisi; pay_no++) {
        for (int parca_no = 1; parca_no <= pay_basina_tasiyici; parca_no++) {
            char yol[100];
            sprintf(yol, "ara_resim/stego_pay%d_%d.png", pay_no, parca_no);

            long degisen = gurultu_dosyaya_ekle(yol, sigma);
            if (degisen < 0) return -1;

            toplam += degisen;
        }
    }

    return toplam;
}

long hibrit_gurultu_ekle(int pay_sayisi, int sifreli_tasiyici_adedi, double sigma) {
    long toplam = 0;

    // 1) şifreli paketin taşıyıcıları
    for (int parca_no = 1; parca_no <= sifreli_tasiyici_adedi; parca_no++) {
        char yol[100];
        sprintf(yol, "ara_resim/hibrit_sifreli_%d.png", parca_no);

        long degisen = gurultu_dosyaya_ekle(yol, sigma);
        if (degisen < 0) return -1;

        toplam += degisen;
    }

    // 2) anahtar paylarının taşıyıcıları
    for (int pay_no = 1; pay_no <= pay_sayisi; pay_no++) {
        char yol[100];
        sprintf(yol, "ara_resim/hibrit_anahtar_pay%d_1.png", pay_no);

        long degisen = gurultu_dosyaya_ekle(yol, sigma);
        if (degisen < 0) return -1;

        toplam += degisen;
    }

    return toplam;
}
