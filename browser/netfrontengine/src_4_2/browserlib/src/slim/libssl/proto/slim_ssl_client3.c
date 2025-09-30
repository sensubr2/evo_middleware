/*
	slim_ssl_client3.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*=============
	ROM Data
 =============*/

/* Length of an exportable RSA Modulus */
#define SLIM_SSL_EXPORTABLE_RSA_MODLEN	128

/* SSLv3 Sender Label */
SLIM_PRIVATE SLIM_ROM slim_char cSlim_SSLv3SenderCLNT[] = "CLNT";
SLIM_PRIVATE SLIM_ROM slim_char cSlim_SSLv3SenderSRVR[] = "SRVR";

/* TLS Finished Label */
#define SLIM_TLS_FIN_SEED_SIZE		(SLIM_CRYPT_MD5_DIGESTSIZE + SLIM_CRYPT_SHS_DIGESTSIZE)
SLIM_PRIVATE SLIM_ROM slim_char cSlim_TLSv1FinLabelClient[] = "client finished";
SLIM_PRIVATE SLIM_ROM slim_char cSlim_TLSv1FinLabelServer[] = "server finished";



/*====================
	Local Functions
 ====================*/

#define TTLSExtension_Type(self) ((self)->fType)
#define iTSSL3_PackExtension(iself, ext, out_buf) (*((ext)->fPack))((iself), (out_buf))
#define iTSSL3_OnExtensionPresent(iself, ext, in_buf, in_len) (*((ext)->fOnPresent))((iself), (in_buf), (in_len))
#define iTSSL3_OnExtensionAbsent(iself, ext) (*((ext)->fOnAbsent))((iself))

#define slim_ssl_is_ca_list_empty(self)	(self == slim_nil)


static slim_bool
slim_ssl_is_trust_root(slim_byte *self, slim_byte *in_ca, slim_int in_len)
{
	slim_int list_len, ca_len;

	SLIM_ASSERT(self != slim_nil);

	slim_ssl_ptr_to_u16(list_len, self);
	self += 2;

	while (list_len > 0) {
		slim_ssl_ptr_to_u16(ca_len, self);
		self += 2;
		if (ca_len == in_len && !slim_memcmp(self, in_ca, ca_len))
			return slim_true;
		self += ca_len;
		list_len = (list_len - (ca_len + 2));
		SLIM_ASSERT(list_len >= 0);
	}
	return slim_false;
}


#define slim_ssl3_master_secret(pms, c_rand, s_rand, ms)		slim_ssl3_secret_digest(3, pms, c_rand, s_rand, ms)
#define slim_ssl3_key_block(cnt, ms, s_rand, c_rand, k_blk)		slim_ssl3_secret_digest(cnt, ms, s_rand, c_rand, k_blk)


/*
	CertificateVerify-Digest
		SSLv3.0
			md5_hash = MD5(master_secret + cSlim_SSL3Padding0x5c(0x5c, 48 times)
						   + MD5(handshake_messages + master_secret + cSlim_SSL3Padding0x36(0x36, 48 times)))
			sha_hash = SHA(master_secret + cSlim_SSL3Padding0x5c(0x5c, 40 times)
						   + SHA(handshake_messages + master_secret + cSlim_SSL3Padding0x36(0x36, 40 times)))
		TLSv1.0
			md5_hash = MD5(handshake_messages)
			sha_hash = SHA(handshake_messages)

	Finished-Digest
		SSLv3.0
			md5 hash = MD5(master_secret + cSlim_SSL3Padding0x5c(0x5c, 48 times)
						   + MD5(handshake_messages + Sender + master_secret + cSlim_SSL3Padding0x36(0x36, 48 times)))
			sha hash = SHA(master_secret + cSlim_SSL3Padding0x5c(0x5c, 40 times)
						   + SHA(handshake_messages + Sender + master_secret + cSlim_SSL3Padding0x36(0x36, 40 times)))
		TLSv1.0
			md5_hash = MD5(handshake_messages)
			sha_hash = SHA(handshake_messages)

			PRF(master_secret, finished_label, MD5(handshake_messages) + SHA(handshake_messages)) [0..11]
*/
static slim_bool
slim_ssl3_digest(TMD *in_ctx, slim_char *in_label, slim_byte *in_ms, slim_byte *out_digest)
{
	TMD *ctx;
	slim_int pad_len;

	ctx = slim_memory_alloc(sizeof(TMD));
	if (ctx == slim_nil)
		return slim_false;

	pad_len = (TMD_Algo(in_ctx) == SLIM_CRYPT_MD_ALGO_MD5 ? 48 : 40);

	/* inner */
	slim_memcpy(ctx, in_ctx, sizeof(TMD));
	if (in_label)
		TMD_UpdateCtx(ctx, in_label, slim_strlen(in_label));
	TMD_UpdateCtx(ctx, in_ms, SLIM_SSL3_MS_SIZE);
	TMD_UpdateCtx(ctx, (slim_byte *)cSlim_SSL3Padding0x36, pad_len);
	TMD_EndCtx(ctx, out_digest);

	/* outer */
	TMD_BeginCtx(ctx);
	TMD_UpdateCtx(ctx, in_ms, SLIM_SSL3_MS_SIZE);
	TMD_UpdateCtx(ctx, (slim_byte *)cSlim_SSL3Padding0x5c, pad_len);
	TMD_UpdateCtx(ctx, out_digest, TMD_Size(in_ctx));
	TMD_EndCtx(ctx, out_digest);

	TMD_Finalize(ctx);
	slim_memory_free(ctx);
	return slim_true;
}


#define slim_ssl3_verify_digest(ctx, ms, digest)		slim_ssl3_digest(ctx, slim_nil, ms, digest)
#define slim_ssl3_fin_digest(ctx, label, ms, digest)	slim_ssl3_digest(ctx, label, ms, digest)


static slim_bool
slim_ssl3_secret_digest(slim_int in_count, slim_byte *in_secret, slim_byte *in_random1, slim_byte *in_random2, 
						slim_byte *out_secret)
{
	slim_char pad_char[1];
	slim_int i, j;
	TMD *ctx;
	slim_byte digest[SLIM_CRYPT_SHS_DIGESTSIZE];

	ctx = slim_memory_alloc(sizeof(TMD));
	if (ctx == slim_nil)
		return slim_false;

	pad_char[0] = SLIM_C('A');

	TMD_Initialize(ctx, SLIM_CRYPT_MD_ALGO_NULL);
	for (i = 0; i < in_count; ++i) {
		SLIM_ASSERT(pad_char[0] >= SLIM_C('A'));
		SLIM_ASSERT(pad_char[0] <= SLIM_C('Z'));

		/* inner hash */
		TMD_ChangeAlgo(ctx, SLIM_CRYPT_MD_ALGO_SHA1);
		TMD_BeginCtx(ctx);
		for (j = 0; j <= i; ++j)
			TMD_UpdateCtx(ctx, (slim_byte *)pad_char, 1);
		TMD_UpdateCtx(ctx, in_secret, SLIM_SSL3_MS_SIZE);
		TMD_UpdateCtx(ctx, in_random1, SLIM_SSL3_RANDOM_SIZE);
		TMD_UpdateCtx(ctx, in_random2, SLIM_SSL3_RANDOM_SIZE);
		TMD_EndCtx(ctx, digest);

		/* outer hash */
		TMD_ChangeAlgo(ctx, SLIM_CRYPT_MD_ALGO_MD5);
		TMD_BeginCtx(ctx);
		TMD_UpdateCtx(ctx, in_secret, SLIM_SSL3_MS_SIZE);
		TMD_UpdateCtx(ctx, digest, SLIM_CRYPT_SHS_DIGESTSIZE);
		TMD_EndCtx(ctx, out_secret);

		out_secret += SLIM_CRYPT_MD5_DIGESTSIZE;
		pad_char[0] = (slim_char)(pad_char[0] + 1);
    }
	TMD_Finalize(ctx);

	slim_memory_free(ctx);
	slim_memset(digest, 0, SLIM_CRYPT_SHS_DIGESTSIZE);
	return slim_true;
}


