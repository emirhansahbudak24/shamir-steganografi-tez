# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — derleme dosyası
CC     = gcc
CFLAGS = -std=c11 -Wall -O2 -Wno-unused-result
LDLIBS = -lm
CRYPTO = -lcrypto

# Aşama 1: doğrudan yöntem
KAYNAK = main.c menu.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c \
         moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c

# Aşama 2: hibrit yöntem (AES-256-CTR + Shamir)
HIBRIT = aes.c hibrit.c

# Aşama 3: gürültü ve deney yardımcıları
GURULTU = gurultu.c deney.c

# hibrit testlerinin ortak kaynakları (menü ve sss_encode/decode hariç)
HIBRIT_TEST = hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c \
              stego_encode.c stego_decode.c psnr.c

# Aşama 3 testlerinin ortak kaynakları: menü (main.c, menu.c) dışındaki her şey
TUM = sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c \
      stego_encode.c stego_decode.c psnr.c aes.c hibrit.c gurultu.c deney.c

# make            -> menü programı ve karşılaştırma aracı
all: klasorler shadowweaver karsilastir

# make pilot      -> Aşama 4 ön deneme programı (BOSSbase havuzu: araclar/bossbase_hazirla.py ile hazırlanır)
#                    çalıştırma: ./araclar/pilot 10 > /dev/null   (özet: sonuclar/pilot_ozet.txt)
pilot: klasorler araclar/pilot.c $(TUM) *.h
	$(CC) $(CFLAGS) -I. -o araclar/pilot araclar/pilot.c $(TUM) $(CRYPTO) $(LDLIBS)

shadowweaver: $(KAYNAK) $(HIBRIT) $(GURULTU) *.h
	$(CC) $(CFLAGS) -o $@ $(KAYNAK) $(HIBRIT) $(GURULTU) $(CRYPTO) $(LDLIBS)

# karsilastir: iki gri görseli bayt bayt karşılaştırır (farklı bayt, BER, MSE, PSNR)
karsilastir: karsilastir.c stb_impl.c
	$(CC) $(CFLAGS) -o $@ karsilastir.c stb_impl.c $(LDLIBS)

# make test       -> birim testlerini derler ve çalıştırır (16 test dosyası; sonuncusu ~20 sn sürer)
# (stb gövdesi psnr.c'de; psnr.c kullanan testlere stb_impl.c eklenmez)
test: klasorler
	$(CC) $(CFLAGS) -I. -o testler/aritmetik_test testler/aritmetik_test.c moduler_aritmetik.c
	$(CC) $(CFLAGS) -I. -o testler/sss_test testler/sss_test.c sss_polinom.c lagrange.c moduler_aritmetik.c stb_impl.c $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/stego_test testler/stego_test.c stego_encode.c stego_decode.c psnr.c $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/aes_test testler/aes_test.c aes.c $(CRYPTO)
	$(CC) $(CFLAGS) -I. -o testler/anahtar_test testler/anahtar_test.c aes.c $(CRYPTO)
	$(CC) $(CFLAGS) -I. -o testler/hibrit_test testler/hibrit_test.c $(HIBRIT_TEST) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/hibrit_gom_test testler/hibrit_gom_test.c $(HIBRIT_TEST) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/hibrit_encode_test testler/hibrit_encode_test.c $(HIBRIT_TEST) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/hibrit_decode_test testler/hibrit_decode_test.c $(HIBRIT_TEST) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/gauss_test testler/gauss_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/gurultu_test testler/gurultu_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/ber_test testler/ber_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/gurultu_dosya_test testler/gurultu_dosya_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/pay_sec_test testler/pay_sec_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/sss_birlestir_test testler/sss_birlestir_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/gurultulu_kurtarma_test testler/gurultulu_kurtarma_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	./testler/aritmetik_test
	./testler/sss_test
	./testler/stego_test
	./testler/aes_test
	./testler/anahtar_test
	./testler/hibrit_test
	./testler/hibrit_gom_test
	./testler/hibrit_encode_test
	./testler/hibrit_decode_test
	./testler/gauss_test
	./testler/gurultu_test
	./testler/ber_test
	./testler/gurultu_dosya_test
	./testler/pay_sec_test
	./testler/sss_birlestir_test
	./testler/gurultulu_kurtarma_test

# GitHub boş klasörleri saklamadığı için çıktı klasörleri burada oluşturulur
klasorler:
	mkdir -p ara_resim output_resim sonuclar

temizle:
	rm -f shadowweaver karsilastir testler/*_test araclar/pilot
	rm -f ara_resim/*.png output_resim/*.png

.PHONY: all test pilot klasorler temizle
