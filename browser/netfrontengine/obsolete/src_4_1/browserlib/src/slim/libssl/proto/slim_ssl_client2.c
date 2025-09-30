/*
	slim_ssl_client2.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#ifndef SLIM_CONFIG_SSL_V2_SUPPORT
SLIM_ROM slim_byte cSlim_SSLCLIENT2 = 1;	/* to avoid empty .c file */

#else /* SLIM_CONFIG_SSL_V2_SUPPORT */


/*====================
	Local Functions
 ====================*/

static slim_bool
iTSSL2_GenerateKeys(iTSSL *iself, slim_byte *in_master_key, slim_int in_master_key_length)
{
	TSSLCipherAlgo cipher_algo;

	slim_char c;
	slim_int km_len;
	slim_byte *key_material;
	TMD *ctx;
	slim_byte *client_random;
	slim_byte *server_random;
	slim_word client_random_len;
	slim_word server_random_len;
	slim_word expanded_size;

	ctx = slim_memory_alloc(sizeof(TMD));
	if (ctx == slim_nil)
		return slim_false;
	key_material = slim_memory_alloc(SLIM_CRYPT_MD5_DIGESTSIZE * 3);
	if (key_material == slim_nil) {
		slim_memory_free(ctx);
		return slim_false;
	}

	client_random = iself->fClientRandom.fData;
	server_random = iself->fServerRandom.fData;
	client_random_len = iself->fClientRandom.fSize;
	server_random_len = iself->fServerRandom.fSize;

	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fPendingSWParams.fCipherSuite);
	expanded_size = TSSLCipherAlgo_ExpKeySize(cipher_algo);

	/*
	  case SLIM_SSL_CIPHER_ALGO_RC2_40:
	  case SLIM_SSL_CIPHER_ALGO_RC2_128:
	  case SLIM_SSL_CIPHER_ALGO_RC4_40:
	  case SLIM_SSL_CIPHER_ALGO_RC4_128:
	  
		  expanded key material = 16;
		  KEY-MATERIAL-0 = MD5[ MASTER-KEY, "0", CHALLENGE, CONNECTION-ID ]
		  KEY-MATERIAL-1 = MD5[ MASTER-KEY, "1", CHALLENGE, CONNECTION-ID ]
		  CLIENT-READ-KEY = KEY-MATERIAL-0[0-15]
		  CLIENT-WRITE-KEY = KEY-MATERIAL-1[0-15]
		  
	  case SLIM_SSL_CIPHER_ALGO_DES_56:
		  
		  expanded key material = 8;
		  KEY-MATERIAL-0 = MD5[ MASTER-KEY, "0", CHALLENGE, CONNECTION-ID ]
		  CLIENT-READ-KEY = KEY-MATERIAL-0[0-7]
		  CLIENT-WRITE-KEY = KEY-MATERIAL-0[8-15]
		 
		  REMARK !!!  In "The SSL PROTOCOL", wiritten as below. But it is wrong !!!!!
		  KEY-MATERIAL-0 = MD5[ MASTER-KEY, CHALLENGE, CONNECTION-ID ]
		  
	  case SLIM_SSL_CIPHER_ALGO_3DES_168:
		  
		  expanded key material = 24;
		  KEY-MATERIAL-0 = MD5[ MASTER-KEY, "0", CHALLENGE, CONNECTION-ID ]
		  KEY-MATERIAL-1 = MD5[ MASTER-KEY, "1", CHALLENGE, CONNECTION-ID ]
		  KEY-MATERIAL-2 = MD5[ MASTER-KEY, "2", CHALLENGE, CONNECTION-ID ]
		  CLIENT-READ-KEY-0 = KEY-MATERIAL-0[0-7]
		  CLIENT-READ-KEY-1 = KEY-MATERIAL-0[8-15]
		  CLIENT-READ-KEY-2 = KEY-MATERIAL-1[0-7]
		  CLIENT-WRITE-KEY-0 = KEY-MATERIAL-1[8-15]
		  CLIENT-WRITE-KEY-1 = KEY-MATERIAL-2[0-7]
		  CLIENT-WRITE-KEY-2 = KEY-MATERIAL-2[8-15]
	*/

	TMD_Initialize(ctx, SLIM_CRYPT_MD_ALGO_MD5);
	for (c = '0', km_len = 0; km_len < 2*expanded_size; ++c, km_len += SLIM_CRYPT_MD5_DIGESTSIZE) {
		TMD_BeginCtx(ctx);
		TMD_UpdateCtx(ctx, in_master_key, in_master_key_length);
		TMD_UpdateCtx(ctx, &c, 1);
		/* challenge */
		TMD_UpdateCtx(ctx, client_random, client_random_len);
		/* connection-id */
		TMD_UpdateCtx(ctx, server_random, server_random_len);
		TMD_EndCtx(ctx, key_material + km_len);
	}
	TMD_Finalize(ctx);

	slim_memcpy(iself->fPendingSWParams.fCipherKey.fData, key_material, expanded_size);
	iself->fPendingSWParams.fCipherKey.fLen = expanded_size;
	slim_memcpy(iself->fPendingCWParams.fCipherKey.fData, key_material + expanded_size, expanded_size);
	iself->fPendingCWParams.fCipherKey.fLen = expanded_size;

	slim_memory_free(key_material);
	slim_memory_free(ctx);

	return slim_true;
}