static slim_bool
iTSSL3_GenerateKeys(iTSSL *iself)
{
	slim_int needed_MD5_outputs;
	slim_int hash_size, key_material, expanded_key_material, iv_size;

	slim_byte *client_random, *server_random;
	slim_byte *master_secret;
	slim_byte *key_block;
	slim_byte *blockp;

	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;

	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fPendingSWParams.fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(iself->fPendingSWParams.fCipherSuite);

	hash_size = TSSLDigestAlgo_DigestSize(digest_algo);
	key_material = TSSLCipherAlgo_KeySize(cipher_algo);
	expanded_key_material = TSSLCipherAlgo_ExpKeySize(cipher_algo);
	iv_size = TSSLCipherAlgo_IVSize(cipher_algo);

	if (TSSLCipherAlgo_IsStream(cipher_algo))
		needed_MD5_outputs = SLIM_HOWMANY((hash_size + key_material) * 2, SLIM_CRYPT_MD5_DIGESTSIZE);
	else
		needed_MD5_outputs = SLIM_HOWMANY((hash_size + key_material + iv_size) * 2, SLIM_CRYPT_MD5_DIGESTSIZE);

	key_block = slim_memory_alloc(needed_MD5_outputs * SLIM_CRYPT_MD5_DIGESTSIZE);
	if (key_block == slim_nil)
		return slim_false;

	client_random = iself->fClientRandom.fData;
	server_random = iself->fServerRandom.fData;
	master_secret = iself->fMasterSecret.fData;

	if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		/* full handshake. pre master -> master */
		if (!slim_ssl3_master_secret(iself->fPreMasterSecret.fData, client_random, server_random, master_secret)) {
			slim_memory_free(key_block);
			return slim_false;
		}
	}

	/* Generate key_block */
	if (!slim_ssl3_key_block(needed_MD5_outputs, master_secret, server_random, client_random, key_block)) {
		slim_memory_free(key_block);
		return slim_false;
	}

	blockp = key_block;

	/* MACSecret */
	slim_memcpy(iself->fPendingCWParams.fMACKey.fData, blockp, hash_size);	blockp += hash_size;
	slim_memcpy(iself->fPendingSWParams.fMACKey.fData, blockp, hash_size);	blockp += hash_size;
	iself->fPendingCWParams.fMACKey.fLen = hash_size;
	iself->fPendingSWParams.fMACKey.fLen = hash_size;

	if (TSSLCipherAlgo_IsExport(cipher_algo)) {
		/* As cipher type is exportable, we must generate final key and final IV */
		TMD *ctx;
		slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE];

		ctx = slim_memory_alloc(sizeof(TMD));
		if (ctx == slim_nil) {
			slim_memory_free(key_block);
			return slim_false;
		}

		TMD_Initialize(ctx, SLIM_CRYPT_MD_ALGO_MD5);

		/* make up final client_write_key */
		TMD_BeginCtx(ctx);
		TMD_UpdateCtx(ctx, blockp, key_material);	blockp += key_material;
		TMD_UpdateCtx(ctx, client_random, SLIM_SSL3_RANDOM_SIZE);
		TMD_UpdateCtx(ctx, server_random, SLIM_SSL3_RANDOM_SIZE);
		TMD_EndCtx(ctx, iself->fPendingCWParams.fCipherKey.fData);
		iself->fPendingCWParams.fCipherKey.fLen = expanded_key_material;

		/* make up final client write IV (reuse newMD5buf of client_hello_random and server hello random) */
		if (iv_size) {
			TMD_BeginCtx(ctx);
			TMD_UpdateCtx(ctx, client_random, SLIM_SSL3_RANDOM_SIZE);
			TMD_UpdateCtx(ctx, server_random, SLIM_SSL3_RANDOM_SIZE);
			TMD_EndCtx(ctx, digest);
			slim_memcpy(iself->fPendingCWParams.fIV.fData, digest, iv_size);
		}
		iself->fPendingCWParams.fIV.fLen = iv_size;

		/* make up final server write key */
		TMD_BeginCtx(ctx);
		TMD_UpdateCtx(ctx, blockp, key_material);		/* blockp += key_material; (unnecessary) */
		TMD_UpdateCtx(ctx, server_random, SLIM_SSL3_RANDOM_SIZE);
		TMD_UpdateCtx(ctx, client_random, SLIM_SSL3_RANDOM_SIZE);
		TMD_EndCtx(ctx, iself->fPendingSWParams.fCipherKey.fData);
		iself->fPendingSWParams.fCipherKey.fLen = expanded_key_material;

		/* make up final server write IV (reuse newMD5buf of server hello random and client_hello_random) */
		if (iv_size) {
			TMD_BeginCtx(ctx);
			TMD_UpdateCtx(ctx, server_random, SLIM_SSL3_RANDOM_SIZE);
			TMD_UpdateCtx(ctx, client_random, SLIM_SSL3_RANDOM_SIZE);
			TMD_EndCtx(ctx, digest);
			slim_memcpy(iself->fPendingSWParams.fIV.fData, digest, iv_size);
		}
		iself->fPendingSWParams.fIV.fLen = iv_size;

		TMD_Finalize(ctx);
		slim_memory_free(ctx);
	}
#ifndef SLIM_CONFIG_SSL_EXPORT
	else {
		/* copy a part of key_block to keys */
		slim_memcpy(iself->fPendingCWParams.fCipherKey.fData, blockp, key_material);	blockp += key_material;
		slim_memcpy(iself->fPendingSWParams.fCipherKey.fData, blockp, key_material);	blockp += key_material;
		slim_memcpy(iself->fPendingCWParams.fIV.fData, blockp, iv_size);		blockp += iv_size;
		slim_memcpy(iself->fPendingSWParams.fIV.fData, blockp, iv_size);		/* blockp += iv_size; (unnecessary) */
		iself->fPendingCWParams.fCipherKey.fLen = key_material;
		iself->fPendingSWParams.fCipherKey.fLen = key_material;
		iself->fPendingCWParams.fIV.fLen = iv_size;
		iself->fPendingSWParams.fIV.fLen = iv_size;
	}
#endif /* SLIM_CONFIG_SSL_EXPORT */

	slim_memory_free(key_block);
	return slim_true;
}


static TClientCertList
iTSSL3_MakeClientCertList(iTSSL *iself)
{
	slim_int i, result, length;
	TClientCertList candidate;
	slim_bool trusted;
	slim_handle ca_list_hdl;
	slim_byte *ca_list;
	TCert *root;

	TClientCertList list = slim_nil;

	SLIM_ENTER(iTSSL3_MakeClientCertList);

	result = TCertDBManager_MakeClientCertList(&iself->fCertDBManager, &candidate);
	if (result != SLIM_E_OK)
		return slim_nil;

	ca_list_hdl = iself->fCAList;

	if (slim_ssl_is_ca_list_empty(ca_list_hdl))
		return candidate;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	list = ClientCertList_New();
	SLIM_FROM_POP();
	if (!list)
		goto fail;

	ca_list = slim_handle_lock(ca_list_hdl);
	length = TClientCertList_Length(candidate);

	for (i = 0; i < length; ++i) {
		if (TClientCertList_BeginDecodeRootCert(candidate, i, &root) != SLIM_CERT_E_OK) {
			slim_handle_unlock(ca_list_hdl);
			goto fail;
		}

		trusted = slim_ssl_is_trust_root(ca_list, root->fIssuer.fData, root->fIssuer.fLen);
		TClientCertList_EndDecodeRootCert(candidate, i, root);

		if (trusted) {
			TClientCertListItem item;

			item.fVerificationResults = SLIM_E_OK;
			item.fCertPath = TClientCertList_CertPath(candidate, i);
			if (TClientCertList_Append(list, &item) < 0) {
				slim_handle_unlock(ca_list_hdl);
				goto fail;
			}
			TClientCertList_SetCertPath(candidate, i, slim_nil);
		}
	}

	slim_handle_unlock(ca_list_hdl);

	TClientCertList_Delete(candidate);

	return list;

fail:
	TClientCertList_Delete(candidate);
	if (list)
		TClientCertList_Delete(list);
	return slim_nil;
}



/*========
	API
 ========*/

/*
	Pack ClientHello message.
*/
slim_int
iTSSL3_ClientHello_Pack(iTSSL *iself)
{
	slim_int suites_len, extensions_len, ext_len;
	slim_byte *handshakep, *packer, *lengthp, *extensions_lengthp;
	TSSLCipherSuitePref pref;
	slim_int i;

	slim_word length = 0;
	
	packer = handshakep = iself->fWriteBuf.fPtr + SLIM_SSL3_REC_HEADER_SIZE;

	/* client hello type */
	*packer++ = SLIM_SSL3_MT_CLIENT_HELLO;

	/* length */
	lengthp = packer;
	packer += 3;

	/* version */
	*packer++ = 0x03;
	*packer++ = (slim_byte)(iself->fVersion.fMinor);	/* 0x00 (V3) or 0x01 (TLS) */
	length += 2;

	/* client random */
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(&iself->fClass->fRandomGenerator, packer, SLIM_SSL3_RANDOM_SIZE)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
	slim_memcpy(iself->fClientRandom.fData, packer, SLIM_SSL3_RANDOM_SIZE);
	iself->fClientRandom.fSize = SLIM_SSL3_RANDOM_SIZE;
	packer += SLIM_SSL3_RANDOM_SIZE;
	length += SLIM_SSL3_RANDOM_SIZE;

	/* session ID */
	*packer++ = (slim_byte)iself->fSessionId.fLen;
	slim_memcpy(packer, &iself->fSessionId.fData, iself->fSessionId.fLen);
	packer += iself->fSessionId.fLen;
	length += (iself->fSessionId.fLen + 1);

	/* cipher suites */
	SSL_CipherSuitePref(iself->fClass, &pref);
	suites_len = TSSLCipherSuitePref_PackV3(&pref, slim_true /* v3 format */, 
											!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST),
											packer + 2);
	slim_ssl_u16_to_ptr(packer, suites_len);
	packer += (2 + suites_len);
	length += (2 + suites_len);

	/* compression is not supported now */
	*packer++ = 0x01;
	*packer++ = 0x00;
	length += 2;

	/* TLS extensions */
	extensions_lengthp = packer;
	packer += 2;	/* Skip 2 bytes as the length of "Extension
					   client_hello_extension_list<0..2^16-1>". (See
					   RFC4366, "2.1. Extended Client Hello") */
	extensions_len = 0;
	for (i = 0; i < iself->fTLSExtensionsNum; i++) {
		ext_len = iTSSL3_PackExtension(iself, &iself->fTLSExtensions[i], packer);
		packer += ext_len;
		extensions_len += ext_len;
	}
	if (extensions_len > 0) {
		slim_ssl_u16_to_ptr(extensions_lengthp, extensions_len);
		length += (2 + extensions_len);
	}

	slim_ssl_u24_to_ptr(lengthp, length);

	/*
		iself->fWriteBuf.fLen    : handshake message length
		iself->fWriteBuf.fOfs    : offset to record header
		iself->fWriteBuf.fCurLen : current buffer length
	*/
	iself->fWriteBuf.fLen = length + SLIM_SSL3_MSG_HEADER_SIZE;
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fLen + SLIM_SSL3_REC_HEADER_SIZE;

	iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fWriteBuf.fLen);

	iself->fState = SLIM_SSL3_ST_CLIENT_HELLO_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_HELLO_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send ClientHello Message
