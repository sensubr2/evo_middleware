/*
	slim_stream_pool.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/*----------------------
    HTTP Stream Timer
 ----------------------*/

static void
THTTPStreamTimer_Tidy(THTTPStreamTimer *self)
{
	SLIM_ENTER(THTTPStreamTimer_Tidy);

	self->fSuspend = slim_false;
	self->fEventType = SLIM_HTTP_STREAM_TMEV_NONE;
}

static void
THTTPStreamTimer_Set(THTTPStreamTimer *self, slim_int in_event)
{
	if (in_event < SLIM_HTTP_STREAM_TMEV_CONNECT ||
		in_event > SLIM_HTTP_STREAM_TMEV_WRITE     )
		return;

	self->fEventType = (slim_short)in_event;
	self->fBaseTick = slimGetTickCountPeer();
}

static void
THTTPStreamTimer_Kill(THTTPStreamTimer *self)
{
	self->fSuspend = slim_false;
	self->fEventType = SLIM_HTTP_STREAM_TMEV_NONE;
}

#define THTTPStreamTimer_HasStarted(self, event)	((self)->fEventType == (event))

static void
THTTPStreamTimer_Suspend(THTTPStreamTimer *self)
{
	if (self->fSuspend)
		return;

	self->fSuspend = slim_true;
	self->fSuspendTick = slimGetTickCountPeer();
}

static void
THTTPStreamTimer_Resume(THTTPStreamTimer *self)
{
	if (!self->fSuspend)
		return;

	self->fSuspend = slim_false;
	self->fBaseTick += slimGetTickCountPeer() - self->fSuspendTick;
}

static slim_int
THTTPStreamTimer_Check(THTTPStreamTimer *self, slim_int *out_event)
{
	slim_int interval;

	SLIM_ASSERT(out_event);
	SLIM_ASSERT(self->fEventType >= SLIM_HTTP_STREAM_TMEV_NONE);
	SLIM_ASSERT(self->fEventType < SLIM_HTTP_STREAM_TMEVS);

	*out_event = SLIM_HTTP_STREAM_TMEV_NONE;

	if (self->fEventType < SLIM_HTTP_STREAM_TMEV_CONNECT || self->fEventType > SLIM_HTTP_STREAM_TMEV_WRITE)
		return -1;

	*out_event = self->fEventType;
	interval = (self->fSuspend ? self->fSuspendTick : slimGetTickCountPeer()) - self->fBaseTick;
	if (interval < 0)
		interval = SLIM_INT_MAX;

	return interval;
}


/*----------------
    SLIM Socket
 ----------------*/

static void
TSSLSocketInfo_Tidy(TSSLSocketInfo *self, slim_bool in_new)
{
	self->fFlag =
		SLIM_SSLSOCKETINFO_VERSION |
		SLIM_SSLSOCKETINFO_CIPHER_SUITE |
		SLIM_SSLSOCKETINFO_SERVER_CERT_LIST;	/* for backward-compatibility */
	self->fVersion.fMajor = 0x03;
	self->fVersion.fMinor = 0x00;
	self->fVerificationResults = SLIM_CERT_E_OK;
	self->fCipherSuite = SLIM_SSL_CS_UNKNOWN;
	if (!in_new && self->fServerCertList != slim_nil) {
		TCertList_Delete(self->fServerCertList);
	}
	self->fServerCertList = slim_nil;
}

static slim_int
slim_socket_open(slim_opaque in_user_data, slim_int in_domain, slim_opaque *out_desc)
{
	slim_int desc, i;
	TSocketDesc *soc = ((TSocketDescContext *)in_user_data)->fDesc;

	for (i = 0; i < SLIM_HTTP_STREAM_MAX_STREAMS; i++) {
		if (soc[i].fTCPDesc == -1)
			break;
	}

	if (i >= SLIM_HTTP_STREAM_MAX_STREAMS)
		return SLIM_E_GENERIC;

	SLIM_LOG_FUNCENTER(TCP, Open, 0, ("domain=%d", in_domain));
	desc = slimTCPOpenPeer(in_domain);
	SLIM_LOG_FUNCEXIT(("ret=%d", desc));
	if (desc < 0)
		return SLIM_E_GENERIC;

	soc[i].fTCPDesc = desc;
	soc[i].fSSL = slim_nil;

	*out_desc = (slim_opaque)i;

	return SLIM_E_OK;
}

static void
slim_socket_close(slim_opaque in_user_data, slim_opaque in_desc)
{
	TSocketDesc *soc;
	slim_int desc;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return;
	}

	if (soc[desc].fSSL != slim_nil) {
		TSSL_Delete(soc[desc].fSSL);
		soc[desc].fSSL = slim_nil;
	}
	if (soc[desc].fTCPDesc != -1) {
		SLIM_LOG_FUNCENTER(TCP, Close, soc[desc].fTCPDesc, (""));
		slimTCPClosePeer(soc[desc].fTCPDesc);
		SLIM_LOG_FUNCEXIT((""));
		soc[desc].fTCPDesc = -1;
	}
}

/**
 * @retval  SLIM_E_OK          Connection Established.
 * @retval  SLIM_E_WOULDBLOCK  Not Established. Need polling by calling IsConnectedProc.
 * @retval  SLIM_E_IOSLEEP     Not established. (Sleep possible/cancel sleep via event notice)
 * @retval  SLIM_E_GENERIC     Other error.
 */
static slim_int
slim_socket_connect(slim_opaque in_user_data, slim_opaque in_desc, slim_ip_addr *in_addr, slim_int in_port)
{
	TSocketDesc *soc;
	slim_int desc;
	slim_int result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	SLIM_LOG_FUNCENTER(TCP, Connect, soc[desc].fTCPDesc,
					   ("%d.%d.%d.%d:%d",
						in_addr->fAddr[0], in_addr->fAddr[1], in_addr->fAddr[2], in_addr->fAddr[3], in_port));
	result = slimTCPConnectPeer(soc[desc].fTCPDesc, in_addr, in_port);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

/**
 * @retval  SLIM_E_OK          Connection Established.
 * @retval  SLIM_E_WOULDBLOCK  Not Established. Need polling.
 * @retval  SLIM_E_IOSLEEP     Not established. (Sleep possible/cancel sleep via event notice)
 * @retval  SLIM_E_GENERIC     Other error.
 */
static slim_int
slim_socket_is_connected(slim_opaque in_user_data, slim_opaque in_desc)
{
	TSocketDesc *soc;
	slim_int desc, result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	SLIM_LOG_FUNCENTER(TCP, IsConnected, soc[desc].fTCPDesc, (""));
	result = slimTCPIsConnectedPeer(soc[desc].fTCPDesc);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	if (result == 1) {
		return SLIM_E_OK;
	}
	if (result == 0) {
		return SLIM_E_WOULDBLOCK;
	}
	if (result == SLIM_E_IOSLEEP) {
		return SLIM_E_IOSLEEP;
	}

	return SLIM_E_GENERIC;
}

#ifdef STB_PATCHES_TCP_LOGGING
#ifdef WIN32
#define TCP_LOG_FILE "./log/tcp_log_file.txt"
#else
#define TCP_LOG_FILE "tcp_log_file.txt"
#endif

#include <stdio.h>
void log_tcp2file(slim_byte* in_buf, slim_int in_len)
{
	FILE *fp;
	char s[20];
	
	if ( (in_len <= 0) || (!in_buf) )
		return;
	if ( (fp = fopen(TCP_LOG_FILE,"a+")) != NULL ) {
		sprintf(s, "\n|||%d|||\n", slimGetTickCountPeer());
		fwrite(s, sizeof(char), slim_strlen(s), fp);
		if (fwrite(in_buf, sizeof(char), in_len, fp ) != in_len) {
			printf("Error while writing into %s.\n", TCP_LOG_FILE);
			fclose(fp);
			return;
		}
		/*		fwrite("\n", sizeof(char), 1,fp );*/
		fclose(fp);
	} else {
		printf("Error by opening  %s.\n", TCP_LOG_FILE);
	}
}
#endif /* STB_PATCHES_TCP_LOGGING */

static slim_int
slim_socket_read(slim_opaque in_user_data, slim_opaque in_desc, slim_byte *out_buf, slim_int in_len)
{
	TSocketDesc *soc;
	slim_int desc, result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (soc[desc].fSSL != slim_nil) {
		result = TSSL_Read(soc[desc].fSSL, out_buf, in_len);
		if (result < 0) {
			switch (result) {
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
			case SLIM_E_NOMEM:
				break;
			case SLIM_SSL_E_EOF:
				/*
				 * Connection was disconnected by TCP/FIN or CloseNotify alert.
				 * We map these result to 0 which means EOF.
				 */
				result = 0;
				break;
			case SLIM_SSL_E_TCP_READ:
				result = SLIM_HTTP_E_TCP_READ;
				break;
			default:
				result = SLIM_HTTP_E_SSL_READ;
				break;
			}
		}
	} else {
		SLIM_LOG_FUNCENTER(TCP, Read, soc[desc].fTCPDesc, ("size=%d", in_len));
		result = slimTCPReadPeer(soc[desc].fTCPDesc, out_buf, in_len);
#ifdef STB_PATCHES_TCP_LOGGING
		log_tcp2file(out_buf, result);
#endif
		SLIM_LOG_FUNCEXIT(("ret=%d", result));
		if (result < 0) {
			switch (result) {
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				break;
			default:
				result = SLIM_HTTP_E_TCP_READ;
				break;
			}
		}
	}

	return result;
}

static slim_int
slim_socket_write(slim_opaque in_user_data, slim_opaque in_desc, slim_byte *in_buf, slim_int in_len)
{
	TSocketDesc *soc;
	slim_int desc, result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (soc[desc].fSSL != slim_nil) {
		result = TSSL_Write(soc[desc].fSSL, in_buf, in_len);
		if (result < 0) {
			switch (result) {
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
			case SLIM_E_NOMEM:
				break;
			case SLIM_SSL_E_TCP_WRITE:
				result = SLIM_HTTP_E_TCP_WRITE;
				break;
			default:
				result = SLIM_HTTP_E_SSL_WRITE;
				break;
			}
		}
	} else {
		SLIM_LOG_FUNCENTER(TCP, Write, soc[desc].fTCPDesc, ("size=%d", in_len));
		result = slimTCPWritePeer(soc[desc].fTCPDesc, in_buf, in_len);
#ifdef STB_PATCHES_TCP_LOGGING
		log_tcp2file(in_buf, result);
#endif
		SLIM_LOG_FUNCEXIT(("ret=%d", result));
		if (result < 0) {
			switch (result) {
			case SLIM_E_WOULDBLOCK:
			case SLIM_E_IOSLEEP:
				break;
			default:
				result = SLIM_HTTP_E_TCP_WRITE;
				break;
			}
		}
	}

	return result;
}

static slim_int
slim_socket_check_read_write(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_rw)
{
	TSocketDesc *soc;
	slim_int desc;
	slim_int result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return -1;
	}

	if ((in_rw & SLIM_STREAM_READWRITE) == SLIM_FLAG_NONE) {
		return 0;
	}

	SLIM_LOG_FUNCENTER(TCP, CanReadWrite, soc[desc].fTCPDesc, ("rw=%08x", soc[desc].fTCPDesc, in_rw));
	result = slimTCPCanReadWritePeer(soc[desc].fTCPDesc, in_rw);
	SLIM_LOG_FUNCEXIT(("ret=%08x", result));
	return result;
}

