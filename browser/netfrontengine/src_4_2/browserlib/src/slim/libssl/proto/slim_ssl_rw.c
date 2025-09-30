/*
	slim_ssl_rw.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*==========
	Local
 ==========*/

static slim_int
iTSSL3_Write(iTSSL *iself, slim_byte *in_buf, slim_int in_len)
{
	slim_int result;
	slim_int send_len;
	slim_byte *packer;

	send_len = SLIM_MIN(in_len, SLIM_SSL3_MAX_PLAIN_TXT_LEN);
	packer = iself->fWriteBuf.fPtr;

	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING) {
		if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_CLOSE_NOTIFY)) {
			/* already closed */
			return SLIM_E_GENERIC;
		}

		if (send_len <= 0) {
			if (iself->fState < SLIM_SSL3_ST_SERVER_HELLO_RECV)
				return 0;

			/* send CloseNotify */
			*packer++ = SLIM_SSL3_CT_ALERT;
			*packer++ = 3;
			*packer++ = (slim_byte)(iself->fVersion.fMinor);
			slim_ssl_u16_to_ptr(packer, 2);
			send_len = 2;	/* lebel and description */
			iself->fAlert.fIsSent = slim_true;	/* send */
			iself->fAlert.fLevel = packer[2] = SLIM_SSL_AL_WARNING;
			iself->fAlert.fDescription = packer[3] = SLIM_SSL_AD_CLOSE_NOTIFY;
			SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_CLOSE_NOTIFY, slim_true);
		} else if (in_buf != slim_nil) {
			/* send data */
			*packer++ = SLIM_SSL3_CT_APPLICATION_DATA;
			*packer++ = 3;
			*packer++ = (slim_byte)(iself->fVersion.fMinor);
			if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_ZERO_APP_DATA)) {
				/* send 0 byte application data before sending data chunk */
				send_len = 0;
				slim_ssl_u16_to_ptr(packer, 0);
			} else {
				slim_ssl_u16_to_ptr(packer, send_len);
				slim_memcpy(packer + 2, in_buf, send_len);
			}
		} else {
			return SLIM_E_GENERIC;
		}

		iself->fWriteBuf.fOfs = 0;
		iself->fWriteBuf.fLen = send_len;
		iself->fWriteBuf.fCurLen = send_len + SLIM_SSL3_REC_HEADER_SIZE;
		iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;
	}

	result = iTSSL3_Send(iself, slim_false);
	if (result != SLIM_E_OK)
		return result;

	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_CLOSE_NOTIFY)) {
		SLIM_SSL_DEBUG_ALRT_NOTIFY_SEND(iself);
		send_len = 0;
	} else if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_ZERO_APP_DATA)) {
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_ZERO_APP_DATA, slim_false);
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_Write: Send 0 byte application data"));
		send_len = SLIM_E_WOULDBLOCK;
	} else {
		SLIM_ASSERT(send_len > 0);
	}

	return send_len;
}