*/
slim_int
iTSSL3_ClientHello_Send(iTSSL *iself)
{
	slim_int status;

	SLIM_ASSERT(iself->fWriteBuf.fOfs == 0);

	/* flush send packet */
	if ((status = iTSSL3_SendHandshake(iself, slim_false)) != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL3_ST_SERVER_HELLO_RECV;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_HELLO_RECV"));

	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_CLIENT_HELLO) >= 0) {
		/* start timer */
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_CLIENT_HELLO;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
/*
	Pack V2ClientHello Message.
	NOT faithful to The SSL Protocol, but to Netscape Navigator
*/
slim_int
iTSSL3_V2ClientHello_Pack(iTSSL *iself)
{
	slim_byte *packer;
	slim_byte *data;
	slim_int length;
	TSSLCipherSuitePref pref;

	slim_int v2_suites_len = 0;
	slim_int v3_suites_len = 0;

	/* Size of record header is 2 bytes because this message is sent as plain text */
	packer = iself->fWriteBuf.fPtr + 2;

	data = packer + 9;

	/* client hello type */
	*packer++ = SLIM_SSL2_MT_CLIENT_HELLO;

	/* version number */
	if (iTSSL_IsConnV3TLS(iself)) {
		/* version 3 in version 2 packet */
		*packer++ = 0x03;
		*packer++ = (slim_byte)(iself->fVersion.fMinor);	/* 0x00 (V3) or 0x01 (TLS) */
	} else {
		/* version 2 packet */
		*packer++ = 0x00;
		*packer++ = 0x02;
	}

	/* cipher suites */
	SSL_CipherSuitePref(iself->fClass, &pref);

#ifndef SLIM_CONFIG_SSL_V2_COMPATIBLE
	if (iTSSL_IsConnV2(iself))
#endif
	{
		v2_suites_len = TSSLCipherSuitePref_PackV2(&pref, data);
		data += v2_suites_len;
	}
#ifndef SLIM_CONFIG_SSL_V2_COMPATIBLE
	if (iTSSL_IsConnV3TLS(iself))
#endif
	{
		v3_suites_len = TSSLCipherSuitePref_PackV3(&pref, slim_false /* v2 format */,
												   !SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST),
												   data);
		data += v3_suites_len;
	}
	*packer++ = 0x00;
	*packer++ = (slim_byte)(v2_suites_len + v3_suites_len);

	/* session ID length */
	*packer++ = 0x00;
	*packer++ = 0x00;

	/* challenge length
		In V2V3 mode, we send 16-byte challenge.
		It denotes that V2V3 mode is ALWAYS performed with NS_CHALLENGE_BUG mode.
	*/
	*packer++ = 0x00;
	*packer++ = SLIM_SSL2_RANDOM_SIZE;
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(&iself->fClass->fRandomGenerator, data, SLIM_SSL2_RANDOM_SIZE)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
	slim_memcpy(iself->fClientRandom.fData, data, SLIM_SSL2_RANDOM_SIZE);
	iself->fClientRandom.fSize = SLIM_SSL2_RANDOM_SIZE;

	/*
		iself->fWriteBuf.fLen    : handshake message length
		iself->fWriteBuf.fOfs    : offset to message
		iself->fWriteBuf.fCurLen : current buffer length
	*/
	length = 9 + v2_suites_len + v3_suites_len + SLIM_SSL2_RANDOM_SIZE;
	iself->fWriteBuf.fLen = length;
	iself->fWriteBuf.fOfs = 2;
	iself->fWriteBuf.fCurLen = length + 2;

	iTSSL3_HashHandshakeMessage(iself, iself->fWriteBuf.fPtr + 2, length);

	iself->fState = SLIM_SSL3_ST_V2CLIENT_HELLO_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_V2CLIENT_HELLO_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send V2ClientHello Message
*/
slim_int
iTSSL3_V2ClientHello_Send(iTSSL *iself)
{
	slim_int status;

	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL3_ST_SERVER_HELLO_RECV;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_HELLO_RECV"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);

	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_CLIENT_HELLO) >= 0) {
		/* start timer */
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_CLIENT_HELLO;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	return SLIM_E_WOULDBLOCK;
}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */


