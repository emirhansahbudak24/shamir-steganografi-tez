#ifndef GURULTU_H
#define GURULTU_H

// Box-Muller yöntemiyle standart normal dağılımdan (ortalama 0, standart sapma 1) bir sayı üretir.
// Tohumlu rand() kullanır: çağırmadan önce srand(tohum) yapılmalıdır (tekrarlanabilirlik, A3 3.3).
double gauss_uret(void);

// Görselin her pikseline ortalaması 0, standart sapması sigma olan Gauss gürültüsü ekler (yerinde değiştirir).
// yeni piksel = yuvarla(eski + sigma * gauss_uret()), sonra 0..255 aralığına kırpılır.
// sigma <= 0 ise görsele dokunmaz (rand() de çağrılmaz).
// Dönüş: değeri değişen piksel sayısı
long gurultu_ekle(unsigned char*, long, double);

// Bir PNG dosyasını gri yükler, gurultu_ekle ile gürültü ekler ve AYNI yola geri kaydeder.
// sigma <= 0 ise dosyaya dokunmaz.
// Dönüş: değeri değişen piksel sayısı, hata olursa -1
long gurultu_dosyaya_ekle(const char*, double);

#endif