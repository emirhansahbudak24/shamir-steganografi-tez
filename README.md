# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — Steganografik Performans ve Kurtarılabilirlik (C)

KTÜ YBS bitirme projesi · Emirhan ŞAHBUDAK (435819) · Danışman: Mustafa Bilgehan İMAMOĞLU

Deneyin veri toplama aracıdır. Yöntem: A3 yöntem planı (Bölüm 3) ve danışman geri bildirimi.
İlk sürüm (mod 251 Shamir, RGB, 2 bit LSB) `v0.1-a3` etiketinde korunmaktadır.
Aşama 1 (doğrudan yöntem) `v0.2`, Aşama 2 (hibrit yöntem) `v0.3`, Aşama 3 (gürültü ve kurtarılabilirlik) `v0.4`, Aşama 4 (BOSSbase hazırlığı ve ön deneme) `v0.5` etiketindedir.

## Durum

| Aşama | İçerik | Durum |
|---|---|---|
| 1 | Kayıpsız Shamir (GF(2⁸)), 8 bit gri görsel, 1 bit LSB, çoklu taşıyıcı, PSNR ve analitik kontrol | ✔ v0.2 |
| 2 | AES-256-CTR (OpenSSL) ve hibrit kurgu (Kurgu B), SHA-256, menü ve `make test` | ✔ v0.3 |
| 3 | Gauss gürültüsü (Box-Muller), BER, kurtarılan PSNR, tohumlu pay seçimi | ✔ v0.4 |
| 4 | BOSSbase hazırlığı (100 taşıyıcı, 30 ayrık gizli görsel), ön deneme (720 koşu): PSNR 51,14 dB kontrolü, σ = {0; 0,10; 0,15; 0,20} kararı | ✔ v0.5 |
| 5 | Toplu deney (1.440 koşu), CSV, gecikme; bellek Massif ile ayrı koşuda (`--stacks=yes`) | — |
| 6 | İstatistik analizi (Python, SciPy) | — |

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

Gereken: gcc, make, OpenSSL geliştirme paketi (`sudo apt install libssl-dev`; OpenSSL 3.0.13 ile denendi).

```sh
make            # shadowweaver (menü) ve karsilastir
make test       # 16 test dosyası (Aşama 1, 2 ve 3; sonuncusu ~20 sn)
make pilot      # Aşama 4 ön deneme programı
make temizle    # derlenmiş programları ve ara_resim/, output_resim/ içeriğini siler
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
| `lagrange.c`, `sss_decode.c` | Lagrange ile f(0); `sss_decode` (menü), `sss_birlestir` (otomatik) |
| `stego_encode.c` | `stego_gomme` (1 bit LSB, değişen piksel sayısı), payı taşıyıcılara bölerek gömme |
| `stego_decode.c` | `stego_cikarma`, parçaları toplayıp payı yeniden kurma |
| `psnr.c` | MSE, PSNR, analitik PSNR, BER, kurtarma ölçümü |
| `aes.c` | AES-256-CTR, SHA-256, anahtar ve nonce üretimi (OpenSSL) |
| `hibrit.c` | Hibrit gömme ve kurtarma (anahtar paylaştırma, paket gömme) |
| `gurultu.c` | Box-Muller, Gauss gürültüsü (bellekte ve dosyada) |
| `deney.c` | Pay seçimi, yöntemlerin stego dosyalarına gürültü |
| `araclar/` | `bossbase_hazirla.py` (BOSSbase hazırlığı), `pilot.c` (ön deneme) |
| `sonuclar/` | Ham CSV çıktıları ve özetler |
| `menu.c`, `main.c` | Etkileşimli menü (0–9) |
| `karsilastir.c` | İki görseli bayt bayt karşılaştırma aracı |
| `testler/` | Birim testleri (`aritmetik`, `sss`, `stego`, `aes`, `anahtar`, `hibrit`, `hibrit_gom`, `hibrit_encode`, `hibrit_decode`, `gauss`, `gurultu`, `ber`, `gurultu_dosya`, `pay_sec`, `sss_birlestir`, `gurultulu_kurtarma`) |
| `stb_image.h`, `stb_image_write.h` | Görsel okuma/yazma (Sean Barrett, kamu malı / MIT) |

`input_resim/tasiyici512/` altındaki taşıyıcılar ve `mona_320.png` yalnızca deneme içindir (doğa fotoğraflarından 512×512 gri).
Deneyde taşıyıcılar ve gizli görseller BOSSbase 1.01'den alınacaktır (Bas vd., 2011).