static slim_int
slim_socket_check_keep_alive(slim_opaque in_user_data, slim_opaque in_desc)
{
	TSocketDesc *soc;
	slim_int desc, result;
	slim_byte buf[4];

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (soc[desc].fSSL != slim_nil) {
		return TSSL_CheckKeepAlive(soc[desc].fSSL);
	}

	/* check TCP FIN/RST */
	SLIM_LOG_FUNCENTER(TCP, Read, soc[desc].fTCPDesc, ("size=1 (CheckKeepAlive)"));
	result = slimTCPReadPeer(soc[desc].fTCPDesc, buf, 1);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	if (result == 0) {
		result = SLIM_E_EOF;
	} else if (result > 0) {
		result = SLIM_E_GENERIC;
	} else if (result != SLIM_E_WOULDBLOCK && result != SLIM_E_IOSLEEP) {
		result = SLIM_E_GENERIC;
	}

	return result;
}

static void
slim_socket_shutdown(slim_opaque in_user_data, slim_opaque in_desc)
{
	TSocketDesc *soc;
	slim_int desc;
	TSSL ssl;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return;
	}

	ssl = soc[desc].fSSL;
	if (ssl == slim_nil) {
		return;
	}

	/**
	 * Send CloseNotify alert before deleting.
	 *
	 * @remark It is not guaranteed that the whole of CloseNotify alert is
	 *         sent. It's depentent on peer implementation.
	 */
	TSSL_Write(ssl, slim_nil, 0);
}

static slim_int
slim_socket_start_ssl(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_ssl_flag,
					 slim_char *in_url_host, slim_int in_url_len, slim_int in_url_port)
{
	TSocketDescContext *context;
	TSocketDesc *soc;
	TSSL ssl;
	slim_int desc;

	context = (TSocketDescContext *)in_user_data;
	soc = context->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	if (context->fSSLClass == slim_nil) {
		return SLIM_E_GENERIC;
	}

	ssl = SSL_New(context->fSSLClass, in_ssl_flag, in_url_host, in_url_port);
	if (ssl == slim_nil) {
		return SLIM_E_NOMEM;
	}

	TSSL_SetFd(ssl, soc[desc].fTCPDesc);
	soc[desc].fSSL = ssl;
	
	return SLIM_E_OK;
}

static slim_int
slim_socket_do_handshake(slim_opaque in_user_data, slim_opaque in_desc)
{
	TSocketDesc *soc;
	TSSL ssl;
	slim_int desc, result;

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	ssl = soc[desc].fSSL;
	if (ssl == slim_nil) {
		return SLIM_E_GENERIC;
	}

	SLIM_LOG_FUNCENTER(TSSL, ConnectProgress, soc[desc].fSSL, ("DoHandShake"));
	result = TSSL_ConnectProgress(ssl);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	switch (result) {
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		break;
	case SLIM_SSL_E_EOF:
		if (TSSL_IsRecvCloseNotify(ssl)) {
			result = SLIM_HTTP_E_SSL_HANDSHAKE;
		} else {
			result = SLIM_HTTP_E_TCP_READ;
		}
		break;
	case SLIM_SSL_E_TLS_INTOLERANT:
		result = SLIM_HTTP_E_TLS_INTOLERANT;
		break;
	case SLIM_SSL_E_TCP_READ:
		result = SLIM_HTTP_E_TCP_READ;
		break;
	case SLIM_SSL_E_TCP_WRITE:
		result = SLIM_HTTP_E_TCP_WRITE;
		break;
	default:
		result = SLIM_HTTP_E_SSL_HANDSHAKE;
		break;
	}

	return result;
}

static void
slim_socket_get_info(slim_opaque in_user_data, slim_opaque in_desc, TSSLSocketInfo *inout_info)
{
	TSocketDesc *soc;
	slim_int i, desc;
	TSSL ssl;
	TCertList cert_list;

	SLIM_ASSERT(inout_info != slim_nil);

	soc = ((TSocketDescContext *)in_user_data)->fDesc;
	desc = (slim_int)in_desc;

	if (desc < 0 || desc >= SLIM_HTTP_STREAM_MAX_STREAMS) {
		inout_info->fFlag = SLIM_FLAG_NONE;
		return;
	}

	ssl = soc[desc].fSSL;
	if (ssl == slim_nil) {
		inout_info->fFlag = SLIM_FLAG_NONE;
		return;
	}

	if ((inout_info->fFlag & SLIM_SSLSOCKETINFO_VERSION) == SLIM_SSLSOCKETINFO_VERSION) {
		TSSL_Version(ssl, &inout_info->fVersion);
	}

	if ((inout_info->fFlag & SLIM_SSLSOCKETINFO_CIPHER_SUITE) == SLIM_SSLSOCKETINFO_CIPHER_SUITE) {
		TSSL_CipherSuite(ssl, &inout_info->fCipherSuite);
	}

	if ((inout_info->fFlag & SLIM_SSLSOCKETINFO_SERVER_CERT_LIST) == SLIM_SSLSOCKETINFO_SERVER_CERT_LIST) {
		cert_list = TSSL_MakeServerCertList(ssl);
		if (cert_list == slim_nil) {
			inout_info->fFlag &= ~SLIM_SSLSOCKETINFO_SERVER_CERT_LIST;
			return;
		}

		for (i = 0; i < TCertList_Length(cert_list); i++) {
			inout_info->fVerificationResults |= TCertList_VerificationResults(cert_list, i);
		}

		inout_info->fServerCertList = cert_list;
	}
}


/*-------------------
    Socket Wrapper
 -------------------*/

#define THTTPTCPStream_Open(self, domain) \
	(*(self)->fClass->fOpenProc)((self)->fClass->fUserData, (domain), &((self)->fTCPDesc))
#define THTTPTCPStream_Close(self) \
	(*(self)->fClass->fCloseProc)((self)->fClass->fUserData, (self)->fTCPDesc)
#define THTTPTCPStream_Connect(self, addr, port) \
	(*(self)->fClass->fConnectProc)((self)->fClass->fUserData, (self)->fTCPDesc, addr, port)
#define THTTPTCPStream_IsConnected(self) \
	(*(self)->fClass->fIsConnectedProc)((self)->fClass->fUserData, (self)->fTCPDesc)
#define THTTPTCPStream_Read(self, buf, len) \
	(*(self)->fClass->fReadProc)((self)->fClass->fUserData, (self)->fTCPDesc, buf, len)
#define THTTPTCPStream_Write(self, buf, len) \
	(*(self)->fClass->fWriteProc)((self)->fClass->fUserData, (self)->fTCPDesc, buf, len)
#define THTTPTCPStream_CheckReadWrite(self, rw) \
	(*(self)->fClass->fCheckReadWriteProc)((self)->fClass->fUserData, (self)->fTCPDesc, rw)
#define THTTPTCPStream_Shutdown(self) \
	(*(self)->fClass->fShutdownProc)((self)->fClass->fUserData, (self)->fTCPDesc)
#define THTTPTCPStream_DoHandshake(self) \
	(*((TSSLSocketClass *)(self)->fClass)->fDoHandshakeProc)((self)->fClass->fUserData, (self)->fTCPDesc)

static slim_bool
THTTPTCPStream_StartSSL(THTTPTCPStream *self, slim_int in_ssl_flag)
{
	TSSLSocketClass *ssl_class;
	slim_char *host;
	slim_int len, result;

	ssl_class = (TSSLSocketClass *)self->fClass;
	SLIM_ASSERT(ssl_class != slim_nil);

	host = TFixedString_Lock(self->fURLHost);
	len = TFixedString_Length(self->fURLHost);
	result = (*ssl_class->fUpgradeProc)(
				self->fClass->fUserData, self->fTCPDesc, in_ssl_flag, host, len, self->fURLPort);
	TFixedString_Unlock(self->fURLHost);

	return (result == SLIM_E_OK ? slim_true : slim_false);
}

static slim_bool
THTTPTCPStream_SSLVersion(THTTPTCPStream *self, TSSLVersion *out_version)
{
	slim_bool result;
	TSSLSocketClass *ssl_class;
	TSSLSocketInfo info;

	SLIM_ASSERT(out_version != slim_nil);

	ssl_class = (TSSLSocketClass *)self->fClass;
	SLIM_ASSERT(ssl_class != slim_nil);

	TSSLSocketInfo_Tidy(&info, slim_true);
	info.fFlag = SLIM_SSLSOCKETINFO_VERSION;
	(*ssl_class->fGetInfoProc)(ssl_class->fBase.fUserData, self->fTCPDesc, &info);
	if ((info.fFlag & SLIM_SSLSOCKETINFO_VERSION) == SLIM_SSLSOCKETINFO_VERSION) {
		slim_memcpy(out_version, &info.fVersion, sizeof(TSSLVersion));
		result = slim_true;
	} else {
		result = slim_false;
	}
	TSSLSocketInfo_Tidy(&info, slim_false);

	return result;
}

static slim_bool
THTTPTCPStream_SSLCipherSuite(THTTPTCPStream *self, TSSLCipherSuite *out_cipher_suite)
{
	slim_bool result;
	TSSLSocketClass *ssl_class;
	TSSLSocketInfo info;

	SLIM_ASSERT(out_cipher_suite != slim_nil);

	ssl_class = (TSSLSocketClass *)self->fClass;
	SLIM_ASSERT(ssl_class != slim_nil);

	TSSLSocketInfo_Tidy(&info, slim_true);
	info.fFlag = SLIM_SSLSOCKETINFO_CIPHER_SUITE;
	(*ssl_class->fGetInfoProc)(ssl_class->fBase.fUserData, self->fTCPDesc, &info);
	if ((info.fFlag & SLIM_SSLSOCKETINFO_CIPHER_SUITE) == SLIM_SSLSOCKETINFO_CIPHER_SUITE) {
		*out_cipher_suite = info.fCipherSuite;
		result = slim_true;
	} else {
		result = slim_false;
	}
	TSSLSocketInfo_Tidy(&info, slim_false);

	return result;
}

static TCertList
THTTPTCPStream_MakeServerCertList(THTTPTCPStream *self)
{
	TSSLSocketClass *ssl_class;
	TSSLSocketInfo info;
	TCertList cert_list;

	ssl_class = (TSSLSocketClass *)self->fClass;
	SLIM_ASSERT(ssl_class != slim_nil);

	TSSLSocketInfo_Tidy(&info, slim_true);
	info.fFlag = SLIM_SSLSOCKETINFO_SERVER_CERT_LIST;
	(*ssl_class->fGetInfoProc)(ssl_class->fBase.fUserData, self->fTCPDesc, &info);
	if ((info.fFlag & SLIM_SSLSOCKETINFO_SERVER_CERT_LIST) == SLIM_SSLSOCKETINFO_SERVER_CERT_LIST) {
		cert_list = info.fServerCertList;
		info.fServerCertList = slim_nil;
	} else {
		cert_list = slim_nil;
	}
	TSSLSocketInfo_Tidy(&info, slim_false);

	return cert_list;
}


/*------------------------------
    HTTP TCP Stream and Entry
 ------------------------------*/

static void
iTHTTPTCPStream_Tidy(THTTPTCPStream* iself, slim_bool in_new)
{
	SLIM_ENTER(iTHTTPTCPStream_Tidy);

	iself->fRefCount = 0;
	iself->fConnectPort = -1;
	if (!in_new && iself->fURLHost)
		TFixedString_Delete(iself->fURLHost);
	iself->fURLHost = slim_nil;
	iself->fURLPort = -1;
	iself->fKeepAliveBaseTick = -1;
	iself->fKeepAliveTimeout = -1;
	iself->fKeepAliveMax = -1;
	iself->fBufOfs = 0;
	iself->fBufLen = 0;
	iself->fFlag = 0;
	/* SSL */
	iself->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_START;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	iself->fWriterNum = 0;
	iself->fReaderNum = 0;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	iself->fServerVersion = -1;
#ifdef SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL
	iself->fKeepAliveCheckLastResult = SLIM_E_NOTFOUND;
	iself->fKeepAliveCheckLastTick = 0;
	iself->fKeepAliveCheckPeriod = 5000;
#endif /* SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL */
}