static TClientCertList
iTSSL2_MakeClientCertList(iTSSL *iself)
{
	slim_int i, result, length;
	TClientCertList candidate;
	TCertList server_cert_list;
	TCert *server_cert, *client_cert;
	slim_bool same;

	TClientCertList list = slim_nil;

	SLIM_ENTER(iTSSL3_MakeClientCertList);

	result = TCertDBManager_MakeClientCertList(&iself->fCertDBManager, &candidate);
	if (result != SLIM_E_OK)
		return slim_nil;

	server_cert_list = iself->fServerCertList;

	SLIM_ASSERT(server_cert_list);
	if (server_cert_list == slim_nil)
		return candidate;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	list = ClientCertList_New();
	SLIM_FROM_POP();
	if (!list)
		goto fail;

	if (TCertList_BeginDecodeFirst(server_cert_list, &server_cert) != SLIM_CERT_E_OK)
		goto fail;

	length = TClientCertList_Length(candidate);

	for (i = 0; i < length; ++i) {
		if (TClientCertList_BeginDecodeClientCert(candidate, i, &client_cert) != SLIM_CERT_E_OK) {
			TCertList_EndDecode(server_cert_list, server_cert);
			goto fail;
		}

		same = TCert_IsSameIssuer(server_cert, client_cert);
		TClientCertList_EndDecodeClientCert(candidate, i, client_cert);

		if (same) {
			TClientCertListItem item;

			item.fVerificationResults = SLIM_E_OK;
			item.fCertPath = TClientCertList_CertPath(candidate, i);
			if (TClientCertList_Append(list, &item) < 0) {
				TCertList_EndDecode(server_cert_list, server_cert);
				goto fail;
			}
			TClientCertList_SetCertPath(candidate, i, slim_nil);
		}
	}

	TCertList_EndDecode(server_cert_list, server_cert);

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
iTSSL2_ClientHello_Pack(iTSSL *iself)
{
	slim_int suites_len;
	slim_byte session_id_len;
	slim_byte *packer, *data;
	TSSLCipherSuitePref pref;

	/* Size of record header is 2 bytes because this message is sent as plain text */
	packer = iself->fWriteBuf.fPtr + 2;

	data = packer + 9;	/* 9 : offset to cipher-suite list field */

	/* client hello type */
	*packer++ = SLIM_SSL2_MT_CLIENT_HELLO;

	/* version (minor, major order) */
	*packer++ = 0x00;
	*packer++ = 0x02;

	/* cipher suite */
	SSL_CipherSuitePref(iself->fClass, &pref);
	suites_len = TSSLCipherSuitePref_PackV2(&pref, data);
	data += suites_len;
	*packer++ = 0x00;
	*packer++ = (slim_byte)suites_len;

	/* session ID */
	session_id_len = (slim_byte)(iself->fSessionId.fLen);
	if (session_id_len > SLIM_SSL_MAX_SESSION_ID_LEN)
		session_id_len = 0;
	slim_memcpy(data, iself->fSessionId.fData, session_id_len);
	data += session_id_len;
	*packer++ = 0x00;
	*packer++ = session_id_len;

	/* challenge */
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(&iself->fClass->fRandomGenerator, data, SLIM_SSL2_RANDOM_SIZE)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
	slim_memcpy(iself->fClientRandom.fData, data, SLIM_SSL2_RANDOM_SIZE);
	iself->fClientRandom.fSize = SLIM_SSL2_RANDOM_SIZE;
	*packer++ = 0x00;
	*packer++ = (slim_byte)(SLIM_SSL2_RANDOM_SIZE);

	iself->fWriteBuf.fLen = 9 + suites_len + session_id_len + SLIM_SSL2_RANDOM_SIZE;
	iself->fWriteBuf.fOfs = 2;
	iself->fWriteBuf.fCurLen = 2 + iself->fWriteBuf.fLen;

	iself->fState = SLIM_SSL2_ST_CLIENT_HELLO_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_HELLO_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientHello_Send(iTSSL *iself)
{
	slim_int status;

	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL2_ST_SERVER_HELLO_RECV;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_HELLO_RECV"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);

	/* stert timer */
	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_CLIENT_HELLO) >= 0) {
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_CLIENT_HELLO;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ServerHello_Receive(iTSSL *iself)
{
	slim_byte *msg;
	slim_int status;

	status = iTSSL2_RecvHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	/* stop timer */
	SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_STOP(iself);
	iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	switch (msg[0]) {
	case SLIM_SSL2_MT_SERVER_HELLO:
		break;
	case SLIM_SSL2_MT_ERROR:
		iself->fAlert.fIsSent = slim_false;
		slim_ssl_ptr_to_u16(iself->fAlert.fDescription, msg + 1);
		iself->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(iself);
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: recv alert %d", iself->fAlert.fDescription));
		return SLIM_SSL_E_GOT_ALERT;
	default:
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: bad message type %d", iself->fReadBuf.fPtr[iself->fReadBuf.fOfs]));
		return SLIM_SSL_E_BAD_MESSAGE;
	}

	iself->fState = SLIM_SSL2_ST_SERVER_HELLO_UNPACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_HELLO_UNPACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_VERSION(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ServerHello_Unpack(iTSSL *iself)
{
	TSSLCipherSuite suite;

    slim_int status;
    slim_byte *unpacker;
	slim_half server_version;
	slim_half cipher_specs_length;
	slim_half connection_id_length;
    slim_half der_cert_len;
	slim_bool reuse_session;

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + 1;

	/* session id hit */
	if (*unpacker++) {
		/* session reuse */
		reuse_session = slim_true;
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: Sessoin reuse"));
		TSSLSessionCache_IncStatHitCnt(&iself->fClass->fSessionCache, iself->fServerName, iself->fServerPort);
	} else {
		/* full-handshake */
		reuse_session = slim_false;
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: Start Full-Handshake"));
	}
	SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION, reuse_session);

	/* certificate type */
	if (!reuse_session) {
		if (*unpacker != SLIM_SSL2_CT_X509_CERTIFICATE) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: unexpected certificate type %d", *unpacker));
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_UNSUPPORTED_CERT_TYPE, SLIM_SSL_E_BAD_MESSAGE);
		}
		iTSSL_ClearSession(iself);
		iTSSL_DeleteSession(iself);
	}
	unpacker++;

	/* server version */
	slim_ssl_ptr_to_u16(server_version, unpacker);
	if (server_version != 2) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: server version mismatch %d", server_version));
		return SLIM_SSL_E_BAD_MESSAGE;
	}
	unpacker += 2;

	/* protocol version */
	iself->fVersion.fMajor = 0x02;
	iself->fVersion.fMinor = 0x00;

	SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: SSL Protocol Version %d.%d", 
				iself->fVersion.fMajor, iself->fVersion.fMinor));

	/* certificate length */
	slim_ssl_ptr_to_u16(der_cert_len, unpacker);
	unpacker += 2;

	/* cipher specs length */
	slim_ssl_ptr_to_u16(cipher_specs_length, unpacker);
	if (!reuse_session && cipher_specs_length < 1) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: no cipher specs"));
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_NO_CIPHER, SLIM_SSL_E_BAD_MESSAGE);
	}
	unpacker += 2;

	/* connection id length */
	slim_ssl_ptr_to_u16(connection_id_length, unpacker);
	if (connection_id_length > SLIM_SSL2_MAX_CONNECTION_ID_LEN) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: too long connection id %d", connection_id_length));
		return SLIM_SSL_E_BAD_MESSAGE;
	}
	unpacker += 2;

	/* certificate */
	if (!reuse_session) {
		/* not resuse session */
		slim_int i;
		slim_byte *der_cert;
		TSSLClass *ssl_class;
		TCertList cert_list;
		slim_int verify_error;
		TSSLCipherSuitePref pref;

		ssl_class = iself->fClass;

		der_cert = unpacker;
		unpacker += der_cert_len;

		if (der_cert_len <= 0)	/* no cert */
			return SLIM_SSL_E_BAD_MESSAGE;

		if (SSL_CertLimitLen(ssl_class) > 0 && der_cert_len > SSL_CertLimitLen(ssl_class))
			return SLIM_SSL_E_CERT_LEN;

		cert_list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
		if (!cert_list)
			return SLIM_E_NOMEM;

		if (TCertList_AppendSS(cert_list, der_cert, der_cert_len, 0) < 0) {
			TCertList_Delete(cert_list);
			return SLIM_E_NOMEM;
		}

		if (iself->fServerCertList != slim_nil) {
			if (!TCertList_EqualServerCert(iself->fServerCertList, cert_list)) {
				iself->fCertVerifResult = SLIM_CERT_E_OK;
			}
			TCertList_Delete(iself->fServerCertList);
		}
		iself->fServerCertList = cert_list;

		status = iTSSL_VerifyCertList(iself, cert_list);

		if (status & SLIM_CERT_E_NOMEM) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: no memory"));
			return SLIM_E_NOMEM;
		}
		if (status & SLIM_CERT_E_DB) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: db error"));
			return SLIM_SSL_E_CERT_DB;
		}

		/* decide cipher kind -- take the first */
		SSL_CipherSuitePref(ssl_class, &pref);
		for (i = 0; i < cipher_specs_length; i += 3) {
			suite = TSSLCipherSuitePref_FindV2(&pref, unpacker + i);
			if (suite != SLIM_SSL_CS_UNKNOWN) {
				iself->fPendingSWParams.fCipherSuite = suite;
				iself->fPendingCWParams.fCipherSuite = suite;
				SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: %s", TSSLCipherSuite_Name(suite)));
				break;
			}
		}
		if (i >= cipher_specs_length) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive: cipher kind mismatch"));
			return (*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_NO_CIPHER, SLIM_SSL_E_CIPHER_SUITE);
		}
		unpacker += cipher_specs_length;

		verify_error = (status & ~(iself->fCertVerifResult));

		if (verify_error && iself->fServerCertConfirmProc) {
			/* up call to the user */
			SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerHello_Receive : Confirm server cert"));
			if ((*iself->fServerCertConfirmProc)(
					iself->fSelf, verify_error, cert_list, iself->fServerCertConfirmAux)) {
				SLIM_ASSERT(!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_true);
			} else {
				return SLIM_E_NOMEM;
			}
		} else {
			if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_REMEMBER_CERT_ERR)) {
				iself->fCertVerifResult |= verify_error;
			}
			SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_AUTHENTICATED_SERVER, slim_true);
		}

		iself->fState = SLIM_SSL2_ST_CLIENT_MKEY_PACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_MKEY_PACK"));
	} else {
		/* reuse session */
		iself->fState = SLIM_SSL2_ST_GENERATE_KEY;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_GENERATE_KEY"));
	}

	/* 
		ConnectionID
		We store the ConnectionID in fServerRandom.
	*/
	iself->fServerRandom.fSize = connection_id_length;
	slim_memcpy(iself->fServerRandom.fData, unpacker, connection_id_length);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);

	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientMasterKey_Pack(iTSSL *iself)
{
	TSSLCipherSuite suite;
	TSSLCipherAlgo cipher_algo;

	slim_int status = 0;
	slim_int master_key_length;
	slim_int encrypted_key_length;
	slim_int clear_key_length;
	slim_int key_arg_length;
	slim_byte *packer, *eklp;
	slim_word output_len = 0;
	TCryptRandom *random;
	TCertList cert_list;
	TCert *server_cert;

	SLIM_WORD_UNINITIALIZE(output_len);

	packer = iself->fWriteBuf.fPtr + 2;	/* 2 : 2-byte header */
	random = &iself->fClass->fRandomGenerator;

	/* message type */
	*packer++ = SLIM_SSL2_MT_CLIENT_MASTER_KEY;

	/* cipher kind */
	suite = iself->fPendingSWParams.fCipherSuite;
	*packer++ = TSSLCipherSuite_ID(suite, 0);
	*packer++ = TSSLCipherSuite_ID(suite, 1);
	*packer++ = TSSLCipherSuite_ID(suite, 2);

	/* --- key generation --- */
	cipher_algo = TSSLCipherSuite_CipherAlgo(suite);
	master_key_length = TSSLCipherAlgo_ExpKeySize(cipher_algo);
	encrypted_key_length = TSSLCipherAlgo_KeySize(cipher_algo);
	clear_key_length = master_key_length - encrypted_key_length;
	key_arg_length = TSSLCipherAlgo_IVSize(cipher_algo);

	/* clear key length */
	slim_ssl_u16_to_ptr(packer, clear_key_length);
	packer += 2;

	/* encrypted key length */
	eklp = packer;
	packer += 2;

	/* key arg length */
	slim_ssl_u16_to_ptr(packer, key_arg_length);
	packer += 2;

	/* generate master key */
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(random, iself->fMasterKey.fData, master_key_length)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	iself->fMasterKey.fLen = master_key_length;
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);

	slim_memcpy(packer, iself->fMasterKey.fData, clear_key_length);
	packer += clear_key_length;

	cert_list = iself->fServerCertList;
	SLIM_ASSERT(cert_list != slim_nil);

	if (TCertList_BeginDecodeFirst(cert_list, &server_cert) != SLIM_CERT_E_OK)
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	if (TCert_PeekSignAlgo(server_cert) != SLIM_BER_OID_ALGO_UNKNOWN) {
		status = TRSAPublicKey_Encrypt(
					&server_cert->fPublicKey, random, 
					iself->fMasterKey.fData + clear_key_length, encrypted_key_length, packer, &output_len);
	} else {
		status = SLIM_E_GENERIC;
	}
