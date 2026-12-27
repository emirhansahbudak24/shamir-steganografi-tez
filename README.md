# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — Steganografik Performans ve Kurtarılabilirlik (C)

KTÜ YBS bitirme projesi · Emirhan ŞAHBUDAK (435819) · Danışman: Mustafa Bilgehan İMAMOĞLU

Deneyin veri toplama aracıdır. Yöntem: A3 yöntem planı (Bölüm 3) ve danışman geri bildirimi.
İlk sürüm (mod 251 Shamir, RGB, 2 bit LSB) `v0.1-a3` etiketinde korunmaktadır.
Aşama 1 (doğrudan yöntem) `v0.2`, Aşama 2 (hibrit yöntem) `v0.3`, Aşama 3 (gürültü ve kurtarılabilirlik) `v0.4`, Aşama 4 (BOSSbase hazırlığı ve ön deneme) `v0.5`, Aşama 5 (bellek içi deney, 1.440 koşu, tepe bellek) `v0.6`, Aşama 6 (istatistik analizi; A4 raporu Bölüm 5) `v0.7`, A4 geri bildirimi sonrası ek analizler (A5 raporu Bölüm 5 ve 6) `v0.8` etiketindedir.

## Durum

| Aşama | İçerik | Durum |
|---|---|---|
| 1 | Kayıpsız Shamir (GF(2⁸)), 8 bit gri görsel, 1 bit LSB, çoklu taşıyıcı, PSNR ve analitik kontrol | ✔ v0.2 |
| 2 | AES-256-CTR (OpenSSL) ve hibrit kurgu (Kurgu B), SHA-256, menü ve `make test` | ✔ v0.3 |
| 3 | Gauss gürültüsü (Box-Muller), BER, kurtarılan PSNR, tohumlu pay seçimi | ✔ v0.4 |
| 4 | BOSSbase hazırlığı (100 taşıyıcı, 30 ayrık gizli görsel), ön deneme (720 koşu): PSNR 51,14 dB kontrolü, σ = {0; 0,10; 0,15; 0,20} kararı | ✔ v0.5 |
| 5 | Bellek içi boru hattı (pilotla birebir), toplu deney (1.440 koşu), gecikme, PSNR/MSE, tepe bellek (Massif, `--stacks=yes`) | ✔ v0.6 |
| 6 | İstatistik analizi (Python, SciPy): Wilcoxon, Mann-Whitney U, Holm, Cliff's δ; 6 tablo, 5 şekil | ✔ v0.7 |
| 7 | A4 geri bildirimi: beklenen değişen piksel, σ = 0,15'te BER dağılımı, bit hatası modeli ile karşılaştırma; toplam 8 tablo, 6 şekil | ✔ v0.8 |

## v0.7 → v0.8: A4 geri bildirimi (Aşama 7)

Deney verileri ve v0.7 testleri değişmemiştir; `analiz/analiz.py` üç ek çıktı üretir:

| Dosya | İçerik |
|---|---|
| `sonuclar/analiz/tablo1_gomme_gecikme.csv` | Beklenen değişen piksel sütunu eklendi (gömülen bayt × 4) |
| `sonuclar/analiz/tablo7_ber_dagilimi.csv`, `sekil6_ber_dagilimi_s015.png` | σ = 0,15'te hibrit BER dağılımı: çökmeyen ve çöken koşular ayrı |
| `sonuclar/analiz/tablo8_model_olculen.csv` | Bit hatası modelinin öngördüğü birebir kurtarma ve çökme sayıları ile ölçülenler |

- σ = 0,15'te hibrit BER iki tepelidir: çökmeyen koşularda %0,04–0,13, çökenlerde %48,8–51,5; arada koşu yoktur.
- Çökme oranı (3,5) için 48/90 (%53,3; model %53,7), (5,8) için 66/90 (%73,3; model %70,1).

## v0.6 → v0.7: istatistik analizi (Aşama 6)

| Dosya | Görev |
|---|---|
| `analiz/analiz.py` | Bütün tablolar, testler ve şekiller (A4 raporu Bölüm 5). Girdi: `deney.csv`, `deney_tasiyici.csv`, `bellek.csv` |
| `sonuclar/analiz/rapor.txt` | Bütün tablolar ve test sonuçları, düz metin |
| `sonuclar/analiz/tablo1–6_*.csv` | Aynı tablolar, makinece okunur (tablo1 gömme ve gecikme, tablo2 taşıyıcı başına PSNR–doluluk, tablo3 Aile 1 testleri, tablo4 Aile 2 testleri, tablo5 kurtarma ve çökme, tablo6 tepe bellek) |
| `sonuclar/analiz/sekil1–5_*.png` | Şekiller (300 dpi, 16 cm genişlik) |
| `araclar/tek_kosu.c` | Tek koşu gösterimi: bir koşuyu adım adım yazdırır, görselleri `output_resim/tek_*.png` olarak kaydeder; sonuçları `deney.csv` ile aynıdır |
| `araclar/tepe_bellek.c` | Düzeltme: `bellek.csv`'de tohum ve taşıyıcı sayısı sütunları yer değiştirmişti; Massif yeniden çalıştırıldı |