static void
THTTPStreamPoolEntry_Tidy(THTTPStreamPoolEntry* iself)
{
	SLIM_ENTER(THTTPStreamPoolEntry_Tidy);

	iself->fPStream = slim_nil;
	iself->fFlag = 0;

	THTTPStreamTimer_Tidy(&iself->fTimer);

#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	iself->fOrderWrite = -1;
	iself->fOrderRead = -1;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
}

#define THTTPStreamPoolEntry_SuspendTimer(iself)		THTTPStreamTimer_Suspend(&(iself)->fTimer)
#define THTTPStreamPoolEntry_ResumeTimer(iself)			THTTPStreamTimer_Resume(&(iself)->fTimer)
#define THTTPStreamPoolEntry_CheckTimer(iself, event)	THTTPStreamTimer_Check(&(iself)->fTimer, event)

static slim_int
THTTPTCPStream_CheckKeepAlive(THTTPTCPStream *iself, THTTPStreamPool *in_pool)
{
	slim_int result;
#ifdef SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL
	slim_int tick, last_result;
#endif /* SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL */

	SLIM_ENTER(THTTPTCPStream_CheckKeepAlive);

	if (iself->fRefCount > 0) {
		/* active */
		return SLIM_E_OK;
	}

	/* DO NOT COMPARE BY "slimGetTickCount() > pStream->fKeepAliveTimeout + BaseTick ", value is wrapped around */
	if ((iself->fKeepAliveTimeout != -1) &&
		(slimGetTickCount() - iself->fKeepAliveBaseTick > iself->fKeepAliveTimeout)) {
		/* keep-alive timeout */
		return SLIM_E_TIMEDOUT;
	}

	SLIM_ASSERT(!THTTPTCPStream_IsClosedByServer(iself));

#ifdef SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL
	tick = slimGetTickCount();
	result = SLIM_E_IOSLEEP;
	last_result = iself->fKeepAliveCheckLastResult;

	switch (last_result) {
	case SLIM_E_NOTFOUND: /* the first time skip keep-alive check */
		iself->fKeepAliveCheckLastTick = tick;
		iself->fKeepAliveCheckLastResult = SLIM_E_IOSLEEP;
		break;
	case SLIM_E_EOF:
	case SLIM_E_GENERIC:
		goto check;
	default:
		if ((tick - iself->fKeepAliveCheckLastTick) < iself->fKeepAliveCheckPeriod) {
			result = last_result;
			iself->fKeepAliveCheckLastResult = SLIM_E_IOSLEEP;
			break;
		}
check:
		result = (*iself->fClass->fCheckKeepAliveProc)(iself->fClass->fUserData, iself->fTCPDesc);
		if (result == SLIM_E_WOULDBLOCK) {
			result = SLIM_E_IOSLEEP;
		}
		iself->fKeepAliveCheckLastTick = tick;
		iself->fKeepAliveCheckLastResult = result;
	}
#else
	result = (*iself->fClass->fCheckKeepAliveProc)(iself->fClass->fUserData, iself->fTCPDesc);
#endif /* SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL */

	if (result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP)
		return result;

	/* not keep-alive if any data (garbage or FIN) is received */
#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
	if (result == SLIM_E_EOF) {
		THTTP_STREAM_POOL_DP(in_pool, ("THTTPTCPStream_CheckKeepAlive(): receive FIN/RST or SSL CloseNotify"));
	} else {
		THTTP_STREAM_POOL_DP(in_pool, ("THTTPTCPStream_CheckKeepAlive(): receive some garbage or TCP error"));
	}
#endif

	THTTPTCPStream_SetClosedByServer(iself, slim_true);

	return result;
}

static slim_bool
THTTPTCPStream_IsKeepAliveTimeout(THTTPTCPStream *iself, THTTPStreamPool *in_pool)
{
	switch (THTTPTCPStream_CheckKeepAlive(iself, in_pool)) {
	case SLIM_E_OK:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		return slim_false;
	default:
		return slim_true;
	}
}

static slim_bool
THTTPTCPStream_CanReuseKeepAlive(THTTPTCPStream *iself, TFixedString in_url_host, slim_int in_url_port,
								 slim_ip_addr *in_connect_addr, slim_int in_connect_port, slim_bool in_ssl)
{
	SLIM_ENTER(THTTPTCPStream_CanReuseKeepAlive);

	if (iself->fRefCount >= 2) {
		return slim_false;
	}
	if (THTTPTCPStream_IsSSL(iself) == in_ssl) {
		if (THTTPTCPStream_IsProxy(iself) && THTTPTCPStream_IsSSL(iself)) {
			return TFixedString_EqualFS(iself->fURLHost, in_url_host) && (iself->fURLPort == in_url_port);
		} else {
			return slim_ip_addr_eq(iself->fConnectAddr, *in_connect_addr) && (iself->fConnectPort == in_connect_port);
		}
	}
	return slim_false;
}


/*---------------------
    HTTP Stream Pool
 ---------------------*/

static void
THTTPStreamPool_SetDefaultTCPSocketClass(THTTPStreamPool *iself)
{
	TTCPSocketClass *socket_class;

	socket_class = &iself->fTCPSocketClass;

	socket_class->fBase.fUserData = (slim_opaque)&iself->fSocketDesc;
	socket_class->fBase.fOpenProc = slim_socket_open;
	socket_class->fBase.fCloseProc = slim_socket_close;
	socket_class->fBase.fConnectProc = slim_socket_connect;
	socket_class->fBase.fIsConnectedProc = slim_socket_is_connected;
	socket_class->fBase.fReadProc = slim_socket_read;
	socket_class->fBase.fWriteProc = slim_socket_write;
	socket_class->fBase.fCheckReadWriteProc = slim_socket_check_read_write;
	socket_class->fBase.fCheckKeepAliveProc = slim_socket_check_keep_alive;
	socket_class->fBase.fShutdownProc = slim_socket_shutdown;
}

static void
THTTPStreamPool_SetDefaultSSLSocketClass(THTTPStreamPool *iself)
{
	TSSLSocketClass *socket_class;

	socket_class = &iself->fSSLSocketClass;

	socket_class->fBase.fUserData = (slim_opaque)&iself->fSocketDesc;
	socket_class->fBase.fOpenProc = slim_socket_open;
	socket_class->fBase.fCloseProc = slim_socket_close;
	socket_class->fBase.fConnectProc = slim_socket_connect;
	socket_class->fBase.fIsConnectedProc = slim_socket_is_connected;
	socket_class->fBase.fReadProc = slim_socket_read;
	socket_class->fBase.fWriteProc = slim_socket_write;
	socket_class->fBase.fCheckReadWriteProc = slim_socket_check_read_write;
	socket_class->fBase.fCheckKeepAliveProc = slim_socket_check_keep_alive;
	socket_class->fBase.fShutdownProc = slim_socket_shutdown;
	socket_class->fUpgradeProc = slim_socket_start_ssl;
	socket_class->fDoHandshakeProc = slim_socket_do_handshake;
	socket_class->fGetInfoProc = slim_socket_get_info;
}

#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
/*
	SLIM_E_OK			can write
	SLIM_E_GENERIC		invalid stream desc or tcp error
	SLIM_E_WOULDBLOCK	can not write because received data
	SLIM_E_STRPIPE		receive FIN or stall pipeline
*/
static slim_int
THTTPStreamPool_CanWriteToPipeline(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;

	SLIM_ENTER(THTTPStreamPool_CheckTCPBuf);
	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return SLIM_E_GENERIC;

	pEntry = &iself->fEntries[in_desc];
	if (THTTPStreamPoolEntry_IsStall(pEntry))
		return SLIM_E_STRPIPE;

	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pStream != slim_nil);
	SLIM_ASSERT(!THTTPTCPStream_IsSSL(pStream));

	while (THTTPTCPStream_CheckReadWrite(pStream, SLIM_STREAM_READ) == SLIM_STREAM_READ) {
		SLIM_ASSERT(pEntry->fOrderRead >= 0);
		if (pEntry->fOrderRead > 0) {
			/* some one is reading the buffer in pipeline, wait for finishing
			   (not to break the TCP buffer after receiving FIN/RST) */
			return SLIM_E_IOSLEEP;
		}

		/* pEntry->fOrderRead == 0, read for checking FIN or skip garbage */
		SLIM_ASSERT(!THTTPTCPStream_IsClosedByServer(pStream));
		result = THTTPTCPStream_Read(pStream, pStream->fBuf, SLIM_HTTP_STREAM_READ_CHUNK);
		if (result > 0) {
			continue;
		}

		switch (result) {
		case 0:
			/* FIN/RST/CloseNotify */
			THTTPTCPStream_SetClosedByServer(pStream, slim_true);
			THTTP_STREAM_POOL_DP(iself, ("	Receive FIN/RST/CloseNotify: desc = %d(%d)", in_desc, pStream->fTCPDesc));
			pStream->fReaderNum--;
			pStream->fWriterNum--;
			THTTPStreamPool_Shutdown(iself, in_desc);
			return SLIM_E_STRPIPE;
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
			return SLIM_E_OK;
		default:
			return SLIM_E_GENERIC;
		}
	}

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */

/* API */

slim_bool
THTTPStreamPool_SSLVersion(THTTPStreamPool *iself, slim_int in_desc, TSSLVersion *out_version)
{
	THTTPTCPStream *pStream;

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return slim_false;
	pStream = iself->fEntries[in_desc].fPStream;
	if (pStream == slim_nil || !THTTPTCPStream_IsSSL(pStream))
		return slim_false;
	return THTTPTCPStream_SSLVersion(pStream, out_version);
}

slim_bool
THTTPStreamPool_SSLCipherSuite(THTTPStreamPool *iself, slim_int in_desc, TSSLCipherSuite *out_cipher_suite)
{
	THTTPTCPStream *pStream;

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return slim_false;
	pStream = iself->fEntries[in_desc].fPStream;
	if (pStream == slim_nil || !THTTPTCPStream_IsSSL(pStream))
		return slim_false;
	return THTTPTCPStream_SSLCipherSuite(pStream, out_cipher_suite);
}

TCertList
THTTPStreamPool_MakeServerCertList(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPTCPStream *pStream;

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return slim_nil;
	pStream = iself->fEntries[in_desc].fPStream;
	if (pStream == slim_nil || !THTTPTCPStream_IsSSL(pStream))
		return slim_nil;
	return THTTPTCPStream_MakeServerCertList(pStream);
}

void
THTTPStreamPool_RegisterTCPInterface(THTTPStreamPool *iself, TTCPSocketClass *in_tcp_class)
{
	SLIM_ASSERT(in_tcp_class);
	slim_memcpy(&iself->fTCPSocketClass, in_tcp_class, sizeof(TTCPSocketClass));
}

void
THTTPStreamPool_RegisterSSLInterface(THTTPStreamPool *iself, TSSLSocketClass *in_ssl_class)
{
	SLIM_ASSERT(in_ssl_class);
	slim_memcpy(&iself->fSSLSocketClass, in_ssl_class, sizeof(TSSLSocketClass));
}

/*
 * This function works only when using SLIM socket.
 */
