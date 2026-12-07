#ifndef HIBRIT_H
#define HIBRIT_H

#include "aes.h"

// anahtar payı = 1 bayt pay numarası (x) + 32 bayt pay değeri  → 33 bayt (A3, 3.2)
#define ANAHTAR_PAY_BOYUTU (1 + ANAHTAR_BOYUTU)

// 32 baytlık anahtarı Shamir (k, n) ile n paya böler.
// anahtar_paylari: n * 33 baytlık tek blok; i. payın (i = 1..n) yeri: anahtar_paylari + (i-1)*33
// her payın ilk baytı pay numarasıdır (x = i), sonraki 32 bayt f(x) değerleridir.
void anahtar_paylastir(const unsigned char*, int, int, unsigned char*);

// k adet anahtar payından (her biri 33 bayt) anahtarı Lagrange ile geri bulur.
// secilen_paylar[j]: j. seçilen payın başlangıç adresi
// Dönüş: 0 başarılı, -1 aynı pay numarası iki kez verilmişse
int anahtar_birlestir(unsigned char**, int, unsigned char*);

int hibrit_veri_gom(const unsigned char*, long, int, const char*);

int hibrit_encode(const char*, int, int, int, int*, int*, int*);

int hibrit_veri_cikar(unsigned char*, long, const char*);

int hibrit_decode(const int*, int, int, int,const char*);

#endif