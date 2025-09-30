/*
	slim_ssl_client.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*====================
	Local Functions
 ====================*/

/*
	Initialize SSL connection parameters.
*/
static void
iTSSL_ClientInit(iTSSL *iself)
{
	iself->fReadBuf.fState = iself->fWriteBuf.fState = SLIM_SSL_RWST_NOTHING;
	iself->fReadBuf.fLen = iself->fReadBuf.fOfs = iself->fReadBuf.fCurLen = 0;
	iself->fWriteBuf.fLen = iself->fWriteBuf.fOfs = iself->fWriteBuf.fCurLen = 0;

	/* Set CipherSuite and CompressionMethod NULL */
	iself->fCurrentSWParams.fCompression = SLIM_SSL_COMPRESSION_NULL;
	iself->fCurrentCWParams.fCompression = SLIM_SSL_COMPRESSION_NULL;
	iself->fCurrentSWParams.fCipherSuite = SLIM_SSL_CS_NULL_NULL_NULL;
	iself->fCurrentCWParams.fCipherSuite = SLIM_SSL_CS_NULL_NULL_NULL;

	/* Clear Sequence Number */
	TSSLSeqNum_Clear(&iself->fReadSeqNum);
	TSSLSeqNum_Clear(&iself->fWriteSeqNum);
	TSSLSeqNum_Clear(&iself->fPendingWriteSeqNum);

	/* Begin MD Context */
	TMD_BeginCtx(&iself->fHandshakeMessagesMD5);
	TMD_BeginCtx(&iself->fHandshakeMessagesSHA);

	/* Clear Alert */
	iself->fAlertSet = slim_nil;
	iself->fAlert.fDescription = SLIM_SSL_AD_NOTHING;
	iself->fAlertEcode = 0;
	iself->fAlertState = 0;
}



/*========
	API
 ========*/

/*
	Select SSL version
*/
slim_int
iTSSL_SelectVersion(iTSSL *iself)
{
	iTSSL_ClientInit(iself);

	if (iTSSL_IsConnTLS(iself)) {
		iself->fVersion.fMajor = 0x03;
		iself->fVersion.fMinor = 0x01;
		iself->fAlertSet = iTTLS_Alert_Set;
	} else if (iTSSL_IsConnV3(iself)) {
		iself->fVersion.fMajor = 0x03;
		iself->fVersion.fMinor = 0x00;
		iself->fFlag &= ~SLIM_SSL_FLAG_CONN_TLS;
		iself->fAlertSet = iTSSL3_Alert_Set;
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	} else if (iTSSL_IsConnV2(iself)) {
		iself->fVersion.fMajor = 0x02;
		iself->fVersion.fMinor = 0x00;
		iself->fFlag &= ~SLIM_SSL_FLAG_CONN_V3TLS;
		iself->fAlertSet = iTSSL2_Alert_Set;
#endif
	} else {
		SLIM_SSL_DP(iself->fClass, ("Please set \"SLIM_HTTP_CHANNEL_DEFAULT_SSL_FLAG\""));
		return SLIM_SSL_E_BAD_FLAG;
	}

	iself->fState = SLIM_SSL_ST_INITIALIZED;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL_ST_INITIALIZED"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_VERSION(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	Select Hello format
*/
slim_int
iTSSL_SelectHelloFormat(iTSSL *iself)
{
	slim_int result;

	/* Open CertDB */
	result = TCertDBManager_OpenDB(&iself->fCertDBManager, SLIM_CERTSTORE_OPENMODE_READ);
	if (result != SLIM_E_OK)
		return result;

	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_OPEN_CERTDB, slim_true);

	/* Select ClientHello Format */
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	if (iself->fVersion.fMajor == 0x03) {
		if (iTSSL_IsConnV2(iself)) {
			iself->fState = SLIM_SSL3_ST_V2CLIENT_HELLO_PACK;
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_V2CLIENT_HELLO_PACK"));
		} else {
			/* If (OnlyV3 || OnlyTLS) */
			iself->fState = SLIM_SSL3_ST_CLIENT_HELLO_PACK;
			SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_HELLO_PACK"));
		}
	} else {
		SLIM_ASSERT(iself->fVersion.fMajor == 0x02);
		iself->fState = SLIM_SSL2_ST_CLIENT_HELLO_PACK;
		SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL2_ST_CLIENT_HELLO_PACK"));
	}
#else
	iself->fState = SLIM_SSL3_ST_CLIENT_HELLO_PACK;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL3_ST_CLIENT_HELLO_PACK"));
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */

	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}


/*
	SSL Done state.
	If this connectin is Full-Handshake, free FullHandshakeData,
		and store session parameters if ID is not empty.
	Else if session parameters are valid in this time, discard session parameters which is cached.
*/
slim_int
iTSSL_Done(iTSSL *iself)
{
	slim_int result;

	if (!SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION)) {
		/* full handshake. cache session parameters */
		result = iTSSL_SaveSession(iself);
		if (result != SLIM_E_OK) {
			return result;
		}
	}

	iself->fReadBuf.fCurLen = iself->fReadBuf.fLen = iself->fReadBuf.fOfs = 0;
	iself->fWriteBuf.fCurLen = iself->fWriteBuf.fLen = iself->fWriteBuf.fOfs = 0;

	/* Close CertDB */
	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_OPEN_CERTDB)) {
		TCertDBManager_CloseDB(&iself->fCertDBManager);
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_OPEN_CERTDB, slim_false);
	}

	if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_AVOID_KNOWN_IV)) {
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SEND_ZERO_APP_DATA, slim_true);
	}

	iself->fState = SLIM_SSL_ST_DORMANT;
	SLIM_SSL_DP(iself->fClass, ("SSL handshake state : SLIM_SSL_ST_DORMANT"));
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(iself);
	return SLIM_E_OK;
}	

#endif /* SLIM_CONFIG_USE_SSL */