/*
	Unpack ServerHello Message, and set SSL data.
*/
slim_int
iTSSL3_ServerHello_Receive(iTSSL *iself)
{
	slim_int status;
	slim_byte *msg;

	status = iTSSL3_RecvHandshake(iself);
	if (status != SLIM_E_OK) {
		if ((status == SLIM_SSL_E_EOF || status == SLIM_SSL_E_TCP_READ) && 
			iself->fVersion.fMajor == 3 && iself->fVersion.fMinor == 1) {
			/* delete for safety */
			iTSSL_DeleteSession(iself);
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Maybe TLS intolerant server..."));
			return SLIM_SSL_E_TLS_INTOLERANT;
		}
		return status;
	}

	SLIM_ASSERT(iself->fReadBuf.fOfs == SLIM_SSL3_REC_HEADER_SIZE);

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;
	slim_ssl_ptr_to_u24(iself->fReadBuf.fLen, msg + 1);
	iself->fReadBuf.fLen += SLIM_SSL3_MSG_HEADER_SIZE;	/* total message length */
	if (iself->fReadBuf.fCurLen < iself->fReadBuf.fLen + iself->fReadBuf.fOfs)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

	switch (*msg) {
	case SLIM_SSL3_MT_HELLO_REQUEST:
		/* HelloRequest message never be included in the message hashes */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We got HelloRequest. Ignore this message"));
		break;
	case SLIM_SSL3_MT_SERVER_HELLO:
		iTSSL3_HashHandshakeMessage(iself, msg, iself->fReadBuf.fLen);
		iself->fState = SLIM_SSL3_ST_SERVER_HELLO_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_HELLO_UNPACK"));
		break;
	default:
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_ServerHello_Unpack(iTSSL *iself)
{
	TSSLCipherSuite suite;
	TSSLCipherSuitePref pref;

	slim_byte session_id_len;
	slim_byte *unpacker;
	slim_byte major, minor;

	slim_bool ext_present[SLIM_SSL_MAX_EXTENSION_NUM];
	slim_int extensions_len, ext_len;
	slim_int ext_type;
	slim_int err;
	slim_int i;

	SLIM_ASSERT(iself->fReadBuf.fOfs == SLIM_SSL3_REC_HEADER_SIZE);

	/* skip message type and length(uint24) */
	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + SLIM_SSL3_MSG_HEADER_SIZE;

	/* protocol version */
	major = *unpacker++;
	minor = *unpacker++;

	/* server random */
	slim_memcpy(iself->fServerRandom.fData, unpacker, SLIM_SSL3_RANDOM_SIZE);
	unpacker += SLIM_SSL3_RANDOM_SIZE;

	/* Client Random
		If this connection is V2V3 mode, 16-byte challenge has beed sent to server.
		Therefore, in order to use 32-byte random, 
		we must fill first 16-byte of ClientRandom 0x00,
		and set last 16-byte the challenge sent to server.
	*/
	if (iself->fClientRandom.fSize == SLIM_SSL2_RANDOM_SIZE) {
		slim_byte tmp[SLIM_SSL2_RANDOM_SIZE];
		slim_byte *random;

		random = iself->fClientRandom.fData;
		slim_memcpy(tmp, random, SLIM_SSL2_RANDOM_SIZE);
		slim_memset(random, 0x00, SLIM_SSL2_RANDOM_SIZE);
		slim_memcpy(random + SLIM_SSL2_RANDOM_SIZE, tmp, SLIM_SSL2_RANDOM_SIZE);
		iself->fClientRandom.fSize = SLIM_SSL3_RANDOM_SIZE;
	}

	/* session id */
	session_id_len = *unpacker++;
	if (session_id_len > SLIM_SSL_MAX_SESSION_ID_LEN) {
		/* too long id!! */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : too long ID length %d!!", session_id_len));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_SSL_E_BAD_MESSAGE);
	} else if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		/* Client has wanted to reuse ID. */
		if (session_id_len == 0) {
			/* Client gets empty-ID. */
			/* The session will NOT be cached and therefore can NOT be resumed. */
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : ID will not be cached in Server's DB"));
			SLIM_ASSERT(iself->fServerCertList != slim_nil);
			iTSSL_ClearSession(iself);
		} else if (iself->fSessionId.fLen == session_id_len &&
			slim_memcmp(iself->fSessionId.fData, unpacker, session_id_len) == 0) {
			/* Start to reuse ID. */
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Session reuse"));
			TSSLSessionCache_IncStatHitCnt(
				&iself->fClass->fSessionCache, iself->fServerName, iself->fServerPort);
		} else {
			/* Fail to resumed, but client gets non-zero ID. */
			/* Start new session. */
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Fail to Reuse-ID"));
			SLIM_ASSERT(iself->fServerCertList != slim_nil);
			iTSSL_ClearSession(iself);
			slim_memcpy(iself->fSessionId.fData, unpacker, session_id_len);
			iself->fSessionId.fLen = session_id_len;
		}
	} else {
		/* Client has wanted to do Full-Handshake. */
		slim_memcpy(iself->fSessionId.fData, unpacker, session_id_len);
		iself->fSessionId.fLen = session_id_len;
	}
	unpacker += session_id_len;

	/* cipher suite */
	SSL_CipherSuitePref(iself->fClass, &pref);
	suite = TSSLCipherSuitePref_FindV3(&pref, unpacker);
	if (suite == SLIM_SSL_CS_UNKNOWN)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_SSL_E_CIPHER_SUITE);
	iself->fPendingSWParams.fCipherSuite = suite;
	iself->fPendingCWParams.fCipherSuite = suite;
	unpacker += 2;

	/* compression method */
	SLIM_ASSERT(*unpacker == SLIM_SSL_COMPRESSION_NULL);
	iself->fPendingSWParams.fCompression = *unpacker;
	iself->fPendingCWParams.fCompression = *unpacker;
	unpacker++;

	SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack: SSL Protocol Version %d.%d", major, minor));
	SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack: CipherSuite : %s", TSSLCipherSuite_Name(suite)));

	/* If SessionID is reused, the state goes to SERVER_HELLO_GENERATE_KEY */
	if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		if (major != iself->fVersion.fMajor || minor != iself->fVersion.fMinor)
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);

		iself->fState = SLIM_SSL3_ST_GENERATE_KEY;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_GENERATE_KEY"));
	} else {
		/* If Full-Handshake, the state goes to SERVER_CERTIFICATE */
		iTSSL_DeleteSession(iself);

		switch (major) {
		case 0x03:
			switch (minor) {
			case 0x00:
				/* SSLv3.0 */
				if (iTSSL_IsConnV3(iself)) {
					SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_CONN_TLS, slim_false);
					iself->fAlertSet = iTSSL3_Alert_Set;
					break;
				}
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
			case 0x01:
				/* TLSv1.0 */
				if (iTSSL_IsConnTLS(iself)) {
					iself->fAlertSet = iTTLS_Alert_Set;
					break;
				}
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
			default:
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
			}
			break;
		default:
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
		}

#ifdef SLIM_CONFIG_SSL_AVOID_VERSION_ROLLBACK_BUG
		/* PreMasterSecret.ClientVersion = ServerHello.ServerVersion */
		iself->fVersion.fMajor = iself->fPreMasterSecret.fData[0] = major;
		iself->fVersion.fMinor = iself->fPreMasterSecret.fData[1] = minor;
#else /* !defined(SLIM_CONFIG_SSL_AVOID_VERSION_ROLLBACK_BUG) */
		/* PreMasterSecret.ClientVersion = ClientHello.ClientVersion */
		iself->fPreMasterSecret.fData[0] = (slim_byte)(iself->fVersion.fMajor & 0x00ff);
		iself->fPreMasterSecret.fData[1] = (slim_byte)(iself->fVersion.fMinor & 0x00ff);
		iself->fVersion.fMajor = major;
		iself->fVersion.fMinor = minor;
#endif /* SLIM_CONFIG_SSL_AVOID_VERSION_ROLLBACK_BUG */

		iself->fState = SLIM_SSL3_ST_SERVER_CERT_RECV;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_CERT_RECV"));
	}

	/* TLS extensions */
	slim_memset(ext_present, 0, sizeof(ext_present));
	if (unpacker + 1 < iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + iself->fReadBuf.fLen) {
		slim_ssl_ptr_to_u16(extensions_len, unpacker);
		unpacker += 2;

		while (extensions_len > 0) {
			slim_ssl_ptr_to_u16(ext_type, unpacker);
			unpacker += 2;
			slim_ssl_ptr_to_u16(ext_len, unpacker);
			unpacker += 2;
			if (4 + ext_len > extensions_len) {
				break;
			}
			for (i = 0; i < iself->fTLSExtensionsNum; i++) {
				if (TTLSExtension_Type(&iself->fTLSExtensions[i]) == ext_type) {
					break;
				}
			}
			if (i >= iself->fTLSExtensionsNum) {
				/* RFC4366, "2.3 Hello Extension" says that:
				   [C]lients MUST abort the handshake if they receive
				   an extension type in the extended server hello that
				   they did not request in the associated (extended)
				   client hello. */
				SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : Unexpected TLS extension, type = 0x%04x", ext_type));
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNSUPPORTED_EXTENSION, SLIM_E_GENERIC);
			} else if (ext_present[i]) {
				/* RFC4366, "2.3 Hello Extension" also says that:
				   There MUST NOT be more than one extension of the
				   same type. */
				SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerHello_Unpack : 2nd instance of TLS extension, type = 0x%04x", ext_type));
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
			} else {
				ext_present[i] = slim_true;
				err = iTSSL3_OnExtensionPresent(iself, &iself->fTLSExtensions[i], unpacker, ext_len);
				if (err != SLIM_E_OK) {
					return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, err);
				}
			}
			unpacker += ext_len;
			extensions_len -= (4 + ext_len);
		}
	}
	for (i = 0; i < iself->fTLSExtensionsNum; i++) {
		if (!ext_present[i]) {
			err = iTSSL3_OnExtensionAbsent(iself, &iself->fTLSExtensions[i]);
			if (err != SLIM_E_OK) {
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, err);
			}
		}
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_VERSION(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	We must require a server certificate.
*/
slim_int
iTSSL3_ServerCertificate_Receive(iTSSL *iself)
{
	slim_int status;
	slim_byte *msg;

	if ((status = iTSSL3_RecvHandshake(iself)) != SLIM_E_OK)
		return status;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;
	slim_ssl_ptr_to_u24(iself->fReadBuf.fLen, msg + 1);
	iself->fReadBuf.fLen += SLIM_SSL3_MSG_HEADER_SIZE;	/* total message length */
	if (iself->fReadBuf.fCurLen < iself->fReadBuf.fLen + iself->fReadBuf.fOfs)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

	switch (*msg) {
	case SLIM_SSL3_MT_HELLO_REQUEST:
		/* HelloRequest message never be included in the message hashes */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We got HelloRequest. Ignore this message"));
		break;
	case SLIM_SSL3_MT_CERTIFICATE:
		iTSSL3_HashHandshakeMessage(iself, msg, iself->fReadBuf.fLen);
		iself->fState = SLIM_SSL3_ST_SERVER_CERT_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_CERT_UNPACK"));
		break;
	default:
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Unpack and Verify the server's certificate.
*/
slim_int
iTSSL3_ServerCertificate_Unpack(iTSSL *iself)
{
	slim_byte *unpacker;
	slim_int chain_len;
	slim_int cert_len;
	slim_int cert_limit_len;
	TCertList cert_list;

	slim_int verify_error = SLIM_CERT_E_OK;

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	/* skip message type and length (uint24) */
	unpacker += SLIM_SSL3_MSG_HEADER_SIZE;

	/* skip the length of a combination of cert_list and cert_body */
	slim_ssl_ptr_to_u24(chain_len, unpacker);
	unpacker += 3;

	if (chain_len <= 0)	/* no cert */
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_SSL_E_BAD_MESSAGE);

	if (iself->fReadBuf.fLen != chain_len + SLIM_SSL3_MSG_HEADER_SIZE + 3)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

	cert_list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
	if (!cert_list)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);

	cert_limit_len = SSL_CertLimitLen(iself->fClass);

	while (chain_len > 0) {
		slim_ssl_ptr_to_u24(cert_len, unpacker);
		if (cert_len + 3 > chain_len) {
			TCertList_Delete(cert_list);
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
		}
		if (cert_limit_len > 0 && cert_len > cert_limit_len) {
			TCertList_Delete(cert_list);
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_SSL_E_CERT_LEN);
		}
		unpacker += 3;
		chain_len -= 3;
		if (TCertList_AppendSS(cert_list, unpacker, cert_len, 0) < 0) {
			TCertList_Delete(cert_list);
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
		}
		unpacker += cert_len;
		chain_len -= cert_len;
	}

	if (chain_len != 0) {
		TCertList_Delete(cert_list);
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
	}

	if (SSL_CertChainLimitLen(iself->fClass) > 0 && 
		SSL_CertChainLimitLen(iself->fClass) < TCertList_Length(cert_list))
		verify_error |= SLIM_CERT_E_NOISSUER;

	verify_error |= iTSSL_VerifyCertList(iself, &cert_list);

	if (iself->fServerCertList != slim_nil) {
		if (!TCertList_EqualServerCert(iself->fServerCertList, cert_list)) {
			iself->fCertVerifResult = SLIM_CERT_E_OK;
		}
		TCertList_Delete(iself->fServerCertList);
	}
	iself->fServerCertList = cert_list;

	if (verify_error & SLIM_CERT_E_NOMEM) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerCertificate_Unpack : no memory"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	}
	if (verify_error & SLIM_CERT_E_DB) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerCertificate_Unpack : no memory"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_SSL_E_CERT_DB);
	}

	iself->fCurCertVerifResult = verify_error;

	iself->fState = SLIM_SSL3_ST_SERVER_RSP_RECV_A;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_RSP_RECV_A"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	ServerKeyExchange
	CertificateRequest
	ServerHelloDone
