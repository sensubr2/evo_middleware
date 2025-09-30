/* ****** The CA module Third Party Security Interface ****** */
#ifndef H_CA3PARTY
#define H_CA3PARTY

#define MAX_RANDOM_LENGTH			256
#define MAX_MODULUS_LENGTH			128
#define MIN_MODULUS_LENGTH			64

/* Generate random number. Maximum length is 256 bytes */
unsigned short ApSec_GetRandom (unsigned char *random_buf, unsigned short random_len);

/* Perform Modular Exponentiation. Maximum len is 128 bytes */
unsigned short ApSec_ExpMod (unsigned char *modulus, unsigned short modulus_len, unsigned char *base, unsigned char *exponent, unsigned char *result);

#define MD5HASHLENGTH		16

/* Produce MD5 hash value. Minimum key length is 8 bytes, The result is 16 bytes. */
unsigned short ApSec_Md5Hash (unsigned char *key, unsigned long key_len, unsigned char *data, unsigned long data_len, unsigned char *result);

#define DES_KEY_SIZE						8
#define TRIPLE_DES_KEY_SIZE			16

typedef enum {
	ENCRYPT,
	DECRYPT
}ENCDEC;

/* Encrypt/Decrypt using DES and Triple-DES. The key length is 8 bytes for DES,
   and 16 bytes for Triple-DES */
unsigned short ApSec_EncDecDES (unsigned char *key, unsigned short key_len, unsigned char *data, unsigned long data_len, ENCDEC ed);

/* Encrypt/Decrypt using AES (Rijndael) with 16, 24 and 32 bytes keys and CBC with initial vector zero. */
unsigned short ApSec_EncDecAES (unsigned char *key, unsigned short key_len, unsigned char *data, unsigned long data_len, ENCDEC ed);

enum {
	THP_OK,
	THP_REQUEST_TOO_LONG,
	THP_INVALID_MODULUS,
	THP_MODULUS_TOO_SMALL,
	THP_BAD_KEY_LEN
};

#endif