slim_bool
THTTPStreamPool_IsRelatedToSSL(THTTPStreamPool *iself, slim_int in_desc, TSSL in_ssl)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES) {
		return slim_false;
	}

	pEntry = &iself->fEntries[in_desc];
	if (!THTTPStreamPoolEntry_IsOpen(pEntry)) {
		return slim_false;
	}

	pStream = pEntry->fPStream;
	if (pStream == slim_nil || 
		!THTTPTCPStream_IsOpened(pStream) || 
		!THTTPTCPStream_IsSSL(pStream) ||
		iself->fSocketDesc.fDesc[(slim_int)pStream->fTCPDesc].fSSL != in_ssl) {
		return slim_false;
	}

	return slim_true;
}

/*
 * This function works only when using SLIM socket.
 */
slim_bool
THTTPStreamPool_IsRelatedToTCP(THTTPStreamPool *iself, slim_int in_tcp_desc)
{
	slim_int i;
	THTTPTCPStream *pStream;

	for (i = 0; i < SLIM_HTTP_STREAM_MAX_STREAMS; i++) {
		pStream = &iself->fStreams[i];
		if (!THTTPTCPStream_IsOpened(pStream)) {
			continue;
		}
		if (iself->fSocketDesc.fDesc[(slim_int)pStream->fTCPDesc].fTCPDesc == in_tcp_desc) {
			return slim_true;
		}
	}

	return slim_false;
}

/*
	SLIM_E_OK:		make ssl socket
	SLIM_E_GENERIC:	stream error
	SLIM_E_NOMEM:	memory error
	SLIM_E_STRPIPE
*/
slim_int
THTTPStreamPool_StartSSL(THTTPStreamPool *iself, slim_int in_desc, slim_int in_ssl_flag)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_StartSSL);

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */

	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	/* if this pool entry is assigned to stream */
	SLIM_ASSERT(pStream);
	if (pStream == slim_nil)
		return SLIM_E_GENERIC;

	/* if keep alive mode, skip start ssl */
	if (THTTPTCPStream_IsKeepAlive(pStream)) {
		return SLIM_E_OK;
	}

	if (!THTTPTCPStream_StartSSL(pStream, in_ssl_flag)) {
		THTTPTCPStream_Shutdown(pStream);
#ifndef STB_PATCHES_126
		THTTPTCPStream_Close(pStream);
#endif /* STB_PATCHES_126 */
		iTHTTPTCPStream_Tidy(pStream, slim_false);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

/* len < 0 : not found */
/* len >=0 : found     */
slim_int
HTTPStreamUtil_FindEndOfResponse(slim_char *in_s, slim_int in_len)
{
	slim_char *s, *found;
	slim_split_ss ss[2];

	SLIM_ENTER(HTTPStreamUtil_FindEndOfResponse);
	s = in_s;
	found = slim_nil;
	slim_ss_skipwhite(&in_s, &in_len);
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splafter_str(ss, SLIM_HTTP_STREAM_TEXT_CRLFCRLF))
		found = ss[0].s;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splafter_str(&ss[0], SLIM_HTTP_STREAM_TEXT_CRCR) && (!found || (found > ss[0].s)))
		found = ss[0].s;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splafter_str(&ss[0], SLIM_HTTP_STREAM_TEXT_LFLF) && (!found || (found > ss[0].s)))
		found = ss[0].s;
	if (found)
		return found - s;
	return -1;
}

slim_bool
THTTPStreamPool_Initialize(THTTPStreamPool *iself)
{
	slim_int i;

	SLIM_ENTER(THTTPStreamPool_Initialize);
	/* this buffer must be big enough to contain chunk control line */
#ifdef SLIM_CONFIG_USE_DEBUG
	SLIM_ASSERT(SLIM_HTTP_STREAM_READ_CHUNK >= 256);
#endif

	iself->fFlag = SLIM_HTTP_STRMPOOL_FLAG_NONE;
	iself->fMaxStreams = SLIM_HTTP_STREAM_MAX_STREAMS;
	iself->fMaxRefCount = SLIM_HTTP_STREAM_MAX_REFCOUNT;
	iself->fMaxKeepAliveTimeout = -1;

	for (i = 0; i < SLIM_HTTP_STREAM_MAX_STREAMS; i++) {
		iself->fSocketDesc.fDesc[i].fTCPDesc = -1;
		iself->fSocketDesc.fDesc[i].fSSL = slim_nil;
	}
	THTTPStreamPool_SetDefaultTCPSocketClass(iself);
	THTTPStreamPool_SetDefaultSSLSocketClass(iself);

	for (i = 0; i < SLIM_HTTP_STREAM_MAX_STREAMS; i++) {
		iTHTTPTCPStream_Tidy(&iself->fStreams[i], slim_true);
		iself->fStreams[i].fClass = slim_nil;
	}
	iself->fSocketDesc.fSSLClass = slim_nil;

	for (i = 0; i < SLIM_HTTP_STREAM_MAX_ENTRIES; i++) {
		THTTPStreamPoolEntry_Tidy(&iself->fEntries[i]);
	}

	THTTPStreamPool_SetTimerResumable(iself, slim_true);

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
	iself->fPrintfProc = slim_nil;
	iself->fNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */
	
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Initialize() streams = %d, entries = %d",
								 SLIM_HTTP_STREAM_MAX_STREAMS, SLIM_HTTP_STREAM_MAX_ENTRIES));
	return slim_true;
}

void
THTTPStreamPool_Finalize(THTTPStreamPool *iself)
{
	SLIM_ENTER(THTTPStreamPool_Finalize);
	THTTPStreamPool_CloseAll(iself);
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Finalize()"));
}

slim_int
THTTPStreamPool_Open(THTTPStreamPool *iself)
{
	slim_int i;

	SLIM_ENTER(THTTPStreamPool_Open);
	for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++)
		if (!THTTPStreamPoolEntry_IsOpen(&iself->fEntries[i])) {
			THTTPStreamPoolEntry_SetOpen(&iself->fEntries[i], slim_true);
			THTTP_STREAM_POOL_NTFY_OPEN(iself, i);
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Open()		desc = %d(-1)", i));
			return i;
		}
	/* there are may entries before this, so this entry is not the minimum sleep */
	return SLIM_E_IOSLEEP;
}

void
THTTPStreamPool_Close(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_Close);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	if (pStream == slim_nil) {
		THTTPStreamPoolEntry_Tidy(pEntry);
		return;
	}
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Close()		desc = %d(%d)", in_desc, pStream->fTCPDesc));

	/* if this pool entry is assigned to stream */
	if ((--pStream->fRefCount <= 0) && (!THTTPTCPStream_IsKeepAlive(pStream))) {
		/* this is the last entry, close stream, free stream, free entry immediately */
		/* if stream is keep alive, preserve it for future reuse */
		THTTP_STREAM_POOL_NTFY_CLOSE(iself, in_desc);
		THTTP_STREAM_POOL_NTFY_TCP_CLOSE(iself, pStream);
		THTTP_STREAM_POOL_DP(iself, ("	actually close stream %d", pStream->fTCPDesc));
		if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
			THTTPTCPStream_Shutdown(pStream);
		}
		THTTPTCPStream_Close(pStream);
		iTHTTPTCPStream_Tidy(pStream, slim_false);
	} else {
		if (pStream->fRefCount <= 0) {
			/* set keep-alive base tick */
			pStream->fKeepAliveBaseTick = slimGetTickCountPeer();

			/* clear buffer
				When stream is closed and socket is kept alive,
				remain some data in the buffer if "Content-Length" < "actual" content length.
				In this case, the remain is received as "garbage" if the keep-alive socket is reused.
			*/
			pStream->fBufLen = pStream->fBufOfs = 0;
		}
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
		/*  OrderWrite	 + + + + + 0 - - - - - - - - - -	*/
		/*  OrderRead 	 + + + + + + + + + + 0 - - - - -	*/
		/*			   	 |--(a)--| |---(c)---| |--(b)--|	*/
		if ((pEntry->fOrderWrite > 0) && (pEntry->fOrderRead > 0)) {
			slim_int i;
			/* case a */
			/* this entry hasn't been written nor read, just remove entry from queue */
			/* decrease other following entries' wait order 						 */
			THTTP_STREAM_POOL_DP(iself, ("	pipelining :	 this entry is not written, remove entry from queue. "
										 "OrderWrite = %d, OrderRead = %d", pEntry->fOrderWrite, pEntry->fOrderRead));
			for (i = 0; i < SLIM_HTTP_STREAM_MAX_ENTRIES; i++) {
				if ((iself->fEntries[i].fPStream == pStream)) {
					if (iself->fEntries[i].fOrderWrite > pEntry->fOrderWrite) {
						iself->fEntries[i].fOrderWrite--;
						THTTP_STREAM_POOL_DP(iself, ("	pipelining :		desc = %d(%d)  write order %d -> %d",
													 i, pStream->fTCPDesc,
													 iself->fEntries[i].fOrderWrite+1, iself->fEntries[i].fOrderWrite));
					}
					if (iself->fEntries[i].fOrderRead > pEntry->fOrderRead) {
						iself->fEntries[i].fOrderRead--;
						THTTP_STREAM_POOL_DP(iself, ("	pipelining :		desc = %d(%d)  read order  %d -> %d",
													 i, pStream->fTCPDesc,
													 iself->fEntries[i].fOrderRead+1, iself->fEntries[i].fOrderRead));
					}
				}
			}
			/* decrement TCP reader/writer counter */
			pStream->fWriterNum--;	SLIM_ASSERT(pStream->fWriterNum >= 0);
			pStream->fReaderNum--;	SLIM_ASSERT(pStream->fReaderNum >= 0);

			THTTP_STREAM_POOL_NTFY_CLOSE(iself, in_desc);
		} else if ((pEntry->fOrderWrite < 0) && (pEntry->fOrderRead < 0)) {
			/* case b */
			/* this entry already has been written and read or not been connected yet,	*/
			/*   just remove this entry													*/
			THTTP_STREAM_POOL_NTFY_CLOSE(iself, in_desc);
			THTTP_STREAM_POOL_DP(iself, ("	pipelining :	 this entry is finish writing and reading, "
										 "just remove entry from queue."));
		} else {
			/* case c */
			/* this entry already has been written, and is waiting for reading (OrderRead > 0) 		*/
			/* OR is beeing read (OrderRead == 0) 													*/
			/* this stream can no longer be used for writing/reading data correctly via this entry	*/
			/*   and following ones 																*/
			THTTP_STREAM_POOL_NTFY_CLOSE(iself, in_desc);
			THTTP_STREAM_POOL_NTFY_TCP_CLOSE(iself, pStream);
			THTTPStreamPool_Shutdown(iself, in_desc);

			/* pEntry->fOrderWrite < 0 if finished to write */
			if (pEntry->fOrderWrite >= 0)
				pStream->fWriterNum--;

			/* pEntry->fOrderRead < 0 if finished to read */
			if (pEntry->fOrderRead >= 0)
				pStream->fReaderNum--;

			if (pStream->fRefCount <= 0) {
				/* wait for the last entry */
				if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
					THTTPTCPStream_Shutdown(pStream);
				}
				THTTPTCPStream_Close(pStream);
				iTHTTPTCPStream_Tidy(pStream, slim_false);
			}
			THTTP_STREAM_POOL_DP(iself, ("	pipelining :	 PIPELINE STALL!!! "
										 "actually close stream %d and stall other entry", pStream->fTCPDesc));
		}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	}
	THTTPStreamPoolEntry_Tidy(pEntry);
}

void
THTTPStreamPool_Shutdown(THTTPStreamPool *iself, slim_int in_desc)
{
	/* Shutdown	prohibit writing (still allow reading) */
	/* mark stream as "Shutdown", close stream after finish reading "in_desc" entry.	*/
	SLIM_ENTER(THTTPStreamPool_Shutdown);
	THTTPTCPStream_SetKeepAlive(iself->fEntries[in_desc].fPStream, slim_false);
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	{
		/* mark all stream pool as pipeline stall, and do not use stream for writing 		*/
		slim_int i;
		for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++)
			if ((iself->fEntries[i].fPStream == iself->fEntries[in_desc].fPStream) &&
				(iself->fEntries[i].fOrderRead > 0))
				THTTPStreamPoolEntry_SetStall(&iself->fEntries[i], slim_true);
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
}