*/
slim_int
iTSSL3_ServerResponse_Receive(iTSSL *iself)
{
	slim_int status;
	slim_byte *msg;
	TCertList cert_list;
	slim_int verify_error;

	if ((status = iTSSL3_RecvHandshake(iself)) != SLIM_E_OK)
		return status;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;
	slim_ssl_ptr_to_u24(iself->fReadBuf.fLen, msg + 1);
	iself->fReadBuf.fLen += SLIM_SSL3_MSG_HEADER_SIZE;	/* total message length */
	if (iself->fReadBuf.fCurLen < iself->fReadBuf.fLen + iself->fReadBuf.fOfs)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

	switch (*msg) {
	case SLIM_SSL3_MT_HELLO_REQUEST:
		/* HelloRequest message never be included in the message hashes */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We got HelloRequest. Ignore this message"));
		break;
	case SLIM_SSL3_MT_SERVER_KEY_EXCHANGE:
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Umm. It may be a server key exchange message."));
		if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_TEMP_RSAKEY)) {
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Not allow to use temporal RSA key!!"))
			goto unexpected_message;
		}
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Trying explicit key exchange mode."));
		if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION) || 
			iself->fState > SLIM_SSL3_ST_SERVER_RSP_RECV_A)
			goto unexpected_message;
		iTSSL3_HashHandshakeMessage(iself, msg, iself->fReadBuf.fLen);
		iself->fState = SLIM_SSL3_ST_SERVER_KEY_EXCH_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_KEY_EXCH_UNPACK"));
		break;
	case SLIM_SSL3_MT_CERTIFICATE_REQUEST:
		if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION) || 
			iself->fState > SLIM_SSL3_ST_SERVER_RSP_RECV_B)
			goto unexpected_message;
		iTSSL3_HashHandshakeMessage(iself, msg, iself->fReadBuf.fLen);
		iself->fState = SLIM_SSL3_ST_CERT_REQ_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CERT_REQ_UNPACK"));
		break;
	case SLIM_SSL3_MT_SERVER_HELLO_DONE:
		/* stop timer */
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_STOP(iself);
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SERVER HELLO DONE"));
		if (iself->fState > SLIM_SSL3_ST_SERVER_HELLO_DONE_RECV)
			goto unexpected_message;

		iTSSL3_HashHandshakeMessage(iself, msg, iself->fReadBuf.fLen);

		if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
			/* full handshake */
			cert_list = iself->fServerCertList;
			verify_error = (iself->fCurCertVerifResult & ~(iself->fCertVerifResult));

			if (cert_list && verify_error && iself->fServerCertConfirmProc) {
				/* upcall to the user */
				if ((*iself->fServerCertConfirmProc)(
						iself->fSelf, verify_error, cert_list, iself->fServerCertConfirmAux)) {
					SLIM_ASSERT(!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));
					SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_true);
				} else {
					goto internal_error;
				}
			} else {
				if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_REMEMBER_CERT_ERR)) {
					iself->fCertVerifResult |= verify_error;
				}
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_AUTHENTICATED_SERVER, slim_true);
			}
		}

		/*
			prepare to send message.

			iself->fWriteBuf.fLen    : message length(0)
			iself->fWriteBuf.fOfs    : offset to record header(0)
			iself->fWriteBuf.fCurLen : offset to packing point(SLIM_SSL3_REC_HEADER_SIZE)
		*/
		iself->fWriteBuf.fLen = iself->fWriteBuf.fOfs = 0;
		iself->fWriteBuf.fCurLen = SLIM_SSL3_REC_HEADER_SIZE;

		if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_CERTIFICATE)) {
			iself->fState = SLIM_SSL3_ST_CLIENT_CERT_SELECT;
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_CERT_SELECT"));
		} else {
			iself->fState = SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS;
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS"));
		}
		break;
	default:
		goto unexpected_message;
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;

unexpected_message:
	return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);

internal_error:
	return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
}


/* 
	Unpack ServerKeyExchange Message, and replace the server's public key.
	Caution!! SLIM supports ONLY RSA.
*/
slim_int
iTSSL3_ServerKeyExchange_Unpack(iTSSL *iself)
{
	slim_int  i, true_modulus_len, status;
	slim_byte *unpacker;
	slim_byte *modulus, *exponent;
	slim_half modulus_len, exponent_len;
	slim_byte *server_params;
	slim_word server_params_len, signature_len;
	slim_half signed_signature_len;
	TSSLSignature signature_buf, digest_buf;
	TMD *ctx;
	TCertList cert_list;
	TRSAPublicKey *pub_key_ptr;
	TCert *server_cert;

	SLIM_WORD_UNINITIALIZE(signature_len);

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	/* skip type and length (uint24) slim_ssl_ptr_to_u24(message_len, unpacker) */
	unpacker += SLIM_SSL3_MSG_HEADER_SIZE;

	server_params = unpacker;

	slim_ssl_ptr_to_u16(modulus_len, unpacker);
	unpacker += 2;
	modulus = unpacker;
	unpacker += modulus_len;

	for (i = 0; modulus[i] == 0x00; ++i) {
		if (i >= modulus_len)
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
	}

	true_modulus_len = modulus_len - i;
	if (true_modulus_len > SLIM_SSL_EXPORTABLE_RSA_MODLEN) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack : RSA Modulus Len = %d. This is invalid !!", 
						true_modulus_len));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
	}
	modulus += i;

	SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack: modulus_len = %d", true_modulus_len));

	slim_ssl_ptr_to_u16(exponent_len, unpacker);
	unpacker += 2;
	exponent = unpacker;
	unpacker += exponent_len;
	server_params_len = 2 + modulus_len + 2 + exponent_len;
	SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack: exponent_len = %d", exponent_len));

	/* public encrypted digests */
	slim_ssl_ptr_to_u16(signed_signature_len, unpacker);
	unpacker += 2;
	SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack: signed_signature_len = %d", signed_signature_len));

	cert_list = iself->fServerCertList;
	SLIM_ASSERT(cert_list);

	if (TCertList_BeginDecodeFirst(cert_list, &server_cert) != SLIM_CERT_E_OK)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_GENERIC);
	if (TCert_PeekSignAlgo(server_cert) != SLIM_BER_OID_ALGO_UNKNOWN) {
		status = TRSAPublicKey_Decrypt(
			&server_cert->fPublicKey, unpacker, (slim_word)signed_signature_len, signature_buf, &signature_len);
	} else {
		status = SLIM_E_GENERIC;
	}
	TCertList_EndDecode(cert_list, server_cert);
	if (status != SLIM_E_OK || signature_len != sizeof(TSSLSignature)) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack: TRSAPublicDecrypt: error status %d", status));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPT_ERROR, SLIM_SSL_E_RSA);
	}
	
	/* generate digests */
	ctx = slim_memory_alloc(sizeof(TMD));
	if (ctx == slim_nil)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	TMD_Initialize(ctx, SLIM_CRYPT_MD_ALGO_MD5);
	TMD_BeginCtx(ctx);
	TMD_UpdateCtx(ctx, iself->fClientRandom.fData, SLIM_SSL3_RANDOM_SIZE);
	TMD_UpdateCtx(ctx, iself->fServerRandom.fData, SLIM_SSL3_RANDOM_SIZE);
	TMD_UpdateCtx(ctx, server_params, server_params_len);
	TMD_EndCtx(ctx, digest_buf);
	TMD_ChangeAlgo(ctx, SLIM_CRYPT_MD_ALGO_SHA1);
	TMD_BeginCtx(ctx);
	TMD_UpdateCtx(ctx, iself->fClientRandom.fData, SLIM_SSL3_RANDOM_SIZE);
	TMD_UpdateCtx(ctx, iself->fServerRandom.fData, SLIM_SSL3_RANDOM_SIZE);
	TMD_UpdateCtx(ctx, server_params, server_params_len);
	TMD_EndCtx(ctx, (slim_byte *)digest_buf + SLIM_CRYPT_MD5_DIGESTSIZE);
	TMD_Finalize(ctx);
	slim_memory_free(ctx);

	/* checking digests */
	if (slim_memcmp(signature_buf, digest_buf, sizeof(TSSLSignature)) != 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerKeyExchange_Unpack: MD5/SHA hash inconsistent!!"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
	}

	pub_key_ptr = &iself->fServerPublicKey;

	/* Set new (temporary) RSA public key */
	if (!TRSAPublicKey_MallocBuf(pub_key_ptr, true_modulus_len, exponent_len)) {
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	}
	slim_memcpy(pub_key_ptr->fModulus.fPtr, modulus, true_modulus_len);
	slim_memcpy(pub_key_ptr->fExponent.fPtr, exponent, exponent_len);

	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_USE_TEMP_RSAKEY, slim_true);
	iself->fState = SLIM_SSL3_ST_SERVER_RSP_RECV_B;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_RSP_RECV_B"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


