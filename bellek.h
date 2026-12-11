#ifndef BELLEK_H
#define BELLEK_H
 
// Aşama 5: bellek içi boru hattı. Gecikme ölçümü dosya okuma/yazmayı içermesin diye (A3 3.4)
// taşıyıcılar bir kez belleğe yüklenir; gömme, gürültü, çıkarma ve birleştirme bellekte yapılır.
 
#define TASIYICI_KENAR 512
#define TASIYICI_BAYT ((long)TASIYICI_KENAR * TASIYICI_KENAR)   // 262.144 piksel
#define TASIYICI_KAPASITE (TASIYICI_BAYT / 8)                   // 1 bit LSB: 32.768 bayt
 
// tasiyici_bicimi'ndeki 1..adet numaralı taşıyıcıları gri yükler: havuz[1] .. havuz[adet]  (havuz[0] kullanılmaz)
// Her taşıyıcı 512x512 olmalıdır. Dönüş: 0 başarılı, -1 hata (yüklenenler bırakılır)
int havuz_yukle(int, unsigned char**);
void havuz_birak(int, unsigned char**);
 
// bayt kadar veri için gereken taşıyıcı sayısı (yukarı yuvarlanmış bölme)
int gereken_tasiyici(long);
 
// veriyi havuz[ilk], havuz[ilk+1], ... taşıyıcılarının KOPYALARINA gömer (havuz değişmez).
// stego: gereken_tasiyici(bayt) * TASIYICI_BAYT uzunluğunda; j. stego görsel stego + j*TASIYICI_BAYT'tadır.
// Dosya tabanlı hibrit_veri_gom ile aynı bölme: her taşıyıcıya en çok 32.768 bayt, son taşıyıcıya kalan.
// Dönüş: toplam değişen piksel sayısı, hata olursa -1
long bellek_gom(const unsigned char*, long, unsigned char**, int, unsigned char*);
 
// bellek_gom'un tersi: stego görsellerden bayt kadar veriyi çıkarır
void bellek_cikar(const unsigned char*, long, unsigned char*);

// ---------- Doğrudan yöntem (bellekte) ----------
 
// gizli veriyi Shamir (k, n) ile n paya böler: j. pay (j = 1..n) paylar + (j-1)*bayt adresindedir.
// sss_encode ile AYNI sırada rand() tüketir (bayt bayt: polinom, sonra n pay) -> aynı tohum, aynı paylar.
// Dönüş: 0 başarılı, -1 geçersiz değerler (1 <= k <= n <= 255)
int dogrudan_paylastir(const unsigned char*, long, int, int, unsigned char*);

// seçilen k paydan gizli veriyi Lagrange ile birleştirir.
// secili_paylar: k pay art arda (j. seçilen pay secili_paylar + j*bayt), secim: bu payların numaraları (x)
// Dönüş: 0 başarılı, -1 aynı pay iki kez seçilmişse
int dogrudan_birlestir(const unsigned char*, const int*, int, long, unsigned char*);

// ---------- Hibrit yöntem (bellekte) ----------
 
// Hibrit paketleme (hibrit_encode'un 2-4. adımları, dosyasız):
//   anahtar (32 B) + nonce (16 B) üretilir -> paket = [nonce | AES-256-CTR(gizli)] -> anahtar n paya bölünür
// paket: NONCE_BOYUTU + bayt uzunluğunda; anahtar_paylari: n * ANAHTAR_PAY_BOYUTU (33) bayt, i. pay (i = 1..n) + (i-1)*33
// hibrit_encode ile AYNI sırada rand() tüketir -> aynı tohum, aynı paket ve aynı anahtar payları.
// Dönüş: 0 başarılı, -1 geçersiz değerler (1 <= k <= n <= 255) ya da şifreleme hatası
int hibrit_paketle(const unsigned char*, long, int, int, unsigned char*, unsigned char*);
 
// Hibrit çözme (hibrit_decode'un 1-4. adımları, dosyasız):
// secili_anahtar_paylari: k pay art arda (j. pay + j*33), secim: bu payların numaraları.
// Her payın x baytı yerine bilinen numara (secim[j]) kullanılır (Aşama 4 x-düzeltmesi).
// Dönüş: 0 başarılı, -1 aynı pay iki kez seçilmişse ya da şifre çözme hatası
int hibrit_coz(const unsigned char*, long, const unsigned char*, const int*, int, unsigned char*);
 
#endif
 