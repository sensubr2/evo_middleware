/*
	slim_ssl_tls.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*==============
	Constants
 ==============*/

#define SLIM_TLS_RANDOM_SEED_SIZE	(2*SLIM_SSL3_RANDOM_SIZE)
#define SLIM_TLS_PRF_MAX_SEED_SIZE	80

#define SLIM_TLS_LABEL_MS			((slim_byte *)("master secret"))
#define SLIM_TLS_LABEL_KYEXP		((slim_byte *)("key expansion"))
#define SLIM_TLS_LABEL_CLNTWKY		((slim_byte *)("client write key"))
#define SLIM_TLS_LABEL_SRVRWKY		((slim_byte *)("server write key"))
#define SLIM_TLS_LABEL_IVBLK		((slim_byte *)("IV block"))

#define SLIM_TLS_LABEL_MS_SIZE		13
#define SLIM_TLS_LABEL_KYEXP_SIZE	13
#define SLIM_TLS_LABEL_CLNTWKY_SIZE	16
#define SLIM_TLS_LABEL_SRVRWKY_SIZE	16
#define SLIM_TLS_LABEL_IVBLK_SIZE	 8



/*====================
	Local Functions
 ====================*/

static slim_bool
slim_tls_phash(slim_int in_algo, slim_byte *in_key, slim_int in_klen, slim_byte *in_seed, slim_int in_slen, 
			   slim_int in_req_len, slim_byte *out_result)
{
	TCryptHMAC *hmac;
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
	slim_int mac_size;
	slim_byte hmac_seed[SLIM_CRYPT_SHS_DIGESTSIZE];
#endif

	hmac = slim_memory_alloc(sizeof(TCryptHMAC));
	if (hmac == slim_nil)
		return slim_false;

#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
	TCryptHMAC_Initialize(hmac, in_algo, in_key, in_klen);
	mac_size = TCryptHMAC_Size(hmac);

	TCryptHMAC_Generate(hmac, in_seed, in_slen, hmac_seed);

	while (in_req_len > 0) {
		TCryptHMAC_BeginCtx(hmac);
		TCryptHMAC_UpdateCtx(hmac, hmac_seed, mac_size);
		TCryptHMAC_UpdateCtx(hmac, in_seed, in_slen);
		TCryptHMAC_EndCtx(hmac, out_result);
		out_result += mac_size;
		in_req_len -= mac_size;
		if (in_req_len > 0)
			TCryptHMAC_Generate(hmac, hmac_seed, mac_size, hmac_seed);
	}

	TCryptHMAC_Finalize(hmac);
#endif
	slim_memory_free(hmac);
	return slim_true;
}


slim_bool
slim_tls1_prf(slim_byte *in_key, slim_int in_klen, slim_byte *in_label, slim_int in_llen, 
			  slim_byte *in_seed, slim_int in_slen, slim_int in_req_len, slim_byte *out_result)
{
	slim_int  i;
	slim_int  seed_len;
	slim_int  key_len;
	slim_byte *left_key, *right_key;
	slim_byte *seed = slim_nil;
	slim_byte *md5_result = slim_nil;
	slim_byte *sha_result = slim_nil;
	slim_bool result = slim_false;

	SLIM_ASSERT(in_llen + in_slen <= SLIM_TLS_PRF_MAX_SEED_SIZE);

	seed = slim_memory_alloc(SLIM_TLS_PRF_MAX_SEED_SIZE);
	if (seed == slim_nil)
		goto end;
	md5_result = slim_memory_alloc(SLIM_ROUNDUP(in_req_len, SLIM_CRYPT_MD5_DIGESTSIZE));
	if (md5_result == slim_nil)
		goto end;
	sha_result = slim_memory_alloc(SLIM_ROUNDUP(in_req_len, SLIM_CRYPT_SHS_DIGESTSIZE));
	if (sha_result == slim_nil)
		goto end;

	slim_memcpy(seed, in_label, in_llen);
	slim_memcpy(seed + in_llen, in_seed, in_slen);
	seed_len = in_llen + in_slen;

	key_len = in_klen / 2;
	left_key = in_key;
	right_key = in_key + key_len;
	key_len += (in_klen & 0x00000001);	/* +1 if odd, +0 if even. */

	if (!slim_tls_phash(SLIM_CRYPT_MD_ALGO_MD5, left_key, key_len, seed, seed_len, in_req_len, md5_result) ||
		!slim_tls_phash(SLIM_CRYPT_MD_ALGO_SHA1, right_key, key_len, seed, seed_len, in_req_len, sha_result)  )
		goto end;

	for (i = 0; i < in_req_len; ++i)
		out_result[i] = (slim_byte)(md5_result[i] ^ sha_result[i]);

	result = slim_true;

end:
	if (seed)
		slim_memory_free(seed);
	if (md5_result)
		slim_memory_free(md5_result);
	if (sha_result)
		slim_memory_free(sha_result);

	return result;
}