#ifdef SLIM_CONFIG_SSL_DEBUG
static void
slim_ssl3_debug_cert_type(iTSSL *in_ssl, slim_byte *in_unpacker, slim_int in_len)
{
	slim_int i;
	enum {
		SLIM_SSL3_CERT_TYPE_RSA_SIGN = 1,
		SLIM_SSL3_CERT_TYPE_DSS_SIGN,
		SLIM_SSL3_CERT_TYPE_RSA_FIXED_DH,
		SLIM_SSL3_CERT_TYPE_DSS_FIXED_DH
	};

	SLIM_SSL_DPW(in_ssl->fClass, ("Request Cert Type : "));
	for (i = 0; i < in_len; ++i) {
		switch (*in_unpacker++) {
		case SLIM_SSL3_CERT_TYPE_RSA_SIGN:
			SLIM_SSL_DPW(in_ssl->fClass, ("rsa_sign, "));
			break;
		case SLIM_SSL3_CERT_TYPE_DSS_SIGN:
			SLIM_SSL_DPW(in_ssl->fClass, ("dss_sign, "));
			break;
		case SLIM_SSL3_CERT_TYPE_RSA_FIXED_DH:
			SLIM_SSL_DPW(in_ssl->fClass, ("rsa_fixed_dh, "));
			break;
		case SLIM_SSL3_CERT_TYPE_DSS_FIXED_DH:
			SLIM_SSL_DPW(in_ssl->fClass, ("dss_fixed_dh, "));
			break;
		default:
			SLIM_SSL_DPW(in_ssl->fClass, ("unknown, "));
		}
	}
	SLIM_SSL_DP(in_ssl->fClass, (""));
}
#else
#define slim_ssl3_debug_cert_type(ssl, unpacker, len)	{}
#endif /* SLIM_CONFIG_SSL_DEBUG */


/*
	CertificateRequest is sent from Server if Client needs to send a data (for example, card number).
*/
slim_int
iTSSL3_CertificateRequest_Unpack(iTSSL *iself)
{
	slim_word msg_len;
	slim_half type_len, list_len;
	slim_byte *unpacker;
	slim_handle ca_list;

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	/* skip type */
	slim_ssl_ptr_to_u24(msg_len, unpacker + 1);
	if (msg_len == 0)
		goto end;
	unpacker += SLIM_SSL3_MSG_HEADER_SIZE;

	/* desrirable certificate type */
	type_len = *unpacker++;
	if (type_len + 1 == msg_len)
		goto end;

	slim_ssl3_debug_cert_type(iself, unpacker, type_len);

	unpacker += type_len;

	/* desrirable certificate DN */
	slim_ssl_ptr_to_u16(list_len, unpacker);
	SLIM_ASSERT(msg_len == type_len + list_len + 3);
	if (list_len <= 3)
		goto end;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	ca_list = slim_handle_alloc(list_len + 2);
	SLIM_FROM_POP();
	if (ca_list == slim_nil)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);

	slim_memcpy(slim_handle_locate(ca_list), unpacker, list_len + 2);
	slim_handle_unlocate(ca_list);

	iself->fCAList = ca_list;

end:
	/* support client certificate */
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_CERTIFICATE, slim_true);

	iself->fState = SLIM_SSL3_ST_SERVER_HELLO_DONE_RECV;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_HELLO_DONE_RECV"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Select client certificate
	iTSSL3_ClientCertificate_Select() := iTSSL_ClientCertificate_Select()
*/
slim_int
iTSSL3_ClientCertificate_Select(iTSSL *iself)
{
	if ((iself->fVersion.fMinor == 0 && SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_V3_CLIENT_AUTH)) ||
		(iself->fVersion.fMinor == 1 && SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_TLS_CLIENT_AUTH))  ) {
		slim_time time, *tm_ptr;
		TClientCertList list;

		list = iTSSL3_MakeClientCertList(iself);
		if (!list)
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);

		if (iself->fCurrentTimeProc)
			tm_ptr = ((*iself->fCurrentTimeProc)(&time, iself->fCurrentTimeAux) ? &time : slim_nil);
		else
			tm_ptr = slim_nil;

		TClientCertList_VerifyAll(
			list, SLIM_SSL_CERT_CHECK_KU | SLIM_SSL_CERT_CHECK_BC, tm_ptr, &iself->fCertDBManager);

		if (iself->fClientCertSelectProc != slim_nil) {
			if ((*iself->fClientCertSelectProc)(iself->fSelf, list, iself->fClientCertSelectAux)) {
				SLIM_ASSERT(!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));
				iself->fClientCertSelectList = list;
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_true);
			} else {
				/* Fail */
				TClientCertList_Delete(list);
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
			}
		} else {
			/* Auto select, select first */
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Select client ceritifcate, automatically"));

			if (TClientCertList_Length(list) > 0) {
				iself->fClientCertList = TClientCertList_CertPath(list, 0);
				TClientCertList_SetCertPath(list, 0, slim_nil /* unchain */);
			}
			TClientCertList_Delete(list);
		}
	} else {
		/*
			Not allow to send client certificate.
			Handle as "No Certificate".
		*/
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Not allow to send client certificate"));
	}

	SLIM_ASSERT(iself->fVersion.fMajor == 0x03);
	iself->fState = SLIM_SSL3_ST_CLIENT_CERT_PACK;
	SLIM_SSL_DP(iself->fClass, ("ssl handshake state : SLIM_SSL3_ST_CLIENT_CERT_PACK"));

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Pack ClientCertificate Message
*/
slim_int
iTSSL3_ClientCertificate_Pack(iTSSL *iself)
{
	slim_int  i;
	slim_byte *handshakep, *packer;
	slim_word length;

	TCertList cert_list;

	slim_word chain_certs_len = 0;

	if (!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_AUTHENTICATED_SERVER)) {
		/* Server which client is connecting now, is an anonymouse server */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : An anonymouse server requests client certificate."));
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : Client will send a fatal handshake_failure alert!!"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
	}

	SLIM_ASSERT(iself->fWriteBuf.fLen == 0);
	SLIM_ASSERT(iself->fWriteBuf.fOfs == 0);
	SLIM_ASSERT(iself->fWriteBuf.fCurLen == SLIM_SSL3_REC_HEADER_SIZE);
	packer = handshakep = iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen;

	/* pack HandskaeType */
	*packer++ = SLIM_SSL3_MT_CERTIFICATE;
	packer += 6;	/* skip message length and cert chain length fields */
	length = 7;		/* 7 : msg_type, msg_len, chain_len */

	cert_list = iself->fClientCertList;

	if (cert_list == slim_nil) {
		/* not found */
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientCertificate_Pack() : client certificate is not found"));
		switch (iself->fVersion.fMinor) {
		case 0x00:
			/* SSLv3.0 : send no_certificate alert (level warning) */
			iself->fAlertState = SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS;
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_NO_CERTIFICATE, SLIM_SSL_E_CERT_NO_CERTIFICATE);
		case 0x01:
			/* TLSv1.0 : send empty client_certificate message */
			break;
		default:
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_ClientCertificate_Pack() : unknown version, v%d.%d", 
						iself->fVersion.fMajor, iself->fVersion.fMinor));
			return SLIM_E_GENERIC;
		}
	} else {	/* found */
		TCert *cert;
		slim_int cert_len;
		slim_int path_len;

		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientCertificate_Pack() : client certificate is found"));
		path_len = TCertList_Length(cert_list);
		for (i = 0; i < path_len; ++i) {
			if (TCertList_BeginDecode(cert_list, i, &cert) != SLIM_CERT_E_OK)
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_SSL_E_CERT_DECODE);

			cert_len = TCert_Len(cert);
			length += (3 + cert_len);
			chain_certs_len += (3 + cert_len);

			if (length >= SLIM_SSL3_MAX_PLAIN_TXT_LEN) {
				TCertList_EndDecode(cert_list, cert);
				return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_SSL_E_RECORD_LEN);
			}

			/* pack certificate */
			slim_ssl_u24_to_ptr(packer, cert_len);
			packer += 3;
			slim_memcpy(packer, TCert_Ptr(cert), cert_len);
			packer += cert_len;

			TCertList_EndDecode(cert_list, cert);
		}
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_SIGNATURE, slim_true);
	}

	SLIM_ASSERT(length == 7 + chain_certs_len);	/* 7 : msg_type, msg_len, chain_len */

	slim_ssl_u24_to_ptr(handshakep + 1, chain_certs_len + 3);	/* message length */
	slim_ssl_u24_to_ptr(handshakep + 4, chain_certs_len);		/* cert chain length */

	iself->fWriteBuf.fLen = length;
	iself->fWriteBuf.fCurLen += length;

	iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fWriteBuf.fLen);

	iself->fState = SLIM_SSL3_ST_CLIENT_CERT_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_CERT_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send ClientCertificate Message
