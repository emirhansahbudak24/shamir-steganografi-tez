#include <stdio.h>
#include <stdlib.h>
#include <openssl/evp.h>
#include "aes.h"

int aes_ctr(const unsigned char* anahtar, const unsigned char* nonce, const unsigned char* girdi, long uzunluk, unsigned char* cikti) {

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return -1;

    int yazilan = 0, son = 0;

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_ctr(), NULL, anahtar, nonce) != 1 ||
        EVP_EncryptUpdate(ctx, cikti, &yazilan, girdi, (int)uzunluk) != 1 ||
        EVP_EncryptFinal_ex(ctx, cikti + yazilan, &son) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx);

    return (yazilan + son == uzunluk) ? 0 : -1;
}

void anahtar_nonce_uret(unsigned char* anahtar, unsigned char* nonce) {
    for (int i = 0; i < ANAHTAR_BOYUTU; i++) {
        anahtar[i] = rand() % 256;
    }
    for (int i = 0; i < NONCE_BOYUTU; i++) {
        nonce[i] = rand() % 256;
    }
}

int sha256_hesapla(const unsigned char* veri, long uzunluk, unsigned char* ozet) {
    unsigned int ozet_boyu = 0;
    if (EVP_Digest(veri, (size_t)uzunluk, ozet, &ozet_boyu, EVP_sha256(), NULL) != 1) {
        return -1;
    }
    return (ozet_boyu == OZET_BOYUTU) ? 0 : -1;
}