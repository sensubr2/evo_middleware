/*
	slim_crypt_camellia.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

/* Camellia encryption scheme.	*/

#ifdef SLIM_CONFIG_CRYPT_USE_CAMELLIA
/*
	Notes:

		This implementation supports block size of 128 bits (16 bytes)
		and key sizes of 128, 192 and 256 bits (16, 24 and 32 bytes). 
*/

/* macro */

/* constant data */

/* API */

void
TCamellia_SetKey(TCamellia *self, slim_byte *in_key, slim_int in_len)
{
	if ((in_len == 16) || (in_len == 24) || (in_len == 32)) {
		self->fKeyBitLength = in_len * 8;
	} else {
		self->fKeyBitLength = 0;
		return;
	}

	/* Call Camellia's API */
	Camellia_Ekeygen(self->fKeyBitLength, in_key, self->fKeyTable);
}

void
TCamellia_Encrypt(TCamellia *self, slim_byte *in_blk, slim_byte *out_blk)
{
	/* Call Camellia's API */
	Camellia_EncryptBlock(self->fKeyBitLength, in_blk, self->fKeyTable, out_blk);
}

void
TCamellia_Decrypt(TCamellia *self, slim_byte *in_blk, slim_byte *out_blk)
{
	/* Call Camellia's API */
	Camellia_DecryptBlock(self->fKeyBitLength, in_blk, self->fKeyTable, out_blk);
}

#endif /* SLIM_CONFIG_CRYPT_USE_CAMELLIA */
