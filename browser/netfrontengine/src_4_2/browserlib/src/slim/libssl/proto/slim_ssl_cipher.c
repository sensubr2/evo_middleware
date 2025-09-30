/*
	slim_ssl_cipher.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*=============
	ROM Data
 =============*/

/* padding data array */
SLIM_ROM slim_byte cSlim_SSL3Padding0x36[] = {
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
	0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36
};


SLIM_ROM slim_byte cSlim_SSL3Padding0x5c[] = {
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
	0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c
};



SLIM_ROM TSSLCipherSuiteInfo cSlim_SSLCipherSuiteInfo[SLIM_SSL_CIPHER_SUITES] = {
	/* SLIM_SSL_CS_NULL_NULL_NULL */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG	
		SLIM_T("Null with Null Null"),
	#endif
		SLIM_SSL_AUTH_ALGO_NULL, SLIM_SSL_KYEX_ALGO_NULL,
		SLIM_SSL_CIPHER_ALGO_NULL, SLIM_SSL_DIGEST_ALGO_NULL,
		{0x00, 0x00, 0x00}
	},

	/* SLIM_SSL2_CS_RSA_RC4_40_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC4-40 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC4_40, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x02, 0x00, 0x80}
	},
	/* SLIM_SSL2_CS_RSA_RC2_40_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC2-40 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC2_40, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x04, 0x00, 0x80}
	},
#ifndef SLIM_CONFIG_SSL_EXPORT
	/* SLIM_SSL2_CS_RSA_RC4_128_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC4-128 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC4_128, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x01, 0x00, 0x80}
	},
	/* SLIM_SSL2_CS_RSA_RC2_128_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC2-128 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC2_128, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x03, 0x00, 0x80}
	},
	/* SLIM_SSL2_CS_RSA_DES_56_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with DES-56 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_DES_56, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x06, 0x00, 0x40}
	},
	/* SLIM_SSL2_CS_RSA_3DES_168_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with 3DES-168 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_3DES_168, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x07, 0x00, 0xc0}
	},
#endif /* SLIM_CONFIG_SSL_EXPORT */

	/* SLIM_SSL3_CS_RSA_NULL_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with Null MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_NULL, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x00, 0x00, 0x01}
	},
	/* SLIM_SSL3_CS_RSA_NULL_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with Null SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_NULL, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x02}
	},
	/* SLIM_SSL3_CS_RSA_RC4_40_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC4-40 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC4_40, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x00, 0x00, 0x03}
	},
	/* SLIM_SSL3_CS_RSA_RC2_40_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC2-40 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC2_40, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x00, 0x00, 0x06}
	},
	/* SLIM_SSL3_CS_RSA_DES_40_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with DES-40 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_DES_40, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x08}
	},
#ifndef SLIM_CONFIG_SSL_EXPORT
	/* SLIM_SSL3_CS_RSA_RC4_128_MD5 */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC4-128 MD5"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC4_128, SLIM_SSL_DIGEST_ALGO_MD5,
		{0x00, 0x00, 0x04}
	},
	/* SLIM_SSL3_CS_RSA_RC4_128_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with RC4-128 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_RC4_128, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x05}
	},
	/* SLIM_SSL3_CS_RSA_DES_56_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with DES-56 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_DES_56, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x09}
	},
	/* SLIM_SSL3_CS_RSA_3DES_168_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with 3DES-168 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_3DES_168, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x0a}
	},
	/* SLIM_TLS1_CS_RSA_AES_128_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with AES-128 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_AES_128, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x2f}
	},
	/* SLIM_TLS1_CS_RSA_AES_256_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with AES-256 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_AES_256, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x35}
	}
#ifdef SLIM_CONFIG_CRYPT_USE_CAMELLIA
	,
	/* SLIM_TLS1_CS_RSA_CAMELLIA_128_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with Camellia-128 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_CAMELLIA_128, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x41}
	},
	/* SLIM_TLS1_CS_RSA_CAMELLIA_256_SHA */
	{
	#ifdef SLIM_CONFIG_SSL_DEBUG
		SLIM_T("RSA with Camellia-256 SHA"),
	#endif
		SLIM_SSL_AUTH_ALGO_RSA, SLIM_SSL_KYEX_ALGO_RSA,
		SLIM_SSL_CIPHER_ALGO_CAMELLIA_256, SLIM_SSL_DIGEST_ALGO_SHA,
		{0x00, 0x00, 0x84}
	}