```sh
~/tez_venv/bin/pip install pandas scipy matplotlib   # bir kez
~/tez_venv/bin/python analiz/analiz.py              # birkaç saniye; çıktılar sonuclar/analiz/
make deney && ./araclar/tek_kosu hibrit 320 3 5 1 0.15
```

Analiz planı (A3 3.5 ve A3 geri bildirimi; testler iki yönlü, α = 0,05):
- **H1a gömme maliyeti:** koşu başına toplam değişen piksel (σ = 0), eşleşmiş Wilcoxon. Taşıyıcı başına PSNR yalnızca
  doluluk oranına bağlı olduğundan (danışman yorumu 23) doluluk oranıyla ve analitik değerle betimleyici raporlanır.
- **H1b gecikme:** gömme + çıkarma süresi (σ = 0), Mann-Whitney U.
- **H1c kurtarılabilirlik:** BER, eşleşmiş Wilcoxon (σ = 0,10 / 0,15 / 0,20; farkı sıfır çiftler çıkarılır, hepsi sıfırsa p = 1).
  Hibrit çökme oranı (BER > 0,40) teorik değer 1 − (1 − p)^(256k + 128) ile birlikte betimleyici.
- Holm: Aile 1 (H1a + H1b) 12, Aile 2 (H1c) 18 karşılaştırma. Etki büyüklüğü: medyan fark ve Cliff's δ (> 0: doğrudan büyük).

Sonuçlar (ayrıntı `sonuclar/analiz/rapor.txt`):

| Hipotez | Holm sonrası anlamlı | δ |
|---|---|---|
| H1a değişen piksel | 6 / 6 | her senaryoda +1,00 |
| H1b gecikme | 6 / 6 | her senaryoda +1,00 |
| H1c BER, σ = 0,10 | 3 / 6 | +0,30 … +0,93 |
| H1c BER, σ = 0,15 | 4 / 6 | −0,47 … −0,20 |
| H1c BER, σ = 0,20 | 6 / 6 | her senaryoda −1,00 |

- Taşıyıcı başına PSNR: 3.870 taşıyıcıda ölçülen ile analitik değer arasındaki en büyük fark 0,02 dB; tam dolu taşıyıcıda 51,14 dB.
- Tepe bellek ≈ 567 KB × taşıyıcı sayısı − 72 KB (R² = 0,999); tekrarlar arasında en büyük std 20 KB.

## v0.5 → v0.6: asıl deney (Aşama 5)

Dosya tabanlı kodda bir koşunun süresinin ~%99'u PNG okuma/yazmadır; gecikme ölçümü (A3 3.4) bunu içermemelidir.
Bu yüzden yöntemlerin bütün adımları bellekte yeniden kuruldu ve dosya tabanlı kodla **aynı tohumda aynı çıktıyı**
verdiği gösterildi; deney bu bellek içi kodla yapıldı.

