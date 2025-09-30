/*
	slim_crypt_rsa.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* package for RSA encryption/decryption using privatekey/publickey */

#include <slim/libcrypt.h>

#ifdef SLIM_CONFIG_CRYPT_USE_RSA

#include <slim/libssl.h>	/* Ugh!: dependency... */


/*=====================
	Common Operation
 =====================*/

/*----------
    Local
 ----------*/
#define SLIM_CRYPT_RSA_HOWMANY_U(x, y) (((slim_word)(x)+((slim_word)(y)-1))/(slim_word)(y))

static slim_int
slim_rsa_generate_digest(slim_int in_algo, slim_byte *in_data, slim_int in_size, slim_byte *out_digest)
{
	TMD ctx;
	slim_int digest_size;

	if (!TMD_Initialize(&ctx, in_algo)) {
		return -1;
	}
	TMD_Generate(&ctx, in_data, in_size, out_digest);
	digest_size = TMD_Size(&ctx);
	TMD_Finalize(&ctx);

	return digest_size;
}


#define TRSAInt_SetBuf(rsa_int, buf, len) \
{ \
	(rsa_int)->fPtr = (buf); \
	(rsa_int)->fLen = (len); \
	(buf) += (len); \
}


/*--------
	API
 --------*/
void
TRSAKey_Initialize(TRSAKey *self, slim_int in_flag)
{
	self->fFlag = in_flag;
	self->fPtr = slim_nil;
	self->fLen = 0;
}


void
TRSAKey_Finalize(TRSAKey *self)
{
	if (self->fFlag & SLIM_CRYPT_RSAKEY_FLAG_ALLOC)
		TRSAKey_FreeBuf(self);
}


slim_byte *
TRSAKey_MallocBuf(TRSAKey *self, slim_int in_size)
{
	slim_byte *ptr;

	ptr = slim_memory_zeroalloc(in_size);
	if (ptr) {
		self->fFlag |= SLIM_CRYPT_RSAKEY_FLAG_ALLOC;
		self->fLen = in_size;
		self->fPtr = ptr;
	}
	else {
		self->fFlag &= ~SLIM_CRYPT_RSAKEY_FLAG_ALLOC;
		self->fLen = 0;
		self->fPtr = slim_nil;
	}
	return ptr;
}


void
TRSAKey_FreeBuf(TRSAKey *self)
{
	slim_memory_free(self->fPtr);
	self->fFlag &= ~SLIM_CRYPT_RSAKEY_FLAG_ALLOC;
	self->fPtr = slim_nil;
	self->fLen = 0;
}



/*=============================
	RSA Public Key Operation
 =============================*/

/*----------
	Local
 ----------*/
