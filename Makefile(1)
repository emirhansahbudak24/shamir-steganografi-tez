# Mevcut (A3) sürüm için derleme dosyası.
# Not: stb kütüphanelerinin gövdesi psnr.c içinde tanımlandığı için stb_impl.c derlemeye eklenmez
# (ikisi birlikte derlenirse "multiple definition" bağlama hatası çıkar).
CC = gcc
CFLAGS = -O2 -Wall
SRC = main.c menu.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c \
      stego_encode.c stego_decode.c psnr.c

shadowweaver: $(SRC)
	$(CC) $(CFLAGS) -o $@ $(SRC) -lm

klasorler:
	mkdir -p ara_resim output_resim

temizle:
	rm -f shadowweaver ara_resim/*.png output_resim/*.png
