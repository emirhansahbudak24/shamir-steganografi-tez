#define BIT_SAYISI 1                          // piksel başına gömülen bit sayısı (A3: 1)
#define BIT_MASKESI ((1 << BIT_SAYISI) - 1)   // BIT_SAYISI = 1 için 1 (ikilik 0000 0001)

int stego_encode(const char*, int, int, int*, int*);
void stego_resim_gomme(unsigned char*, unsigned char*);
void stego_genislik_gomme(unsigned char*, int*);
void stego_yukseklik_gomme(unsigned char*, int*);
int stego_decode(int, int, int, int);
void stego_genislik_bulma(unsigned char*, int*);
void stego_yukseklik_bulma(unsigned char*, int*);
void stego_gizli_resim_bulma(unsigned char*, unsigned char*, int);
long stego_gomme(unsigned char*, long, const unsigned char*, long);
int stego_cikarma(unsigned char*, long, unsigned char*, long);

// Taşıyıcı dosyalarının yol biçimi (%d: taşıyıcı numarası). Varsayılan: deneme taşıyıcıları.
// Deney/pilot BOSSbase havuzunu kullanmak için bunu değiştirir:
//   tasiyici_bicimi = "input_resim/bossbase/tasiyici/tasiyici_gorsel%d.png";
extern const char* tasiyici_bicimi;