static slim_bool
slim_tls1_secret(slim_byte *in_secret, slim_int in_slen, slim_byte *in_label, slim_int in_llen, 
				 slim_byte *in_random1, slim_byte *in_random2, slim_int in_req_len, slim_byte *out_secret)
{
	slim_byte random_seed[SLIM_TLS_RANDOM_SEED_SIZE];

	slim_memcpy(random_seed, in_random1, SLIM_SSL3_RANDOM_SIZE);
	slim_memcpy(random_seed + SLIM_SSL3_RANDOM_SIZE, in_random2, SLIM_SSL3_RANDOM_SIZE);

	return slim_tls1_prf(in_secret, in_slen, in_label, in_llen, random_seed, SLIM_TLS_RANDOM_SEED_SIZE, in_req_len, out_secret);
}


static slim_bool
iTTLS_GenerateMasterSecret(iTSSL *iself)
{
	slim_bool result;

	result = slim_tls1_secret(
				iself->fPreMasterSecret.fData, SLIM_SSL3_PMS_SIZE, 
				SLIM_TLS_LABEL_MS, SLIM_TLS_LABEL_MS_SIZE, 
				iself->fClientRandom.fData, iself->fServerRandom.fData, 
				SLIM_SSL3_MS_SIZE, iself->fMasterSecret.fData);

	return result;
}


#define iTTLS_GenerateKeyBlock(self, req_len, key_blk)					\
	slim_tls1_secret((self)->fMasterSecret.fData, SLIM_SSL3_MS_SIZE,	\
					 SLIM_TLS_LABEL_KYEXP, SLIM_TLS_LABEL_KYEXP_SIZE,	\
					 (self)->fServerRandom.fData, (self)->fClientRandom.fData, req_len, key_blk)



/*========
	API
 ========*/

slim_bool
slim_tls1_digest(TMD *in_md5, TMD *in_sha, slim_char *in_label, slim_byte *in_ms, slim_byte *out_digest)
{
	TMD *ctx;

	ctx = slim_memory_alloc(sizeof(TMD));
	if (ctx == slim_nil)
		return slim_false;

	/*== MD5 ==*/
	slim_memcpy(ctx, in_md5, sizeof(TMD));
	TMD_EndCtx(ctx, out_digest);

	/*== SHA-1 ==*/
	slim_memcpy(ctx, in_sha, sizeof(TMD));
	TMD_EndCtx(ctx, out_digest + SLIM_CRYPT_MD5_DIGESTSIZE);

	slim_memory_free(ctx);

	if (in_label) {
		return slim_tls1_prf(in_ms, SLIM_SSL3_MS_SIZE, in_label, slim_strlen(in_label), 
							 out_digest, SLIM_CRYPT_MD5_DIGESTSIZE + SLIM_CRYPT_SHS_DIGESTSIZE, 12, out_digest);
	} else {
		return slim_true;
	}
}