#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
/*
	in_len > 0
*/
static slim_int
iTSSL2_Write(iTSSL *iself, slim_byte *in_buf, slim_int in_len)
{
	slim_int result;
	slim_int send_len;
	slim_int ofs;
	slim_int len;
	slim_byte *packer;
	TSSLCipherAlgo cipher_algo;

	SLIM_ASSERT(in_buf != slim_nil);
	if (in_buf == slim_nil)
		return SLIM_E_GENERIC;

	packer = iself->fWriteBuf.fPtr;
	cipher_algo = TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite);

	if (TSSLCipherAlgo_IsStream(cipher_algo)) {
		/* no padding, 2-byte header */
		send_len = SLIM_MIN(in_len, SLIM_SSL2_2BH_MAX_STRM_PLAIN_TXT_LEN);
		ofs = 2 + SLIM_SSL2_MAC_SIZE;
		len = ofs + send_len;	/* total size */
	} else {
		slim_int blk_size;

		blk_size = TSSLCipherAlgo_BlkSize(cipher_algo);
		len = in_len + SLIM_SSL2_MAC_SIZE;

		if (SLIM_ROUNDUP(len, blk_size) <= SLIM_SSL2_3BH_MAX_CIPHER_TXT_LEN) {
			/* 3-byte header */
			send_len = in_len;
			ofs = 3 + SLIM_SSL2_MAC_SIZE;
			len = SLIM_ROUNDUP(len, blk_size);
			len += 3;	/* total size */
		} else {
			/* 2-byte header */
			len = SLIM_MIN(len, SLIM_SSL2_2BH_MAX_CIPHER_TXT_LEN);
			len = SLIM_ROUNDDOWN(len, blk_size);
			send_len = len - SLIM_SSL2_MAC_SIZE;
			ofs = 2 + SLIM_SSL2_MAC_SIZE;
			len += 2;	/* total size */
		}
	}

	if (send_len > 0) {
		if (iself->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING) {
			SLIM_ASSERT(iself->fWriteBuf.fCurLen == 0);
			if (len > slim_vhandle_size(iself->fWriteBuf.fHdl)) {
				slim_bool ok;

				SLIM_SSL_DP(iself->fClass, ("iTSSL2_Write: try to reallocate buffer"));

				slim_vhandle_unlock(iself->fWriteBuf.fHdl);
				if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_FULL_DUPLEX))
					slim_vhandle_unlock(iself->fReadBuf.fHdl);
				SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
				ok = slim_vhandle_realloc(iself->fWriteBuf.fHdl, len);
				SLIM_FROM_POP();
				packer = iself->fWriteBuf.fPtr = slim_vhandle_lock(iself->fWriteBuf.fHdl);
				if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_FULL_DUPLEX))
					iself->fReadBuf.fPtr = slim_vhandle_lock(iself->fReadBuf.fHdl);
				if (!ok) {
					SLIM_SSL_DP(iself->fClass, ("iTSSL2_Write: Fail to reallocate buffer"));
					return SLIM_E_NOMEM;
				}
			}

			slim_memcpy(packer + ofs, in_buf, send_len);

			iself->fWriteBuf.fLen = send_len;
			iself->fWriteBuf.fOfs = ofs;
			iself->fWriteBuf.fCurLen = ofs + send_len;
			iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;
		}

		result = iTSSL2_Send(iself);
		if (result != SLIM_E_OK)
			return result;
	} else if (send_len <= 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_Write: invalid length, %d", send_len));
		return SLIM_E_GENERIC;
	}

	return send_len;
}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */

static void
iTSSL3_ResetStateForReHandshake(iTSSL *iself)
{
	slim_int prev_state;
	
	prev_state = iself->fState;

	iself->fState = SLIM_SSL_ST_INITIALIZED;
	iself->fStateFlag &= SLIM_SSL_ST_FLAG_SECURE_RENEGOTIATION; /* Reset the state except the RI flag */

	SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_CONN_V2, slim_false);	/* connect without SSLv2 */
	SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION, slim_false);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_HELLO_REQUEST, slim_true);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED, slim_true);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED, slim_true);

	iself->fReadBuf.fState = iself->fWriteBuf.fState = SLIM_SSL_RWST_NOTHING;
	iself->fReadBuf.fCurLen = iself->fReadBuf.fOfs = iself->fReadBuf.fLen = 0;
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fOfs = iself->fWriteBuf.fLen = 0;	/* Ugh!: should callback */

	/* handshake message hash for finished message */
	TMD_BeginCtx(&iself->fHandshakeMessagesMD5);
	TMD_BeginCtx(&iself->fHandshakeMessagesSHA);

	iself->fCertVerifResult = SLIM_CERT_E_OK;
	iself->fCurCertVerifResult = SLIM_CERT_E_OK;

	iself->fSessionId.fLen = 0;
	iTSSL_DeleteSession(iself);

	if (iself->fCAList != slim_nil) {
		slim_handle_free(iself->fCAList);
		iself->fCAList = slim_nil;
	}
	if (iself->fServerCertList != slim_nil) {
		TCertList_Delete(iself->fServerCertList);
		iself->fServerCertList = slim_nil;
	}
	if (iself->fClientCertList != slim_nil) {
		TCertList_Delete(iself->fClientCertList);
		iself->fClientCertList = slim_nil;
	}

	TRSAPublicKey_Finalize(&iself->fServerPublicKey);
	TRSAPublicKey_Initialize(&iself->fServerPublicKey);

	if (iself->fClass->fNotifyStateProc != slim_nil) {
		SLIM_ASSERT(iself->fState != prev_state);
		(*iself->fClass->fNotifyStateProc)(
			iself->fSelf, prev_state, iself->fState, iself->fClass->fNotifyStateAux);
	}

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
}

