# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — Steganografik Performans ve Kurtarılabilirlik (C)

KTÜ YBS bitirme projesi · Emirhan ŞAHBUDAK (435819) · Danışman: Mustafa Bilgehan İMAMOĞLU

Deneyin veri toplama aracıdır. Yöntem: A3 yöntem planı (Bölüm 3) ve danışman geri bildirimi.
İlk sürüm (mod 251 Shamir, RGB, 2 bit LSB) `v0.1-a3` etiketinde korunmaktadır.
Aşama 1 (doğrudan yöntem) `v0.2`, Aşama 2 (hibrit yöntem) `v0.3` etiketindedir.

## Durum

| Aşama | İçerik | Durum |
|---|---|---|
| 1 | Kayıpsız Shamir (GF(2⁸)), 8 bit gri görsel, 1 bit LSB, çoklu taşıyıcı, PSNR ve analitik kontrol | ✔ v0.2 |
| 2 | AES-256-CTR (OpenSSL) ve hibrit kurgu (Kurgu B), SHA-256, menü ve `make test` | ✔ v0.3 |
| 3 | Gauss gürültüsü (Box-Muller), BER, kurtarılan PSNR | — |
| 4 | Ön deneme: PSNR ≈ 51,1 dB kontrolü, σ düzeylerinin seçimi | — |
| 5 | Toplu deney (1.440 koşu), CSV, gecikme; bellek Massif ile ayrı koşuda (`--stacks=yes`) | — |
| 6 | İstatistik analizi (Python, SciPy) | — |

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
make test       # 9 test dosyası (Aşama 1 ve 2)
make temizle    # derlenmiş programları ve ara_resim/, output_resim/ içeriğini siler
./shadowweaver
./karsilastir input_resim/mona_320.png output_resim/sss_decode_image.png
```

Menü:
- Doğrudan yöntem: (1) gizli görseli paylara böl → (2) payları taşıyıcılara göm → (3) stegolardan payları çıkar → (4) k payla birleştir
- Hibrit yöntem: (6) şifrele, anahtarı paylaştır ve göm (n, k, tohum) → (7) seçilen k anahtar payıyla kurtar
- (5) iki görselin PSNR'ı · (8) çıkış

## Dosyalar

| Dosya | Görev |
|---|---|
| `moduler_aritmetik.c` | GF(2⁸) toplama, çıkarma, çarpma, ters |
| `sss_polinom.c`, `sss_encode.c` | Shamir paylaştırma |
| `lagrange.c`, `sss_decode.c` | Lagrange ile f(0), birleştirme |
| `stego_encode.c` | `stego_gomme` (1 bit LSB, değişen piksel sayısı), payı taşıyıcılara bölerek gömme |
| `stego_decode.c` | `stego_cikarma`, parçaları toplayıp payı yeniden kurma |
| `psnr.c` | MSE, PSNR, analitik PSNR |
| `aes.c` | AES-256-CTR, SHA-256, anahtar ve nonce üretimi (OpenSSL) |
| `hibrit.c` | Hibrit gömme ve kurtarma (anahtar paylaştırma, paket gömme) |
| `menu.c`, `main.c` | Etkileşimli menü |
| `karsilastir.c` | İki görseli bayt bayt karşılaştırma aracı |
| `testler/` | Birim testleri (`aritmetik`, `sss`, `stego`, `aes`, `anahtar`, `hibrit`, `hibrit_gom`, `hibrit_encode`, `hibrit_decode`) |
| `stb_image.h`, `stb_image_write.h` | Görsel okuma/yazma (Sean Barrett, kamu malı / MIT) |

`input_resim/tasiyici512/` altındaki taşıyıcılar ve `mona_320.png` yalnızca deneme içindir (doğa fotoğraflarından 512×512 gri).
Deneyde taşıyıcılar ve gizli görseller BOSSbase 1.01'den alınacaktır (Bas vd., 2011).