#endif /* SLIM_CONFIG_CRYPT_USE_CAMELLIA */
#endif /* SLIM_CONFIG_SSL_EXPORT */
};


/*
	struct TSSLCipherAlgoInfo_ {
		slim_int	fFlag;
		slim_int	fID;
		slim_int	fKeySize;
		slim_int	fExpKeySize;
		slim_int	fEffKeyBits;
		slim_int	fIVSize;
		slim_int	fBlkSize;
	};
	typedef struct TSSLCipherAlgoInfo_ TSSLCipherAlgoInfo;
*/
SLIM_ROM TSSLCipherAlgoInfo cSlim_SSLCipherAlgoInfo[SLIM_SSL_CIPHER_ALGOS] = {
	/* SLIM_SSL_CIPHER_ALGO_NULL */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_STREAM | SLIM_SSL_CIPHER_ALGO_FLAG_EXPORT,
		SLIM_CRYPT_CIPHER_ALGO_NULL, 0, 0, 0, 0, 1
	},
	/* SLIM_SSL_CIPHER_ALGO_RC4_40 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_STREAM | SLIM_SSL_CIPHER_ALGO_FLAG_EXPORT,
		SLIM_CRYPT_CIPHER_ALGO_RC4, 5, 16, 40, 0, 1
	},
	/* SLIM_SSL_CIPHER_ALGO_RC4_128 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_STREAM,
		SLIM_CRYPT_CIPHER_ALGO_RC4, 16, 16, 128, 0, 1
	},
	/* SLIM_SSL_CIPHER_ALGO_RC2_40 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_EXPORT,
		SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 5, 16, 40, 8, 8
	},
	/* SLIM_SSL_CIPHER_ALGO_RC2_128 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_RC2_CBC, 16, 16, 128, 8, 8
	},
	/* SLIM_SSL_CIPHER_ALGO_DES_40 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_EXPORT,
		SLIM_CRYPT_CIPHER_ALGO_DES_CBC, 5, 8, 40, 8, 8
	},
	/* SLIM_SSL_CIPHER_ALGO_DES_56 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_DES_CBC, 8, 8, 56, 8, 8
	},
	/* SLIM_SSL_CIPHER_ALGO_3DES_168 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_DES3_CBC, 24, 24, 168, 8, 8
	},
	/* SLIM_SSL_CIPHER_ALGO_AES_128 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_AES_CBC, 16, 16, 128, 16, 16
	},
	/* SLIM_SSL_CIPHER_ALGO_AES_256 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_AES_CBC, 32, 32, 256, 16, 16
	}
#ifdef SLIM_CONFIG_CRYPT_USE_CAMELLIA
	,
	/* SLIM_SSL_CIPHER_ALGO_CAMELLIA_128 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_CAMELLIA_CBC, 16, 16, 128, 16, 16
	},
	/* SLIM_SSL_CIPHER_ALGO_CAMELLIA_256 */
	{
		SLIM_SSL_CIPHER_ALGO_FLAG_NONE,
		SLIM_CRYPT_CIPHER_ALGO_CAMELLIA_CBC, 32, 32, 256, 16, 16
	}
#endif /* SLIM_CONFIG_CRYPT_USE_CAMELLIA */
};


/*
	struct TSSLDigestAlgoInfo_ {
		slim_int	fID;
		slim_int	fDigestSize;
		slim_int	fPaddingSize;
	};
	typedef TSSLDigestAlgoInfo_ TSSLDigestAlgoInfo;
*/
SLIM_ROM TSSLDigestAlgoInfo cSlim_SSLDigestAlgoInfo[SLIM_SSL_DIGEST_ALGOS] = {
	/* SLIM_SSL_DIGEST_ALGO_NULL */
	{SLIM_CRYPT_MD_ALGO_NULL, 0, 0},
	/* SLIM_SSL_DIGEST_ALGO_MD5 */
	{SLIM_CRYPT_MD_ALGO_MD5, SLIM_CRYPT_MD5_DIGESTSIZE, 48},
	/* SLIM_SSL_DIGEST_ALGO_SHA */
	{SLIM_CRYPT_MD_ALGO_SHA1, SLIM_CRYPT_SHS_DIGESTSIZE, 40}
};



