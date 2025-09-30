/*
	slim_pkcs5.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_PKCS5

/*--------------------------------------------
	Password-Based Key Derivation Functions
 --------------------------------------------*/

/* PBKDF1 */
static slim_int
slim_p5_pbkdf1(TPBESParams *in_params, slim_byte *out_key)
{
	TMD ctx;
	slim_int i;
	slim_byte tmp[SLIM_CRYPT_SHS_DIGESTSIZE];	/* Ugh! */

	SLIM_ASSERT(in_params->fPassword != slim_nil);
	SLIM_ASSERT(in_params->fPasswordLen >= 0);

	if (in_params->fSaltLen != SLIM_P5_SALT_SIZE)
		return SLIM_E_GENERIC;

	if (!TMD_Initialize(&ctx, in_params->fInfo->fDigestAlgo))
		return SLIM_PX_E_UNSUPPORTED_ALGO;

	/* password and salt */
	TMD_BeginCtx(&ctx);
	TMD_UpdateCtx(&ctx, in_params->fPassword, in_params->fPasswordLen);
	TMD_UpdateCtx(&ctx, in_params->fSalt, in_params->fSaltLen);
	TMD_EndCtx(&ctx, tmp);

	/* iterate */
	for (i = 1; i < in_params->fIterationCount; ++i)
		TMD_Generate(&ctx, tmp, TMD_Size(&ctx), tmp);

	slim_memcpy(out_key, tmp, 16);
	slim_memset(tmp, 0, sizeof(tmp));

	TMD_Finalize(&ctx);
	return SLIM_E_OK;
}

/* PBKDF2 */
static slim_int
slim_p5_pbkdf2(void)
{
	return SLIM_PX_E_NOT_IMPLEMENTED;
}


/*---------------------------------------------------------
	Key Derivation Method - defined in PKCS#12 v2.1

	This method is used for password privacy mode 
	and password integrity mode in the present standard.
 ---------------------------------------------------------*/
#ifdef SLIM_CONFIG_USE_PKCS12

enum {
	SLIM_P12_PBKDM_ID_KEY = 1,
	SLIM_P12_PBKDM_ID_IV = 2,
	SLIM_P12_PBKDM_ID_MACKEY = 3
};

static slim_int
slim_p12_make_password(slim_byte *in_passwd, slim_int in_passwd_len, slim_byte **out_passwd, slim_int *out_passwd_len)
{
	slim_byte *passwd;
	slim_int i, passwd_len;

	SLIM_ENTER(slim_p12_make_password);

	SLIM_ASSERT(in_passwd != slim_nil);
	SLIM_ASSERT(in_passwd_len >= 0);
	SLIM_ASSERT(out_passwd != slim_nil);
	SLIM_ASSERT(out_passwd_len != slim_nil);

	passwd_len = (in_passwd_len + 1) * 2;

	passwd = slim_memory_alloc(passwd_len);
	if (passwd == slim_nil) {
		*out_passwd = slim_nil;
		*out_passwd_len = 0;
		return SLIM_E_NOMEM;
	}

	*out_passwd = passwd;
	*out_passwd_len = passwd_len;

	for (i = 0; i < in_passwd_len; ++i) {
		*passwd++ = 0x00;
		*passwd++ = (slim_byte)(in_passwd[i]);
	}
	*passwd++ = 0x00;	/* terminator */
	*passwd   = 0x00;	/* terminator */

	return SLIM_E_OK;
}

#define slim_p12_md_block_size(algo)	(64)