slim_bool
iTTLS_GenerateKeys(iTSSL *self)
{
	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;

	slim_int req_len;
	slim_int hash_size, key_material, expanded_key_material, iv_size;
	slim_byte *buf, *key_block, *iv_block;
	slim_byte *blockp;

	cipher_algo = TSSLCipherSuite_CipherAlgo(self->fPendingSWParams.fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(self->fPendingSWParams.fCipherSuite);

	hash_size = TSSLDigestAlgo_DigestSize(digest_algo);
	key_material = TSSLCipherAlgo_KeySize(cipher_algo);
	expanded_key_material = TSSLCipherAlgo_ExpKeySize(cipher_algo);
	iv_size = TSSLCipherAlgo_IVSize(cipher_algo);

	if (TSSLCipherAlgo_IsStream(cipher_algo))
		req_len = (hash_size + key_material) * 2;
	else
		req_len = (hash_size + key_material + iv_size) * 2;

	buf = slim_memory_alloc(req_len + 2 * iv_size);
	if (buf == slim_nil)
		return slim_false;

	key_block = buf;
	iv_block = buf + req_len;

	if (!SLIM_SSL_CHECK_FLAG(self->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		/* Transform the PreMasterSecret into the MasterSecret. */
		if (!iTTLS_GenerateMasterSecret(self)) {
			slim_memory_free(buf);
			return slim_false;
		}
	}

	/* Transform the MasterSecret into the KeyBlock. */
	if (!iTTLS_GenerateKeyBlock(self, req_len, key_block)) {
		slim_memory_free(buf);
		return slim_false;
	}

	blockp = key_block;

	/* MACSecret */
	slim_memcpy(self->fPendingCWParams.fMACKey.fData, blockp, hash_size);	blockp += hash_size;
	slim_memcpy(self->fPendingSWParams.fMACKey.fData, blockp, hash_size);	blockp += hash_size;
	self->fPendingCWParams.fMACKey.fLen = hash_size;
	self->fPendingSWParams.fMACKey.fLen = hash_size;

	if (TSSLCipherAlgo_IsExport(cipher_algo)) {
		slim_byte random_seed[SLIM_TLS_RANDOM_SEED_SIZE];

		slim_memcpy(random_seed, self->fClientRandom.fData, SLIM_SSL3_RANDOM_SIZE);
		slim_memcpy(random_seed + SLIM_SSL3_RANDOM_SIZE, self->fServerRandom.fData, SLIM_SSL3_RANDOM_SIZE);

		/* Client Final Write Key */
		if (!slim_tls1_prf(blockp, key_material, SLIM_TLS_LABEL_CLNTWKY, SLIM_TLS_LABEL_CLNTWKY_SIZE, 
			random_seed, SLIM_TLS_RANDOM_SEED_SIZE, expanded_key_material, self->fPendingCWParams.fCipherKey.fData)) {
			slim_memory_free(buf);
			return slim_false;
		}

		self->fPendingCWParams.fCipherKey.fLen = expanded_key_material;
		
		blockp += key_material;

		/* Server Final Write Key */
		if (!slim_tls1_prf(blockp, key_material, SLIM_TLS_LABEL_SRVRWKY, SLIM_TLS_LABEL_SRVRWKY_SIZE, 
			random_seed, SLIM_TLS_RANDOM_SEED_SIZE, expanded_key_material, self->fPendingSWParams.fCipherKey.fData)) {
			slim_memory_free(buf);
			return slim_false;
		}

		self->fPendingSWParams.fCipherKey.fLen = expanded_key_material;

		if (iv_size > 0) {
			if (!slim_tls1_prf(slim_nil, 0, SLIM_TLS_LABEL_IVBLK, SLIM_TLS_LABEL_IVBLK_SIZE, 
				random_seed, SLIM_TLS_RANDOM_SEED_SIZE, 2 * iv_size, iv_block)) {
				slim_memory_free(buf);
				return slim_false;
			}

			slim_memcpy(self->fPendingCWParams.fIV.fData, iv_block, iv_size);
			slim_memcpy(self->fPendingSWParams.fIV.fData, iv_block + iv_size, iv_size);
			self->fPendingCWParams.fIV.fLen = self->fPendingSWParams.fIV.fLen = iv_size;
		}
	}
#ifndef SLIM_CONFIG_SSL_EXPORT
	else {
		/* copy a part of key_block to keys */
		slim_memcpy(self->fPendingCWParams.fCipherKey.fData, blockp, key_material);	blockp += key_material;
		slim_memcpy(self->fPendingSWParams.fCipherKey.fData, blockp, key_material);	blockp += key_material;
		slim_memcpy(self->fPendingCWParams.fIV.fData, blockp, iv_size);		blockp += iv_size;
		slim_memcpy(self->fPendingSWParams.fIV.fData, blockp, iv_size);		/* blockp += iv_size; (unnecessary) */
		self->fPendingCWParams.fCipherKey.fLen = key_material;
		self->fPendingSWParams.fCipherKey.fLen = key_material;
		self->fPendingCWParams.fIV.fLen = iv_size;
		self->fPendingSWParams.fIV.fLen = iv_size;
	}
#endif /* SLIM_CONFIG_SSL_EXPORT */

	slim_memory_free(buf);
	return slim_true;
}


slim_int
iTTLS_Alert_Set(iTSSL *self, TSSLAlertDescription in_alert_description, slim_int in_alert_ecode)
{
	slim_bool unresumable;

	switch (in_alert_description) {
	case SLIM_SSL_AD_CLOSE_NOTIFY:
	case SLIM_SSL_AD_USER_CANCELED:
		self->fAlert.fLevel = SLIM_SSL_AL_WARNING;
		unresumable = slim_false;
		break;
	case SLIM_SSL_AD_UNEXPECTED_MESSAGE:
	case SLIM_SSL_AD_BAD_RECORD_MAC:
	case SLIM_SSL_AD_DECRYPTION_FAILED:
	case SLIM_SSL_AD_RECORD_OVERFLOW:
	case SLIM_SSL_AD_DECOMPRESSION_FAILURE:
	case SLIM_SSL_AD_HANDSHAKE_FAILURE:
	case SLIM_SSL_AD_BAD_CERTIFICATE:
	case SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE:
	case SLIM_SSL_AD_CERTIFICATE_REVOKED:
	case SLIM_SSL_AD_CERTIFICATE_EXPIRED:
	case SLIM_SSL_AD_CERTIFICATE_UNKNOWN:
	case SLIM_SSL_AD_ILLEGAL_PARAMETER:
	case SLIM_SSL_AD_UNKNOWN_CA:
	case SLIM_SSL_AD_ACCESS_DENIED:
	case SLIM_SSL_AD_DECODE_ERROR:
	case SLIM_SSL_AD_DECRYPT_ERROR:
	case SLIM_SSL_AD_EXPORT_RESTRICTION:
	case SLIM_SSL_AD_PROTOCOL_VERSION:
	case SLIM_SSL_AD_INSUFFICIENT_SECURITY:
	case SLIM_SSL_AD_INTERNAL_ERROR:
		self->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		unresumable = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		in_alert_description = SLIM_SSL_AD_INTERNAL_ERROR;
		self->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		unresumable = slim_true;
		break;
	}

	if (unresumable) {
		iTSSL_DeleteSession(self);
	}

	if (self->fState == SLIM_SSL_ST_DORMANT && in_alert_description == SLIM_SSL_AD_HANDSHAKE_FAILURE) {
		/* no alert is sent */
		return in_alert_ecode;
	}

	self->fAlert.fDescription = in_alert_description;
	self->fAlertEcode = in_alert_ecode;
	self->fState = SLIM_SSL3_ST_ALERT_PACK;
	SLIM_SSL_DP(self->fClass, ("SSL handshake state : SLIM_SSL3_ST_ALERT_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(self);
	return SLIM_E_WOULDBLOCK;
}

#endif /* SLIM_CONFIG_USE_SSL */