void
THTTPStreamPool_SetKeepAlive(THTTPStreamPool *iself, slim_int in_desc, slim_bool in_keep_alive,
							 slim_int in_timeout, slim_int in_max)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_SetKeepAlive);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	if (pStream != slim_nil) {
		THTTPTCPStream_SetKeepAlive(pStream, in_keep_alive);
		if (in_timeout < 0 || ((iself->fMaxKeepAliveTimeout > 0) && (iself->fMaxKeepAliveTimeout < in_timeout)))
			in_timeout = iself->fMaxKeepAliveTimeout;
		/* time limit and max count are set, but base tick is not set */
		/* keep-alive timer is started after closing all HTTP stream entry using this TCP socket */
		pStream->fKeepAliveTimeout = in_timeout;
		pStream->fKeepAliveMax = in_max;
		THTTP_STREAM_POOL_NTFY_SET_KEEP_ALIVE(iself, in_desc);
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_SetKeepAlive()	desc = %d(%d) keep alive = %d, "
									 "timeout =%d, max = %d",
									 in_desc, pStream->fTCPDesc, in_keep_alive, in_timeout, in_max));
		if (!in_keep_alive)
			THTTPStreamPool_Shutdown(iself, in_desc);
	}
}

/*
	SLIM_E_OK:				connected
	SLIM_E_IOSLEEP:			wait for connect (can sleep)
	SLIM_E_WOULDBLOCK:		wait for connect
	SLIM_E_STRPIPE:			pipeline stalled
	SLIM_E_GENERIC:			other error
	SLIM_HTTP_E_TCP_CONNECT	fail to connect
*/
slim_int
THTTPStreamPool_IsConnected(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;

	SLIM_ENTER(THTTPStreamPool_IsConnected);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	/* if this pool entry is assigned to stream */
	SLIM_ASSERT(pStream);
	if (pStream == slim_nil)
		return SLIM_E_GENERIC;

	result = THTTPTCPStream_IsConnected(pStream);
	if (result != SLIM_E_OK) {
		if (result == SLIM_E_GENERIC) {
			return SLIM_HTTP_E_TCP_CONNECT;
		}
		return result;
	}
	
	THTTP_STREAM_POOL_NTFY_TCP_CONNECTED(iself, pStream);
	if (!THTTPTCPStream_IsSSL(pStream)) {
		THTTP_STREAM_POOL_NTFY_CONNECTED(iself, in_desc);
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsConnected()	desc = %d(%d) connected",
									 in_desc, pStream->fTCPDesc));
	}

	THTTPStreamTimer_Kill(&pEntry->fTimer);

	return SLIM_E_OK;
}

/*
	SLIM_E_OK:			succeed to SSL tunneling or receive error status-code
	SLIM_E_WOULDBLOCK:	wait for finishing SSL tunneling
	SLIM_E_IOSLEEP:		wait for finishing SSL tunneling (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_WRITE 	TCP write error for SSL tunneling
*/
slim_int
THTTPStreamPool_ProxyConnect(THTTPStreamPool *iself, slim_int in_desc, TString in_connect_req)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;
	slim_byte *connect_str;

	SLIM_ENTER(THTTPStreamPool_ProxyConnect);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	/* if this pool entry is assigned to stream */
	SLIM_ASSERT(pStream);
	if (pStream == slim_nil)
		return SLIM_E_GENERIC;

	SLIM_ASSERT(THTTPTCPStream_IsSSL(pStream));

	/* if keep alive mode, skip ssl handhshake */
	if (THTTPTCPStream_IsKeepAlive(pStream))
		return SLIM_E_OK;

	switch (pStream->fSSLState) {
		
	case SLIM_HTTP_STREAM_POOL_SSL_ST_START:
		THTTP_STREAM_POOL_NTFY_SSL_START(iself, in_desc);
		THTTP_STREAM_POOL_NTFY_TCP_CONNECTED(iself, pStream);
		/* proxy check */
		if (!THTTPTCPStream_IsProxy(pStream)) {
			pStream->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_HANDSHAKE;
			THTTP_STREAM_POOL_NTFY_SSL_HANDSHAKE(iself, in_desc);
			return SLIM_E_OK;
		}
		
		pStream->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_SEND_PROXY;
		/* reuse receive buffer variables for proxy connection */
		pStream->fBufOfs = 0;
		pStream->fBufLen = TString_Length(in_connect_req);
		THTTP_STREAM_POOL_NTFY_SSL_SEND_PROXY(iself, in_desc);
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_ProxyConnect() SSL: proxy tunneling"));
		/* go through */

	case SLIM_HTTP_STREAM_POOL_SSL_ST_SEND_PROXY:
		connect_str = TString_Lock(in_connect_req);
		result = THTTPTCPStream_Write(pStream, connect_str + pStream->fBufOfs, pStream->fBufLen);
		TString_Unlock(in_connect_req);

		if (result >= 0) {
			pStream->fBufOfs += result;
			pStream->fBufLen -= result;
			THTTPStreamTimer_Set(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_WRITE);
		} else {
			if ((result == SLIM_E_WOULDBLOCK) || (result == SLIM_E_IOSLEEP))
				return result;
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_ProxyConnect(): SSL Tunneling: returns error %d", result));
			return result;
		}
		if (pStream->fBufLen == 0) {
			pStream->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_RECV_PROXY;
			pStream->fBufOfs = 0;
			pStream->fBufLen = 0;
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_ProxyConnect(): Set Timer"));
			THTTP_STREAM_POOL_NTFY_SSL_RECV_PROXY(iself, in_desc);
			return SLIM_E_OK;
		}
		SLIM_ASSERT(pStream->fBufLen > 0);
		return SLIM_E_WOULDBLOCK;
		
	default:
		break;
	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

/*
	SLIM_E_OK:			succeed to SSL tunneling or receive error status-code
	SLIM_E_WOULDBLOCK:	wait for finishing SSL tunneling
	SLIM_E_IOSLEEP:		wait for finishing SSL tunneling (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ	TCP read error for SSL tunneling
	SLIM_HTTP_E_SSL_CONNECT error for SSL tunneling
*/
slim_int
THTTPStreamPool_IsProxyConnected(THTTPStreamPool *iself, slim_int in_desc, slim_byte **out_buf, slim_int *out_len)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;

	SLIM_ENTER(THTTPStreamPool_IsProxyConnected);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	/* if this pool entry is assigned to stream */
	SLIM_ASSERT(pStream);
	if (pStream == slim_nil)
		return SLIM_E_GENERIC;

	SLIM_ASSERT(THTTPTCPStream_IsSSL(pStream));

	*out_len = -1;
	*out_buf = slim_nil;

	/* if keep alive mode, skip ssl handhshake */
	if (THTTPTCPStream_IsKeepAlive(pStream))
		return SLIM_E_OK;

	if (pStream->fSSLState != SLIM_HTTP_STREAM_POOL_SSL_ST_RECV_PROXY) {
		SLIM_ASSERT(slim_false);
		return SLIM_HTTP_E_SSL_CONNECT;
	}

	SLIM_ASSERT(!THTTPTCPStream_IsClosedByServer(pStream));

	if (pStream->fBufLen >= SLIM_HTTP_STREAM_READ_CHUNK) {
		/* over-flow */
		return SLIM_HTTP_E_SSL_CONNECT;
	}

	result = THTTPTCPStream_Read(pStream, pStream->fBuf + pStream->fBufLen,
									SLIM_HTTP_STREAM_READ_CHUNK - pStream->fBufLen);

	if (result == 0) {
		/* FIN */
		THTTPTCPStream_SetClosedByServer(pStream, slim_true);
		return SLIM_HTTP_E_TCP_READ;
	}

	if (result > 0) {
		/* set timer */
		THTTPStreamTimer_Set(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_READ);
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsProxyConnected(): Set Timer"));
	}

	if ((result == SLIM_E_WOULDBLOCK) || (result == SLIM_E_IOSLEEP)) {
		/* no data available, wait */
		return result;
	} else if (result > 0) {
		/* read some byte, return data available in buffer */
		slim_split_ss ss[3];

		*out_len = result;
		pStream->fBufLen += result;
		/* find end of response */
		SLIM_LOG_FUNCENTER(HTTPStreamUtil, FindEndOfResponse, 0, ("len=%d", pStream->fBufLen));
		*out_len = HTTPStreamUtil_FindEndOfResponse(pStream->fBuf, pStream->fBufLen);
		SLIM_LOG_FUNCEXIT(("ret=%d", *out_len));
		if (*out_len >= 0) {
			SLIM_SPLIT_SS_SET(ss[0], pStream->fBuf, pStream->fBufLen);
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsProxyConnected() SSL: header %-.20s",
										 pStream->fBuf));
			/* mark as tunneling connection is established */
			*out_buf = pStream->fBuf;
			if (slim_splafter_eol(ss)) {
				/* find CRLF + CRLF */
				if (slim_splboth_char(&ss[1], SLIM_C(' '))) {
					slim_ss_skipwhite(&ss[1].s, &ss[1].len);
					if ((slim_memcmp(ss[1].s, SLIM_T("200"), 3) == 0) && slim_splafter_eol(ss)) {
						/* connected */
						pStream->fBufOfs = 0;
						pStream->fBufLen = 0;
						pStream->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_HANDSHAKE;
						THTTPStreamTimer_Kill(&pEntry->fTimer);
						THTTP_STREAM_POOL_NTFY_SSL_HANDSHAKE(iself, in_desc);
					} else if ((slim_memcmp(ss[1].s, SLIM_T("407"), 3) == 0) && slim_splafter_eol(ss)) {
						/* need proxy authentication, skip handhsake and receive response */
						/* keep pStream->fBufOfs, and fBufLen to read receive in THTTPStreamPool_Read() */
						THTTPTCPStream_SetSSLProxyAuthFail(pStream, slim_true);
					} else {
						/* use error response as content */
						pStream->fBufOfs = 0;
						pStream->fBufLen = 0;
						THTTPTCPStream_SetSSLConFailContent(pStream, slim_true);
						return SLIM_HTTP_E_SSL_CONNECT;
					}
					return SLIM_E_OK;
				}

				/* not found eol or format error */
				return SLIM_HTTP_E_SSL_CONNECT;
			}
		} else {
			/* wait for CRLF + CRLF */
			return SLIM_E_WOULDBLOCK;
		}
	}
	THTTP_STREAM_POOL_DP(iself, ("	SSL Tunneling: TCPReadPeer() returns error %d", result));
	return SLIM_HTTP_E_TCP_READ;
}

