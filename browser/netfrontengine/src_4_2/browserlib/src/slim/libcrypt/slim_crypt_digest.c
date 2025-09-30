/*
	slim_crypt_digest.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcrypt.h>

#ifdef SLIM_CONFIG_CRYPT_USE_MD

/*===================
	Message Digest
 ===================*/

/*----------
	Local
 ----------*/
static void
TCryptNull_Null(void)
{
}

/*--------
	API
 --------*/
SLIM_API slim_int
MD_DigestSize(slim_int in_algo)
{
	SLIM_ASSERT(in_algo >= SLIM_CRYPT_MD_ALGO_NULL);
	SLIM_ASSERT(in_algo < SLIM_CRYPT_MD_ALGOS);

	switch (in_algo) {
	case SLIM_CRYPT_MD_ALGO_NULL:
		return 0;

#ifdef SLIM_CONFIG_CRYPT_USE_MD2
	case SLIM_CRYPT_MD_ALGO_MD2:
		return SLIM_CRYPT_MD2_DIGESTSIZE;
#endif /* SLIM_CONFIG_CRYPT_USE_MD2 */

#ifdef SLIM_CONFIG_CRYPT_USE_MD5
	case SLIM_CRYPT_MD_ALGO_MD5:
		return SLIM_CRYPT_MD5_DIGESTSIZE;
#endif /* SLIM_CONFIG_CRYPT_USE_MD5 */

#ifdef SLIM_CONFIG_CRYPT_USE_SHA1
	case SLIM_CRYPT_MD_ALGO_SHA1:
		return SLIM_CRYPT_SHS_DIGESTSIZE;
#endif /* SLIM_CONFIG_CRYPT_USE_SHA1 */

#ifdef SLIM_CONFIG_CRYPT_USE_SHA256
	case SLIM_CRYPT_MD_ALGO_SHA256:
		return SLIM_CRYPT_SHA256_DIGESTSIZE;
#endif /* SLIM_CONFIG_CRYPT_USE_SHA256 */

	default:
		SLIM_ASSERT(slim_false);
		return -1;
	}
}