static slim_int
slim_p12_pbkdf(slim_int in_algo, slim_int in_id, slim_byte *in_passwd, slim_int in_passwd_len, 
			   slim_byte *in_salt, slim_int in_salt_len, slim_int in_iter, slim_int in_required_len, 
			   slim_byte *out_buf)
{
	TMD ctx;

	slim_int result, i, j, n, ofs;
	slim_int md_blk_size, md_size;
	slim_int passwd_len, pw_len, salt_len, message_len;

	slim_byte *passwd = slim_nil;
	slim_byte *diversifier = slim_nil;
	slim_byte *message = slim_nil;
	slim_byte *digest = slim_nil;
	slim_byte *tmp = slim_nil;
	TBignum *m_bn = slim_nil;
	TBignum *t_bn = slim_nil;

	SLIM_ENTER(slim_p12_pbkdf);

	SLIM_ASSERT(in_passwd != slim_nil);
	SLIM_ASSERT(in_passwd_len >= 0);
	SLIM_ASSERT(in_salt != slim_nil);
	SLIM_ASSERT(in_salt_len > 0);

	if (!TMD_Initialize(&ctx, in_algo))
		return SLIM_PX_E_UNSUPPORTED_ALGO;

	result = slim_p12_make_password(in_passwd, in_passwd_len, &passwd, &pw_len);
	if (result != SLIM_E_OK)
		goto end;

	result = SLIM_E_NOMEM;

	md_size = TMD_Size(&ctx);
	md_blk_size = slim_p12_md_block_size(in_algo);

	passwd_len = SLIM_ROUNDUP(pw_len, md_blk_size);
	salt_len = SLIM_ROUNDUP(in_salt_len, md_blk_size);

	/* setup diversifier */
	diversifier = slim_memory_alloc(md_blk_size);
	if (diversifier == slim_nil)
		goto end;
	slim_memset(diversifier, in_id, md_blk_size);

	/* setup initial message */
	message_len = passwd_len + salt_len;
	message = slim_memory_alloc(message_len);
	if (message == slim_nil)
		goto end;

	for (i = 0; i < salt_len; ++i)
		message[i] = in_salt[i % in_salt_len];
	for (i = 0; i < passwd_len; ++i)
		message[salt_len + i] = passwd[i % pw_len];

	n = SLIM_ROUNDUP(in_required_len, md_size);
	ofs = 0;

	digest = slim_memory_alloc(md_size);
	if (digest == slim_nil)
		goto end;

	tmp = slim_memory_alloc(md_blk_size);
	if (tmp == slim_nil)
		goto end;

	m_bn = TBignum_Malloc(md_blk_size / sizeof(slim_word) + 1);
	if (m_bn == slim_nil)
		goto end;
	t_bn = TBignum_Malloc(md_blk_size / sizeof(slim_word) + 1);
	if (t_bn == slim_nil)
		goto end;

	for (i = 0; i < n; ++i) {
		TMD_BeginCtx(&ctx);
		TMD_UpdateCtx(&ctx, diversifier, md_blk_size);
		TMD_UpdateCtx(&ctx, message, message_len);
		TMD_EndCtx(&ctx, digest);
		for (j = 1; j < in_iter; ++j)
			TMD_Generate(&ctx, digest, md_size, digest);

		if (ofs + md_size >= in_required_len) {
			slim_memcpy(out_buf + ofs, digest, in_required_len - ofs);
			break;
		} else {
			slim_memcpy(out_buf + ofs, digest, md_size);
			ofs += md_size;
		}

		/* setup tmp bn */
		for (j = 0; j < md_blk_size; ++j)
			tmp[j] = digest[j % md_size];
		TBignum_FromByteArray(t_bn, tmp, md_blk_size);
		TBignum_AddQ(t_bn, 1);

		for (j = 0; j < message_len; j += md_blk_size) {
			TBignum_FromByteArray(m_bn, message + j, md_blk_size);
			TBignum_Add(m_bn, t_bn);
			TBignum_ModP2(m_bn, md_blk_size * 8);
			TBignum_ToByteArray(m_bn, message + j, md_blk_size);
		}
	}

	result = SLIM_E_OK;

end:
	if (passwd != slim_nil)
		slim_memory_free(passwd);
	if (diversifier != slim_nil)
		slim_memory_free(diversifier);
	if (message != slim_nil)
		slim_memory_free(message);
	if (digest != slim_nil)
		slim_memory_free(digest);
	if (tmp != slim_nil)
		slim_memory_free(tmp);
	if (m_bn != slim_nil)
		TBignum_Free(m_bn);
	if (t_bn != slim_nil)
		TBignum_Free(t_bn);
	TMD_Finalize(&ctx);

	return result;
}