/*
	SLIM_E_OK:			handshake finished
	SLIM_E_WOULDBLOCK:	wait for finishing handshake
	SLIM_E_IOSLEEP:		wait for finishing handshake (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ	TCP read error for SSL handshake
	SLIM_HTTP_E_TCP_WRITE 	TCP write error for SSL handshake
	SLIM_HTTP_E_SSL_HANDSHAKE 	SSL handshake error
*/
slim_int
THTTPStreamPool_IsHandshakeFinished(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;

	SLIM_ENTER(THTTPStreamPool_IsHandshakeFinished);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	/* if this pool entry is assigned to stream */
	SLIM_ASSERT(pStream);
	if (pStream == slim_nil)
		return SLIM_E_GENERIC;

	SLIM_ASSERT(THTTPTCPStream_IsSSL(pStream));
	
	/* SSL, continue to handshake */
	/* if keep alive mode, skip ssl handhshake */
	if (THTTPTCPStream_IsKeepAlive(pStream))
		return SLIM_E_OK;

	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsHandshakeFinished()"));

	if ((result = THTTPTCPStream_DoHandshake(pStream)) < 0) {
		if ((result == SLIM_E_WOULDBLOCK) || (result == SLIM_E_IOSLEEP))
			return result;

		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsHandshakeFinished() desc = %d(%d) error = %d", 
									 in_desc, pStream->fTCPDesc, result));
		return result;
	}
	pStream->fSSLState = SLIM_HTTP_STREAM_POOL_SSL_ST_DONE;
	THTTP_STREAM_POOL_NTFY_SSL_DONE(iself, in_desc);
	THTTP_STREAM_POOL_NTFY_CONNECTED(iself, in_desc);
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_IsHandshakeFinished()	desc = %d(%d) connected",
								 in_desc, pStream->fTCPDesc));
	return SLIM_E_OK;
}

/*
	SLIM_E_OK:				stream is allocated, go on next state immediately 
	SLIM_E_IOSLEEP:			stream is allocated, go on next state and sleep
	SLIM_E_WOULDBLOCK:		stream is not allocated, continue to call this function
	SLIM_E_NOMEM:			memory error
	SLIM_E_GENERIC:			stream allocation error
	SLIM_HTTP_E_TCP_OPEN	TCP open error
	SLIM_HTTP_E_TCP_CONNECT TCP connect error
*/
slim_int
THTTPStreamPool_Connect(THTTPStreamPool *iself, slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port,
						slim_bool in_pipeline, slim_bool in_ssl, slim_bool in_proxy,
						TFixedString in_url_host, slim_int in_url_port)
{
	enum {
		ALLOC_UNKNOWN = 0,
		ALLOC_KEEPALIVE_PIPELINE,
		ALLOC_KEEPALIVE_NONPIPELINE,
		ALLOC_NEW
	};
	slim_int i, free_desc, alloc_desc, alloc_type, result;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	slim_int pipeline_len;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_Connect);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
	pEntry = &iself->fEntries[in_desc];
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream == slim_nil);
	alloc_type = ALLOC_UNKNOWN;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	pipeline_len = SLIM_HTTP_STREAM_MAX_ENTRIES;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	free_desc = alloc_desc = iself->fMaxStreams;
	result = SLIM_E_OK;

	/* 0. clean up timeout or countout keep alive stream */
	for (i=0; i<iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];

		/* skip non keep-alive stream */
		if (!THTTPTCPStream_IsKeepAlive(pStream))
			continue;

		if (THTTPTCPStream_IsKeepAliveTimeout(pStream, iself)) {
			/* if timeout and nobody use this stream, make this free, it will reuse in step 1 */
			THTTP_STREAM_POOL_NTFY_TCP_CLOSE(iself, pStream);
			if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
				THTTPTCPStream_Shutdown(pStream);
			}
			THTTPTCPStream_Close(pStream);
			iTHTTPTCPStream_Tidy(pStream, slim_false);
		}

		/* find free keepalive stream */
		if (THTTPTCPStream_CanReuseKeepAlive(pStream, in_url_host, in_url_port, in_addr, in_port, in_ssl) &&
			(pStream->fRefCount <= 0)) {
			alloc_desc = i;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
			if (in_pipeline) {
				alloc_type = ALLOC_KEEPALIVE_PIPELINE;		/* use free KeepAlive stream as pipline mode */
				THTTPTCPStream_SetPipeline(pStream, slim_true);
			} else {
				alloc_type = ALLOC_KEEPALIVE_NONPIPELINE;		/* use free KeepAlive stream as non pipline mode */
				THTTPTCPStream_SetPipeline(pStream, slim_false);
			}
#else
			alloc_type = ALLOC_KEEPALIVE_NONPIPELINE;		/* use free KeepAlive stream as non pipline mode */
#endif			
			goto find_stream;
		}
	}

	/* 1. find free stream */
	for (i=0; i<iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];
		if ((pStream->fRefCount <= 0) && (!THTTPTCPStream_IsOpened(pStream))) {
			free_desc = i;
			alloc_type = ALLOC_NEW;
			pStream->fServerVersion = -1;
			goto find_stream;
		}
	}

	/* 2. check active keep alive stream (same host and port) */
	for (i=0; i<iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];

		/* skip non keep-alive stream */
		if (!THTTPTCPStream_IsKeepAlive(pStream))
			continue;

		/* same host, port and SSL	refcount	usage						*/
		/*		yes						0		reuse stream in own mode	*/
		/*		yes						1+		reuse stream, if same mode	*/
		if (THTTPTCPStream_CanReuseKeepAlive(pStream, in_url_host, in_url_port, in_addr, in_port, in_ssl) &&
			((pStream->fKeepAliveMax == -1) /* no limit */ ||
			 (pStream->fRefCount < pStream->fKeepAliveMax-1))) {
			/* same host and port, and nor timed out, nor max is not 0 */

			if (pStream->fRefCount <= 0) {
				/* KeepAlive stream is not used, reuse stream in own mode */
				alloc_desc = i;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
				if (in_pipeline) {
					alloc_type = ALLOC_KEEPALIVE_PIPELINE;		/* use free KeepAlive stream as pipline mode */
					THTTPTCPStream_SetPipeline(pStream, slim_true);
				} else {
					alloc_type = ALLOC_KEEPALIVE_NONPIPELINE;		/* use free KeepAlive stream as non pipline mode */
					THTTPTCPStream_SetPipeline(pStream, slim_false);
				}
#else
				alloc_type = ALLOC_KEEPALIVE_NONPIPELINE;		/* use free KeepAlive stream as non pipline mode */
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
				goto find_stream;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
			} else if (THTTPTCPStream_IsPipeline(pStream) && in_pipeline &&
				pStream->fRefCount < iself->fMaxRefCount) {
				/* pipelining is applied to keep alive pipeline mode stream, reuse if same mode */
				/* share this conneection and enqueue as last item */
				alloc_type = ALLOC_KEEPALIVE_PIPELINE;
				/* find shorter pipeline */
				if (pipeline_len > pStream->fRefCount) {
					pipeline_len = pStream->fRefCount;
					alloc_desc = i;
				}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
			}
		}
	}
	if (alloc_desc != iself->fMaxStreams)
		goto find_stream;

	/* 3. no free_desc  no alloc_desc, check unused active keep alive stream (different host and port)*/
	SLIM_ASSERT(alloc_desc == iself->fMaxStreams);
	SLIM_ASSERT(free_desc == iself->fMaxStreams);
	for (i=0; i<iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];

		/* skip non keep-alive stream */
		if (!THTTPTCPStream_IsKeepAlive(pStream))
			continue;

		/* same host, port and SSL	refcount	usage						*/
		/*		no						0		close stream, use it		*/
		/*		no						1+		someone use stream, skip	*/
		if (!THTTPTCPStream_CanReuseKeepAlive(pStream, in_url_host, in_url_port, in_addr, in_port, in_ssl)) {
			/* KeepAlive steam is still alive and stream is not used by anyone 	*/
			/* (wait for following request), close and tidy it, make it free 	*/
			if (pStream->fRefCount <= 0) {
				THTTP_STREAM_POOL_NTFY_TCP_CLOSE(iself, pStream);
				if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
					THTTPTCPStream_Shutdown(pStream);
				}
				THTTPTCPStream_Close(pStream);
				iTHTTPTCPStream_Tidy(pStream, slim_false);
				free_desc = i;
				alloc_type = ALLOC_NEW;
				break;
			}
		}
	}

	/* strategy:
	   First, check if thers is free stream, use it as specified mode.
	   Second, check if thers is available free KeepAlive stream, use it as specified mode.
	   Third, chech if there is pipelined stream, use shorter one.

	   if you want to change strategy, change if-else's order below
	*/
 find_stream:
	if (alloc_type == ALLOC_NEW) {

		/* find free steam as specified mode */
		SLIM_ASSERT(free_desc != iself->fMaxStreams);
		pStream = &iself->fStreams[free_desc];
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Connect()	desc = %d(%d) use free steam",
									 in_desc, pStream->fTCPDesc));
		SLIM_ASSERT(!THTTPTCPStream_IsOpened(pStream));
		if (in_ssl)
			pStream->fClass = (TSocketClass *)&iself->fSSLSocketClass;
		else
			pStream->fClass = (TSocketClass *)&iself->fTCPSocketClass;
		if ((THTTPTCPStream_Open(pStream, in_addr->fType)) != SLIM_E_OK) {
			THTTP_STREAM_POOL_DP(iself, ("	TCPOpenPeer() returns error %d", pStream->fTCPDesc));
			return SLIM_HTTP_E_TCP_OPEN;
		}
		THTTPTCPStream_SetOpened(pStream, slim_true);
		THTTPTCPStream_SetSSL(pStream, in_ssl);
		THTTP_STREAM_POOL_NTFY_TCP_OPEN(iself, pStream);
		THTTP_STREAM_POOL_DP(iself, ("	actually open and connect stream %d", pStream->fTCPDesc));
		pStream->fConnectAddr = *in_addr;
		pStream->fConnectPort = in_port;
		pStream->fRefCount = 1;
		pEntry->fPStream = pStream;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
		pEntry->fOrderWrite = 0;
		pEntry->fOrderRead = 0;
		pStream->fWriterNum = 1;
		pStream->fReaderNum = 1;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		/* return TCPConnectPeer error (it also returns SLIM_E_WOULDBLOCK when need retry) */
		result = THTTPTCPStream_Connect(pStream, &pStream->fConnectAddr, pStream->fConnectPort);
		if (result < 0) {
			if (result == SLIM_E_WOULDBLOCK) {
				/* in this case E_WOULDBLOCK means stream is allocated, go on next state immediately */
				result = SLIM_E_OK;
			} else if (result == SLIM_E_IOSLEEP) {
				/* in this case E_IOSLEEP means stream is allocated, go on next state and sleep */
				/* so return SLIM_E_IOSLEEP */
			}  else {
				THTTP_STREAM_POOL_DP(iself, ("	TCPConnectPeer() returns error %d", result));
#ifndef STB_PATCHES_126 
				THTTPTCPStream_Close(pStream);
#endif /* STB_PATCHES_126 */
				iTHTTPTCPStream_Tidy(pStream, slim_false);
				return SLIM_HTTP_E_TCP_CONNECT;
			}
		}
		THTTP_STREAM_POOL_NTFY_TCP_CONNECT(iself, pStream);

		if (!THTTPStreamTimer_HasStarted(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_CONNECT)) {
			/* set timer */
			THTTPStreamTimer_Set(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_CONNECT);
		}

		/* set data to new stream */
		THTTPTCPStream_SetProxy(pStream, in_proxy);
		SLIM_ASSERT(!pStream->fURLHost);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_url_host != slim_nil);
#endif
		pStream->fURLHost = FixedString_NewFS(in_url_host);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!pStream->fURLHost) {
			/* fail to allocate URL */
			THTTPTCPStream_Shutdown(pStream);
			THTTPTCPStream_Close(pStream);
			iTHTTPTCPStream_Tidy(pStream, slim_false);
			return SLIM_E_NOMEM;
		}
#endif
		pStream->fURLPort = in_url_port;
	} else if (alloc_type == ALLOC_KEEPALIVE_NONPIPELINE) {

		/* use KeepAlive stream as non pipeline mode */
		SLIM_ASSERT(alloc_desc != iself->fMaxStreams);
		pStream = &iself->fStreams[alloc_desc];
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Connect()	desc = %d(%d) use KeepAlive stream as "
									 "non pipleine mode", in_desc, pStream->fTCPDesc));
		pStream->fRefCount = 1;
		pEntry->fPStream = pStream;

