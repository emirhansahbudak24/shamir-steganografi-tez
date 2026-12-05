# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — Steganografik Performans ve Kurtarılabilirlik (C)

KTÜ YBS bitirme projesi · Emirhan ŞAHBUDAK (435819) · Danışman: Mustafa Bilgehan İMAMOĞLU

Deneyin veri toplama aracıdır. Yöntem: A3 yöntem planı (Bölüm 3) ve danışman geri bildirimi.
İlk sürüm (mod 251 Shamir, RGB, 2 bit LSB) `v0.1-a3` etiketinde korunmaktadır.

## Durum

| Aşama | İçerik | Durum |
|---|---|---|
| 1 | Kayıpsız Shamir (GF(2⁸)), 8 bit gri görsel, 1 bit LSB, çoklu taşıyıcı, PSNR ve analitik kontrol | ✔ v0.2 |
| 2 | AES-256-CTR (OpenSSL) ve hibrit kurgu, SHA-256 | — |
| 3 | Gauss gürültüsü (Box-Muller), BER, kurtarılan PSNR | — |
| 4 | Ön deneme: PSNR ≈ 51,1 dB kontrolü, σ düzeylerinin seçimi | — |
| 5 | Toplu deney (1.440 koşu), CSV, gecikme; bellek Massif ile ayrı koşuda (`--stacks=yes`) | — |
| 6 | İstatistik analizi (Python, SciPy) | — |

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

## Doğrulama (v0.2)

- GF(2⁸): 65.536 çarpım, FIPS-197 örnekleri (0x57·0x83 = 0xC1), 255 elemanın tersi
- Shamir: (3,5) ve (5,8), 0–255 arası her bayt değeri ve her k'lı pay grubu birebir; eşik altında şans düzeyi
- LSB: çıkarılan veri birebir; piksel değişimi en fazla ±1; değişen piksel ≈ %50
- PSNR: tam dolu taşıyıcıda 51,12–51,16 dB (analitik 51,14 dB); %12,5 dolu taşıyıcıda 60,16–60,19 dB (analitik 60,17 dB)
- Uçtan uca: 320×320 gri gizli görsel, (3,5), 20 taşıyıcı, 1-3-5. paylarla kurtarma → MSE = 0 (birebir)

## Derleme ve çalıştırma

```sh
make            # shadowweaver (menü) ve karsilastir
make test       # birim testleri (testler/ klasörü)
./shadowweaver
./karsilastir input_resim/mona_320.png output_resim/sss_decode_image.png
```

Menü sırası: (1) gizli görseli paylara böl → (2) payları taşıyıcılara göm → (3) stegolardan payları çıkar →
(4) k payla birleştir → (5) iki görselin PSNR'ı.

## Dosyalar

| Dosya | Görev |
|---|---|
| `moduler_aritmetik.c` | GF(2⁸) toplama, çıkarma, çarpma, ters |
| `sss_polinom.c`, `sss_encode.c` | Shamir paylaştırma |
| `lagrange.c`, `sss_decode.c` | Lagrange ile f(0), birleştirme |
| `stego_encode.c` | `stego_gomme` (1 bit LSB, değişen piksel sayısı), payı taşıyıcılara bölerek gömme |
| `stego_decode.c` | `stego_cikarma`, parçaları toplayıp payı yeniden kurma |
| `psnr.c` | MSE, PSNR, analitik PSNR |
| `menu.c`, `main.c` | Etkileşimli menü |
| `karsilastir.c` | İki görseli bayt bayt karşılaştırma aracı |
| `testler/` | Birim testleri |
| `stb_image.h`, `stb_image_write.h` | Görsel okuma/yazma (Sean Barrett, kamu malı / MIT) |

`input_resim/tasiyici512/` altındaki taşıyıcılar ve `mona_320.png` yalnızca deneme içindir (doğa fotoğraflarından 512×512 gri).
Deneyde taşıyıcılar ve gizli görseller BOSSbase 1.01'den alınacaktır (Bas vd., 2011).
