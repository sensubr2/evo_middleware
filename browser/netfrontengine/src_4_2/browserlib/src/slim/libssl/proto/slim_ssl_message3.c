/*
	slim_ssl_message3.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*========
	API
 ========*/

/*
	We strongly assume that the area pointed by 'handshake' is not smaller than sizeof(TSSLPlaintext).
	We think all the call site of this function holds this condition. 
*/
slim_int
iTSSL3_RecvHandshake(iTSSL *self)
{
	slim_int status;
	slim_byte *msg;

	/*
		self->fBufLen   : current buffer length
		self->fBufRWOfs : offset to prev handshake message
		self->fBufRWLen : prev handshale message length
	*/
	if (self->fReadBuf.fCurLen != 0 && self->fReadBuf.fCurLen > self->fReadBuf.fOfs + self->fReadBuf.fLen) {
		/* There exist some cached handshake messages. */
		self->fReadBuf.fOfs += self->fReadBuf.fLen;
		return SLIM_E_OK;
	}

	/*
		self->fBufLen == 0
			no SSL records are received

		self->fBufLen == self->fBufRWOfs + self->fBufRWLen
			no more handshake messages are cached
	*/
	SLIM_ASSERT(self->fReadBuf.fCurLen == 0 || self->fReadBuf.fCurLen == self->fReadBuf.fOfs + self->fReadBuf.fLen);

	if (self->fReadBuf.fState == SLIM_SSL_RWST_NOTHING) {
		self->fReadBuf.fCurLen = self->fReadBuf.fOfs = self->fReadBuf.fLen = 0;
		self->fReadBuf.fState = SLIM_SSL_RWST_READ_START;
	}

	if ((status = iTSSL3_Recv(self)) != SLIM_E_OK)
		return status;

	/* receive new SSL record */
	SLIM_ASSERT(self->fReadBuf.fOfs == SLIM_SSL3_REC_HEADER_SIZE);
	SLIM_ASSERT(self->fReadBuf.fCurLen == self->fReadBuf.fOfs + self->fReadBuf.fLen);

	if (self->fReadBuf.fLen == 0) {
		SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: Receive an empty fragment!"));
		return (*self->fAlertSet)(self, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_SSL_E_BAD_MESSAGE);
	}

	/* analyze content type */
	msg = self->fReadBuf.fPtr;
	switch (*msg) {
	case SLIM_SSL3_CT_HANDSHAKE:
		return SLIM_E_OK;
	case SLIM_SSL3_CT_CHANGE_CIPHER_SPEC:
		if (self->fState == SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV) {
			return SLIM_E_OK;
		} else {
			SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: Unknown message %d", *msg));
			SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: unexpected message"));
			return (*self->fAlertSet)(self, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
		}
	case SLIM_SSL3_CT_ALERT:
		/* msg[5]:Alert Level, msg[6]:Alert Description */
		SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: RecvAlert %d %d", msg[5], msg[6]));
		self->fAlert.fIsSent = slim_false;	/* received */
		self->fAlert.fLevel = msg[5];
		self->fAlert.fDescription = msg[6];

		SLIM_SSL_DEBUG_ALRT_NOTIFY_RECV(self);
		SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: I have got alert %d %d", msg[5], msg[6]));

		/* stop timer */
		SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_STOP(self);
		self->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

		if (self->fAlert.fDescription == SLIM_SSL_AD_CLOSE_NOTIFY) {
			/* If this flag is set, we never try to perform any 'real' TCP/IP receive operation */
			SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: receive close notify alert"));
			SLIM_SSL_SET_FLAG(self->fStateFlag, SLIM_SSL_ST_FLAG_RECV_CLOSE_NOTIFY, slim_true);
			/* treat closure notify as eof */
			status = SLIM_SSL_E_EOF;
		} else {
			status = SLIM_SSL_E_GOT_ALERT;
		}

		/* keep session-id if and only if warning close-notify */
		if (self->fAlert.fLevel != SLIM_SSL_AL_WARNING || 
			self->fAlert.fDescription != SLIM_SSL_AD_CLOSE_NOTIFY) {
			iTSSL_DeleteSession(self);
		}

		return status;
	default:
		SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: Unknown message %d", *msg));
		SLIM_SSL_DP(self->fClass, ("iTSSL3_RecvHandshake: unexpected message"));
		return (*self->fAlertSet)(self, SLIM_SSL_AD_UNEXPECTED_MESSAGE, SLIM_SSL_E_BAD_MESSAGE);
	}
}


/* 
	We strongly assume that the area pointed by 'handshake' is not smaller than sizeof(TSSLPlaintext).
	We think all the call site of this function holds this condition. 
*/
slim_int
iTSSL3_SendHandshake(iTSSL *self, slim_bool in_pending)
{
	if (self->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING) {
		slim_byte *packer;

		/* Set SSL Record Header
			self->fBufLen   : current buffer length
			self->fBufRWOfs : offset to SSL record heaser
			self->fBufRWLen : handshake message length
		*/
		packer = self->fWriteBuf.fPtr + self->fWriteBuf.fOfs;
		*packer++ = SLIM_SSL3_CT_HANDSHAKE;
		*packer++ = 0x03;
		*packer++ = (slim_byte)(self->fVersion.fMinor);
		slim_ssl_u16_to_ptr(packer, self->fWriteBuf.fLen);
		self->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;

		SLIM_ASSERT(self->fWriteBuf.fCurLen == self->fWriteBuf.fOfs + self->fWriteBuf.fLen + SLIM_SSL3_REC_HEADER_SIZE);
	}

	return iTSSL3_Send(self, in_pending);
}


slim_int
iTSSL3_Alert_Set(iTSSL *self, TSSLAlertDescription in_alert_description, slim_int in_alert_ecode)
{
	slim_bool unresumable;

	switch (in_alert_description) {
	case SLIM_SSL_AD_CLOSE_NOTIFY:
	case SLIM_SSL_AD_NO_CERTIFICATE:
		self->fAlert.fLevel = SLIM_SSL_AL_WARNING;
		unresumable = slim_false;
		break;
	case SLIM_SSL_AD_UNEXPECTED_MESSAGE:
	case SLIM_SSL_AD_BAD_RECORD_MAC:
	case SLIM_SSL_AD_DECOMPRESSION_FAILURE:
	case SLIM_SSL_AD_HANDSHAKE_FAILURE:
	case SLIM_SSL_AD_BAD_CERTIFICATE:
	case SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE:
	case SLIM_SSL_AD_CERTIFICATE_REVOKED:
	case SLIM_SSL_AD_CERTIFICATE_EXPIRED:
	case SLIM_SSL_AD_CERTIFICATE_UNKNOWN:
	case SLIM_SSL_AD_ILLEGAL_PARAMETER:
		self->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		unresumable = slim_true;
		break;
	case SLIM_SSL_AD_UNSUPPORTED_EXTENSION:
		in_alert_description = SLIM_SSL_AD_ILLEGAL_PARAMETER;
		self->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		unresumable = slim_true;
		break;
	default:
		in_alert_description = SLIM_SSL_AD_HANDSHAKE_FAILURE;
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

	self->fAlert.fIsSent = slim_true;	/* send */
	self->fAlert.fDescription = in_alert_description;
	self->fAlertEcode = in_alert_ecode;
	self->fState = SLIM_SSL3_ST_ALERT_PACK;
	SLIM_SSL_DP(self->fClass, ("SSL handshake state : SLIM_SSL3_ST_ALERT_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(self);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_Alert_Pack(iTSSL *self)
{
	slim_byte *packer;

	if (self->fAlert.fLevel == SLIM_SSL_AL_FATAL) {
		/* clear the SSL buffer */
		self->fWriteBuf.fCurLen = SLIM_SSL3_REC_HEADER_SIZE;
		self->fWriteBuf.fOfs = 0;
		self->fWriteBuf.fState = SLIM_SSL_RWST_NOTHING;

		/* reset sequence number */
		self->fWriteSeqNum = self->fPendingWriteSeqNum;
	}

	SLIM_ASSERT(self->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING);

	packer = self->fWriteBuf.fPtr + self->fWriteBuf.fOfs;
	*packer++ = SLIM_SSL3_CT_ALERT;
	*packer++ = 0x03;
	*packer++ = (slim_byte)(self->fVersion.fMinor);

	/* 2 is the length of plain text */
	slim_ssl_u16_to_ptr(packer, (slim_half)2);
	self->fWriteBuf.fLen = 2;
	self->fWriteBuf.fCurLen += 2;

	packer += 2;

	*packer++ = (slim_byte)self->fAlert.fLevel;
	*packer++ = (slim_byte)self->fAlert.fDescription;

	self->fState = SLIM_SSL3_ST_ALERT_SEND;
	SLIM_SSL_DP(self->fClass, ("SSL handshake state : SLIM_SSL3_ST_ALERT_SEND"));
	self->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(self);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL3_Alert_Send(iTSSL *self)
{
	slim_int status;

	SLIM_SSL_DP(self->fClass, ("SSL3 Alert Send     : Level = %d, Description = %d", self->fAlert.fLevel, self->fAlert.fDescription));

	status = iTSSL3_Send(self, (self->fAlert.fLevel == SLIM_SSL_AL_WARNING ? slim_true : slim_false));
	if (status != SLIM_E_OK)
		return status;

	SLIM_SSL_DEBUG_ALRT_NOTIFY_SEND(self);

	if (self->fAlert.fLevel == SLIM_SSL_AL_WARNING) {
		/* if waring, continue SSL handshake */
		self->fState = self->fAlertState;
		SLIM_SSL_DP(self->fClass, ("iTSSL3_Alert_Send   :  self->fAlertState = %d", self->fAlertState));
		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(self);
		return SLIM_E_WOULDBLOCK;
	} else {
		return self->fAlertEcode;
	}
}


slim_int
iTSSL3_SendChangeCipherSpec(iTSSL *self)
{
	if (self->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING) {
		/* hash is added to this area, so we allocate longer bytes (6+256 bytes) than 6 bytes */
		slim_byte *packer;

		packer = self->fWriteBuf.fPtr + self->fWriteBuf.fOfs;
		packer[0] = SLIM_SSL3_CT_CHANGE_CIPHER_SPEC;
		packer[1] = 3;
		packer[2] = (slim_byte)(self->fVersion.fMinor);

		/* length of plain text(change cipher spec) */
		slim_ssl_u16_to_ptr(packer + 3, (slim_half)1);
		self->fWriteBuf.fLen = 1;
		self->fWriteBuf.fCurLen += 1;

		packer[5] = SLIM_SSL3_CHANGE_CIPHER_SPEC;

		self->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;
	}

	return iTSSL3_Send(self, slim_true);
}

void
iTSSL3_ChangeReadCipherSpec(iTSSL *self)
{
	if (SLIM_SSL_CHECK_FLAG(self->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED)) {
		iTSSL_FinalizeCipherContext(self, self->fSWCipherCtx, &self->fCurrentSWParams);
	}

	self->fCurrentSWParams = self->fPendingSWParams;
	TSSLSeqNum_Clear(&self->fReadSeqNum);

	SLIM_SSL_DEBUG_SOCK_NOTIFY_CH_READ_CIPHER(self);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_READ_SEQNUM(self);

	iTSSL_InitializeCipherContext(self, self->fSWCipherCtx, &self->fCurrentSWParams, slim_false);
	SLIM_SSL_SET_FLAG(self->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED, slim_true);
}


void
iTSSL3_ChangeWriteCipherSpec(iTSSL *self)
{
	if (SLIM_SSL_CHECK_FLAG(self->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED)) {
		iTSSL_FinalizeCipherContext(self, self->fCWCipherCtx, &self->fCurrentCWParams);
	}

	self->fCurrentCWParams = self->fPendingCWParams;
	TSSLSeqNum_Clear(&self->fWriteSeqNum);
	TSSLSeqNum_Clear(&self->fPendingWriteSeqNum);

	SLIM_SSL_DEBUG_SOCK_NOTIFY_CH_WRITE_CIPHER(self);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_WRITE_SEQNUM(self);

	iTSSL_InitializeCipherContext(self, self->fCWCipherCtx, &self->fCurrentCWParams, slim_true);
	SLIM_SSL_SET_FLAG(self->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED, slim_true);
}


void
iTSSL3_HashHandshakeMessage(iTSSL *self, slim_byte *in_msg, slim_int in_len)
{
	TMD_UpdateCtx(&self->fHandshakeMessagesMD5, in_msg, in_len);
	TMD_UpdateCtx(&self->fHandshakeMessagesSHA, in_msg, in_len);
}

#endif /* SLIM_CONFIG_USE_SSL */