static slim_int
iTSSL3_Read(iTSSL *iself)
{
	slim_int result;
	slim_int len;
	slim_byte *rec;
	slim_byte content_type;

	if (iself->fReadBuf.fState == SLIM_SSL_RWST_NOTHING) {
		iself->fReadBuf.fCurLen = iself->fReadBuf.fOfs = iself->fReadBuf.fLen = 0;
		iself->fReadBuf.fState = SLIM_SSL_RWST_READ_START;
	}

	/* SSLv3.0 or TLSv1.0 */
	result = iTSSL3_Recv(iself);
	if (result != SLIM_E_OK)
		return result;

	rec = iself->fReadBuf.fPtr;

	SLIM_ASSERT(iself->fReadBuf.fOfs == SLIM_SSL3_REC_HEADER_SIZE);
	SLIM_ASSERT(iself->fReadBuf.fCurLen == iself->fReadBuf.fOfs + iself->fReadBuf.fLen);

	/* error handling */
	content_type = rec[0];
	if (content_type != SLIM_SSL3_CT_APPLICATION_DATA) {
		if (iself->fReadBuf.fLen == 0) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: Receive an empty fragment!"));
			return SLIM_SSL_E_BAD_MESSAGE;
		}

		switch (content_type) {
		case SLIM_SSL3_CT_CHANGE_CIPHER_SPEC:
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: I have got change cipher spec while communicating appilcation data"));
			iTSSL_DeleteSession(iself);
			return SLIM_SSL_E_NOT_IMPLEMENTED;
		case SLIM_SSL3_CT_ALERT:
			iself->fAlert.fIsSent = slim_false;	/* received */
			iself->fAlert.fLevel = rec[5];
			iself->fAlert.fDescription = rec[6];

			SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(iself);
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: I have got alert %d %d", rec[5], rec[6]));

			if (iself->fAlert.fDescription == SLIM_SSL_AD_CLOSE_NOTIFY) {
				/* If this flag is set, we never try to perform any 'real' TCP/IP receive operation */
				SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: receive close notify alert"));
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_CLOSE_NOTIFY, slim_true);
				/* treat closure notify as eof */
				result = SLIM_SSL_E_EOF;
			} else {
				result = SLIM_SSL_E_GOT_ALERT;
			}

			/* keep session-id if and only if warning close-notify */
			if (iself->fAlert.fLevel != SLIM_SSL_AL_WARNING || 
				iself->fAlert.fDescription != SLIM_SSL_AD_CLOSE_NOTIFY) {
				iTSSL_DeleteSession(iself);
			}

			return result;
		case SLIM_SSL3_CT_HANDSHAKE:
			/* I have got handshake message */
			slim_ssl_ptr_to_u16(len, rec + 3);
			if (len == 4 && rec[5] == SLIM_SSL3_MT_HELLO_REQUEST && (rec[6] | rec[7] | rec[8]) == 0) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read:  We got HelloRequest"));
				if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_RENEGOTIATION)) {
					iTSSL3_ResetStateForReHandshake(iself);
					return SLIM_E_WOULDBLOCK;
				}
			}
			/* go through */
		default:
			SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: unexpected message"));
			return SLIM_SSL_E_BAD_MESSAGE;
		}
	}

	/* receive application data */

	/* Ugh!: If record length is zero, ignore this record. */
	/* Ugh!: see also http://www.openssl.org/~bodo/tls-cbc.txt */
	if (iself->fReadBuf.fLen == 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL3_Read: Receive an empty fragment! Ignore this record and retry receiving"));
		return iTSSL3_Read(iself);
	}

	return SLIM_E_OK;
}


