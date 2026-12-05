/* İki gri görseli bayt bayt karşılaştırır: farklı bayt, BER, MSE, PSNR.
 * Derleme:  gcc -std=c11 -Wall -o karsilastir karsilastir.c stb_impl.c -lm
 * Kullanım: ./karsilastir input_resim/mona_320.png output_resim/sss_decode_image.png */
#include <stdio.h>
#include <math.h>
#include "stb_image.h"

int main(int argc, char** argv) {
    if (argc != 3) { printf("kullanim: %s gorsel1 gorsel2\n", argv[0]); return 1; }
    int g1, y1, k1, g2, y2, k2;
    unsigned char* a = stbi_load(argv[1], &g1, &y1, &k1, 1);
    unsigned char* b = stbi_load(argv[2], &g2, &y2, &k2, 1);
    if (!a || !b) { printf("gorsel acilamadi\n"); return 1; }
    if (g1 != g2 || y1 != y2) { printf("boyutlar farkli: %dx%d ve %dx%d\n", g1, y1, g2, y2); return 1; }

    long n = (long)g1 * y1, farkli = 0, hatali_bit = 0;
    double kare = 0;
    for (long i = 0; i < n; i++) {
        int d = (int)a[i] - (int)b[i];
        if (d) farkli++;
        kare += (double)d * d;
        hatali_bit += __builtin_popcount((unsigned)(a[i] ^ b[i]));
    }
    double mse = kare / n;
    printf("boyut         : %dx%d (%ld bayt)\n", g1, y1, n);
    printf("farkli bayt   : %ld\n", farkli);
    printf("BER           : %.6f\n", (double)hatali_bit / (8.0 * n));
    printf("MSE           : %.4f\n", mse);
    if (mse == 0) printf("PSNR          : sonsuz (gorseller birebir ayni)\n");
    else          printf("PSNR          : %.2f dB\n", 10.0 * log10(255.0 * 255.0 / mse));
    stbi_image_free(a); stbi_image_free(b);
    return 0;
}