#endif
	TCertList_EndDecode(cert_list, server_cert);
	if (status != SLIM_E_OK) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientMasterKey_Pack: error status %d", status));
		return SLIM_SSL_E_RSA;
	}
	slim_ssl_u16_to_ptr(eklp, output_len);
	packer += output_len;

	/* pack key arg */
	SLIM_ASSERT(key_arg_length <= SLIM_SSL_MAX_IV_LEN);
	SLIM_SSL_MUTEX_LOCK(iself->fClass);
	if (!TCryptRandom_GenerateBytes(random, packer, key_arg_length)) {
		SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
		return SLIM_E_NOMEM;
	}
	SLIM_SSL_MUTEX_UNLOCK(iself->fClass);
	slim_memcpy(iself->fPendingCWParams.fIV.fData, packer, key_arg_length);
	slim_memcpy(iself->fPendingSWParams.fIV.fData, packer, key_arg_length);
	iself->fPendingCWParams.fIV.fLen = key_arg_length;
	iself->fPendingSWParams.fIV.fLen = key_arg_length;

	/*
		iself->fWriteBuf.fLen    : handshake message length
		iself->fWriteBuf.fOfs    : offset to handshake message
		iself->fWriteBuf.fCurLen : current buffer length
	*/
	iself->fWriteBuf.fLen = 10 + clear_key_length + output_len + key_arg_length;
	iself->fWriteBuf.fOfs = 2;
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fLen + 2;

	iself->fState = SLIM_SSL2_ST_CLIENT_MKEY_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_MKEY_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientMasterKey_Send(iTSSL *iself)
{
	slim_int status;

	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	iself->fState = SLIM_SSL2_ST_GENERATE_KEY;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_GENERATE_KEY"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_GenerateKey(iTSSL *iself)
{
	/*
		Generate client_write_key and server_write_key.
		Here IV and MAC-Key is not generated.
	*/
	if (!iTSSL2_GenerateKeys(iself, iself->fMasterKey.fData, iself->fMasterKey.fLen))
		return SLIM_E_NOMEM;

	/* Change the cipher spec */
	iTSSL2_ChangeCipherSpec(iself);

	iself->fState = SLIM_SSL2_ST_CLIENT_FINISH_PACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_FINISH_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientFinish_Pack(iTSSL *iself)
{
	slim_int msg_ofs;
	slim_byte *packer;

	if (TSSLCipherAlgo_IsStream(TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite))) {
		msg_ofs = 2 + SLIM_SSL2_MAC_SIZE;
	} else {
		msg_ofs = 3 + SLIM_SSL2_MAC_SIZE;
	}

	packer = iself->fWriteBuf.fPtr + msg_ofs;

	/* message type */
	*packer++ = SLIM_SSL2_MT_CLIENT_FINISH;

	/* pack connection id */
	slim_memcpy(packer, iself->fServerRandom.fData, iself->fServerRandom.fSize);

	/*
		iself->fWriteBuf.fLen    : handshake message length
		iself->fWriteBuf.fOfs    : offset to handshake message
		iself->fWriteBuf.fCurLen : current buffer length
	*/
	iself->fWriteBuf.fLen = 1 + iself->fServerRandom.fSize;
	iself->fWriteBuf.fOfs = msg_ofs;
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fLen + msg_ofs;

	iself->fState = SLIM_SSL2_ST_CLIENT_FINISH_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_FINISH_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientFinish_Send(iTSSL *iself)
{
	slim_int status;

	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_V2_CLIENT_FINISH) >= 0) {
		/* start timer */
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_V2_CLIENT_FINISH;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	iself->fState = SLIM_SSL2_ST_SERVER_VERIFY_RECV;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_VERIFY_RECV"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ServerVerify_Receive(iTSSL *iself)
{
	slim_byte *msg;
	slim_int status;

	status = iTSSL2_RecvHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	switch (msg[0]) {
	case SLIM_SSL2_MT_SERVER_VERIFY:
		break;
	case SLIM_SSL2_MT_ERROR:
		iself->fAlert.fIsSent = slim_false;
		slim_ssl_ptr_to_u16(iself->fAlert.fDescription, msg + 1);
		iself->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(iself);
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerVerify_Receive: recv alert %d", iself->fAlert.fDescription));
		return SLIM_SSL_E_GOT_ALERT;
	default:
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerVerify_Receive: bad message type %d", iself->fReadBuf.fPtr[iself->fReadBuf.fOfs]));
		return SLIM_SSL_E_BAD_MESSAGE;
	}

	iself->fState = SLIM_SSL2_ST_SERVER_VERIFY_UNPACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_VERIFY_UNPACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ServerVerify_Unpack(iTSSL *iself)
{
	slim_byte *unpacker;
	slim_int msg_len;

	msg_len = iself->fReadBuf.fLen;
	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + 1;

	/* challenge data */
	if (msg_len - 1 != iself->fClientRandom.fSize ||
		slim_memcmp(unpacker, iself->fClientRandom.fData, iself->fClientRandom.fSize) != 0) {
		return SLIM_SSL_E_BAD_MESSAGE;
	}

	iself->fState = SLIM_SSL2_ST_SERVER_RSP_RECV_A;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_RSP_RECV_A"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

slim_int
iTSSL2_ServerResponse_Receive(iTSSL *iself)
{
	slim_byte *msg;
	slim_int status;
	slim_int err_code;

	status = iTSSL2_RecvHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	/* stop timer */
	SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_STOP(iself);
	iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

	msg = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;

	switch (msg[0]) {
	case SLIM_SSL2_MT_ERROR:
		err_code = iself->fReadBuf.fPtr[iself->fReadBuf.fOfs + 2];
		iself->fAlert.fIsSent = slim_false;
		slim_ssl_ptr_to_u16(err_code, msg + 1);
		iself->fAlert.fDescription = err_code;
		if (iself->fState == SLIM_SSL2_ST_SERVER_RSP_RECV_B && 
			SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_CERTIFICATE) &&
			(err_code == SLIM_SSL_AD_V2_BAD_CERTIFICATE || err_code == SLIM_SSL_AD_V2_UNSUPPORTED_CERT_TYPE)) {
			iself->fAlert.fLevel = SLIM_SSL_AL_WARNING;
			SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(iself);
			/* ignore this message. */
			return SLIM_E_WOULDBLOCK;
		} else {
			iself->fAlert.fLevel = SLIM_SSL_AL_FATAL;
			SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(iself);
			return SLIM_SSL_E_GOT_ALERT;
		}
	case SLIM_SSL2_MT_REQUEST_CERTIFICATE:
		iself->fState = SLIM_SSL2_ST_REQ_CERT_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_REQ_CERT_UNPACK"));
		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	case SLIM_SSL2_MT_SERVER_FINISH:
		iself->fState = SLIM_SSL2_ST_SERVER_FINISH_UNPACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_FINISH_UNPACK"));
		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	default:
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ServerResponse_Receive: Unknown Message, %d", 
			iself->fReadBuf.fPtr[iself->fReadBuf.fOfs]));
		return SLIM_SSL_E_BAD_MESSAGE;
	}
}		


slim_int
iTSSL2_RequestCertificate_Unpack(iTSSL *iself)
{
	slim_byte *unpacker;
	slim_int challenge_len;

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + 1;	/* +1 : skip message type */

	if (*unpacker != SLIM_SSL2_AT_MD5_WITH_RSA_ENCRYPTION)
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_UNSUPPORTED_CERT_TYPE, SLIM_SSL_E_BAD_MESSAGE);

	/* certificate challenge data */
	challenge_len = iself->fReadBuf.fLen - 2;
	SLIM_ASSERT(challenge_len >= 0);
	if (challenge_len > SLIM_SSL2_MAX_CHALLENGE_LEN)
		return SLIM_SSL_E_BAD_MESSAGE;
	slim_memcpy(iself->fCertificateChallenge.fData, unpacker+1, challenge_len);
	iself->fCertificateChallenge.fLen = challenge_len;

	SLIM_ASSERT(iself->fServerCertList != slim_nil);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_NEED_CLIENT_CERTIFICATE, slim_true);

	iself->fState = SLIM_SSL2_ST_CLIENT_CERT_SELECT;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_CERT_SELECT"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ServerFinish_Unpack(iTSSL *iself)
{
    slim_byte *unpacker;
	slim_int session_id_len;

	unpacker = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs + 1;

	/* session id */
	session_id_len = iself->fReadBuf.fLen - 1;
	if (session_id_len > SLIM_SSL_MAX_SESSION_ID_LEN)
		return SLIM_SSL_E_BAD_MESSAGE;
	slim_memcpy(iself->fSessionId.fData, unpacker, session_id_len);
	iself->fSessionId.fLen = session_id_len;

	iself->fState = SLIM_SSL_ST_DONE;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL_ST_DONE"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Select client certificate
	iTSSL2_ClientCertificate_Select() := iTSSL_ClientCertificate_Select()
*/
slim_int
iTSSL2_ClientCertificate_Select(iTSSL *iself)
{
	if (iself->fVersion.fMajor == 2 && SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_V2_CLIENT_AUTH)) {
		slim_time time, *tm_ptr;
		TClientCertList list;

		list = iTSSL2_MakeClientCertList(iself);
		if (!list)
			return SLIM_E_NOMEM;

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
				return SLIM_E_NOMEM;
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

	iself->fState = SLIM_SSL2_ST_CLIENT_CERT_PACK;
	SLIM_SSL_DP(iself->fClass, ("ssl handshake state : SLIM_SSL2_ST_CLIENT_CERT_PACK"));

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientCertificate_Pack(iTSSL* iself)
{
	slim_int  msg_ofs;
	slim_int  md5_digest_len;
	slim_byte *packer;
	slim_byte *lengthp;
	slim_byte md5_digest[SLIM_CRYPT_MD5_DIGESTSIZE];
	slim_byte md5_digestInfo[SLIM_CRYPT_MD5_DIGESTSIZE*3];
	slim_word sign_len;
	slim_word cert_len;

	TMD *md_ctx;
	TCertList cert_list, server_cert_list;
	TCert *client_cert, *server_cert;

	slim_int result;

	cert_list = iself->fClientCertList;
	server_cert_list = iself->fServerCertList;

	if (cert_list == slim_nil) {
		/* not found */
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientCertificate_Pack() : client certificate is not found"));
		iself->fAlertState = SLIM_SSL2_ST_SERVER_RSP_RECV_B;
		return (*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_NO_CERTIFICATE, SLIM_SSL_E_CERT_NO_CERTIFICATE);
	}

	/* found */
	SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientCertificate_Pack() : client certificate is found"));

	if (TSSLCipherAlgo_IsStream(TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite))) {
		msg_ofs = 2 + SLIM_SSL2_MAC_SIZE;
	} else {
		msg_ofs = 3 + SLIM_SSL2_MAC_SIZE;
	}

	packer = iself->fWriteBuf.fPtr + msg_ofs;

	/* message type */
	*packer++ = SLIM_SSL2_MT_CLIENT_CERTIFICATE;

	/* certificate type */
	*packer++ = SLIM_SSL2_CT_X509_CERTIFICATE;

	if (TCertList_BeginDecodeFirst(cert_list, &client_cert) != SLIM_CERT_E_OK)
		return SLIM_E_GENERIC;

	cert_len = TCert_Len(client_cert);

	/* certificate length */
	slim_ssl_u16_to_ptr(packer, cert_len);
	packer += 2;

	lengthp = packer;
	packer += 2;

	/* certificate data */
	slim_memcpy(packer, TCert_Ptr(client_cert), cert_len);
	packer += cert_len;

	TCertList_EndDecode(cert_list, client_cert);

	/* encrypt hash */
	md_ctx = slim_memory_alloc(sizeof(TMD));
	if (md_ctx == slim_nil)
		return SLIM_E_NOMEM;
	TMD_Initialize(md_ctx, SLIM_CRYPT_MD_ALGO_MD5);
	TMD_BeginCtx(md_ctx);
	TMD_UpdateCtx(md_ctx, iself->fPendingSWParams.fCipherKey.fData, iself->fPendingSWParams.fCipherKey.fLen);
	TMD_UpdateCtx(md_ctx, iself->fPendingCWParams.fCipherKey.fData, iself->fPendingCWParams.fCipherKey.fLen);
	TMD_UpdateCtx(md_ctx, iself->fCertificateChallenge.fData, iself->fCertificateChallenge.fLen);
	if (TCertList_BeginDecodeFirst(server_cert_list, &server_cert) != SLIM_CERT_E_OK) {
		TMD_Finalize(md_ctx);
		slim_memory_free(md_ctx);
		return SLIM_E_GENERIC;
	}
	TMD_UpdateCtx(md_ctx, TCert_Ptr(server_cert), TCert_Len(server_cert));
	TCertList_EndDecode(server_cert_list, server_cert);
	TMD_EndCtx(md_ctx, md5_digest);
	TMD_Finalize(md_ctx);
	slim_memory_free(md_ctx);

	md5_digest_len = 
		TDER_EncodeDigestInfo(SLIM_BER_OID_ALGO_MD5, md5_digest, SLIM_CRYPT_MD5_DIGESTSIZE, md5_digestInfo);
	if (md5_digest_len < 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_ClientCertificate_Pack: fail to encode digest info"));
		return SLIM_SSL_E_CERT_DECODE;
	}

	result = iTSSL_EncryptByPrivateKey(iself, cert_list, md5_digestInfo, md5_digest_len, packer, &sign_len);
	switch (result) {
	case SLIM_E_OK:
		slim_ssl_u16_to_ptr(lengthp, sign_len);

		/*
			iself->fWriteBuf.fLen    : handshake message length
			iself->fWriteBuf.fOfs    : offset to handshake message
			iself->fWriteBuf.fCurLen : current buffer length
		*/
		iself->fWriteBuf.fLen = 6 + cert_len + sign_len;
		iself->fWriteBuf.fOfs = msg_ofs;
		iself->fWriteBuf.fCurLen = iself->fWriteBuf.fLen + msg_ofs;
		break;
	case SLIM_E_WOULDBLOCK:
		iself->fWriteBuf.fLen = 6 + cert_len;
		iself->fWriteBuf.fOfs = msg_ofs;
		break;
	default:
		return result;
	}

	iself->fState = SLIM_SSL2_ST_CLIENT_CERT_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_CERT_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_ClientCertificate_Send(iTSSL* iself)
{
	slim_int status;

	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_CLIENT_CERT) >= 0) {
		/* start timer */
		iself->fStartTick = slimGetTickCount();
		iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_CLIENT_CERT;
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
	}

	iself->fState = SLIM_SSL2_ST_SERVER_RSP_RECV_B;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_SERVER_RSP_RECV_B"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */

#endif /* SLIM_CONFIG_USE_SSL */