#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
static slim_int
iTSSL2_Read(iTSSL *iself)
{
	if (iself->fReadBuf.fState == SLIM_SSL_RWST_NOTHING) {
		iself->fReadBuf.fCurLen = iself->fReadBuf.fOfs = iself->fReadBuf.fLen = 0;
		iself->fReadBuf.fState = SLIM_SSL_RWST_READ_START;
	}

	return iTSSL2_Recv(iself);
}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */


#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
static slim_int
iTSSL2_CheckKeepAlive(iTSSL *iself)
{
	slim_int result;

	SLIM_ENTER(iTSSL2_CheckKeepAlive);

	result = iTSSL_RecvPacket(iself, iself->fReadBuf.fPtr, 1);
	if (result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP)
		return result;
	if (result == SLIM_SSL_E_EOF)
		return SLIM_E_EOF;
	return SLIM_E_GENERIC;
}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */


static slim_int
iTSSL3_CheckKeepAlive(iTSSL *iself)
{
	slim_int result;

	if (iself->fReadBuf.fState == SLIM_SSL_RWST_NOTHING) {
		result = iTSSL_RecvPacket(iself, iself->fReadBuf.fPtr, 1);
		if (result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP)
			return result;
		if (result == SLIM_SSL_E_EOF)
			return SLIM_E_EOF;
		if (result < 0)
			return SLIM_E_GENERIC;
		if (iself->fReadBuf.fPtr[0] != SLIM_SSL3_CT_ALERT)
			return SLIM_E_GENERIC;
		SLIM_ASSERT(result == 1);
		iself->fReadBuf.fState = SLIM_SSL_RWST_READ_START;
		iself->fReadBuf.fOfs = 1;
	}

	result = iTSSL3_Read(iself);
	if (result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP)
		return result;
	if (result == SLIM_SSL_E_EOF)
		return SLIM_E_EOF;
	return SLIM_E_GENERIC;
}



/*========
	API
 ========*/

/*
	in_len >  0	: send application data
	in_len <= 0	: SSLv3.x, send close notify alert (level:warning), return 0
	            : SSLv2.0, return 0
*/
SLIM_API slim_int
TSSL_Write(TSSL self, slim_byte *in_buf, slim_int in_len)
{
	iTSSL *iself;
	slim_int send_len;

	if (TSSL_State(self) <= SLIM_SSL_ST_INITIALIZED || TSSL_IsSendCloseNotify(self))
		return SLIM_E_GENERIC;

	iself = TSSL_Lock(self);

	/* massage can be split into several application data, so there is no need to expand buffer */
	SLIM_ASSERT(iself->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING || 
				(SLIM_SSL_RWST_WRITE_START <= iself->fWriteBuf.fState && iself->fWriteBuf.fState <= SLIM_SSL_RWST_WRITE_DONE));

	if (iself->fVersion.fMajor == 0x03) {
		send_len = iTSSL3_Write(iself, in_buf, in_len);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	} else if (in_len > 0) {
		send_len = iTSSL2_Write(iself, in_buf, in_len);
#endif	/* SLIM_CONFIG_SSL_V2_SUPPORT */
	} else {	/* Version != 3.x && in_len < 0 */
		send_len = 0;
	}

	if (send_len >= 0) {
		/* finish sending */
		iself->fWriteBuf.fCurLen = iself->fWriteBuf.fOfs = iself->fWriteBuf.fLen = 0;

		if (in_len > 0 && in_len == send_len) {
			/* finish to send a chunk */
			if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_AVOID_KNOWN_IV)) {
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_ZERO_APP_DATA, slim_true);
			}
		}
	}

	TSSL_Unlock(self);
	return send_len;
}


