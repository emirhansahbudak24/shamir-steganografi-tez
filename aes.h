#ifndef AES_H
#define AES_H

#define ANAHTAR_BOYUTU 32   // AES-256: 256 bit = 32 bayt
#define NONCE_BOYUTU   16   // CTR başlangıç sayacı (nonce): 16 bayt
#define OZET_BOYUTU    32   // SHA-256 özeti: 32 bayt

// AES-256-CTR ile şifreler. CTR modunda çözme de aynı işlemdir (aynı anahtar + aynı nonce).
// Dönüş: 0 başarılı, -1 hata
int aes_ctr(const unsigned char*, const unsigned char*, const unsigned char*, long, unsigned char*);

void anahtar_nonce_uret(unsigned char*, unsigned char*);

// verinin SHA-256 özetini 'ozet' dizisine (32 bayt) yazar. Dönüş: 0 başarılı, -1 hata
int sha256_hesapla(const unsigned char*, long, unsigned char*);

#endif