| Dosya | Görev |
|---|---|
| `lagrange.c`, `sss.h`, `sss_decode.c` | `lagrange_katsayilari` (L_i(0) bir kez, yalnızca x'lere bağlı), `lagrange_birlestir` (bayt başına k çarpım); `sss_birlestir` bunları kullanır |
| `bellek.c`, `bellek.h` | `havuz_yukle` / `havuz_birak` (100 taşıyıcı bir kez belleğe), `bellek_gom` / `bellek_cikar`; `dogrudan_paylastir` / `dogrudan_birlestir`; `hibrit_paketle` / `hibrit_coz` (x = payın bilinen numarası). `sss_encode` / `hibrit_encode` ile aynı sırada `rand()` tüketir |
| `kosu.c`, `kosu.h` | `kosu_yap`: bir koşu tamamen bellekte (taşıyıcı ve pay seçimi → gömme → taşıyıcı başına PSNR/MSE/değişen piksel → gürültü → kurtarma → BER, kurtarılan PSNR, SHA-256); gömme ve çıkarma süresi ayrı ayrı (`clock_gettime(CLOCK_MONOTONIC)`) |
| `araclar/dogrula.c` | Pilotun 720 koşusunu `kosu_yap` ile yeniden yapar, `pilot.csv` ve `pilot_tasiyici.csv` ile satır satır karşılaştırır |
| `araclar/deney_surucu.c` | Asıl deney: 12 senaryo × σ {0; 0,10; 0,15; 0,20} × 30 tekrar = 1.440 koşu |
| `araclar/tepe_bellek.c`, `tepe_bellek.sh` | Tepe bellek: tek koşu (σ = 0, yalnızca koşunun taşıyıcıları yüklenir), Valgrind Massif altında `--stacks=yes --time-unit=B`; 12 senaryo × 5 tekrar |
| `sonuclar/deney.csv`, `deney_tasiyici.csv`, `deney_ozet.txt` | Ham sonuçlar (A3 Adım 8 alanları + taşıyıcı sayısı, değişen piksel), σ = 0'da her stego taşıyıcı (gömülen bayt, doluluk, PSNR, beklenen PSNR, MSE, değişen piksel), özet |
| `sonuclar/bellek.csv`, `sonuclar/massif/` | Tepe bellek (yığın + ek yük + yığıt), Massif ham çıktıları |
| `sonuclar/donanim.txt` | İşlemci, çekirdek, derleyici ve OpenSSL sürümü (A3 3.7: ölçümler bu ortama bağlıdır) |
| `testler/` | `lagrange_test`, `bellek_gom_test`, `bellek_dogrudan_test`, `bellek_hibrit_test` |
| `Makefile` | `make deney`, `make test_bossbase`; `make test` 17 test dosyası |

```sh
make deney
./araclar/dogrula 10            # bellek içi kod = dosya tabanlı pilot (önce make pilot && ./araclar/pilot 10 > /dev/null)
./araclar/deney_surucu 30       # ~2 dk; bilgisayar prizde, başka ağır program açık değilken (süreler ölçülür)
bash araclar/tepe_bellek.sh 5   # ~2 dk; Valgrind gerekir (sudo apt install valgrind)
```

Deney tasarımı:
- Tekrar t (1..30): **tohum = 1000 + t** (pilotun 1..10 tohumlarından ayrı: σ kararı pilottan alındı, deney ondan bağımsızdır),
  gizli görsel `gizli<t>`, gürültü tohumu tohum + 10⁶.
- Aynı tohumla doğrudan ve hibrit koşular aynı taşıyıcı başlangıcını, aynı k payı ve aynı gürültü dizisini kullanır:
  eşleşmiş karşılaştırma (Wilcoxon) için çiftler.
- Gömme süresi: paylaştırma/paketleme (AES dahil) + LSB gömme. Çıkarma süresi: LSB çıkarma + birleştirme/çözme.
  Bellek ayırma, gürültü ve ölçüm süreye dahil değildir. Ölçümden önce kaydedilmeyen iki ısınma koşusu yapılır.
- Tepe bellek ayrı koşularla ölçülür (Massif programı yavaşlatır; danışman yorumu 20), yalnızca gömme ve çıkarma (σ = 0).

Sonuçlar (30 tekrar, medyan; ayrıntı `sonuclar/deney_ozet.txt`):

| Senaryo | Taşıyıcı (D / H) | Değişen piksel (D / H) | Gömme ms (D / H) | Çıkarma ms (D / H) | Tepe bellek KB (D / H) |
|---|---|---|---|---|---|
| 32×32 (3,5) | 5 / 6 | 20.500 / 4.806 | 0,196 / 0,079 | 0,026 / 0,016 | 2.721 / 3.363 |
| 32×32 (5,8) | 8 / 9 | 32.739 / 5.186 | 0,483 / 0,114 | 0,044 / 0,026 | 4.259 / 4.893 |
| 100×100 (3,5) | 5 / 6 | 199.923 / 40.700 | 1,137 / 0,107 | 0,246 / 0,049 | 2.809 / 3.399 |
| 100×100 (5,8) | 8 / 9 | 320.178 / 41.112 | 3,850 / 0,228 | 0,459 / 0,064 | 4.392 / 4.929 |
| 320×320 (3,5) | 20 / 9 | 2.048.252 / 410.496 | 11,523 / 0,645 | 2,482 / 0,398 | 11.380 / 5.296 |
| 320×320 (5,8) | 32 / 12 | 3.277.023 / 410.888 | 37,924 / 0,759 | 4,297 / 0,410 | 18.010 / 6.832 |

Birebir kurtarma (SHA-256 eşleşmesi, 30 koşuda):

| σ | 32×32 (3,5) | 32×32 (5,8) | 100×100 (3,5) | 100×100 (5,8) | 320×320 (3,5) | 320×320 (5,8) |
|---|---|---|---|---|---|---|
| 0 | 30 / 30 | 30 / 30 | 30 / 30 | 30 / 30 | 30 / 30 | 30 / 30 |
| 0,10 | 30 / 29 | 29 / 29 | 24 / 27 | 19 / 27 | 8 / 18 | 1 / 18 |
| 0,15 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 0,20 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |

(D: doğrudan, H: hibrit; tepe bellek sütunu düzeltilmiş `bellek.csv` ile.) Gözlemler (istatistiksel sınama: v0.7):
- Hibrit yöntem her senaryoda 4–8 kat daha az piksel değiştirir ve her senaryoda daha hızlıdır (gömmede 2,5–50 kat):
  doğrudan yöntemde Shamir her bayta (bayt × n × k işlem), hibritte yalnızca 32 baytlık anahtara uygulanır.
- Taşıyıcı sayısı ve tepe bellek aynı kesişimi gösterir: 32×32 ve 100×100'de hibrit 1 taşıyıcı (%12–24 bellek) fazla,
  320×320'de 2,2–2,7 kat az taşıyıcı ve 2,1–2,6 kat az bellek. Tepe bellek ≈ 567 KB × taşıyıcı sayısı − 72 KB
  (R² = 0,999; v0.7 analizi); tekrarlar arasında neredeyse değişmez (en büyük std 20 KB), A3 3.5 gereği betimleyici raporlanır.
- σ = 0,15 ve 0,20'de iki yöntem de birebir kurtaramaz; doğrudan yöntem kademeli bozulur (medyan BER %0,8–1,6 ve %11–19),
  hibrit çöker (medyan BER %25–50: anahtar ya da nonce'taki tek bit hatası görselin tamamını kaybettirir).
- Koşu düzeyindeki ortalama PSNR hibritte, neredeyse boş anahtar payı taşıyıcıları (33 bayt, ~80 dB) nedeniyle yüksek çıkar;
  PSNR bu yüzden taşıyıcı başına doluluk oranıyla birlikte (`deney_tasiyici.csv`) raporlanacaktır (danışman yorumu 23).
- Kısıt: uygulama bütün taşıyıcıları ve stego kopyalarını aynı anda bellekte tutar; mutlak bellek değerleri bu tasarıma aittir,
  iki yöntem aynı tasarımla ölçüldüğünden göreli karşılaştırma geçerlidir.

## v0.4 → v0.5: BOSSbase hazırlığı ve ön deneme (Aşama 4)

A3 danışman geri bildirimi: "seçtiğin gürültü düzeylerinde (σ = 0,5, 1, 2) iki yöntem de büyük olasılıkla hiç kurtarma
yapamaz; kodu bitirmeden küçük bir ön denemeyle gör". Bu aşama o ön denemedir.

| Dosya | Görev |
|---|---|
| `araclar/bossbase_hazirla.py` | BOSSbase 1.01'den sabit tohumla (2026) tek çekilişte 130 kimlik: ilk 100 taşıyıcı havuzu, sonraki 30 gizli görsel (ayrık). Taşıyıcılar PGM → PNG (kayıpsız); gizli görseller Pillow 13.0.0 bicubic ile 32×32, 100×100, 320×320 |
| `input_resim/bossbase/secim.csv`, `hazirlik.txt` | Seçilen BOSSbase kimlikleri, tohum, Pillow sürümü (görsellerin kendisi depoda yok, betikle yeniden üretilir) |
| `stego.h`, `stego_encode.c`, `hibrit.c` | `tasiyici_bicimi`: taşıyıcı yolu ayarlanabilir (varsayılan deneme taşıyıcıları; pilot/deney BOSSbase havuzu) |
| `hibrit.c` | Birleştirmede x = payın bilinen numarası (gömülü numara yalnızca kontrol); doğrudan yöntemle aynı koşul |
| `araclar/pilot.c` | Ön deneme: 3 boyut × 2 eşik × σ {0; 0,10; 0,15; 0,20; 0,30; 0,50} × 2 yöntem × 10 tekrar = 720 koşu |
| `sonuclar/pilot.csv`, `pilot_tasiyici.csv`, `pilot_ozet.txt` | Ham sonuçlar (koşu başına seçilen paylar dahil), σ = 0'da her stego görselin doluluk/PSNR/beklenen PSNR/değişen piksel değeri, özet |
| `Makefile` | `make pilot`; `sonuclar/` klasörü |

```sh
~/tez_venv/bin/python araclar/bossbase_hazirla.py <BOSSbase_1.01 klasörü>   # bir kez (Python sanal ortamı, Pillow 13.0.0)
make pilot && ./araclar/pilot 10 > /dev/null                             # ~10 dk
```

Bir koşunun sırası: `srand(tohum)` → havuzdan taşıyıcı başlangıcı ve `pay_sec` (iki yöntemde aynı) → `srand(tohum)` → gömme →
`srand(tohum + 10⁶)` → gürültü (her σ aynı z dizisi, yalnızca ölçek farklı) → kurtarma → ölçüm. Tekrar t, `gizli<t>` görselini kullanır.

Ön deneme sonuçları (10 tekrar; ayrıntı `sonuclar/pilot_ozet.txt`):
- **σ = 0 kontrolü:** 12 hücrenin tamamında SHA-256 10/10; tam dolu taşıyıcılarda PSNR 51,14 dB (analitik 51,14 dB).
- **Gömme maliyeti:** hibrit yöntem her boyutta 4–8 kat daha az piksel değiştirir; taşıyıcı sayısında kesişim vardır
  (32×32 ve 100×100'de hibrit 1 taşıyıcı fazla, 320×320'de 9/12'ye karşı 20/32).
- **A3'teki σ = 0,5'te** iki yöntemin BER'i de ~%49–50 (kurtarma yok); σ = 1 ve 2 daha da kötüdür.
- **Üç rejim:** σ = 0,10'da hibrit birebir kurtarmada önde; σ = 0,15'te hibrit anahtar %50–70 olasılıkla çöker
  (çökmediğinde BER ≈ %0,09); σ = 0,20'de hibrit her koşuda çöker, doğrudan yöntemin BER'i %7 (3,5) / %18 (5,8).
- **Hibrit çöküş oranı teoriyle uyumlu** (σ = 0,15, p ≈ %0,086): (3,5) için 1 − (1−p)^(3·256+128) ≈ %54, ölçülen 17/30;
  (5,8) için ≈ %70, ölçülen 21/30. Çöküş oranı gizli görselin boyutundan bağımsızdır.

Kararlar (A4 Geri Bildirim Yanıt Tablosu'na işlenecek):
- **σ = {0 (kontrol); 0,10; 0,15; 0,20}** — bit hata olasılığı p ≈ {0; 6·10⁻⁷; 9·10⁻⁴; 1,2·10⁻²}. 12 senaryo × 4 σ × 30 tekrar = 1.440 koşu (A3 ile aynı).
- **Birincil kurtarılabilirlik ölçütleri BER ve kurtarılan PSNR**; SHA-256 yalnızca σ = 0 kontrolünde ve betimleyici birebir kurtarma oranı olarak.
- **H1c:** tohum düzeyinde eşleşmiş BER üzerinde Wilcoxon işaretli sıralar testi, Holm (2 eşik × 3 boyut × 3 σ = 18), Cliff's delta;
  hibrit çöküş oranı betimleyici olarak teorik değerle birlikte raporlanır.
- Taşıyıcı havuzu sabit (100, tohum 2026); her tekrar havuzdan kendi tohumuyla başlangıç seçer. Tekrar t, gizli görsel t'yi kullanır.

## v0.3 → v0.4: gürültü ve kurtarılabilirlik (Aşama 3)

| Dosya | Görev |
|---|---|
| `gurultu.c`, `gurultu.h` | `gauss_uret` (Box-Muller, tohumlu `rand()`), `gurultu_ekle` (yuvarla + 0–255 kırp; σ = 0'da `rand()` çağrılmaz), `gurultu_dosyaya_ekle` (PNG'ye gürültü) |
| `psnr.c` | `ber_hesapla` (XOR ile hatalı bit / toplam bit), `kurtarma_olc` (farklı bayt, BER, PSNR) |
| `deney.c`, `deney.h` | `pay_sec` (k payı tohumlu, eşit olasılıklı seçim: kısmi Fisher-Yates, sıralı), `dogrudan_gurultu_ekle`, `hibrit_gurultu_ekle` (yöntemin bütün stego dosyalarına) |
| `sss_decode.c` | `sss_birlestir`: soru sormadan birleştirme (deney ve testler için); `sss_decode` menü için aynen duruyor |
| `sss_encode.c` | `srand(time(NULL))` kaldırıldı: tohumu çağıran kod verir (A3 3.3) |
| `menu.c` | (1) tohum sorar; (8) gürültü ekle; (9) kurtarma ölçümü; çıkış (0) |
| `Makefile` | `gurultu.c`, `deney.c`; `make test` 16 test dosyası |

Bir koşunun sırası (tekrarlanabilirlik):

```
srand(tohum) → pay_sec          seçilen paylar yalnızca tohuma bağlı: iki yöntem ve her σ aynı paylarla karşılaştırılır
srand(tohum) → gömme            polinom katsayıları / AES anahtarı ve nonce
gürültü (σ)                     yöntemin BÜTÜN stego dosyalarına
kurtarma (seçilen k pay) → ölçüm (farklı bayt, BER, PSNR)
```

Gürültünün LSB'de bit hatasına dönüşmesi (1 taşıyıcı, 32.768 bayt): yuvarlanmış gürültü tek sayıysa gizli bit çevrilir,
teorik BER(σ) = Σ_{m tek} P(m−½ ≤ |σz| < m+½).

| σ | Değişen piksel | Ölçülen BER | Teorik BER |
|---|---|---|---|
| 0,2 | %1,24 | %1,24 | %1,24 |
| 0,3 | %9,56 | %9,56 | %9,56 |
| 0,5 | %31,85 | %31,58 | %31,46 |
| 1,0 | %61,80 | %49,61 | %49,54 |

İlk karşılaştırma (Mona Lisa 320×320 gri, (3,5), tohum 2026, seçilen paylar {2, 3, 4}):

| σ | Doğrudan BER | Doğrudan PSNR | Doğrudan farklı bayt | Hibrit BER | Hibrit PSNR | Hibrit farklı bayt |
|---|---|---|---|---|---|---|
| 0,00 | %0 | sonsuz | 0 | %0 | sonsuz | 0 |
| 0,10 | %0,001 | 54,96 dB | 2 | %0 | sonsuz | 0 |
| 0,15 | %0,832 | 24,38 dB | 2.079 | %0,085 | 35,54 dB | 693 |
| 0,20 | %10,861 | 13,34 dB | 26.326 | %49,893 | 6,88 dB | 101.968 |
| 0,30 | %43,423 | 7,41 dB | 92.551 | %49,988 | 6,88 dB | 101.985 |

(σ = 0,30 hibrit satırı v0.5'teki x düzeltmesinden sonraki değerdir.)

Gözlemler (tek koşu; olasılıklar Aşama 5'te çok tohumla ölçülecek):
- **Doğrudan yöntem kademeli bozulur.** Bir gizli bayt, k payın 8k bitinden biri bozulursa yanlış çıkar:
  yanlış bayt oranı 1 − (1 − p)^(8k) (σ = 0,15: ölçülen %2,03 / teorik %2,04; σ = 0,20: %25,71 / %25,91).
- **Hibrit yöntem "ya hep ya hiç" davranır.** Anahtar doğru çözülürse CTR bit hatalarını yaymadığından BER ≈ p'dir
  (σ = 0,15'te doğrudan yöntemden ~10 kat düşük). Ancak k × 33 bayt anahtar payı ve 16 bayt nonce tek hata noktasıdır:
  bunlara isabet eden tek bit görselin tamamını kaybettirir (BER ≈ %50). (3,5) için anahtarın doğru çıkma olasılığı
  yaklaşık σ = 0,10'da ~%99,9, σ = 0,15'te ~%45–50, σ = 0,20'de ~%0'dır.
- Bu nedenle iki yöntemin ayrıştığı aralık **σ ≈ 0,10–0,20**'dir; σ ≥ 0,2'de hibrit yöntem her koşuda çöker.

## v0.2 → v0.3: hibrit yöntem (Aşama 2)

Hibrit kurgu (A3 3.2, Kurgu B): gizli görsel AES-256-CTR ile şifrelenir, şifreli paket **bir kez** LSB ile gömülür;
Shamir (k, n) yalnızca 32 baytlık anahtara uygulanır ve her anahtar payı ayrı bir taşıyıcıya gömülür.

```
paket        = nonce (16 B) | AES-256-CTR(anahtar, nonce, gizli görsel)     320×320 → 102.416 B → 4 taşıyıcı
anahtar payı = pay numarası x (1 B) | 32 baytın f(x) değerleri (32 B)       33 B → 1 taşıyıcı (n adet)
```

| Dosya | Görev |
|---|---|
| `aes.c`, `aes.h` | `aes_ctr` (OpenSSL EVP, AES-256-CTR; şifreleme ve çözme aynı işlem), `sha256_hesapla`, `anahtar_nonce_uret` |
| `hibrit.c`, `hibrit.h` | `anahtar_paylastir` / `anahtar_birlestir` (32 baytlık anahtara GF(2⁸) Shamir), `hibrit_veri_gom` / `hibrit_veri_cikar` (bayt dizisini taşıyıcılara bölerek gömme/çıkarma), `hibrit_encode`, `hibrit_decode` |
| `menu.c` | (6) Hibrit Encryption, (7) Hibrit Decryption; çıkış (8) |
| `Makefile` | `aes.c`, `hibrit.c`, `-lcrypto`; `make test` 9 test dosyasının hepsini çalıştırır |

Taşıyıcı sayısı (320×320 gizli görsel, A3 Tablo 2):

| Eşik | Doğrudan | Hibrit |
|---|---|---|
| (3,5) | 5 × 4 = 20 | 4 + 5 = 9 |
| (5,8) | 8 × 4 = 32 | 4 + 8 = 12 |

Notlar:
- Anahtar ve nonce tohumlu `rand()` ile üretilir (`srand(tohum)` çağıran kodda; menü tohumu sorar). Bu, deneyin
  tekrarlanabilirliği içindir (A3 3.3); gerçek bir uygulamada kriptografik üreteç (OpenSSL `RAND_bytes`) kullanılmalıdır.
- Menü, kurtarmada yalnızca son hibrit gömmenin 1..n pay numaralarını kabul eder; eşikten az pay girilirse uyarır
  ama kurtarmayı dener (eşik güvenliğinin gösterimi için).
- Kurtarmada pay dosyasındaki numara ile istenen numara uyuşmazsa yalnızca uyarı verilir: Aşama 3'te gürültü bu
  baytı bozabilir ve BER/PSNR ölçümü için yine de bir çıktı üretilmelidir.

## v0.1 → v0.2 değişiklikleri

| v0.1 | v0.2 | Neden |
|---|---|---|
| Shamir mod 251; 250'den büyük pikseller 250'ye kırpılıyordu | GF(2⁸) aritmetiği (indirgeme polinomu x⁸+x⁴+x³+x+1 = 0x11B); toplama/çıkarma XOR, çarpma kaydır-XOR, ters Fermat (a²⁵⁴) | 0–255 arasının tamamı kayıpsız; gürültüsüz koşulda %100 kurtarma (A3 3.1) |
| Katsayılar `rand() % 2000 + 1` | Katsayılar 0–255 arası bayt | GF(2⁸) elemanı olmalı |
| RGB görseller, kanal başına 2 bit LSB | 8 bit gri görseller, piksel başına 1 bit LSB (`BIT_SAYISI`) | A3 3.2; taşıyıcı başına 32.768 bayt |
| Gizli görselin boyutu taşıyıcının ilk 12 baytına yazılıyordu | Boyut başlığı yok; boyut menüden aktarılır | Taşıyıcı kapasitesi tam 32.768 bayt (A3 Tablo 2) |
| Bir pay tek taşıyıcıya | Pay gerektiği kadar taşıyıcıya bölünür (320×320 → 4 taşıyıcı; (3,5) → 20 taşıyıcı) | A3 Tablo 2 |
| Gömme/çıkarma dosya işleriyle iç içe | `stego_gomme` / `stego_cikarma` dosyadan bağımsız; değişen piksel sayısını döndürür | Süre ölçümü ve toplam gömme maliyeti (danışman geri bildirimi) |
| PSNR sabit iki dosya, RGB | `psnr(yol1, yol2)` gri; `psnr_hesapla` (bellekte), `beklenen_psnr(φ)` = 10·log10(255² / 0,5φ) | PSNR doluluk oranıyla raporlanır ve analitik değerle kontrol edilir (danışman geri bildirimi) |

## Doğrulama (v0.6)

- Lagrange ön hesabı: her seçimde eski `lagrange_interpolasyon` ile aynı sonuç; 320×320 (5,8) birleştirme 18–25 kat hızlı
  (iki ölçüm: 129,6 → 5,2 ms ve 63,6 → 3,6 ms; mutlak süre makinenin o anki durumuna bağlı)
- Bellekte gömme: `bellek_gom` çıktıları dosya tabanlı `hibrit_veri_gom` PNG'leriyle piksel piksel aynı
- `dogrudan_paylastir`: aynı tohumda `sss_encode` PNG paylarıyla bayt bayt aynı ve `rand()` dizisinde aynı yerde durur;
  (3,5)'in 10 ve (5,8)'in 56 k'lı grubu birebir; tam zincir (paylaştır → göm → çıkar → birleştir) birebir
- `hibrit_paketle` / `hibrit_coz`: paket, anahtar payları ve stego görseller `hibrit_encode` çıktılarıyla aynı;
  bütün k'lı gruplar birebir; x baytı bozuk paylarla da birebir (x düzeltmesi)
- `kosu_yap`: pilotun 720 koşusu (`pilot.csv`, 721 satır) ve 1.290 taşıyıcı satırı (`pilot_tasiyici.csv`) bellekte birebir aynı;
  720 koşu dosya tabanlı ~10 dk, bellekte ~1–2 dk
- Valgrind: bellek içi testlerde bellek hatası ve sızıntı yok

## Doğrulama (v0.4)

- Box-Muller: 1.000.000 sayıda ortalama 0,0007, standart sapma 1,0002; ±1/±2/±3 içinde %68,25 / %95,44 / %99,727 (normal: %68,27 / %95,45 / %99,73)
- Gürültü: değişen piksel oranı teorik 2·(1 − Φ(0,5/σ)) ile uyumlu (σ = 0,2: %1,23 / %1,24; σ = 0,3: %9,54 / %9,56; σ = 1: %61,77 / %61,71); ortalama kayma 0; kırpma; σ = 0'da `rand()` çağrılmaz
- BER: bilinen örnekler (1/32, 4/32, 1, 0,5) ve yukarıdaki teorik BER tablosu
- Dosyaya gürültü: PNG kayıpsız; dosyaya eklenen gürültü, bellekte aynı tohumla eklenenle birebir aynı
- Pay seçimi: (3,5)'in 10 ve (5,8)'in 56 k'lı grubu eşit sıklıkta (ki-kare); aynı tohum → aynı seçim
- `sss_birlestir`: (3,5) her seçimde 0 farklı bayt; tam zincir (paylaştır → 20 taşıyıcı → çıkar → birleştir) 0 farklı bayt
- Gürültülü kurtarma: yukarıdaki tablo; doğrudan yöntemin yanlış bayt oranı teorik formülle uyumlu

## Doğrulama (v0.3)

- AES-256-CTR: NIST SP 800-38A F.5.5 test vektörü; 102.400 baytta şifrele → çöz birebir; şifreli verinin açık veriyle
  aynı bayt oranı %0,40 (şans ~%0,39); şifreli veride 1 bit hata çözülen veride yalnızca aynı biti bozar (CTR)
- SHA-256: FIPS 180-2 ("abc") test vektörü
- Anahtar üretimi: aynı tohum → aynı anahtar ve nonce; farklı tohum → farklı
- Anahtar paylaştırma: (3,5)'in 10 ve (5,8)'in 56 k'lı pay grubunun hepsi 32 baytlık anahtarı birebir verir; k−1 payla bulunamaz
- Hibrit uçtan uca (320×320, tohum 2026): (3,5) 9 taşıyıcı, (5,8) 12 taşıyıcı; doğru k payla 0 farklı bayt ve aynı SHA-256;
  k−1 payla çözülen görselin baytlarının ~%99,6'sı hatalı (PSNR ≈ 6,85 dB)
- PSNR: paket taşıyıcılarında 51,13–51,14 dB ve 60,16 dB, anahtar payı taşıyıcılarında 80,7–81,5 dB (analitik 81,11 dB)
- Menü (make ile derlenmiş program): doğrudan (3,5) 20 taşıyıcı ve hibrit (3,5) 9 taşıyıcı, ikisinde de PSNR = sonsuz

## Doğrulama (v0.2)

- GF(2⁸): 65.536 çarpım, FIPS-197 örnekleri (0x57·0x83 = 0xC1), 255 elemanın tersi
- Shamir: (3,5) ve (5,8), 0–255 arası her bayt değeri ve her k'lı pay grubu birebir; eşik altında şans düzeyi
- LSB: çıkarılan veri birebir; piksel değişimi en fazla ±1; değişen piksel ≈ %50
- PSNR: tam dolu taşıyıcıda 51,12–51,16 dB (analitik 51,14 dB); %12,5 dolu taşıyıcıda 60,16–60,19 dB (analitik 60,17 dB)
- Uçtan uca: 320×320 gri gizli görsel, (3,5), 20 taşıyıcı, 1-3-5. paylarla kurtarma → MSE = 0 (birebir)

## Derleme ve çalıştırma

Gereken: gcc, make, OpenSSL geliştirme paketi (`sudo apt install libssl-dev`; OpenSSL 3.0.13 ile denendi);
tepe bellek ölçümü için Valgrind (`sudo apt install valgrind`); BOSSbase hazırlığı için Python 3 ve Pillow.

```sh
make            # shadowweaver (menü) ve karsilastir
make test       # 17 test dosyası (BOSSbase gerekmez; gurultulu_kurtarma ~20 sn)
make test_bossbase  # bellek içi boru hattı testleri (Aşama 5; BOSSbase havuzu gerekir)
make pilot      # Aşama 4 ön deneme programı
make deney      # Aşama 5 araçları: dogrula, deney_surucu, tepe_bellek, tek_kosu
make temizle    # derlenmiş programları ve ara_resim/, output_resim/ içeriğini siler (sonuclar/ kalır)
./shadowweaver
./karsilastir input_resim/mona_320.png output_resim/sss_decode_image.png
```

Menü:
- Doğrudan yöntem: (1) gizli görseli paylara böl (n, k, tohum) → (2) payları taşıyıcılara göm → (3) stegolardan payları çıkar → (4) k payla birleştir
- Hibrit yöntem: (6) şifrele, anahtarı paylaştır ve göm (n, k, tohum) → (7) seçilen k anahtar payıyla kurtar
- Gürültü: (2) ya da (6)'dan sonra (8) yöntemi, σ'yı ve tohumu seç → kurtar → (9) farklı bayt, BER, PSNR.
  (8) aynı stego görsellere iki kez uygulanırsa gürültü birikir; temiz başlamak için (2) ya da (6) yeniden çalıştırılır.
- (5) iki görselin PSNR'ı · (0) çıkış

## Dosyalar

| Dosya | Görev |
|---|---|
| `moduler_aritmetik.c` | GF(2⁸) toplama, çıkarma, çarpma, ters |
| `sss_polinom.c`, `sss_encode.c` | Shamir paylaştırma |
| `lagrange.c`, `sss_decode.c` | Lagrange ile f(0) (katsayılar bir kez hesaplanır); `sss_decode` (menü), `sss_birlestir` (otomatik) |
| `stego_encode.c` | `stego_gomme` (1 bit LSB, değişen piksel sayısı), payı taşıyıcılara bölerek gömme |
| `stego_decode.c` | `stego_cikarma`, parçaları toplayıp payı yeniden kurma |
| `psnr.c` | MSE, PSNR, analitik PSNR, BER, kurtarma ölçümü |
| `aes.c` | AES-256-CTR, SHA-256, anahtar ve nonce üretimi (OpenSSL) |
| `hibrit.c` | Hibrit gömme ve kurtarma (anahtar paylaştırma, paket gömme) |
| `gurultu.c` | Box-Muller, Gauss gürültüsü (bellekte ve dosyada) |
| `deney.c` | Pay seçimi, yöntemlerin stego dosyalarına gürültü |
| `bellek.c` | Taşıyıcı havuzu, bellekte gömme/çıkarma, iki yöntemin bellek içi paylaştırma ve kurtarması |
| `kosu.c` | Bir deney koşusu (bellekte): gömme, kalite, gürültü, kurtarma, ölçüm ve süre |
| `araclar/` | `bossbase_hazirla.py` (BOSSbase hazırlığı), `pilot.c` (ön deneme), `dogrula.c` (bellek içi = dosya tabanlı), `deney_surucu.c` (asıl deney), `tepe_bellek.c` / `.sh` (Massif), `tek_kosu.c` (tek koşu gösterimi) |
| `analiz/` | `analiz.py`: istatistik analizi, tablolar ve şekiller → `sonuclar/analiz/` |
| `sonuclar/` | Ham CSV çıktıları ve özetler |
| `menu.c`, `main.c` | Etkileşimli menü (0–9) |
| `karsilastir.c` | İki görseli bayt bayt karşılaştırma aracı |
| `testler/` | Birim testleri (`aritmetik`, `sss`, `stego`, `aes`, `anahtar`, `hibrit`, `hibrit_gom`, `hibrit_encode`, `hibrit_decode`, `gauss`, `gurultu`, `ber`, `gurultu_dosya`, `pay_sec`, `sss_birlestir`, `gurultulu_kurtarma`, `lagrange`; BOSSbase ile: `bellek_gom`, `bellek_dogrudan`, `bellek_hibrit`) |
| `stb_image.h`, `stb_image_write.h` | Görsel okuma/yazma (Sean Barrett, kamu malı / MIT) |

`input_resim/tasiyici512/` altındaki taşıyıcılar ve `mona_320.png` yalnızca menü ve birim testleri içindir (doğa fotoğraflarından 512×512 gri).
Ön deneme ve deneyde taşıyıcılar ve gizli görseller BOSSbase 1.01'den alınır (Bas vd., 2011; https://dde.binghamton.edu/download/ImageDB/BOSSbase_1.01.zip);
seçilen kimlikler `input_resim/bossbase/secim.csv` dosyasındadır.
