int psnr(const char*, const char*);
double mse(unsigned char*, unsigned char*, long int);
double psnr_hesapla(unsigned char*, unsigned char*, long int);
double beklenen_psnr(double);
double ber_hesapla(const unsigned char*, const unsigned char*, long);
int kurtarma_olc(const char*, const char*, double*, double*, long*);