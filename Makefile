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

# hibrit testlerinin ortak kaynakları (menü ve sss_encode/decode hariç)
HIBRIT_TEST = hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c \
              stego_encode.c stego_decode.c psnr.c

# make            -> menü programı ve karşılaştırma aracı
all: klasorler shadowweaver karsilastir

shadowweaver: $(KAYNAK) $(HIBRIT) *.h
	$(CC) $(CFLAGS) -o $@ $(KAYNAK) $(HIBRIT) $(CRYPTO) $(LDLIBS)

# karsilastir: iki gri görseli bayt bayt karşılaştırır (farklı bayt, BER, MSE, PSNR)
karsilastir: karsilastir.c stb_impl.c
	$(CC) $(CFLAGS) -o $@ karsilastir.c stb_impl.c $(LDLIBS)

# make test       -> birim testlerini derler ve çalıştırır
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
	./testler/aritmetik_test
	./testler/sss_test
	./testler/stego_test
	./testler/aes_test
	./testler/anahtar_test
	./testler/hibrit_test
	./testler/hibrit_gom_test
	./testler/hibrit_encode_test
	./testler/hibrit_decode_test

# GitHub boş klasörleri saklamadığı için çıktı klasörleri burada oluşturulur
klasorler:
	mkdir -p ara_resim output_resim

temizle:
	rm -f shadowweaver karsilastir testler/*_test
	rm -f ara_resim/*.png output_resim/*.png

.PHONY: all test klasorler temizle