#endif /* SLIM_CONFIG_USE_PKCS12 */


/*--------------------------------------
	Password-Based Encryption Schemes
 --------------------------------------*/

static slim_int
slim_pbes_encrypt_decrypt(TSymCipherInfo *in_info, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	slim_int i, bytes;
	slim_byte pad_len;
	TSymCipher ctx;

	SLIM_ENTER(slim_pbes_encrypt_decrypt);

	/* TSymCipher_Initialize() return slim_false,
	   a specified cypher algorithm  is wrong.  */
	TSymCipher_Initialize(&ctx, in_info);
	bytes = TSymCipher_Update(&ctx, in_buf, in_len, out_buf);
	if (!TSymCipher_IsStream(&ctx)) {
		if (in_info->fEncrypt) {
			/* append padding */
			pad_len = (slim_byte)(in_info->fBlkSize - in_len % in_info->fBlkSize);
			for (i = 0; i < pad_len; ++i)
				bytes += TSymCipher_Update(&ctx, &pad_len, 1, out_buf + bytes);
		} else {
			/* remove padding */
			pad_len = out_buf[bytes - 1];
			if (bytes < pad_len) {
				bytes = SLIM_PX_E_DECRYPTION_ERROR;
			} else {
				bytes -= pad_len;
				for (i = 0; i < pad_len; ++i) {
					if (out_buf[bytes + i] != pad_len) {
						bytes = SLIM_PX_E_DECRYPTION_ERROR;
						break;
					}
				}
			}
		}
	}
	TSymCipher_Finalize(&ctx);

	return bytes;
}

/* PBES1 */
slim_int
slim_p5_pbes1(TPBESParams *in_params, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	slim_int result;
	slim_byte dk[16];
	TSymCipherInfo info;

	/* derive key */
	result = slim_p5_pbkdf1(in_params, dk);
	if (result != SLIM_E_OK)
		return result;

	/* set sym cipher info */
	info.fAlgo = in_params->fInfo->fCipherAlgo;
	info.fEncrypt = in_params->fEncryption;
	info.fKey = dk;
	info.fKeyLen = 8;
	info.fIV = &dk[8];
	info.fBlkSize = 8;

	return slim_pbes_encrypt_decrypt(&info, in_buf, in_len, out_buf);
}

/* PBES2: not implemented, yet... */
slim_int
slim_p5_pbes2(void)
{
	slim_p5_pbkdf2();

	return SLIM_PX_E_NOT_IMPLEMENTED;
}

/* PKCS#12 PBES */
#ifdef SLIM_CONFIG_USE_PKCS12
static slim_int
slim_p12_pbes(TPBESParams *in_params, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	/* in encryption by using block cipher, we assume that 
		sizeof(out_buf) is equal to SLIM_ROUNDUP(in_len + 1, "block size of cipher used") */

	slim_int result;
	TSymCipherInfo info;

	slim_byte *key = slim_nil;
	slim_byte *iv = slim_nil;

	/* generate key */
	key = slim_memory_alloc(in_params->fInfo->fKeyLen);
	if (key == slim_nil) {
		result = SLIM_E_NOMEM;
		goto end;
	}

	result = slim_p12_pbkdf(
				in_params->fInfo->fDigestAlgo, SLIM_P12_PBKDM_ID_KEY, 
				in_params->fPassword, in_params->fPasswordLen,
				in_params->fSalt, in_params->fSaltLen, 
				in_params->fIterationCount, in_params->fInfo->fKeyLen, key);
	if (result != SLIM_E_OK)
		goto end;

	if (in_params->fInfo->fBlkSize > 1) {
		/* generate iv */
		iv = slim_memory_alloc(in_params->fInfo->fBlkSize);
		if (iv == slim_nil) {
			result = SLIM_E_NOMEM;
			goto end;
		}

		result = slim_p12_pbkdf(
					in_params->fInfo->fDigestAlgo, SLIM_P12_PBKDM_ID_IV, 
					in_params->fPassword, in_params->fPasswordLen,
					in_params->fSalt, in_params->fSaltLen, 
					in_params->fIterationCount, in_params->fInfo->fBlkSize, iv);
		if (result != SLIM_E_OK)
			goto end;
	}

	info.fAlgo = in_params->fInfo->fCipherAlgo;
	info.fEncrypt = in_params->fEncryption;
	info.fKey = key;
	info.fKeyLen = in_params->fInfo->fKeyLen;
	info.fIV = iv;
	info.fBlkSize = in_params->fInfo->fBlkSize;

	result = slim_pbes_encrypt_decrypt(&info, in_buf, in_len, out_buf);

end:
	if (key)
		slim_memory_free(key);
	if (iv)
		slim_memory_free(iv);

	return result;
}
#endif


