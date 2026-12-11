#ifndef KOSU_H
#define KOSU_H
 
// Aşama 5 — bir deney koşusu, tamamen bellekte (dosya yok).
// Pilotun (araclar/pilot.c) kos() fonksiyonunun bellek içi karşılığı; aynı tohumla aynı sonuçları verir.
 
#define YONTEM_DOGRUDAN 0
#define YONTEM_HIBRIT   1
 
#define HAVUZ_ADEDI       100   // BOSSbase taşıyıcı havuzu
#define EN_COK_TASIYICI   32    // en büyük ihtiyaç: doğrudan, (5,8), 320x320 = 8 x 4
#define GURULTU_TOHUM_FARKI 1000000
 
// taşıyıcının rolü (pilot_tasiyici.csv'deki "rol" sütunu)
#define ROL_PAY     0   // doğrudan: bir Shamir payının parçası
#define ROL_PAKET   1   // hibrit: şifreli paketin parçası
#define ROL_ANAHTAR 2   // hibrit: bir anahtar payı (33 bayt)
 
typedef struct {
    // kayıt (A3 geri bildirimi: hangi k payın kullanıldığı kaydedilir)
    int ilk_tasiyici;
    int secim[8];
    int tasiyici_sayisi;
 
    // gömme maliyeti, gürültüden ÖNCE, her taşıyıcı için (A3 geri bildirimi: PSNR doluluk oranıyla)
    int    tas_no[EN_COK_TASIYICI];        // havuzdaki numara
    int    tas_rol[EN_COK_TASIYICI];       // ROL_PAY / ROL_PAKET / ROL_ANAHTAR
    long   tas_bayt[EN_COK_TASIYICI];      // bu taşıyıcıya gömülen bayt (doluluk = 8 * bayt / 262144)
    long   tas_degisen[EN_COK_TASIYICI];   // değişen piksel
    double tas_psnr[EN_COK_TASIYICI];      // taşıyıcı - stego PSNR
    double tas_mse[EN_COK_TASIYICI];       // taşıyıcı - stego MSE (A3 3.4)
 
    // işlem gecikmesi (A3 3.4: clock_gettime(CLOCK_MONOTONIC), gömme ve çıkarma ayrı ayrı), milisaniye
    double gomme_ms;     // paylaştırma/paketleme + LSB gömme
    double cikarma_ms;   // LSB çıkarma + birleştirme/çözme
 
    // gürültü ve kurtarma
    long   gurultu_degisen;
    long   farkli_bayt;
    double ber, kurtarilan_psnr;
    int    sha_esit;
} KosuSonucu;
 
// Bir koşu: (1) srand(tohum) -> ilk taşıyıcı + pay_sec  (2) srand(tohum) -> paylaştır/paketle + göm
//           (3) srand(tohum + GURULTU_TOHUM_FARKI) -> gürültü  (4) seçilen k paydan kurtar  (5) ölç
// gizli: gizli görselin baytları (bayt kadar); havuz: havuz_yukle ile yüklenmiş taşıyıcılar.
// Dönüş: 0 başarılı, -1 hata
int kosu_yap(int yontem, int tohum, const unsigned char* gizli, long bayt, int esik_degeri, int pay_sayisi,
             double sigma, unsigned char** havuz, KosuSonucu* s);
 
#endif
 