SLIM_API slim_int
TSSL_Read(TSSL self, slim_byte *out_buf, slim_int in_len)
{
	iTSSL *iself;
	slim_int status;
	slim_int read_len;

	if (TSSL_IsRecvCloseNotify(self))
		return SLIM_E_GENERIC;

	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT(out_buf != slim_nil);
	if (in_len <= 0 || out_buf == slim_nil)
		return SLIM_E_GENERIC;

	/* renegotiation by hello request */
	if (TSSL_State(self) != SLIM_SSL_ST_DORMANT) {
		SLIM_LOG_FUNCENTER(TSSL, ConnectProgress, self, (""));
		status = TSSL_ConnectProgress(self);
		SLIM_LOG_FUNCEXIT(("ret=%d", status));
		if (status == SLIM_E_OK)
			return SLIM_E_WOULDBLOCK;
		return status;
	}

	iself = TSSL_Lock(self);

	SLIM_ASSERT(SLIM_SSL_RWST_NOTHING <= iself->fReadBuf.fState && iself->fReadBuf.fState <= SLIM_SSL_RWST_READ_DONE);

	if (iself->fReadBuf.fCurLen <= 0) {
		/* Now let's begin SSL receive */
		if (iself->fVersion.fMajor == 0x03) {
			status = iTSSL3_Read(iself);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
		} else {
			status = iTSSL2_Read(iself);
#endif	/* SLIM_CONFIG_SSL_V2_SUPPORT */
		}

		if (status != SLIM_E_OK) {
			TSSL_Unlock(self);
			return status;
		}
	}

	SLIM_ASSERT(iself->fReadBuf.fCurLen == iself->fReadBuf.fOfs + iself->fReadBuf.fLen);
	read_len = SLIM_MIN(iself->fReadBuf.fLen, in_len);

	SLIM_ASSERT(read_len >= 0);
	if (read_len >= 0) {
		slim_memcpy(out_buf, iself->fReadBuf.fPtr + iself->fReadBuf.fOfs, read_len);
		iself->fReadBuf.fLen -= read_len;
		iself->fReadBuf.fOfs += read_len;
		if (iself->fReadBuf.fLen < 0) {
			read_len = SLIM_E_GENERIC;
		} else if (iself->fReadBuf.fLen == 0) {
			iself->fReadBuf.fCurLen = 0;
		}
	} else {
		read_len = SLIM_E_GENERIC;
	}

	TSSL_Unlock(self);
	return read_len;
}


slim_int
TSSL_CheckKeepAlive(TSSL self)
{
	iTSSL *iself;
	slim_int result;

	SLIM_ENTER(TSSL_CheckKeepAlive);

	iself = TSSL_Lock(self);
	if (iself->fState != SLIM_SSL_ST_DORMANT ||
		SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_CLOSE_NOTIFY) ||
		SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_RECV_CLOSE_NOTIFY)) {
		result = SLIM_E_EOF;
	} else {
		if (iself->fVersion.fMajor == 3)
			result = iTSSL3_CheckKeepAlive(iself);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
		else
			result = iTSSL2_CheckKeepAlive(iself);
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
	}
	TSSL_Unlock(self);

	return result;
}

SLIM_API slim_bool
TSSL_IsAlive(TSSL self)
{
	switch (TSSL_CheckKeepAlive(self)) {
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		return slim_true;
	default:
		return slim_false;
	}
}

#endif /* SLIM_CONFIG_USE_SSL */
