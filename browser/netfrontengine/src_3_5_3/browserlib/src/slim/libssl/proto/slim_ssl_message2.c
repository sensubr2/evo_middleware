/*
	slim_ssl_message2.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#ifndef SLIM_CONFIG_SSL_V2_SUPPORT
SLIM_ROM slim_byte cSlim_SSLMESSAGE2 = 1;	/* to avoid empty .c file */

#else /* SLIM_CONFIG_SSL_V2_SUPPORT */


/*========
	API
 ========*/

slim_int
iTSSL2_RecvHandshake(iTSSL *iself)
{
	if (iself->fReadBuf.fState == SLIM_SSL_RWST_NOTHING) {
		iself->fReadBuf.fCurLen = iself->fReadBuf.fOfs = iself->fReadBuf.fLen = 0;
		iself->fReadBuf.fState = SLIM_SSL_RWST_READ_START;
	}

	return iTSSL2_Recv(iself);
}


slim_int
iTSSL2_SendHandshake(iTSSL *iself)
{
	if (iself->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING)
		iself->fWriteBuf.fState = SLIM_SSL_RWST_WRITE_START;

	return iTSSL2_Send(iself);
}


slim_int
iTSSL2_Alert_Set(iTSSL *iself, TSSLAlertDescription in_error_no, slim_int in_alert_ecode)
{
	slim_bool unresumable;
	slim_bool generic_error;

	switch (in_error_no) {
	case SLIM_SSL_AD_V2_NO_CERTIFICATE:
		iself->fAlert.fLevel = SLIM_SSL_AL_WARNING;
		unresumable = slim_false;
		generic_error = slim_false;
		break;
	case SLIM_SSL_AD_V2_NO_CIPHER:
	case SLIM_SSL_AD_V2_BAD_CERTIFICATE:
	case SLIM_SSL_AD_V2_UNSUPPORTED_CERT_TYPE:
		iself->fAlert.fLevel = SLIM_SSL_AL_FATAL;
		unresumable = slim_true;
		generic_error = slim_false;
		break;
	default:
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : unknown error, &d", in_error_no));
		unresumable = slim_true;
		generic_error = slim_true;
		break;
	}

	if (unresumable) {
		iTSSL_DeleteSession(iself);
	}

	if (generic_error)
		return SLIM_E_GENERIC;

	iself->fAlert.fIsSent = slim_true;	/* send */
	iself->fAlert.fDescription = in_error_no;
	iself->fAlertEcode = in_alert_ecode;
	iself->fState = SLIM_SSL2_ST_ALERT_PACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_ALERT_PACK"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_Alert_Pack(iTSSL *iself)
{
	slim_int msg_ofs;
	slim_byte *packer;

	SLIM_ASSERT(iself->fWriteBuf.fState == SLIM_SSL_RWST_NOTHING);

	if (TSSLCipherAlgo_IsStream(TSSLCipherSuite_CipherAlgo(iself->fCurrentCWParams.fCipherSuite))) {
		msg_ofs = 2 + SLIM_SSL2_MAC_SIZE;
	} else {
		msg_ofs = 3 + SLIM_SSL2_MAC_SIZE;
	}

	packer = iself->fWriteBuf.fPtr + msg_ofs;

	/* message type */
	*packer++ = SLIM_SSL2_MT_ERROR;

	slim_ssl_u16_to_ptr(packer, (slim_half)(iself->fAlert.fDescription));

	/*
		iself->fWriteBuf.fLen    : alert message length
		iself->fWriteBuf.fOfs    : offset to alert message
		iself->fWriteBuf.fCurLen : current buffer length
	*/
	iself->fWriteBuf.fLen = 3;
	iself->fWriteBuf.fOfs = msg_ofs;
	iself->fWriteBuf.fCurLen = 3 + msg_ofs;

	iself->fState = SLIM_SSL2_ST_ALERT_SEND;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_ALERT_SEND"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


slim_int
iTSSL2_Alert_Send(iTSSL *iself)
{
	slim_int status;

	/* V2 Error Protocol */
	status = iTSSL2_SendHandshake(iself);
	if (status != SLIM_E_OK)
		return status;

	SLIM_SSL_DEBUG_ALRT_NOTIFY_SEND(iself);

	if (iself->fAlert.fLevel == SLIM_SSL_AL_WARNING) {
		if (SSL_TimeLimit(iself->fClass, SLIM_SSL_TIMER_EVENT_NO_CLIENT_CERT) >= 0) {
			/* start timer */
			iself->fStartTick = slimGetTickCount();
			iself->fTimerEvent = SLIM_SSL_TIMER_EVENT_NO_CLIENT_CERT;
			SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_START(iself);
		}
		iself->fState = iself->fAlertState;
		SLIM_SSL_DP(iself->fClass, ("iTSSL2_Alert_Send   :  iself->fAlertState = %d", iself->fAlertState));
		SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	} else {
		return iself->fAlertEcode;
	}
}


void
iTSSL2_ChangeCipherSpec(iTSSL *iself)
{
	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED)) {
		iTSSL_FinalizeCipherContext(iself, iself->fCWCipherCtx, &iself->fCurrentCWParams);
	}
	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED)) {
		iTSSL_FinalizeCipherContext(iself, iself->fSWCipherCtx, &iself->fCurrentSWParams);
	}

	iself->fCurrentSWParams = iself->fPendingSWParams;
	iself->fCurrentCWParams = iself->fPendingCWParams;

	SLIM_SSL_DEBUG_SOCK_NOTIFY_CH_READ_CIPHER(iself);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_CH_WRITE_CIPHER(iself);

	iTSSL_InitializeCipherContext(iself, iself->fCWCipherCtx, &iself->fCurrentCWParams, slim_true);
	iTSSL_InitializeCipherContext(iself, iself->fSWCipherCtx, &iself->fCurrentSWParams, slim_false);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED, slim_true);
	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED, slim_true);
}

#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */

#endif /* SLIM_CONFIG_USE_SSL */
