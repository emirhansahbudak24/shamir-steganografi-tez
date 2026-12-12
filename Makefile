# Doğrudan ve Hibrit Shamir Gizli Paylaşımı — derleme dosyası
CC     = gcc
# _POSIX_C_SOURCE: -std=c11 ile clock_gettime (süre ölçümü, A3 3.4) için gerekli
CFLAGS = -std=c11 -Wall -O2 -Wno-unused-result -D_POSIX_C_SOURCE=199309L
LDLIBS = -lm
CRYPTO = -lcrypto

# Aşama 1: doğrudan yöntem
KAYNAK = main.c menu.c sss_encode.c sss_decode.c sss_polinom.c lagrange.c \
         moduler_aritmetik.c stego_encode.c stego_decode.c psnr.c

# Aşama 2: hibrit yöntem (AES-256-CTR + Shamir)
HIBRIT = aes.c hibrit.c

# Aşama 3: gürültü ve deney yardımcıları
GURULTU = gurultu.c deney.c

# Aşama 5: bellek içi boru hattı ve bir deney koşusu
BELLEK = bellek.c kosu.c

# hibrit testlerinin ortak kaynakları (menü ve sss_encode/decode hariç)
HIBRIT_TEST = hibrit.c aes.c sss_polinom.c lagrange.c moduler_aritmetik.c \
              stego_encode.c stego_decode.c psnr.c

# menü (main.c, menu.c) dışındaki her şey
TUM = sss_encode.c sss_decode.c sss_polinom.c lagrange.c moduler_aritmetik.c \
      stego_encode.c stego_decode.c psnr.c aes.c hibrit.c gurultu.c deney.c $(BELLEK)

# make            -> menü programı ve karşılaştırma aracı
all: klasorler shadowweaver karsilastir

shadowweaver: $(KAYNAK) $(HIBRIT) $(GURULTU) *.h
	$(CC) $(CFLAGS) -o $@ $(KAYNAK) $(HIBRIT) $(GURULTU) $(CRYPTO) $(LDLIBS)

# karsilastir: iki gri görseli bayt bayt karşılaştırır (farklı bayt, BER, MSE, PSNR)
karsilastir: karsilastir.c stb_impl.c
	$(CC) $(CFLAGS) -o $@ karsilastir.c stb_impl.c $(LDLIBS)

# make pilot      -> Aşama 4 ön deneme programı (BOSSbase havuzu: araclar/bossbase_hazirla.py ile hazırlanır)
#                    çalıştırma: ./araclar/pilot 10 > /dev/null   (özet: sonuclar/pilot_ozet.txt)
pilot: klasorler araclar/pilot.c $(TUM) *.h
	$(CC) $(CFLAGS) -I. -o araclar/pilot araclar/pilot.c $(TUM) $(CRYPTO) $(LDLIBS)

# make deney      -> Aşama 5 araçları (BOSSbase havuzu gerekir):
#   ./araclar/dogrula 10           bellek içi kodun pilotu birebir ürettiğinin kontrolü (önce pilot çalışmış olmalı)
#   ./araclar/deney_surucu 30      asıl deney: 1.440 koşu -> sonuclar/deney.csv, deney_tasiyici.csv, deney_ozet.txt
#   bash araclar/tepe_bellek.sh 5  tepe bellek (Valgrind Massif, --stacks=yes) -> sonuclar/bellek.csv
#   ./araclar/tek_kosu hibrit 320 3 5 1 0.15     tek koşu gösterimi (yöntem boyut k n tekrar σ; görseller output_resim/tek_*.png)
deney: klasorler araclar/dogrula araclar/deney_surucu araclar/tepe_bellek araclar/tek_kosu

araclar/dogrula: araclar/dogrula.c $(TUM) *.h
	$(CC) $(CFLAGS) -I. -o $@ araclar/dogrula.c $(TUM) $(CRYPTO) $(LDLIBS)

araclar/deney_surucu: araclar/deney_surucu.c $(TUM) *.h
	$(CC) $(CFLAGS) -I. -o $@ araclar/deney_surucu.c $(TUM) $(CRYPTO) $(LDLIBS)

araclar/tek_kosu: araclar/tek_kosu.c $(TUM) *.h
	$(CC) $(CFLAGS) -I. -o $@ araclar/tek_kosu.c $(TUM) $(CRYPTO) $(LDLIBS)

# -g: Massif raporunda belleğin ayrıldığı dosya ve satır görünür
araclar/tepe_bellek: araclar/tepe_bellek.c $(TUM) *.h
	$(CC) $(CFLAGS) -g -I. -o $@ araclar/tepe_bellek.c $(TUM) $(CRYPTO) $(LDLIBS)

# make test       -> birim testleri (17 test dosyası; BOSSbase gerekmez; gurultulu_kurtarma ~20 sn sürer)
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
	$(CC) $(CFLAGS) -I. -o testler/lagrange_test testler/lagrange_test.c $(TUM) $(CRYPTO) $(LDLIBS)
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
	./testler/lagrange_test

# make test_bossbase -> bellek içi boru hattı testleri (Aşama 5; BOSSbase havuzu gerekir)
#                       "parça" satırları gizlenir, sonuçlar stderr'e yazılır
test_bossbase: klasorler
	$(CC) $(CFLAGS) -I. -o testler/bellek_gom_test testler/bellek_gom_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/bellek_dogrudan_test testler/bellek_dogrudan_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	$(CC) $(CFLAGS) -I. -o testler/bellek_hibrit_test testler/bellek_hibrit_test.c $(TUM) $(CRYPTO) $(LDLIBS)
	./testler/bellek_gom_test > /dev/null
	./testler/bellek_dogrudan_test > /dev/null
	./testler/bellek_hibrit_test > /dev/null

# GitHub boş klasörleri saklamadığı için çıktı klasörleri burada oluşturulur
klasorler:
	mkdir -p ara_resim output_resim sonuclar

# derlenmiş programları ve ara görselleri siler (sonuclar/ klasörüne dokunmaz)
temizle:
	rm -f shadowweaver karsilastir testler/*_test
	rm -f araclar/pilot araclar/dogrula araclar/deney_surucu araclar/tepe_bellek araclar/tek_kosu
	rm -f ara_resim/*.png output_resim/*.png

.PHONY: all test test_bossbase pilot deney klasorler temizle