SLIM_API slim_bool
TMD_Initialize(TMD *self, slim_int in_algo)
{
	SLIM_ASSERT(in_algo >= SLIM_CRYPT_MD_ALGO_NULL);
	SLIM_ASSERT(in_algo < SLIM_CRYPT_MD_ALGOS);

	switch (in_algo) {
	case SLIM_CRYPT_MD_ALGO_NULL:
		self->fDigestAlgo = SLIM_CRYPT_MD_ALGO_NULL;
		self->fDigestSize = 0;
		self->fBeginCtxProc = (TMDBeginCtxProc)TCryptNull_Null;
		self->fUpdateCtxProc = (TMDUpdateCtxProc)TCryptNull_Null;
		self->fEndCtxProc = (TMDEndCtxProc)TCryptNull_Null;
		return slim_true;

#ifdef SLIM_CONFIG_CRYPT_USE_MD2
	case SLIM_CRYPT_MD_ALGO_MD2:
		self->fDigestAlgo = SLIM_CRYPT_MD_ALGO_MD2;
		self->fDigestSize = SLIM_CRYPT_MD2_DIGESTSIZE;
		self->fBeginCtxProc = (TMDBeginCtxProc)TMD2_Initialize;
		self->fUpdateCtxProc = (TMDUpdateCtxProc)TMD2_Update;
		self->fEndCtxProc = (TMDEndCtxProc)TMD2_Finalize;
		return slim_true;
#endif /* SLIM_CONFIG_CRYPT_USE_MD2 */

#ifdef SLIM_CONFIG_CRYPT_USE_MD5
	case SLIM_CRYPT_MD_ALGO_MD5:
		self->fDigestAlgo = SLIM_CRYPT_MD_ALGO_MD5;
		self->fDigestSize = SLIM_CRYPT_MD5_DIGESTSIZE;
		self->fBeginCtxProc = (TMDBeginCtxProc)TMD5_Initialize;
		self->fUpdateCtxProc = (TMDUpdateCtxProc)TMD5_Update;
		self->fEndCtxProc = (TMDEndCtxProc)TMD5_Finalize;
		return slim_true;
#endif /* SLIM_CONFIG_CRYPT_USE_MD5 */

#ifdef SLIM_CONFIG_CRYPT_USE_SHA1
	case SLIM_CRYPT_MD_ALGO_SHA1:
		self->fDigestAlgo = SLIM_CRYPT_MD_ALGO_SHA1;
		self->fDigestSize = SLIM_CRYPT_SHS_DIGESTSIZE;
		self->fBeginCtxProc = (TMDBeginCtxProc)TSHS_Initialize;
		self->fUpdateCtxProc = (TMDUpdateCtxProc)TSHS_Update;
		self->fEndCtxProc = (TMDEndCtxProc)TSHS_Finalize;
		return slim_true;
#endif /* SLIM_CONFIG_CRYPT_USE_SHA1 */

#ifdef SLIM_CONFIG_CRYPT_USE_SHA256
	case SLIM_CRYPT_MD_ALGO_SHA256:
		self->fDigestAlgo = SLIM_CRYPT_MD_ALGO_SHA256;
		self->fDigestSize = SLIM_CRYPT_SHA256_DIGESTSIZE;
		self->fBeginCtxProc = (TMDBeginCtxProc)TSHA256_Initialize;
		self->fUpdateCtxProc = (TMDUpdateCtxProc)TSHA256_Update;
		self->fEndCtxProc = (TMDEndCtxProc)TSHA256_Finalize;
		return slim_true;
#endif /* SLIM_CONFIG_CRYPT_USE_SHA256 */

	default:
		return slim_false;
	}
}
	

SLIM_API void
TMD_BeginCtx(TMD *self)
{
	(*self->fBeginCtxProc)(&self->fCtx);
}


SLIM_API void
TMD_UpdateCtx(TMD *self, slim_byte *in_msg, slim_word in_len)
{
	(*self->fUpdateCtxProc)(&self->fCtx, in_msg, in_len);
}


SLIM_API void
TMD_EndCtx(TMD *self, slim_byte *out_digest)
{
	(*self->fEndCtxProc)(&self->fCtx, out_digest);
}


SLIM_API void
TMD_Generate(TMD *self, slim_byte *in_msg, slim_word in_len, slim_byte *out_digest)
{
	TMD_BeginCtx(self);
	TMD_UpdateCtx(self, in_msg, in_len);
	TMD_EndCtx(self, out_digest);
}


SLIM_API void
TMD_Finalize(TMD *self)
{
	slim_memset(self, 0, sizeof(TMD));
}


SLIM_API slim_int
TMD_Algorithm(TMD *self)
{
	return self->fDigestAlgo;
}



/*=========
	HMAC
 =========*/
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC

/*--------
	API
 --------*/