/*----------------
	Cipher Info
 ----------------*/

/* PKCS#5 PBES1 */
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithMD2AndDESCBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_MD2, SLIM_CRYPT_CIPHER_ALGO_DES_CBC, 8, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithMD2AndRC2CBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_MD2, SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 8, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithMD5AndDESCBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_MD5, SLIM_CRYPT_CIPHER_ALGO_DES_CBC, 8, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithMD5AndRC2CBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_MD5, SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 8, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithSHA1AndDESCBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_DES_CBC, 8, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P5_pbeWithSHA1AndRC2CBC = {
	SLIM_PBES_TYPE_P5PBES1, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 8, 8
};

/* PKCS#12 PBES */
#ifdef SLIM_CONFIG_USE_PKCS12
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd128BitRC4 = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_RC4, 16, 1
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd40BitRC4 = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_RC4, 5, 1
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd3KeyTripleDESCBC = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_DES3_CBC, 24, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd2KeyTripleDESCBC = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_2KEYDES3_CBC, 16, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd128BitRC2CBC = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 16, 8
};
SLIM_PRIVATE SLIM_ROM TPBESInfo cSlim_CI_P12_pbeWithSHAAnd40BitRC2CBC = {
	SLIM_PBES_TYPE_P12PBES, SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 5, 8
};
#endif

/*--------
	API
 --------*/

