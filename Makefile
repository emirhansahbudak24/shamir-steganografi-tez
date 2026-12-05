# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — derleme dosyası
CC     = gcc
CFLAGS = -std=c11 -Wall -O2
LDLIBS = -lm

KAYNAK = main.c menu.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c \
         moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c

# make            -> menü programı ve karşılaştırma aracı
all: klasorler shadowweaver karsilastir

shadowweaver: $(KAYNAK) *.h
	$(CC) $(CFLAGS) -o $@ $(KAYNAK) $(LDLIBS)

# karsilastir: iki gri görseli bayt bayt karşılaştırır (farklı bayt, BER, MSE, PSNR)
karsilastir: karsilastir.c stb_impl.c
	$(CC) $(CFLAGS) -o $@ karsilastir.c stb_impl.c $(LDLIBS)

# make test       -> birim testlerini derler ve çalıştırır
# (stego_test psnr.c'yi kullanır; stb gövdesi psnr.c'de olduğu için stb_impl.c eklenmez)
test: klasorler
	$(CC) $(CFLAGS) -I. -o testler/aritmetik_test testler/aritmetik_test.c moduler_aritmetik.c
	$(CC) $(CFLAGS) -I. -o testler/sss_test testler/sss_test.c sss_polinom.c lagrange.c moduler_aritmetik.c stb_impl.c $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/stego_test testler/stego_test.c stego_encode.c stego_decode.c psnr.c $(LDLIBS)
	./testler/aritmetik_test
	./testler/sss_test
	./testler/stego_test

# GitHub boş klasörleri saklamadığı için çıktı klasörleri burada oluşturulur
klasorler:
	mkdir -p ara_resim output_resim

temizle:
	rm -f shadowweaver karsilastir testler/aritmetik_test testler/sss_test testler/stego_test
	rm -f ara_resim/*.png output_resim/*.png

.PHONY: all test klasorler temizle