#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
		THTTPTCPStream_SetPipeline(pStream, slim_false);
		THTTPStreamPoolEntry_SetPipeCheck(pEntry, slim_false);
		pEntry->fOrderWrite = 0;
		pEntry->fOrderRead = 0;
		pStream->fWriterNum = 1;
		pStream->fReaderNum = 1;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE

	} else if (alloc_type == ALLOC_KEEPALIVE_PIPELINE) {

		/* use KeepAlive stream as pipeline mode */
		SLIM_ASSERT(alloc_desc != iself->fMaxStreams);
		pStream = &iself->fStreams[alloc_desc];
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Connect()	desc = %d(%d) use KeepAlive stream as "
									 "pipleine mode", in_desc, pStream->fTCPDesc));
		if (pStream->fRefCount > 0)
			result = SLIM_E_IOSLEEP; /* if more than 1 stream share the pipeline, later request should sleep */
		pStream->fRefCount++;
		pEntry->fPStream = pStream;
		THTTPTCPStream_SetPipeline(pStream, slim_true);
		THTTPStreamPoolEntry_SetPipeCheck(pEntry, slim_true);
		pEntry->fOrderWrite = pStream->fWriterNum++;
		pEntry->fOrderRead = pStream->fReaderNum++;

#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	} else {
		/* no stream is available, wait */
		return SLIM_E_WOULDBLOCK;
	}
	THTTP_STREAM_POOL_NTFY_CONNECT(iself, in_desc);
	THTTP_STREAM_POOL_DP(iself, ("	IP addr = %d.%d.%d.%d, port = %d, pipeline = %d, proxy = %d, SSL = %d",
								 DUMP_IPADDR(in_addr->fAddr), in_port, in_pipeline, in_proxy, in_ssl));
	return result;
}

/*
  	>= 0:				number of written bytes
	SLIM_E_WOULDBLOCK:	no data is written, continue to write
	SLIM_E_IOSLEEP:		no data is written, continue to write (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_WRITE TCP write error
	SLIM_HTTP_E_SSL_WRITE SSL write error
*/
slim_int
THTTPStreamPool_Write(THTTPStreamPool *iself, slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;
	slim_int result;

	SLIM_ENTER(THTTPStreamPool_Write);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
	/* if this pool entry is able to write */
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (pEntry->fOrderWrite == 0) {
		if (THTTPStreamPoolEntry_IsPipeCheck(pEntry) && THTTPTCPStream_IsPipeline(pStream)) {
			result = THTTPStreamPool_CanWriteToPipeline(iself, in_desc);
			if (result != SLIM_E_OK)
				return result;
		}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		if ((!THTTPTCPStream_IsKeepAlive(pStream)) || !THTTPTCPStream_IsKeepAliveTimeout(pStream, iself)) {
			/* this heuristic logic (according to KeepAliveTimeout value) is used, when OS can't get socket status  */
			/* this logic is less efficient, because Write breaks readable data in socket whose state is CLOSE_WAIT */
			/* if possible, check TCP_SOCKET_STATE == ESTABLISHED */
			result = THTTPTCPStream_Write(pStream, in_buf, in_len);

			/*
				For asynchronous TCP.
				Pipeline check is not examined after TCP_Write function is once called,
				in order to avoid invalid TCP_Read call for checking pipeline.
			*/
			THTTPStreamPoolEntry_SetPipeCheck(pEntry, slim_false);

			if (result >= 0) {
				THTTP_STREAM_POOL_NTFY_WRITE(iself, in_desc);
				THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Write()		desc = %d(%d) write = %d / %d, "
											 "cont = %-.50s", in_desc, pStream->fTCPDesc, result, in_len, in_buf));
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
				if (pEntry->fOrderRead == 0) {
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
					THTTPStreamTimer_Set(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_WRITE);
					THTTP_STREAM_POOL_DP(iself, ("	Set Timer"));
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
				}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
				return result;
			}
			if ((result == SLIM_E_WOULDBLOCK) || (result == SLIM_E_IOSLEEP))
				return result;
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Write()		desc = %d(%d) error = %d",
										 in_desc, pStream->fTCPDesc, result));
			return result;
		}
		return SLIM_E_STRPIPE;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	} else {
		/* prior entries return E_WOULDBLOCK or E_IOSLEEP,
		   if E_WOULDBLOCK, minimum time out is used, so this return value is not used.
		   if E_IOSLEEP, TCP/IP will wake up the application, so this return value is not problem */
		return SLIM_E_IOSLEEP; 
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
}


slim_int
THTTPStreamPool_FinishWrite(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_FinishWrite);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_FinishWrite()	desc = %d(%d)", in_desc, pStream->fTCPDesc));
	/* make next Stream is able to write */
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
	{
		slim_int i;
		SLIM_ASSERT(pEntry->fOrderWrite == 0);
		pStream->fWriterNum--;
		for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++) {
			if (iself->fEntries[i].fPStream == pStream) {
				iself->fEntries[i].fOrderWrite--;
				THTTP_STREAM_POOL_DP(iself, ("	pipelining :		desc = %d(%d) write order %d -> %d",
											 i, pStream->fTCPDesc,
											 iself->fEntries[i].fOrderWrite+1, iself->fEntries[i].fOrderWrite));
			}
		}
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */

	THTTP_STREAM_POOL_NTFY_FINISH_WRITE(iself, in_desc);
	return SLIM_E_OK;
}

/*
  	>= 0:				number of read bytes
	SLIM_E_WOULDBLOCK:	no data is available, continue to readTHTTPStreamPool_Read
	SLIM_E_IOSLEEP:		no data is available, continue to readTHTTPStreamPool_Read (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_WRITE TCP read error
	SLIM_HTTP_E_SSL_WRITE SSL read error
*/
slim_int
THTTPStreamPool_Read(THTTPStreamPool *iself, slim_int in_desc, slim_byte **out_buf, slim_int in_len, slim_int in_flag)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_Read);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (THTTPStreamPoolEntry_IsStall(&iself->fEntries[in_desc]))
		return SLIM_E_STRPIPE;
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
	SLIM_ASSERT(0 <= in_len);
	/* if this pool entry is able to read */
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	if (pEntry->fOrderRead == 0) {
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		if (in_len <= 0)
			return 0;
		if (in_flag & SLIM_HTTP_STREAM_POOL_READ_DIRECT) {
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_ReadDirect() desc = %d", in_desc));
		} else {
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_Read() desc = %d", in_desc));
		}
		if ((pStream->fBufLen > 0) && !(in_flag & SLIM_HTTP_STREAM_POOL_READ_FORCE)) {
			/* some data available in buffer */
			slim_int size = SLIM_MIN(pStream->fBufLen, in_len);
			THTTP_STREAM_POOL_NTFY_READ(iself, in_desc);
			THTTP_STREAM_POOL_DP(iself, ("	buffer	desc = %d(%d) read = %d / %d, cont = %-.50s",
										 in_desc, pStream->fTCPDesc,
										 size, pStream->fBufLen, pStream->fBuf + pStream->fBufOfs));
			if (in_flag & SLIM_HTTP_STREAM_POOL_READ_DIRECT) {
				slim_memcpy (*out_buf, pStream->fBuf + pStream->fBufOfs, size);
				THTTPStreamPool_SkipReadBuf(iself, in_desc, size);
			} else {
				/* just return out_buf */
				*out_buf = pStream->fBuf + pStream->fBufOfs;
			}
			return size;
		} else {
			/* need to read more, (no dataread bytes as many as possible */
			slim_int result, len;
			slim_byte *buf;
			THTTP_STREAM_POOL_DP(iself, ("	need to read more"));
			if (in_flag & SLIM_HTTP_STREAM_POOL_READ_DIRECT) {
				SLIM_ASSERT(pStream->fBufOfs == 0);
				SLIM_ASSERT(pStream->fBufLen == 0);
				len = in_len;
				buf = *out_buf;
			} else {
				len = SLIM_HTTP_STREAM_READ_CHUNK - (pStream->fBufOfs + pStream->fBufLen);
				if (len <= 0) {
					/* there is no space, memmove */
					if (pStream->fBufOfs > 0) {
						slim_memmove(pStream->fBuf, pStream->fBuf + pStream->fBufOfs, pStream->fBufLen);
						pStream->fBufOfs = 0;
					}
					len = SLIM_HTTP_STREAM_READ_CHUNK - pStream->fBufLen;
				}
				*out_buf = pStream->fBuf + pStream->fBufOfs;
				buf = pStream->fBuf + pStream->fBufOfs + pStream->fBufLen;
			}

			if (len > 0 && !THTTPTCPStream_IsClosedByServer(pStream)) {
				/* actually read */
				result = THTTPTCPStream_Read(pStream, buf, len);

				if (result == 0)
					THTTPTCPStream_SetClosedByServer(pStream, slim_true);

				if (result >= 0) {
					/* set timer */
					THTTPStreamTimer_Set(&pEntry->fTimer, SLIM_HTTP_STREAM_TMEV_READ);
					THTTP_STREAM_POOL_DP(iself, ("	Set Timer"));
				}
			} else {
				/* no space */
				/* avoid TCPRead() with in_len == 0 */
				result = 0;
			}

			THTTP_STREAM_POOL_DP(iself, ("	read len = %d, buf = %-.10s, result = %d", len, buf, result));
			if ((result == SLIM_E_WOULDBLOCK) || (result == SLIM_E_IOSLEEP)) {
				/* no data available, wait */
				return result;
			} else if (result >= 0) {
				/* read some byte, return data available in buffer */
				THTTP_STREAM_POOL_NTFY_READ(iself, in_desc);
				THTTP_STREAM_POOL_DP(iself, ("	stream	desc = %d(%d) read = %d / %d, cont = %-.50s",
											 in_desc, pStream->fTCPDesc, SLIM_MIN(result, in_len), result, *out_buf));
				if (in_flag & SLIM_HTTP_STREAM_POOL_READ_DIRECT) {
					SLIM_ASSERT(in_len != 0);
					return result;
				} else {
					pStream->fBufLen += result;
					result = pStream->fBufLen;
					return SLIM_MIN(result, in_len);
				}
			} else {
				THTTP_STREAM_POOL_DP(iself, ("	returns error %d", result));
				return result;
			}
		}
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	} else {
		/* prior entries return E_WOULDBLOCK or E_IOSLEEP,
		   if E_WOULDBLOCK, minimum time out is used, so this return value is not used.
		   if E_IOSLEEP, TCP/IP will wake up the application, so this return value is not problem */
		return SLIM_E_IOSLEEP; 
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
}

void
THTTPStreamPool_SkipReadBuf(THTTPStreamPool *iself, slim_int in_desc, slim_int in_len)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_Read);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
	SLIM_ASSERT(0 <= in_len);
	SLIM_ASSERT(in_len <= pStream->fBufLen);
	/* if this pool entry is able to read */
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	SLIM_ASSERT(pEntry->fOrderRead == 0);
	if (pEntry->fOrderRead == 0) {
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		pStream->fBufOfs += in_len;
		pStream->fBufLen -= in_len;
		THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_SkipReadBuf()	desc = %d(%d) skip = %d, remain = %d",
									 in_desc, pStream->fTCPDesc, in_len, pStream->fBufLen));
		if (pStream->fBufLen == 0) {
			/* there is no useful data in buffer, rewind buffer offset to head */
			pStream->fBufOfs = 0;
		} else {
			/* use SLIM_HTTP_STREAM_MIN_CHUNK_CONTROLS to reduce frequent memmove for improving performance */
			if (SLIM_HTTP_STREAM_READ_CHUNK - SLIM_HTTP_STREAM_MIN_CHUNK_CONTROLS <	pStream->fBufOfs) {
				slim_memmove(pStream->fBuf, pStream->fBuf + pStream->fBufOfs, pStream->fBufLen);
				pStream->fBufOfs = 0;
				THTTP_STREAM_POOL_DP(iself, ("memmove len = %d", pStream->fBufLen));
			}
		}
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
}