/*========
	API
 ========*/

slim_int
TSSLCipherAlgo_CalcPadLen(TSSLCipherAlgo self, slim_int in_len)
{
	slim_int blk_size;

	if (TSSLCipherAlgo_IsStream(self))
		return 0;

	blk_size = TSSLCipherAlgo_BlkSize(self);
	SLIM_ASSERT(blk_size == 8 || blk_size == 16);

	return SLIM_POSITIVE_MOD_P2((blk_size - SLIM_POSITIVE_MOD_P2(in_len, blk_size)), blk_size);
}


slim_int
TSSLCipherSuitePref_PackV2(TSSLCipherSuitePref *self, slim_byte *out_buf)
{
	if (out_buf) {
		slim_int i, j;
		TSSLCipherSuite suite;

		for (i = 0; i < self->fV2Size; ++i) {
			suite = self->fV2List[i];
			for (j = 0; j < 3; ++j)
				*out_buf++ = TSSLCipherSuite_ID(suite, j);
		}
	}

	return (self->fV2Size * 3);
}

SLIM_ROM slim_byte cSlim_TLSEmptyRenegotiationInfoSCSV[4] = {0x00, 0x00, 0xFF};

slim_int
TSSLCipherSuitePref_PackV3(TSSLCipherSuitePref *self, slim_bool in_v3, slim_bool in_with_ri_scsv, slim_byte *out_buf)
{
	slim_int n, m;

	if (in_v3) {
		n = 1, m = 2;
	}
	else {
		n = 0, m = 3;
	}

	if (out_buf) {
		slim_int i, j;
		TSSLCipherSuite suite;

		if (in_with_ri_scsv) {
			for (j = n; j < 3; ++j)
				*out_buf++ = cSlim_TLSEmptyRenegotiationInfoSCSV[j];
		}

		for (i = 0; i < self->fV3Size; ++i) {
			suite = self->fV3List[i];
			for (j = n; j < 3; ++j)
				*out_buf++ = TSSLCipherSuite_ID(suite, j);
		}
	}

	if (in_with_ri_scsv) {
		return ((self->fV3Size + 1) * m);
	} else {
		return (self->fV3Size * m);
	}
}


TSSLCipherSuite
TSSLCipherSuitePref_FindV2(TSSLCipherSuitePref *self, slim_byte *in_id)
{
	slim_int i;
	TSSLCipherSuite suite;

	SLIM_INT_UNINITIALIZE(suite);

	for (i = 0; i < self->fV2Size; ++i) {
		suite = self->fV2List[i];
		if (TSSLCipherSuite_ID(suite, 0) == in_id[0] &&
			TSSLCipherSuite_ID(suite, 1) == in_id[1] &&
			TSSLCipherSuite_ID(suite, 2) == in_id[2]    )
			break;
	}

	return (i < self->fV2Size ? suite : SLIM_SSL_CS_UNKNOWN);
}


TSSLCipherSuite
TSSLCipherSuitePref_FindV3(TSSLCipherSuitePref *self, slim_byte *in_id)
{
	slim_int i;
	TSSLCipherSuite suite;

	SLIM_INT_UNINITIALIZE(suite);

	for (i = 0; i < self->fV3Size; ++i) {
		suite = self->fV3List[i];
		if (TSSLCipherSuite_ID(suite, 1) == in_id[0] && 
			TSSLCipherSuite_ID(suite, 2) == in_id[1]    )
			break;
	}

	return (i < self->fV3Size ? suite : SLIM_SSL_CS_UNKNOWN);
}

#endif /* SLIM_CONFIG_USE_SSL */