*/
slim_int
iTSSL3_ClientCertificate_Send(iTSSL *iself)
{
	slim_int status;

	/* pending send packet */
	if ((status = iTSSL3_SendHandshake(iself, slim_false)) != SLIM_E_OK)
		return status;

	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_CLIENT_CERT) >= 0) {
		/* start timer */
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_CLIENT_CERT;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	iself->fWriteBuf.fCurLen = SLIM_SSL3_REC_HEADER_SIZE;	/* Ugh! */

	iself->fState = SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*
	Pack PreMasterSecret
*/
slim_int
iTSSL3_ClientKeyExchange_PMS(iTSSL *iself)
{
	/* PreMasterSecret.Version has been already set at ServerHello_Unpack() */
	/* Setting PreMasterSecret.Random, which consists of 46 bytes */
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(&iself->fClass->fRandomGenerator, 
		&iself->fPreMasterSecret.fData[SLIM_SSL3_PMS_RAND_OFS], SLIM_SSL3_PMS_RAND_SIZE)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);

	iself->fState = SLIM_SSL3_ST_CLIENT_KEY_EXCH_PACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_KEY_EXCH_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Encrypt PreMasterSecret, and pack handshake-type and length of handshake message
*/
slim_int
iTSSL3_ClientKeyExchange_Pack(iTSSL *iself)
{
	slim_int  status;
	slim_word outputlen;
	slim_byte *handshakep, *packer;
	slim_int tls_enclen_offset;
	TCert *server_cert;
	TRSAPublicKey *pub_key;

	SLIM_PTR_UNINITIALIZE(server_cert);

	tls_enclen_offset = (iself->fVersion.fMinor == 0x01 ? 2 : 0);

	SLIM_ASSERT(iself->fWriteBuf.fLen == 0);
	SLIM_ASSERT(iself->fWriteBuf.fCurLen == iself->fWriteBuf.fOfs + SLIM_SSL3_REC_HEADER_SIZE);
	packer = handshakep = iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen;

	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_USE_TEMP_RSAKEY)) {
		pub_key = &iself->fServerPublicKey;
	} else {
		if (TCertList_BeginDecodeFirst(iself->fServerCertList, &server_cert) != SLIM_CERT_E_OK) {
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_GENERIC);
		}
		if (TCert_PeekSignAlgo(server_cert) == SLIM_BER_OID_ALGO_UNKNOWN) {
			TCertList_EndDecode(iself->fServerCertList, server_cert);
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPT_ERROR, SLIM_SSL_E_RSA);
		}
		pub_key = &server_cert->fPublicKey;
	}

	/* encrypt 48 byte pre-master secret by server's RSA key */
	/* I am afraid the length of encrypted pre-master secret may be different from that of pre-master secret */
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	status = TRSAPublicKey_Encrypt(
				pub_key, &iself->fClass->fRandomGenerator, 
				iself->fPreMasterSecret.fData, SLIM_SSL3_PMS_SIZE, 
				packer + SLIM_SSL3_MSG_HEADER_SIZE + tls_enclen_offset, &outputlen);
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);

	if (!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_USE_TEMP_RSAKEY))
		TCertList_EndDecode(iself->fServerCertList, server_cert);

	if (status != SLIM_E_OK) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ClientKeyExchange_Encrypt: TRSAPublicEncrypt: error status %d", status));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPT_ERROR, SLIM_SSL_E_RSA);
	}

	if (tls_enclen_offset)
		slim_ssl_u16_to_ptr(packer + SLIM_SSL3_MSG_HEADER_SIZE, outputlen);

	/* pack message type */
	*packer++ = SLIM_SSL3_MT_CLIENT_KEY_EXCHANGE;

	/* length of handshake message body */
	slim_ssl_u24_to_ptr(packer, outputlen + tls_enclen_offset);

	iself->fWriteBuf.fLen = outputlen + tls_enclen_offset + SLIM_SSL3_MSG_HEADER_SIZE;
	iself->fWriteBuf.fCurLen += iself->fWriteBuf.fLen;

	iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fWriteBuf.fLen);

	iself->fState = SLIM_SSL3_ST_CLIENT_KEY_EXCH_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_KEY_EXCH_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send ClientKeyExchange Message
*/
slim_int
iTSSL3_ClientKeyExchange_Send(iTSSL *iself)
{
	slim_int status;

	/* pending send packet */
	if ((status = iTSSL3_SendHandshake(iself, slim_true)) != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL3_ST_GENERATE_KEY;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_GENERATE_KEY"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_GenerateKey(iTSSL *iself)
{
	SLIM_ASSERT(iself->fVersion.fMajor == 0x03);
	SLIM_ASSERT(iself->fVersion.fMinor == 0x00 || iself->fVersion.fMinor == 0x01);

	if (iself->fVersion.fMinor == 0x00) {
		if (!iTSSL3_GenerateKeys(iself))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	} else {
		if (!iTTLS_GenerateKeys(iself))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	}

	if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		iself->fState = SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV"));
	} else if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_SIGNATURE)) {
		iself->fState = SLIM_SSL3_ST_CERT_VERIFY_PACK;
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_SIGNATURE, slim_false);
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CERT_VERIFY_PACK"));
	} else {
		iself->fState = SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND"));
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Pack CertificateVerify Message
*/
slim_int
iTSSL3_CertificateVerify_Pack(iTSSL *iself)
{
	TSSLSignature md5_sha;
	slim_byte *hash_bytes;
	slim_word  sign_len;
	slim_byte *handshakep, *packer;
	TCertList cert_list;
	slim_int result;
	
	SLIM_ASSERT(iself->fWriteBuf.fLen == 0);
	SLIM_ASSERT(iself->fWriteBuf.fCurLen == iself->fWriteBuf.fOfs + SLIM_SSL3_REC_HEADER_SIZE);
	packer = handshakep = iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen;

	hash_bytes = md5_sha;
	*packer++ = SLIM_SSL3_MT_CERTIFICATE_VERIFY;

	/* genereate verify-digests */
	if (iself->fVersion.fMinor == 0x00) {	/* SSLv3 */
		if (!slim_ssl3_verify_digest(&iself->fHandshakeMessagesMD5, iself->fMasterSecret.fData, hash_bytes) || 
			!slim_ssl3_verify_digest(&iself->fHandshakeMessagesSHA, iself->fMasterSecret.fData, hash_bytes + SLIM_CRYPT_MD5_DIGESTSIZE))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	} else {
		/* TLSv1 */
		if (!slim_tls1_verify_digest(&iself->fHandshakeMessagesMD5, &iself->fHandshakeMessagesSHA, iself->fMasterSecret.fData, hash_bytes))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
	}

	cert_list = iself->fClientCertList;

	/* We assume that message length is smaller than maximum length of buffer */
	result = iTSSL_EncryptByPrivateKey(iself, cert_list, md5_sha, sizeof(md5_sha), packer+5, &sign_len);
	switch (result) {
	case SLIM_E_OK:
		/* length of handshake message body */
		slim_ssl_u24_to_ptr(packer, sign_len + 2);
		packer += 3;

		slim_ssl_u16_to_ptr(packer, sign_len);

		iself->fWriteBuf.fLen = sign_len + 6;
		iself->fWriteBuf.fCurLen += iself->fWriteBuf.fLen;

		iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fWriteBuf.fLen);
		break;
	case SLIM_E_WOULDBLOCK:
		break;
	case SLIM_SSL_E_RSA:
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_DECRYPT_ERROR, result);
	default:
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, result);
	}

	iself->fState = SLIM_SSL3_ST_CERT_VERIFY_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CERT_VERIFY_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send CertificateVerify Message