static slim_int
TRSAPublicKey_ExpMod(TRSAPublicKey *self, slim_byte *in_buf, slim_byte *out_buf)
{
	slim_int result;

	TRSAInt *mod;
	TRSAInt *exp;
	TBignum *enc_blk = slim_nil;
	TBignum *plane = slim_nil;
	TBignum *exponent = slim_nil;
	TBignum *modulus =slim_nil;

	slim_int mod_len;
	slim_int exp_len;

	mod = &self->fModulus;
	exp = &self->fExponent;
	mod_len = mod->fLen;
	exp_len = exp->fLen;

	/* Malloc bignum objects */
	if ((enc_blk = TBignum_Malloc((mod_len +3)/4)) == slim_nil ||
		(exponent = TBignum_Malloc((exp_len +3)/4)) == slim_nil ||
		(modulus = TBignum_Malloc((mod_len +3)/4 + 1)) == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

	/* Tranform byte-array to bignum */
	if (!TBignum_FromByteArray(enc_blk, in_buf, mod_len) ||
		!TBignum_FromByteArray(exponent, exp->fPtr, exp_len) ||
		!TBignum_FromByteArray(modulus, mod->fPtr, mod_len)) {
		result = SLIM_CRYPT_RSA_E_TRANS;
		goto end;
	}

	if ((plane = TBignum_Malloc(TBignum_GetLongerLen(enc_blk, modulus) +TBignum_Len(modulus) +2)) == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	if (TBignum_Optimize(modulus, exponent)) {
		slim_int bn_result;

		bn_result = TBignum_CreateModTable(modulus);
		switch (bn_result) {
		case SLIM_BIGNUM_E_OK:
			break;
		case SLIM_BIGNUM_E_NOMEM:
			result = SLIM_E_NOMEM;
			goto end;
		default:
			result = SLIM_E_GENERIC;
			goto end;
		}
	}
#endif /* SLIM_CONFIG_BIGNUM_USE_TABLE */

	result = TBignum_ExpMod(plane, enc_blk, exponent, modulus);
	switch (result) {
	case SLIM_BIGNUM_E_OK:
		break;
	case SLIM_BIGNUM_E_NOMEM:
		result = SLIM_E_NOMEM;
		goto end;
	default:
		result = SLIM_E_GENERIC;
		goto end;
	}

	if (!TBignum_ToByteArray(plane, out_buf, mod_len)) {
		result = SLIM_CRYPT_RSA_E_TRANS;
		goto end;
	}

	result = SLIM_E_OK;

end:
	if (enc_blk)
		TBignum_Free(enc_blk);
	if (plane)
		TBignum_Free(plane);
	if (exponent)
		TBignum_Free(exponent);
	if (modulus) {
#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
		TBignum_DestroyModTable(modulus);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */
		TBignum_Free(modulus);
	}

	return result;
}


/*--------
	API
 --------*/
slim_bool
TRSAPublicKey_MallocBuf(TRSAPublicKey *self, slim_int in_mod_len, slim_int in_exp_len)
{
	slim_byte *buf;
	TRSAInt *rsa_int;

	if (self->fBase.fFlag & SLIM_CRYPT_RSAKEY_FLAG_ALLOC)
		TRSAPublicKey_FreeBuf(self);

	buf = TRSAKey_MallocBuf(&self->fBase, in_mod_len + in_exp_len);
	if (buf == slim_nil)
		return slim_false;

	/* Modulus */
	rsa_int = &self->fModulus;
	TRSAInt_SetBuf(rsa_int, buf, in_mod_len);

	/* Exponent */
	rsa_int = &self->fExponent;
	TRSAInt_SetBuf(rsa_int, buf, in_exp_len);

	self->fBase.fFlag |= SLIM_CRYPT_RSAKEY_FLAG_ALLOC;
	return slim_true;
}


slim_int
TRSAPublicKey_Encrypt(TRSAPublicKey *self, TCryptRandom *inout_random, 
					  slim_byte *in_buf, slim_word in_len, slim_byte *out_buf, slim_word *out_len)
{
	slim_byte *enc_block;
	slim_int padding_length;
	slim_int write_index = 2;
	slim_word mod_len;
	slim_int result;
	
	slim_byte randombyte;

	mod_len = self->fModulus.fLen;

	if (in_len > mod_len - 11)
		return SLIM_CRYPT_RSA_E_LEN;

	if ((enc_block = slim_memory_alloc(mod_len)) == slim_nil)
		return SLIM_E_NOMEM;

	/* specified constant */
	enc_block[0] = 0x00;

	/* BT */
	enc_block[1] = 0x02;

	/* PS */
	padding_length = mod_len - in_len - 3;
	while (padding_length-- > 0) {
		if (!TCryptRandom_GenerateBytes(inout_random, &randombyte, 1)) {
			slim_memory_free(enc_block);
			return SLIM_E_GENERIC;
		}
		/* In PKCS#1, randombyte never be equal to 0x00. */
		enc_block[write_index++] = (slim_byte)((randombyte == 0x00)? 0x01: randombyte);
	}

	/* Rollback Protection -- for SSLv3.x
		padding_length = modulusLen - in_len - 8;
		while (padding_length-- > 0) {
			TCryptRandom_GenerateBytes(inout_random, &randombyte, 1);
			encryption_block[write_index++] = (slim_byte)((randombyte == 0x00)? 0x01: randombyte);
		}
		slim_memset(enc_block + write_index, 0x03, 8);
		write_index += 8;
	*/

	/* delimiter */
	enc_block[write_index++] = 0x00;

	/* data */
	while (in_len-- > 0)
		enc_block[write_index++] = *in_buf++;

	if ((result = TRSAPublicKey_ExpMod(self, enc_block, out_buf)) != SLIM_E_OK)
		*out_len = 0;
	else
		*out_len = mod_len;

	slim_memory_free(enc_block);
	return result;
}


slim_int
TRSAPublicKey_Decrypt(TRSAPublicKey *self, 
					  slim_byte *in_buf, slim_word in_len, slim_byte *out_buf, slim_word *out_len)
{
    slim_byte *enc_block;
    slim_word read_index = 2;
    slim_word mod_len;
    slim_byte delimiter;
	slim_int result;

	mod_len = self->fModulus.fLen;
    
    if (in_len > mod_len)
		return SLIM_CRYPT_RSA_E_LEN;

	if ((enc_block = slim_memory_alloc(mod_len)) == slim_nil)
		return SLIM_E_NOMEM;
	
	if ((result = TRSAPublicKey_ExpMod(self, in_buf, enc_block)) != SLIM_E_OK)
		goto err;

    if (enc_block[0] != 0x00) {
		/* first byte is not 0x00 */
		result = SLIM_CRYPT_RSA_E_DATA;
		goto err;
    }
    if (enc_block[1] != 0x01) {
		/* second byte is not 0x01 */
		result = SLIM_CRYPT_RSA_E_DATA;
		goto err;
    }

    while ((delimiter = enc_block[read_index++]) == 0xff);

    if (delimiter != 0x00) {
		/* PKCS delimiter not found */
		result = SLIM_CRYPT_RSA_E_DATA;
		goto err;
    }

    *out_len = mod_len - read_index;
    while (read_index < mod_len)
		*out_buf++ = enc_block[read_index++];

err:
	slim_memory_free(enc_block);
    return result;
}


/* Verify a signature */
slim_int
TRSAPublicKey_Verify(TRSAPublicKey *self, slim_int in_algo, 
					 slim_byte *in_tbs, slim_int in_tbs_len, slim_byte *in_sign, slim_int in_sign_len)
{
	slim_int  our_digest_algo;
	slim_byte our_digest[SLIM_CRYPT_SHA256_DIGESTSIZE];
	slim_int  our_digest_len;
	slim_byte digest_info[51];
	slim_word digest_info_len;
	slim_int  base_algo;
	slim_int  digest_algo = 0;
	slim_byte *digest = slim_nil;
	slim_int  digest_len = 0;

	base_algo = (in_algo & SLIM_CRYPT_SIGN_ALGO_BASE_MASK);
	if (base_algo != SLIM_CRYPT_SIGN_ALGO_BASE_RSA && base_algo != SLIM_CRYPT_SIGN_ALGO_BASE_RSA_SIGN)
		return SLIM_CRYPT_RSA_E_ALGO;	/* not RSA */

	our_digest_algo = in_algo & SLIM_CRYPT_MD_ALGO_MASK;
	if (our_digest_algo <= SLIM_CRYPT_MD_ALGO_NULL || our_digest_algo >= SLIM_CRYPT_MD_ALGOS)
		return SLIM_CRYPT_RSA_E_ALGO;

	/* Decrypt the signature with the issuer RSA Public Key */
	if (TRSAPublicKey_Decrypt(self, in_sign, in_sign_len, digest_info, &digest_info_len) != SLIM_E_OK)
		return SLIM_CRYPT_RSA_E_SIGN;

	SLIM_ASSERT(digest_info_len <= 51);

	our_digest_len = slim_rsa_generate_digest(our_digest_algo, in_tbs, in_tbs_len, our_digest);
	if (our_digest_len < 0)
		return SLIM_CRYPT_RSA_E_ALGO;

	/* Decode DigestInfo */
#ifdef SLIM_CONFIG_USE_SSL
	if (TBER_DecodeDigestInfo(digest_info, digest_info_len, &digest_algo, &digest, &digest_len) != digest_info_len)
		return SLIM_CRYPT_RSA_E_SIGN;
#endif

	/* Compare digests */
	if (digest_algo != our_digest_algo || digest_len != our_digest_len || slim_memcmp(digest, our_digest, digest_len))
		return SLIM_CRYPT_RSA_E_SIGN;

	return SLIM_E_OK;
}


/*==============================
	RSA Private Key Operation
 ==============================*/

/*----------
	Local
 ----------*/
static slim_int
TRSAPrivateKey_ExpMod(TRSAPrivateKey *self,	slim_byte *in_buf,	slim_byte *out_buf)
{
	slim_int result;

	TRSAInt *mod;
	TRSAInt *exp;
    TBignum *enc_blk = slim_nil;
    TBignum *plane = slim_nil;
    TBignum *exponent = slim_nil;
    TBignum *modulus = slim_nil;

#ifdef SLIM_CONFIG_CRYPT_USE_RSA_BLINDING
	TBignum *pub_exp = slim_nil;
	TBignum *blind = slim_nil;
	TBignum *blind_inv = slim_nil;
	TBignum *blind_tmp = slim_nil;
#endif /* SLIM_CONFIG_CRYPT_USE_RSA_BLINDING */

    slim_int mod_len;
	slim_int exp_len;

	mod = &self->fModulus;
	exp = &self->fExponent;
	mod_len = mod->fLen;
	exp_len = exp->fLen;

	if ((enc_blk = TBignum_Malloc((mod_len +3)/4)) == slim_nil ||
		(exponent = TBignum_Malloc((exp_len +3)/4)) == slim_nil ||
		(modulus = TBignum_Malloc((mod_len +3)/4 + 1)) == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

#ifdef SLIM_CONFIG_CRYPT_USE_RSA_BLINDING
	if ((pub_exp = TBignum_Malloc(1)) == slim_nil || 
		(blind = TBignum_Malloc(2 *TBignum_MaxLen(modulus) + 3)) == slim_nil || 
		(blind_inv = TBignum_Malloc(2 * TBignum_MaxLen(modulus) + 3)) == slim_nil || 
		(blind_tmp = TBignum_Malloc(2 * TBignum_MaxLen(modulus) + 3)) == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}
#endif /* SLIM_CONFIG_CRYPT_USE_RSA_BLINDING */

	if (!TBignum_FromByteArray(enc_blk, in_buf, mod_len) ||
		!TBignum_FromByteArray(exponent, exp->fPtr, exp_len) ||
		!TBignum_FromByteArray(modulus, mod->fPtr, mod_len)) {
		result = SLIM_CRYPT_RSA_E_TRANS;
		goto end;
	}

	if ((plane = TBignum_Malloc(TBignum_GetLongerLen(enc_blk, modulus) + TBignum_Len(modulus) + 2)) == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	if (TBignum_Optimize(modulus, exponent)) {
		slim_int bn_result;
		
		bn_result = TBignum_CreateModTable(modulus);
		switch (bn_result) {
		case SLIM_BIGNUM_E_OK:
			break;
		case SLIM_BIGNUM_E_NOMEM:
			result = SLIM_E_NOMEM;
			goto end;
		default:
			result = SLIM_E_GENERIC;
			goto end;
		}
	}
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */

#ifdef SLIM_CONFIG_CRYPT_USE_RSA_BLINDING
	if (!TBignum_FromByteArray(pub_exp, self->fPublicExponent.fPtr, self->fPublicExponent.fLen)) {
		result = SLIM_CRYPT_RSA_E_TRANS;
		goto end;
	}
	TBignum_GenerateRandom(blind_tmp, TBignum_Len(modulus)-1);
	if (TBignum_InvMod(blind_inv, blind_tmp, modulus) != SLIM_BIGNUM_E_OK) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	TBignum_MulMod(blind, blind_inv, blind_tmp, modulus);
	if (TBignum_ExpMod(blind, blind_tmp, pub_exp, modulus) != SLIM_BIGNUM_E_OK) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	if (TBignum_MulMod(blind_tmp, enc_blk, blind, modulus) != SLIM_BIGNUM_E_OK) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	TBignum_Cpy(enc_blk, blind_tmp);
#endif /* SLIM_CONFIG_CRYPT_USE_RSA_BLINDING */

	result = TBignum_ExpMod(plane, enc_blk, exponent, modulus);
	switch (result) {
	case SLIM_BIGNUM_E_OK:
		break;
	case SLIM_BIGNUM_E_NOMEM:
		result = SLIM_E_NOMEM;
		goto end;
	default:
		result = SLIM_E_GENERIC;
		goto end;
	}

#ifdef SLIM_CONFIG_CRYPT_USE_RSA_BLINDING
	if (TBignum_MulMod(blind_tmp, plane, blind_inv, modulus) != SLIM_BIGNUM_E_OK) {
		result = SLIM_E_NOMEM;
		goto end;
	}
	TBignum_Cpy(plane, blind_tmp);
#endif /* SLIM_CONFIG_CRYPT_USE_RSA_BLINDING */

	if (!TBignum_ToByteArray(plane, out_buf, mod_len)) {
		result = SLIM_CRYPT_RSA_E_TRANS;
		goto end;
	}

	result = SLIM_E_OK;

end:
	if (enc_blk)
		TBignum_Free(enc_blk);
	if (plane)
		TBignum_Free(plane);
	if (exponent)
		TBignum_Free(exponent);
	if (modulus) {
#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
		TBignum_DestroyModTable(modulus);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */
		TBignum_Free(modulus);
	}

#ifdef SLIM_CONFIG_CRYPT_USE_RSA_BLINDING
	if (pub_exp)
		TBignum_Free(pub_exp);
	if (blind)
		TBignum_Free(blind);
	if (blind_inv)
		TBignum_Free(blind_inv);
	if (blind_tmp)
		TBignum_Free(blind_tmp);
#endif /* SLIM_CONFIG_CRYPT_USE_RSA_BLINDING */

	return result;
}


/*--------
    API
 --------*/
slim_bool
TRSAPrivateKey_MallocBuf(TRSAPrivateKey *self, 
						 slim_int in_mod_len, slim_int in_exp_len, slim_int in_pubexp_len, 
						 slim_int in_p1_len, slim_int in_p2_len, 
						 slim_int in_pexp1_len, slim_int in_pexp2_len, slim_int in_coeff_len)
{
	slim_byte *buf;
	TRSAInt *rsa_int;

	if (self->fBase.fFlag & SLIM_CRYPT_RSAKEY_FLAG_ALLOC)
		TRSAPrivateKey_FreeBuf(self);

	buf = TRSAKey_MallocBuf(&self->fBase, in_mod_len + in_exp_len + in_pubexp_len + in_p1_len + in_p2_len 
											 + in_pexp1_len + in_pexp2_len + in_coeff_len);
	if (buf == slim_nil)
		return slim_false;

	/* Modulus */
	rsa_int = &self->fModulus;	
	TRSAInt_SetBuf(rsa_int, buf, in_mod_len);

	/* Public Exponent */
	rsa_int = &self->fPublicExponent;
	TRSAInt_SetBuf(rsa_int, buf, in_pubexp_len);

	/* Exponent */
	rsa_int = &self->fExponent;
	TRSAInt_SetBuf(rsa_int, buf, in_exp_len);

	/* Prime[0] */
	rsa_int = &self->fPrime[0];
	TRSAInt_SetBuf(rsa_int, buf, in_p1_len);

	/* Prime[1] */
	rsa_int = &self->fPrime[1];
	TRSAInt_SetBuf(rsa_int, buf, in_p2_len);

	/* PrimeExponent[0] */
	rsa_int = &self->fPrimeExponent[0];
	TRSAInt_SetBuf(rsa_int, buf, in_pexp1_len);

	/* PrimeExponent[1] */
	rsa_int = &self->fPrimeExponent[1];
	TRSAInt_SetBuf(rsa_int, buf, in_pexp2_len);

	/* CRT Coefficient */
	rsa_int = &self->fCoefficient;
	TRSAInt_SetBuf(rsa_int, buf, in_coeff_len);

	return slim_true;
}


slim_bool
TRSAPrivateKey_Decode(TRSAPrivateKey *self, slim_byte *in_der, slim_int in_len)
{
#ifdef SLIM_CONFIG_USE_SSL
	return (TBER_DecodeRSAPrivateKey(in_der, in_len, self) == SLIM_BER_E_OK ? slim_true : slim_false);
#else
	return slim_false;
#endif
}


slim_int
TRSAPrivateKey_Encrypt(TRSAPrivateKey *self, 
					   slim_byte *in_buf, slim_word in_len, slim_byte *out_buf, slim_word *out_len)
{
	slim_byte *enc_block;
	slim_int padding_length;
	slim_int write_index = 2;
	slim_word mod_len;
	slim_int result;

	mod_len = self->fModulus.fLen;

	if (in_len > mod_len - 11)
		return SLIM_CRYPT_RSA_E_LEN;

	if ((enc_block = slim_memory_alloc(mod_len)) == slim_nil)
		return SLIM_E_NOMEM;

	/* specified constant */
	enc_block[0] = 0x00;

	/* BT */
	enc_block[1] = 0x01;

	/* PS */
	padding_length = mod_len - in_len - 3;
	while (padding_length-- > 0)
		enc_block[write_index++] = 0xff;

	/* delimiter */
	enc_block[write_index++] = 0x00;

	/* data */
	while (in_len-- > 0)
		enc_block[write_index++] = *in_buf++;

	if ((result = TRSAPrivateKey_ExpMod(self, enc_block, out_buf)) != SLIM_E_OK)
		*out_len = 0;
	else
		*out_len = mod_len;

	slim_memory_free(enc_block);
	return result;
}


slim_int
TRSAPrivateKey_Decrypt(TRSAPrivateKey *self, 
					   slim_byte *in_buf, slim_word in_len, slim_byte *out_buf, slim_word *out_len)
{
	slim_byte *enc_block;
	slim_word read_index = 2;
	slim_word mod_len;
	slim_int result;

	mod_len = self->fModulus.fLen;

	if (in_len > mod_len)
		return SLIM_CRYPT_RSA_E_LEN;

	if ((enc_block = slim_memory_alloc(mod_len)) == slim_nil)
		return SLIM_E_NOMEM;
	
	*out_len = 0;
	if ((result = TRSAPrivateKey_ExpMod(self, in_buf, enc_block)) != SLIM_E_OK)
		goto err;

	if (enc_block[0] != 0x00) {
		/* first byte is not 0x00 */
		result = SLIM_CRYPT_RSA_E_DATA;
		goto err;
	}
	if (enc_block[1] != 0x02) {
		/* second byte not 0x02 */
		result = SLIM_CRYPT_RSA_E_DATA;
		goto err;
	}

	/* skip zero padding */
	while (enc_block[read_index++] != 0x00);

	*out_len = mod_len - read_index;
	while (read_index < mod_len)
		*out_buf++ = enc_block[read_index++];

err:
	slim_memory_free(enc_block);
	return result;
}


/* Sign */
slim_int
TRSAPrivateKey_Sign(TRSAPrivateKey *self, slim_int in_algo, 
					slim_byte *in_tbs, slim_int in_tbs_len, slim_byte *out_sign)
{
	slim_int  base_algo;
	slim_int  digest_algo;
	slim_byte digest[SLIM_CRYPT_SHA256_DIGESTSIZE];
	slim_int  digest_size;
	slim_byte digest_info[51];
	slim_int  digest_info_size;
	slim_word sign_size;

	base_algo = (in_algo & SLIM_CRYPT_SIGN_ALGO_BASE_MASK);
	if (base_algo != SLIM_CRYPT_SIGN_ALGO_BASE_RSA && base_algo != SLIM_CRYPT_SIGN_ALGO_BASE_RSA_SIGN)
		return -1;	/* not RSA */

	digest_algo = in_algo & SLIM_CRYPT_MD_ALGO_MASK;
	SLIM_ASSERT(digest_algo > SLIM_CRYPT_MD_ALGO_NULL);
	SLIM_ASSERT(digest_algo < SLIM_CRYPT_MD_ALGOS);
	if (digest_algo <= SLIM_CRYPT_MD_ALGO_NULL || digest_algo >= SLIM_CRYPT_MD_ALGOS)
		return -1;

	digest_size = slim_rsa_generate_digest(digest_algo, in_tbs, in_tbs_len, digest);
	if (digest_size < 0)
		return -1;

	SLIM_ASSERT(TDER_EncodeDigestInfo(digest_algo, digest, digest_size, slim_nil) <= 51);

#ifdef SLIM_CONFIG_USE_SSL
	digest_info_size = TDER_EncodeDigestInfo(digest_algo, digest, digest_size, digest_info);
#else
	digest_info_size = 0;
#endif

	if (digest_info_size < 0)
		return -1;

	if (TRSAPrivateKey_Encrypt(self, digest_info, digest_info_size, out_sign, &sign_size) != SLIM_E_OK)
		return -1;

	return sign_size;
}


slim_bool
TRSAPrivateKey_ExtractPublicKey(TRSAPrivateKey *self, slim_bool in_ref, TRSAPublicKey *out_public)
{
	if (out_public->fBase.fFlag & SLIM_CRYPT_RSAKEY_FLAG_ALLOC)
		TRSAPublicKey_FreeBuf(out_public);

	if (in_ref) {
		out_public->fModulus = self->fModulus;
		out_public->fExponent = self->fPublicExponent;
	}
	else {
		if (!TRSAPublicKey_MallocBuf(out_public, self->fModulus.fLen, self->fExponent.fLen))
			return slim_false;
		slim_memcpy(out_public->fModulus.fPtr, self->fModulus.fPtr, self->fModulus.fLen);
		out_public->fModulus.fLen = self->fModulus.fLen;
		slim_memcpy(out_public->fExponent.fPtr, self->fPublicExponent.fPtr, self->fPublicExponent.fLen);
		out_public->fExponent.fLen = self->fPublicExponent.fLen;
	}

	return slim_true;
}


#ifdef SLIM_CONFIG_CRYPT_USE_RSA_KEYGEN

slim_bool
TRSAPrivateKey_Generate(TRSAPrivateKey *self, slim_word in_exponent, slim_word in_bits)
{
	TBignum *e = slim_nil, *d = slim_nil;
	TBignum *n = slim_nil, *m = slim_nil;
	TBignum *p = slim_nil, *q = slim_nil;
	TBignum *i = slim_nil, *j = slim_nil;
	TBignum *c = slim_nil;

	slim_int bn_result;
	slim_bool result = slim_false;
	slim_word len;

	TRSAInt *rsa_int;
	slim_int e_len, d_len, n_len, p_len, q_len, i_len, j_len, c_len;

	len = SLIM_CRYPT_RSA_HOWMANY_U(in_bits, SLIM_BIGNUM_BITS_PER_WORD);

	SLIM_ASSERT(len % 2 == 0);

	e = TBignum_Malloc(1);			if (e == slim_nil)	goto end;
	d = TBignum_Malloc(len*2+3);	if (d == slim_nil)	goto end;
	n = TBignum_Malloc(len*2+3);	if (n == slim_nil)	goto end;
	m = TBignum_Malloc(len*2+3);	if (m == slim_nil)	goto end;
	p = TBignum_Malloc(len*2+3);	if (p == slim_nil)	goto end;
	q = TBignum_Malloc(len*2+3);	if (q == slim_nil)	goto end;
	i = TBignum_Malloc(len*2+3);	if (i == slim_nil)	goto end;
	j = TBignum_Malloc(len*2+3);	if (j == slim_nil)	goto end;
	c = TBignum_Malloc(len*2+3);	if (c == slim_nil)	goto end;

	TBignum_SetQ(e, in_exponent);	/* public exponent */

	/* generate primes */
	do {
		/* prime1 */
		for (;;) {
			TBignum_GenerateRandom(p, len/2);
			p->fPtr[p->fLen-1] |= 0xc0000000;	/* Ugh! */
			bn_result = TBignum_GeneratePrime(p);
			if (bn_result == SLIM_BIGNUM_IS_PRIME) {
				TBignum_SubQ(p, 1);
				bn_result = TBignum_IsReltvPrime(p, e);
				TBignum_AddQ(p, 1);
				if (bn_result == SLIM_BIGNUM_IS_PRIME)
					break;
			}
			if (bn_result != SLIM_BIGNUM_IS_NOT_PRIME)
				goto end;
		}

		/* prime2 */
		for (;;) {
			TBignum_GenerateRandom(q, len/2);
			q->fPtr[q->fLen-1] |= 0xc0000000;	/* Ugh! */
			bn_result = TBignum_GeneratePrime(q);
			if (bn_result == SLIM_BIGNUM_IS_PRIME) {
				if (TBignum_Cmp(p, q) == 0)
					continue;
				TBignum_SubQ(q, 1);
				bn_result = TBignum_IsReltvPrime(q, e);
				TBignum_AddQ(q, 1);
				if (bn_result == SLIM_BIGNUM_IS_PRIME)
					break;
			}
			if (bn_result != SLIM_BIGNUM_IS_NOT_PRIME)
				goto end;
		}

		TBignum_MulKO(n, p, q);	/* modulus */
	} while (TBignum_Bits(n) != in_bits);

	if (TBignum_Cmp(p, q) < 0)
		TBignum_Swap(p,q);

	TBignum_SubQ(p, 1);
	TBignum_SubQ(q, 1);
	TBignum_MulKO(m, p, q);	/* m = (p-1)(q-1) */

	SLIM_ASSERT(TBignum_IsReltvPrime(m, e) == SLIM_BIGNUM_IS_PRIME);

	/* private exponent d = e^(-1) (mod (p-1)(q-1)) */
	if (TBignum_InvMod(d, e, m) != SLIM_BIGNUM_E_OK)	goto end;
	/* p's exponent i = e^(-1) (mod p-1) */
	if (TBignum_InvMod(i, e, p) != SLIM_BIGNUM_E_OK)	goto end;
	/* q's exponent j = e^(-1) (mod q-1) */
	if (TBignum_InvMod(j, e, q) != SLIM_BIGNUM_E_OK)	goto end;

	TBignum_AddQ(q, 1);
	TBignum_AddQ(p, 1);

	/* CRT coefficient c = q^(-1) (mod p) */
	if (TBignum_InvMod(c, q, p) != SLIM_BIGNUM_E_OK)	goto end;

	n_len = TBignum_Bytes(n);
	d_len = TBignum_Bytes(d);
	e_len = TBignum_Bytes(e);
	p_len = TBignum_Bytes(p);
	q_len = TBignum_Bytes(q);
	i_len = TBignum_Bytes(i);
	j_len = TBignum_Bytes(j);
	c_len = TBignum_Bytes(c);

	/* RSA Private Key */
	if (!TRSAPrivateKey_MallocBuf(self, n_len, d_len, e_len, p_len, q_len, i_len, j_len, c_len))
		goto end;

	rsa_int = &self->fModulus;

	if (!TBignum_ToByteArray(n, rsa_int->fPtr, n_len))	goto end;
	rsa_int->fLen = n_len;	rsa_int++;
	if (!TBignum_ToByteArray(e, rsa_int->fPtr, e_len))	goto end;
	rsa_int->fLen = e_len;	rsa_int++;
	if (!TBignum_ToByteArray(d, rsa_int->fPtr, d_len))	goto end;
	rsa_int->fLen = d_len;	rsa_int++;
	if (!TBignum_ToByteArray(p, rsa_int->fPtr, p_len))	goto end;
	rsa_int->fLen = p_len;	rsa_int++;
	if (!TBignum_ToByteArray(q, rsa_int->fPtr, q_len))	goto end;
	rsa_int->fLen = q_len;	rsa_int++;
	if (!TBignum_ToByteArray(i, rsa_int->fPtr, i_len))	goto end;
	rsa_int->fLen = i_len;	rsa_int++;
	if (!TBignum_ToByteArray(j, rsa_int->fPtr, j_len))	goto end;
	rsa_int->fLen = j_len;	rsa_int++;
	if (!TBignum_ToByteArray(c, rsa_int->fPtr, c_len))	goto end;
	rsa_int->fLen = c_len;

	result = slim_true;

end:
	if (e)	TBignum_Free(e);
	if (d)	TBignum_Free(d);
	if (n)	TBignum_Free(n);
	if (m)	TBignum_Free(m);
	if (p)	TBignum_Free(p);
	if (q)	TBignum_Free(q);
	if (i)	TBignum_Free(i);
	if (j)	TBignum_Free(j);
	if (c)	TBignum_Free(c);

	return result;
}

#endif /* SLIM_CONFIG_CRYPT_USE_RSA_KEYGEN */

#endif /* SLIM_CONFIG_CRYPT_USE_RSA */