slim_bool
TCryptHMAC_Initialize(TCryptHMAC *self, slim_int in_algo, slim_byte *in_key, slim_word in_len)
{
	slim_int  i;
	slim_byte true_key[SLIM_CRYPT_HMAC_KEYTMPSIZE];
	slim_byte ipad_xor_key[SLIM_CRYPT_HMAC_KEYLEN];
	slim_byte opad_xor_key[SLIM_CRYPT_HMAC_KEYLEN];

	TMDCtx *inner_ctx;
	TMDCtx *outer_ctx;
	TMD *md;

	SLIM_ASSERT(in_algo >= SLIM_CRYPT_MD_ALGO_NULL);
	SLIM_ASSERT(in_algo < SLIM_CRYPT_MD_ALGOS);

	md = &self->fBase;
	if (!TMD_Initialize(md, in_algo))
		return slim_false;

	if (in_algo == SLIM_CRYPT_MD_ALGO_NULL)
		return slim_true;

	inner_ctx = &self->fInnerCtx;
	outer_ctx = &self->fOuterCtx;

	/* If in_key is longer than 64 bytes, reset it to in_key = Hash(in_key). */
	if (in_len > SLIM_CRYPT_HMAC_KEYLEN) {
		(*md->fBeginCtxProc)(inner_ctx);
		(*md->fUpdateCtxProc)(inner_ctx, in_key, in_len);
		(*md->fEndCtxProc)(inner_ctx, true_key);

		in_key = true_key;
		in_len = md->fDigestSize;
	}

	/*
		Compute HMAC_Hash := Hash(Key ^ opad, Hash(Key ^ ipad, Text)).
		
			ipad is the byte 0x36 repeated 64 times.
			opad is the byte 0x5c repeated 64 times.
	*/
	/* Set xor-ed keys. */
	slim_memset(ipad_xor_key, 0x00, sizeof(ipad_xor_key));
	slim_memset(opad_xor_key, 0x00, sizeof(opad_xor_key));
	slim_memcpy(ipad_xor_key, in_key, in_len);
	slim_memcpy(opad_xor_key, in_key, in_len);

	for (i = 0; i < SLIM_CRYPT_HMAC_KEYLEN; ++i) {
		ipad_xor_key[i] ^= SLIM_CRYPT_HMAC_IPAD;
		opad_xor_key[i] ^= SLIM_CRYPT_HMAC_OPAD;
	}

	/* Initialize inner context */
	(*md->fBeginCtxProc)(inner_ctx);
	(*md->fUpdateCtxProc)(inner_ctx, ipad_xor_key, SLIM_CRYPT_HMAC_KEYLEN);

	/* Initialize outer context */
	(*md->fBeginCtxProc)(outer_ctx);
	(*md->fUpdateCtxProc)(outer_ctx, opad_xor_key, SLIM_CRYPT_HMAC_KEYLEN);

	/* Ugh!: tmp buffer is not zeroized 
		slim_memset(true_key, 0, sizeof(true_key));
		slim_memset(ipad_xor_key, 0, sizeof(ipad_xor_key));
		slim_memset(opad_xor_key, 0, sizeof(opad_xor_key));
	*/

	return slim_true;
}


void
TCryptHMAC_BeginCtx(TCryptHMAC *self)
{
	self->fBase.fCtx = self->fInnerCtx;
}


void
TCryptHMAC_UpdateCtx(TCryptHMAC *self, slim_byte *in_data, slim_word in_size)
{
	(*self->fBase.fUpdateCtxProc)(&self->fBase.fCtx, in_data, in_size);
}


void
TCryptHMAC_EndCtx(TCryptHMAC *self, slim_byte *out_mac)
{
	TMD *md;
	TMDCtx *md_ctx;

	md = &self->fBase;
	md_ctx = &md->fCtx;

	(*md->fEndCtxProc)(md_ctx, out_mac);
	*md_ctx = self->fOuterCtx;
	(*md->fUpdateCtxProc)(md_ctx, out_mac, md->fDigestSize);
	(*md->fEndCtxProc)(md_ctx, out_mac);
}


void
TCryptHMAC_Generate(TCryptHMAC *self, slim_byte *in_data, slim_word in_size, slim_byte *out_mac)
{
	TCryptHMAC_BeginCtx(self);
	TCryptHMAC_UpdateCtx(self, in_data, in_size);
	TCryptHMAC_EndCtx(self, out_mac);
}


void
TCryptHMAC_Finalize(TCryptHMAC *self)
{
	slim_memset(self, 0, sizeof(TCryptHMAC));
}

#endif /* SLIM_CONFIG_CRYPT_USE_HMAC */

#endif /* SLIM_CONFIG_CRYPT_USE_MD */