*/
slim_int
iTSSL3_CertificateVerify_Send(iTSSL *iself)
{
	slim_int status;

	if ((status = iTSSL3_SendHandshake(iself, slim_true /* pending */)) != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_ChCipherSpec_Send(iTSSL *iself)
{
	slim_int status;

	SLIM_ASSERT(iself->fWriteBuf.fLen == 0);
	SLIM_ASSERT(iself->fWriteBuf.fCurLen == iself->fWriteBuf.fOfs + SLIM_SSL3_REC_HEADER_SIZE);

	/* pending send packet */
	if ((status = iTSSL3_SendChangeCipherSpec(iself)) != SLIM_E_OK)
		return status;

	iTSSL3_ChangeWriteCipherSpec(iself);

	iself->fState = SLIM_SSL3_ST_CLIENT_FINISHED_PACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_FINISHED_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Pack ClientFinished Message
*/
slim_int
iTSSL3_ClientFinished_Pack(iTSSL *iself)
{
	slim_byte *handshakep, *packer;

	SLIM_ASSERT(iself->fWriteBuf.fLen == 0);
	SLIM_ASSERT(iself->fWriteBuf.fCurLen == iself->fWriteBuf.fOfs + SLIM_SSL3_REC_HEADER_SIZE);
	packer = handshakep = iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen;

	*packer++ = SLIM_SSL3_MT_FINISHED;

	if (iself->fVersion.fMinor == 0x00) {
		/* SSL v3.0 */
		slim_ssl_u24_to_ptr(packer, SLIM_SSL3_FIN_HASH_SIZE);

		iself->fWriteBuf.fLen = SLIM_SSL3_MSG_HEADER_SIZE + SLIM_SSL3_FIN_HASH_SIZE;
		iself->fWriteBuf.fCurLen += iself->fWriteBuf.fLen;

		packer += 3;

		if (slim_ssl3_fin_digest(&iself->fHandshakeMessagesMD5, (slim_char *)cSlim_SSLv3SenderCLNT, iself->fMasterSecret.fData, packer) &&
			slim_ssl3_fin_digest(&iself->fHandshakeMessagesSHA, (slim_char *)cSlim_SSLv3SenderCLNT, iself->fMasterSecret.fData, packer + SLIM_CRYPT_MD5_DIGESTSIZE)) {
			iself->fClientVerifyDataLen = SLIM_SSL3_FIN_HASH_SIZE;
			slim_memcpy(iself->fClientVerifyData, packer, SLIM_SSL3_FIN_HASH_SIZE);
		} else {
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
		}
	} else {
		/* TLS v1.0 */
		slim_ssl_u24_to_ptr(packer, SLIM_TLS_FIN_HASH_SIZE);

		iself->fWriteBuf.fLen = SLIM_SSL3_MSG_HEADER_SIZE + SLIM_TLS_FIN_HASH_SIZE;
		iself->fWriteBuf.fCurLen += iself->fWriteBuf.fLen;

		packer += 3;

		if (slim_tls1_fin_digest(&iself->fHandshakeMessagesMD5, &iself->fHandshakeMessagesSHA, 
				(slim_char *)cSlim_TLSv1FinLabelClient, iself->fMasterSecret.fData, packer)) {
			iself->fClientVerifyDataLen = SLIM_TLS_FIN_HASH_SIZE;
			slim_memcpy(iself->fClientVerifyData, packer, SLIM_TLS_FIN_HASH_SIZE);
		} else {
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
		}
	}

	iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fWriteBuf.fLen);

	iself->fState = SLIM_SSL3_ST_CLIENT_FINISHED_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_FINISHED_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Send ClientFinished Message.
	Being ID-Reuse cace, change state to DONE
 */
slim_int
iTSSL3_ClientFinished_Send(iTSSL *iself)
{
	slim_int status;

	if ((status = iTSSL3_SendHandshake(iself, slim_false /* flush */)) != SLIM_E_OK)
		return status;

	if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		iself->fState = SLIM_SSL_ST_DONE;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL_ST_DONE"));
	} else {
		if (iself->fTimerEvent == SLIM_SSL_TIMER_EVENT_NOTHING && 
			SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_V3_CLIENT_FINISHED) >= 0) {
			/* start timer */
			iself->fStartTick = slimGetTickCount();
			iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_V3_CLIENT_FINISHED;
			SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
		}

		iself->fState = SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV"));
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_ChCipherSpec_Receive(iTSSL *iself)
{
	slim_int status;
	slim_byte *msg;

	status = iTSSL3_RecvHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	if (iself->fReadBuf.fPtr[0] == SLIM_SSL3_CT_CHANGE_CIPHER_SPEC) {
		if (msg[0] != SLIM_SSL3_CHANGE_CIPHER_SPEC || iself->fReadBuf.fCurLen != iself->fReadBuf.fOfs + 1)
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);
		iself->fReadBuf.fCurLen = 0;
		iTSSL3_ChangeReadCipherSpec(iself);
		iself->fState = SLIM_SSL3_ST_SERVER_FINISHED_RECV;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_SERVER_FINISHED_RECV"));
		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	} else {
		SLIM_ASSERT(iself->fReadBuf.fPtr[0] == SLIM_SSL3_CT_HANDSHAKE);
		slim_ssl_ptr_to_u24(iself->fReadBuf.fLen, msg + 1);
		iself->fReadBuf.fLen += SLIM_SSL3_MSG_HEADER_SIZE;	/* total message length */
		if (iself->fReadBuf.fCurLen < iself->fReadBuf.fLen + iself->fReadBuf.fOfs)
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

		switch (msg[0]) {
		case SLIM_SSL3_MT_HELLO_REQUEST:
			/* HelloRequest message never be included in the message hashes */
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We got HelloRequest. Ignore this message"));
			return SLIM_E_WOULDBLOCK;
		default:
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
		}
	}
}


slim_int
iTSSL3_ServerFinished_Receive(iTSSL *iself)
{
	slim_int status;
	slim_byte *msg;

	if ((status = iTSSL3_RecvHandshake(iself)) != SLIM_E_OK)
		return status;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;
	slim_ssl_ptr_to_u24(iself->fReadBuf.fLen, msg + 1);
	iself->fReadBuf.fLen += SLIM_SSL3_MSG_HEADER_SIZE;	/* total message length */
	if (iself->fReadBuf.fCurLen < iself->fReadBuf.fLen + iself->fReadBuf.fOfs)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_ILLEGAL_PARAMETER, SLIM_E_GENERIC);

	switch (*msg) {
	case SLIM_SSL3_MT_HELLO_REQUEST:
		/* HelloRequest message never be included in the message hashes */
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : We got HelloRequest. Ignore this message"));
		return SLIM_E_WOULDBLOCK;
	case SLIM_SSL3_MT_FINISHED:
		iself->fState = SLIM_SSL3_ST_SERVER_FINISHED_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_SERVER_FINISHED_UNPACK"));

		/* stop timer */
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_STOP(iself);
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	default:
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
	}
}


slim_int
iTSSL3_ServerFinished_Unpack(iTSSL *iself)
{
	slim_byte *handshakep, *unpacker;
	slim_byte digest[SLIM_CRYPT_MD5_DIGESTSIZE + SLIM_CRYPT_SHS_DIGESTSIZE];
	slim_int cmp_size;

	unpacker = handshakep = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	/* skip length field */
	unpacker += SLIM_SSL3_MSG_HEADER_SIZE;

	if (iself->fVersion.fMinor == 0x00) {
		/* SSL v3.0 */
		if (!slim_ssl3_fin_digest(&iself->fHandshakeMessagesMD5, (slim_char *)cSlim_SSLv3SenderSRVR, iself->fMasterSecret.fData, digest) || 
			!slim_ssl3_fin_digest(&iself->fHandshakeMessagesSHA, (slim_char *)cSlim_SSLv3SenderSRVR, iself->fMasterSecret.fData, digest + SLIM_CRYPT_MD5_DIGESTSIZE))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
		cmp_size = SLIM_SSL3_FIN_HASH_SIZE;
	} else {
		/* TLS v1.0 */
		if (!slim_tls1_fin_digest(&iself->fHandshakeMessagesMD5, &iself->fHandshakeMessagesSHA, 
				(slim_char *)cSlim_TLSv1FinLabelServer, iself->fMasterSecret.fData, digest))
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_E_NOMEM);
		cmp_size = SLIM_TLS_FIN_HASH_SIZE;
	}

	if (slim_memcmp(unpacker, digest, cmp_size)) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_ServerFinished_Unpack : Invaid MAC"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_SSL_E_MAC);
	} else {
		slim_memcpy(iself->fServerVerifyData, unpacker, cmp_size);
		iself->fServerVerifyDataLen = cmp_size;
	}

	/*== verify succeeded!!! ==*/
	iTSSL3_HashHandshakeMessage(iself, handshakep, iself->fReadBuf.fLen);

	if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		iself->fWriteBuf.fLen = iself->fWriteBuf.fOfs = 0;
		iself->fWriteBuf.fCurLen = SLIM_SSL3_REC_HEADER_SIZE;
		iself->fState = SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND"));
	} else {
		iself->fState = SLIM_SSL_ST_DONE;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL_ST_DONE"));
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

#endif /* SLIM_CONFIG_USE_SSL */
