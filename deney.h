#ifndef DENEY_H
#define DENEY_H

// Deney yardımcıları (Aşama 3-5)

// 1..pay_sayisi arasından esik_degeri kadar FARKLI pay numarasını eşit olasılıkla seçer
// (kısmi Fisher-Yates karıştırması) ve küçükten büyüğe sıralı olarak 'secilen' dizisine yazar.
// Tohumlu rand() kullanır: çağırmadan önce srand(tohum) yapılmalıdır (tekrarlanabilirlik, A3 3.3).
// Dönüş: 0 başarılı, -1 geçersiz değerler (1 <= k <= n <= 255 olmalı)
int pay_sec(int, int, int*);

// Doğrudan yöntemin BÜTÜN stego dosyalarına gürültü ekler:
//   ara_resim/stego_pay<i>_<parca>.png   (i = 1..pay_sayisi, parca = 1..pay_basina_tasiyici)
// Dönüş: toplam değişen piksel sayısı, hata olursa -1
long dogrudan_gurultu_ekle(int, int, double);

// Hibrit yöntemin BÜTÜN stego dosyalarına gürültü ekler:
//   ara_resim/hibrit_sifreli_<parca>.png       (parca = 1..sifreli_tasiyici_adedi)
//   ara_resim/hibrit_anahtar_pay<i>_1.png      (i = 1..pay_sayisi)
// Dönüş: toplam değişen piksel sayısı, hata olursa -1
long hibrit_gurultu_ekle(int, int, double);

#endif