/* filter */
TPBESInfo *
slim_pbes_lookup_info(slim_int in_algo)
{
	SLIM_ENTER(slim_pbes_info);

	switch (in_algo) {
	/* PKCS#5 PBES1 */
	case SLIM_A1OID_pkcs_5_1_pbeWithMD2AndDES_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithMD2AndDESCBC;
	case SLIM_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithMD5AndDESCBC;
	case SLIM_A1OID_pkcs_5_4_pbeWithMD2AndRC2_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithMD2AndRC2CBC;
	case SLIM_A1OID_pkcs_5_6_pbeWithMD5AndRC2_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithMD5AndRC2CBC;
	case SLIM_A1OID_pkcs_5_10_pbeWithSHA1AndDES_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithSHA1AndDESCBC;
	case SLIM_A1OID_pkcs_5_11_pbeWithSHA1AndRC2_CBC:
		return (TPBESInfo *)&cSlim_CI_P5_pbeWithSHA1AndRC2CBC;
	/* PKCS#12 PBES */
#ifdef SLIM_CONFIG_USE_PKCS12
	case SLIM_A1OID_pbe_SHA_128BitRC4:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd128BitRC4;
	case SLIM_A1OID_pbe_SHA_40BitRC4:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd40BitRC4;
	case SLIM_A1OID_pbe_SHA_3KeyTripleDES_CBC:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd3KeyTripleDESCBC;
	case SLIM_A1OID_pbe_SHA_2KeyTripleDES_CBC:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd2KeyTripleDESCBC;
	case SLIM_A1OID_pbe_SHA_128BitRC2_CBC:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd128BitRC2CBC;
	case SLIM_A1OID_pbe_SHA_40BitRC2_CBC:
		return (TPBESInfo *)&cSlim_CI_P12_pbeWithSHAAnd40BitRC2CBC;
#endif
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}

slim_int
slim_pbes_set_params(TPBESInfo *in_info, slim_bool in_encryption, slim_byte *in_passwd, slim_int in_passwd_len, 
					 slim_byte *in_salt, slim_int in_salt_len, slim_int in_iter, TPBESParams *out_params)
{
	SLIM_ENTER(slim_pbes_set_params);

	switch (in_info->fType) {
	case SLIM_PBES_TYPE_P5PBES1:
		if (in_salt_len != 8 || in_iter < 1)
			return SLIM_PX_E_BAD_PARAMS;
		break;
	case SLIM_PBES_TYPE_P5PBES2:
		return SLIM_PX_E_NOT_IMPLEMENTED;
#ifdef SLIM_CONFIG_USE_PKCS12
	case SLIM_PBES_TYPE_P12PBES:
		if (in_iter == 0)
			return SLIM_PX_E_BAD_PARAMS;
		else if (in_iter < 0)
			in_iter = 1;
		break;
#endif
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
	out_params->fInfo = in_info;
	out_params->fEncryption = in_encryption;
	out_params->fPassword = in_passwd;
	out_params->fPasswordLen = in_passwd_len;
	out_params->fSalt = in_salt;
	out_params->fSaltLen = in_salt_len;
	out_params->fIterationCount = in_iter;

	return SLIM_E_OK;
}

slim_int
slim_pbes_update(TPBESParams *in_params, slim_byte *in_buf, slim_int in_len, slim_byte *out_buf)
{
	slim_int result;

	SLIM_ENTER(slim_pbes);

	SLIM_ASSERT(in_params != slim_nil);
	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len >= 0);
	SLIM_ASSERT(out_buf != slim_nil);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_PKCS);

	switch (in_params->fInfo->fType) {
	case SLIM_PBES_TYPE_P5PBES1:
		result = slim_p5_pbes1(in_params, in_buf, in_len, out_buf);
		break;
	case SLIM_PBES_TYPE_P5PBES2:
		result = SLIM_PX_E_NOT_IMPLEMENTED;
		break;
#ifdef SLIM_CONFIG_USE_PKCS12
	case SLIM_PBES_TYPE_P12PBES:
		result = slim_p12_pbes(in_params, in_buf, in_len, out_buf);
		break;
#endif
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}

	SLIM_FROM_POP();

	return result;
}


/*-----------------------------------
	Message Authentication Schemes
 -----------------------------------*/

/* PBMAC1: not implemented, yet... */
slim_int
slim_p5_pbmac1(void)
{
	return SLIM_PX_E_NOT_IMPLEMENTED;
}

#ifdef SLIM_CONFIG_USE_PKCS12
slim_int
slim_pbmac_p12_generate(slim_int in_algo, slim_byte *in_password, slim_int in_password_len, 
						slim_byte *in_salt, slim_int in_salt_len, slim_int in_iter, 
						slim_byte *in_msg, slim_int in_len, slim_byte *out_mac)
{
	slim_int result;
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
	TCryptHMAC hmac;
#endif
	slim_byte key[20];	/* Ugh! */

	result = slim_p12_pbkdf(
				in_algo, SLIM_P12_PBKDM_ID_MACKEY, 
				in_password, in_password_len, in_salt, in_salt_len, in_iter, 20 /* Ugh! */, key);
	if (result != SLIM_E_OK)
		return result;

#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
	if (!TCryptHMAC_Initialize(&hmac, in_algo, key, 20 /* Ugh! */))
		return SLIM_E_NOMEM;
	result = TCryptHMAC_Size(&hmac);
	TCryptHMAC_Generate(&hmac, in_msg, in_len, out_mac);
	TCryptHMAC_Finalize(&hmac);
#endif

	return result;
}
#endif

#endif /* SLIM_CONFIG_USE_PKCS5 */
