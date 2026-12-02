# ShadowWeaver — Shamir Gizli Paylaşımı ve LSB Steganografi (C)

KTÜ YBS bitirme projesi: *Doğrudan ve Hibrit Shamir Gizli Paylaşım Yöntemlerinin Steganografik Performans ve Kurtarılabilirlik Analizi*
Emirhan ŞAHBUDAK (435819) · Danışman: Mustafa Bilgehan İMAMOĞLU

## Bu sürümün durumu (v0.1, A3 ara rapor dönemi)

Bu, deney aracının **ilk hâlidir**. A4 sürecinde aşağıdaki yönlerde değiştirilecektir:

| Bu sürümde | Hedef (A3 raporundaki yöntem) |
|---|---|
| Shamir, mod 251 asal cisminde; 250'den büyük piksel değerleri 250'ye kırpılır | GF(2⁸) aritmetiği (indirgeme polinomu 0x11B), kayıpsız |
| RGB görseller, kanal başına 2 bit LSB | 8 bit gri görseller, piksel başına 1 bit LSB |
| Taşıyıcılar farklı boyutlarda JPG doğa fotoğrafları | BOSSbase 512×512 gri görseller |
| Yalnızca doğrudan Shamir | Doğrudan SSS ve hibrit AES-256-CTR + SSS |
| Etkileşimli menü | Komut satırından toplu deney, sonuçlar CSV'ye |
| PSNR (gizli görsel) | Gömme maliyeti, doluluk oranlı PSNR, gecikme, tepe bellek, BER, kurtarılan PSNR, SHA-256 (σ = 0) |

## Derleme ve çalıştırma

```sh
make klasorler
make
./shadowweaver
```

Menü sırası: (1) gizli görseli paylara böl → (2) payları `input_resim/dogaN.jpg` örtülerine göm →
(3) stego görsellerden payları çıkar → (4) k payla gizli görseli birleştir → (5) PSNR.

## Dosyalar

- `sss_encode.c`, `sss_polinom.c`, `sss_decode.c`, `lagrange.c`, `moduler_aritmetik.c` — Shamir paylaşımı ve Lagrange ile geri birleştirme (mod 251)
- `stego_encode.c`, `stego_decode.c` — LSB gömme/çıkarma (ilk 12 bayt: gizli görselin genişlik ve yüksekliği)
- `psnr.c` — MSE ve PSNR
- `stb_image.h`, `stb_image_write.h` — görsel okuma/yazma (Sean Barrett, kamu malı / MIT)
