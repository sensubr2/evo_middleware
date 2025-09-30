/* ****** The CA module Third Party Security Interface ****** */
#ifndef H_CA3PARTY
#define H_CA3PARTY

#include "ndstypes.h"

#define MAX_RANDOM_LENGTH			256
#define MAX_MODULUS_LENGTH			128
#define MIN_MODULUS_LENGTH			64

/* Generate random number. Maximum length is 256 bytes */
NDS_STATUS ApSec_GetRandom (NDS_BYTE *random_buf, NDS_USHORT random_len);

/* Perform Modular Exponentiation. Maximum len is 128 bytes */
NDS_STATUS ApSec_ExpMod (NDS_BYTE *modulus, NDS_USHORT modulus_len, NDS_BYTE *base, NDS_BYTE *exponent, NDS_BYTE *result);

#define MD5HASHLENGTH		16

/* Produce MD5 hash value. Minimum key length is 8 bytes, The result is 16 bytes. */
NDS_STATUS ApSec_Md5Hash (NDS_BYTE *key, NDS_ULONG key_len, NDS_BYTE *data, NDS_ULONG data_len, NDS_BYTE *result);

#define DES_KEY_SIZE						8
#define TRIPLE_DES_KEY_SIZE			16

typedef enum {
	ENCRYPT,
	DECRYPT
}ENCDEC;

/* Encrypt/Decrypt using DES and Triple-DES. The key length is 8 bytes for DES,
   and 16 bytes for Triple-DES */
NDS_STATUS ApSec_EncDecDES (NDS_BYTE *key, NDS_USHORT key_len, NDS_BYTE *data, NDS_ULONG data_len, ENCDEC ed);

enum {
	THP_OK,
	THP_REQUEST_TOO_LONG,
	THP_INVALID_MODULUS,
	THP_MODULUS_TOO_SMALL,
	THP_BAD_KEY_LEN
};

#endif