slim_int
THTTPStreamPool_PeekReadBuf(THTTPStreamPool *iself, slim_int in_desc, slim_byte **out_buf, slim_int *out_len, 
							slim_bool *out_eof)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_Read);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	SLIM_ASSERT(pEntry->fOrderRead == 0);
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
	if (pStream != slim_nil) {
		if (out_buf)
			*out_buf = pStream->fBuf + pStream->fBufOfs;
		if (out_len)
			*out_len = pStream->fBufLen;
		if (out_eof)
			*out_eof = THTTPTCPStream_IsClosedByServer(pStream);
		return SLIM_E_OK;
	} else {
		return SLIM_E_GENERIC;
	}
}

void
THTTPStreamPool_FinishRead(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_FinishRead);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	SLIM_ASSERT(THTTPStreamPoolEntry_IsOpen(pEntry));
	SLIM_ASSERT(pEntry->fPStream != slim_nil);
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_FinishRead()	desc = %d(%d)", in_desc, pStream->fTCPDesc));
	/* make next Stream is able to read */
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
	{
		slim_int i;
		SLIM_ASSERT(pEntry->fOrderRead == 0);
		pStream->fReaderNum--;
		for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++) {
			if (iself->fEntries[i].fPStream == pStream) {
				iself->fEntries[i].fOrderRead--;
				THTTP_STREAM_POOL_DP(iself, ("	pipelining :		desc = %d(%d) read  order %d -> %d",
											 i, pStream->fTCPDesc,
											 iself->fEntries[i].fOrderRead+1, iself->fEntries[i].fOrderRead));

				if (iself->fEntries[i].fOrderRead == 0) {
					THTTP_STREAM_POOL_DP(iself, ("	Set Timer"));
					THTTPStreamTimer_Set(&iself->fEntries[i].fTimer, SLIM_HTTP_STREAM_TMEV_WRITE);
				}
			}
		}
	}
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */

	/* Reset timer. Use keep-alive timer. */
	THTTPStreamTimer_Kill(&pEntry->fTimer);

	THTTP_STREAM_POOL_NTFY_FINISH_READ(iself, in_desc);
}

slim_bool
THTTPStreamPool_CheckFlag(THTTPStreamPool *iself, slim_int in_desc, slim_int in_flag)
{
	/* valid value is returned, after SSL handshake is finished */
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_CheckFlag);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return slim_false;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	return SLIM_FLAG_CK(pStream,in_flag);
}

void
THTTPStreamPool_CloseAll(THTTPStreamPool *iself)
{
	slim_int i;
	
	SLIM_ENTER(THTTPStreamPool_CloseAll);
	for (i=0; i<iself->fMaxStreams; i++) {
		if (THTTPTCPStream_IsOpened(&iself->fStreams[i])) {
			THTTPTCPStream_Close(&iself->fStreams[i]);
		}
		iTHTTPTCPStream_Tidy(&iself->fStreams[i], slim_false);
	}
	for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++)
		THTTPStreamPoolEntry_Tidy(&iself->fEntries[i]);
	
	THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_CloseAll()"));
}

void
THTTPStreamPool_CloseAllKeepAlive(THTTPStreamPool *iself)
{
	slim_int i;
	THTTPTCPStream* pStream;

	SLIM_ENTER(THTTPStreamPool_CloseAll);
	for (i=0; i<iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];
		if (THTTPTCPStream_IsKeepAlive(pStream) && pStream->fRefCount <= 0) {
			if (THTTPTCPStream_IsOpened(pStream)) {
				if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
					THTTPTCPStream_Shutdown(pStream);
				}
				THTTPTCPStream_Close(&iself->fStreams[i]);
			}
			iTHTTPTCPStream_Tidy(&iself->fStreams[i], slim_false);
		}
	}
}

slim_int
THTTPStreamPool_KeepAliveTimeout(THTTPStreamPool *iself)
{
	slim_int i, sleep, timeout;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_KeepAliveTimeout);

	sleep = SLIM_INT_MAX;

	for (i = 0; i < iself->fMaxStreams; i++) {
		pStream = &iself->fStreams[i];
		/* skip non keep-alive stream */
		if (!THTTPTCPStream_IsKeepAlive(pStream))
			continue;

		switch (THTTPTCPStream_CheckKeepAlive(pStream, iself)) {
		case SLIM_E_OK:
			/* active socket */
			break;
		case SLIM_E_IOSLEEP:
			/* keep-alive: sleepable */
			if (pStream->fKeepAliveTimeout != -1) {
				timeout = pStream->fKeepAliveTimeout - (slimGetTickCount() - pStream->fKeepAliveBaseTick);
				sleep = SLIM_MAX(0, SLIM_MIN(sleep, timeout));
			}
			break;
		case SLIM_E_WOULDBLOCK:
			/* keep-alive: polling */
			sleep = 0;
			break;
		default:
			/* make this free if nobody use this stream */
			SLIM_ASSERT(pStream->fRefCount <= 0);
			THTTP_STREAM_POOL_NTFY_TCP_CLOSE(iself, pStream);
			THTTP_STREAM_POOL_DP(iself, ("THTTPStreamPool_KeepAliveTimeout() close keep-alive socket"));
			if (!THTTPTCPStream_IsSSL(pStream) || !THTTPStreamPool_IsOmitCloseNotify(iself)) {
				THTTPTCPStream_Shutdown(pStream);
			}
			THTTPTCPStream_Close(pStream);
			iTHTTPTCPStream_Tidy(pStream, slim_false);
			break;
		}
	}

	return sleep;
}

slim_int
THTTPStreamPool_SSLState(THTTPStreamPool *iself, slim_int in_desc)
{
	THTTPStreamPoolEntry *pEntry;
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_SSLState);
	SLIM_ASSERT(0 <= in_desc);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);
	if ((in_desc < 0) || (SLIM_HTTP_STREAM_MAX_ENTRIES <= in_desc))
		return SLIM_E_GENERIC;
	pEntry = &iself->fEntries[in_desc];
	pStream = pEntry->fPStream;
	return pStream->fSSLState;
}

slim_int
THTTPStreamPool_CheckTimer(THTTPStreamPool *iself, slim_int in_desc, slim_int *out_event)
{
	SLIM_ENTER(THTTPStreamPool_CheckTimer);

	SLIM_ASSERT(out_event);

	*out_event = SLIM_HTTP_STREAM_TMEV_NONE;

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return -1;

	return THTTPStreamPoolEntry_CheckTimer(&iself->fEntries[in_desc], out_event);
}

void
THTTPStreamPool_SuspendTimer(THTTPStreamPool *iself, slim_int in_desc)
{
	SLIM_ENTER(THTTPStreamPool_SuspendTimer);

	SLIM_ASSERT(in_desc >= 0);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return;

	if (THTTPStreamPool_IsTimerResumable(iself))
		THTTPStreamPoolEntry_SuspendTimer(&iself->fEntries[in_desc]);
}

void
THTTPStreamPool_ResumeTimer(THTTPStreamPool *iself, slim_int in_desc)
{
	SLIM_ENTER(THTTPStreamPool_ResumeTimer);

	SLIM_ASSERT(in_desc >= 0);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return;

	if (THTTPStreamPool_IsTimerResumable(iself))
		THTTPStreamPoolEntry_ResumeTimer(&iself->fEntries[in_desc]);
}

slim_bool
THTTPStreamPool_VerifyVersionForKeepAlive(THTTPStreamPool *iself, slim_int in_desc,
								  slim_short in_version)
{
	THTTPTCPStream *pStream;

	SLIM_ENTER(THTTPStreamPool_VerifyVersionForKeepAlive);

	SLIM_ASSERT(in_desc >= 0);
	SLIM_ASSERT(in_desc < SLIM_HTTP_STREAM_MAX_ENTRIES);

	if (in_desc < 0 || in_desc >= SLIM_HTTP_STREAM_MAX_ENTRIES)
		return slim_false;

	pStream = iself->fEntries[in_desc].fPStream;

	if( (in_version == SLIM_HTTP_VERSION_0_9)
		&& (pStream->fServerVersion > SLIM_HTTP_VERSION_0_9) ){
		return slim_false;
	}

	pStream->fServerVersion = in_version;
	return slim_true;
}

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
void THTTPStreamPool_SetDebugProc(THTTPStreamPool *iself,
								  HTTPStreamPool_DebugPrintProc in_printf_proc,
								  HTTPStreamPool_DebugNotifyProc  in_notify_proc)
{
	iself->fPrintfProc = in_printf_proc;
	iself->fNotifyProc = in_notify_proc;
}

void
THTTPStreamPool_DebugDump(THTTPStreamPool *iself)
{
	slim_int i;

	for (i=0; i<iself->fMaxStreams; i++) {
		THTTP_STREAM_POOL_DP(iself,("--- Stream [%d] ---", i));
		if (THTTPTCPStream_IsOpened(&iself->fStreams[i])) {
			THTTP_STREAM_POOL_DP(iself,("fTCPDesc: %d", iself->fStreams[i].fTCPDesc));
			THTTP_STREAM_POOL_DP(iself,("fRefCount: %d", iself->fStreams[i].fRefCount));
			THTTP_STREAM_POOL_DP(iself,("fConnectAddr: %d.%d.%d.%d",
										DUMP_IPADDR(iself->fStreams[i].fConnectAddr.fAddr)));
			THTTP_STREAM_POOL_DP(iself,("fConnectPort: %d", iself->fStreams[i].fConnectPort));
			THTTP_STREAM_POOL_DP(iself,("fKeepAliveTimeout: %d", iself->fStreams[i].fKeepAliveTimeout));
			THTTP_STREAM_POOL_DP(iself,("fKeepAliveMax: %d", iself->fStreams[i].fKeepAliveMax));
			THTTP_STREAM_POOL_DP(iself,("fBufOfs: %d", iself->fStreams[i].fBufOfs));
			THTTP_STREAM_POOL_DP(iself,("fBufLen: %d", iself->fStreams[i].fBufLen));
			THTTP_STREAM_POOL_DP(iself,("fKeepAlive: %d", THTTPTCPStream_IsKeepAlive(&iself->fStreams[i])));
			THTTP_STREAM_POOL_DP(iself,("fPipeline: %d", THTTPTCPStream_IsPipeline(&iself->fStreams[i])));
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
			THTTP_STREAM_POOL_DP(iself,("fWriterNum: %d", iself->fStreams[i].fWriterNum));
			THTTP_STREAM_POOL_DP(iself,("fReaderNum: %d", iself->fStreams[i].fReaderNum));
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		}
	}
	for (i=0; i<SLIM_HTTP_STREAM_MAX_ENTRIES; i++) {
		THTTP_STREAM_POOL_DP(iself,("--- Entry [%d] ---", i));
		if (THTTPStreamPoolEntry_IsOpen(&iself->fEntries[i])) {
			THTTP_STREAM_POOL_DP(iself,("fOpen: %d", THTTPStreamPoolEntry_IsOpen(&iself->fEntries[i])));
#ifdef SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
			THTTP_STREAM_POOL_DP(iself,("fOrderWrite: %d", iself->fEntries[i].fOrderWrite));
			THTTP_STREAM_POOL_DP(iself,("fOrderRead: %d", iself->fEntries[i].fOrderRead));
#endif /* SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE */
		}
	}

}
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */
