/*
	plugin_stream.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/app/plginwrap.h>
#include <slim/app/plginmgr.h>

#ifdef SLIM_CONFIG_USE_TCPWRAPPER

slim_bool TTCPWrap_CallBack(slim_opaque in_pluginstream, TAWSEvent *in_event);

/*** Debug **************************************/
#ifdef	SLIM_CONFIG_DEBUG

#endif	/* SLIM_CONFIG_DEBUG */
/************************************************/
/* Function										*/
/************************************************/

/* internal function */
/*
	<>-1	Descriptor representing communication endpoint.
	-1		Error.
 */
static slim_int
TPluginStream_TCPOpen(TPluginStream *self, TTCPWrapEvent *in_event)
{
	TPluginManager *pluginmgr = slim_nil;
	slim_int ret;
	SLIM_ASSERT(self && in_event);

	self->fDesc = slimTCPOpenPeer(self->fIPAddress.fType);
	SLIM_DP(("TPluginStream_TCPOpen:%d",self->fDesc));

	/*--- Get PluginManager ---------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret != SLIM_TPM_E_OK) || (!pluginmgr)) {
		SLIM_DP(("***FATAL*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		SLIM_DP(("[TWP][O] TPluginStream_TCPOpen"));
		if(self->fDesc != -1){
			slimTCPClosePeer(self->fDesc);
		}
		self->fDesc = -1;
		return -1;
	}else{
		/*キーワードの値をDescriptorに変えるために一旦登録を解除する*/
		TPluginManager_UnRegisterNotify(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self);
		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("[TWP] UnRegisterNotify self fail ret=%d", ret));
		}
	}
	if(self->fDesc == -1) return -1;

	/*--- PluginManager Regist ---------*/
	ret = TPluginManager_RegisterNotify(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self->fDesc, (slim_opaque)self, TTCPWrap_CallBack);
	if (ret != SLIM_TPM_E_OK) {
		SLIM_DP(("***ERROR*** [TWP] RegisterNotify error ret=%d", ret));
		slimTCPClosePeer(self->fDesc);
		self->fDesc = -1;
		return -1;
	}
	return self->fDesc;
}

static void
TPluginStream_TCPClose(TPluginStream *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);
	
	SLIM_DP(("TPluginStream_TCPClose:%d",self->fDesc));
	if(self->fDNSTicket != -1){
		TBrowser *browser;
		TDNS *dns;

		browser = NPN_Browser(self->fPlugin);
		dns = TBrowser_DNSClass(browser);
		TDNS_ReleaseTicket(dns, self->fDNSTicket);
	}
	if (self->fConnectHost) {
		TFixedString_Delete(self->fConnectHost);
		self->fConnectHost = slim_nil;
		self->fPort = -1;
	}
	if (self->fDesc != -1) {
		slimTCPClosePeer(self->fDesc);
		self->fDesc = -1;
	}
}

/*
	Convert host name to IP address. 
	SLIM_E_OK			Success to convert to IP Address.
	SLIM_E_INVAL		Can't convert to IP Address.
	SLIM_E_NOMEM		Can't convert, becase of no memory.
 */
static slim_int
TPluginStream_StartConnect(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int ret;
	self->fPort = in_event->fData.fConnectData.fPort;
	if(slim_inet_read_netaddr(in_event->fData.fConnectData.fHostName, in_event->fData.fConnectData.fHostNameLen, &self->fIPAddress)){
		/*CASE: if fHostName is IP address*/
		ret = SLIM_E_OK;
	}else{
		/*CASE: if fHostName is not IP address*/
		ret = SLIM_E_INVAL;
	}
	self->fConnectHost = FixedString_NewSS(in_event->fData.fConnectData.fHostName, in_event->fData.fConnectData.fHostNameLen);
	SLIM_DP(("TPluginStream_StartConnect:%s",((ret == SLIM_E_OK)?SLIM_T("IP Address"):SLIM_T("Host Name"))));
	if(self->fConnectHost == slim_nil){
		in_event->fReturn = SLIM_E_NOMEM;
		return SLIM_E_NOMEM;
	}else{
		in_event->fReturn = SLIM_E_OK;
		return ret;
	}
}

/*
	Start to resolve host name. Get Ticket for resolving.
	SLIM_E_OK			Success to get ticket for resolving.
	SLIM_E_GENERIC		Can't get ticket for resolving.
	SLIM_E_WOULDBLOCK	Can't get ticket, becase of IO Sleep. 
 */
static slim_int
TPluginStream_StartResolving(TPluginStream *self, TTCPWrapEvent *in_event)
{
	TBrowser *browser;
	TDNS *dns;
	
 	browser = NPN_Browser(self->fPlugin);
	dns = TBrowser_DNSClass(browser);
	
	self->fDNSTicket = TDNS_GetTicket(dns, TFixedString_Lock(self->fConnectHost), TFixedString_Length(self->fConnectHost));
	SLIM_DP(("TPluginStream_StartResolving:ticket = %d",self->fDNSTicket));
	TFixedString_Unlock(self->fConnectHost);
	if (self->fDNSTicket >= 0) {
		/*Success!開始…Progress*/
		return SLIM_E_OK;
	} else if (self->fDNSTicket == SLIM_E_GENERIC) {/*DNS メッセージが不正*/
		return SLIM_E_GENERIC;
	} else {/*下回りの準備が整ったらもう一度呼んで*/
		SLIM_ASSERT(self->fDNSTicket == SLIM_E_IOSLEEP);
		return SLIM_E_WOULDBLOCK;
	}
}

/*
	Resolve host name. look up IP address and get IP address.
	SLIM_E_OK			Success to get IP address.
	SLIM_E_WOULDBLOCK	Can't get IP address, and call this function again. 
	SLIM_E_IOSLEEP		Can't get IP address, and call this function again. Because of IO sleep.
	SLIM_E_GENERIC		Can't get IP address, because of any reason.
 */
static slim_int
TPluginStream_Resolve(TPluginStream *self, TTCPWrapEvent *in_event)
{
	TBrowser *browser;
	TDNS *dns;
 	slim_word ttl;
	slim_int result;

	browser = NPN_Browser(self->fPlugin);
	dns = TBrowser_DNSClass(browser);

	if ((result = TDNS_LookUp(dns, self->fDNSTicket)) == SLIM_E_OK) {
		result = TDNS_GetAddress(dns, self->fDNSTicket, &self->fIPAddress, 1, &ttl);
		TDNS_ReleaseTicket(dns, self->fDNSTicket);
		SLIM_DP(("TPluginStream_Resolve:Lookup! ticket = %d (%d.%d.%d.%d)",self->fDNSTicket, 
			self->fIPAddress.fAddr[0],
			self->fIPAddress.fAddr[1],
			self->fIPAddress.fAddr[2],
			self->fIPAddress.fAddr[3],
			self->fIPAddress.fAddr[4]
			));/*v4のみ表示*/
		self->fDNSTicket = -1;
	} else {
		switch (result) {
		case SLIM_E_WOULDBLOCK:/* one more call! */
		case SLIM_E_IOSLEEP:/* one more call!, when you should do.*/
			SLIM_DP(("TPluginStream_Resolve:wait.. ticket = %d",self->fDNSTicket));
			return result;
		case SLIM_E_GENERIC:
			SLIM_DP(("TPluginStream_Resolve:generic error.. ticket = %d",self->fDNSTicket));
			TDNS_ReleaseTicket(dns, self->fDNSTicket);
			self->fDNSTicket = -1;
			return SLIM_E_GENERIC;/*no seever*/
		case SLIM_E_TIMEDOUT:
			SLIM_DP(("TPluginStream_Resolve:timeout.. ticket = %d",self->fDNSTicket));
			TDNS_ReleaseTicket(dns, self->fDNSTicket);
			self->fDNSTicket = -1;
			return SLIM_E_GENERIC;/*timeout*/
		default:
			SLIM_DP(("TPluginStream_Resolve:error.. ticket = %d",self->fDNSTicket));
			TDNS_ReleaseTicket(dns, self->fDNSTicket);
			self->fDNSTicket = -1;
			SLIM_ASSERT(slim_false);
			return SLIM_E_GENERIC;
		}
	}
	return SLIM_E_OK;
}

/*
	Establish a connection.
	SLIM_E_OK          Connection Established.
	SLIM_E_WOULDBLOCK  Not Established. 
	SLIM_E_IOSLEEP     Not established. (Sleep possible/cancel sleep via event notice)
	SLIM_E_GENERIC     Other error.
 */
static slim_int
TPluginStream_TCPConnect(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int result;
	slim_int desc;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	result  = SLIM_E_OK;
	desc = self->fDesc;
	if (desc == -1) {
		in_event->fReturn = SLIM_E_GENERIC;
		return SLIM_E_GENERIC;
	}
	if(!self->fIsWaitConnect){
		result = slimTCPConnectPeer(desc, &self->fIPAddress, self->fPort);
	}

	if (result == SLIM_E_OK) {
		self->fIsWaitConnect = slim_true;
		result = slimTCPIsConnectedPeer(desc);
		if (result == 1) {
			self->fIsWaitConnect = slim_false;
			result = SLIM_E_OK;
		} else if (result == 0) {
			result = SLIM_E_WOULDBLOCK;
		} else if (result == SLIM_E_GENERIC) {
			self->fIsWaitConnect = slim_false;
		}
	} else if(result == SLIM_E_IOSLEEP) {
		self->fIsWaitConnect = slim_true;
	}
	in_event->fReturn = result;
	SLIM_DP(("TPluginStream_TCPConnect:Connecting = %d",result));
	return result;
}

static slim_int
TPluginStream_TCPCanReadWrite(TPluginStream *self, TTCPWrapEvent *in_event, slim_int in_rw)
{
	slim_int ret;
	if ((in_rw & SLIM_STREAM_READWRITE) == SLIM_FLAG_NONE) {
		return 0;
	}

	/* free the write buffer if write data isn't deleted. */
	if (in_event->fEvent.fId == SLIM_TCPWRAP_EVENT_WRITE) {
		if (self->fWBufLen > 0) {
			in_event->fReturn = SLIM_E_FOUND;
			return SLIM_E_GENERIC;
		}
		if (self->fWBuf != slim_nil) {
			slim_memory_free(self->fWBuf);
			self->fWBuf = slim_nil;
			self->fWBufLen = 0;
		}
		self->fWBuf = slim_memory_alloc(in_event->fData.fWriteData.fLen);
		if (self->fWBuf == slim_nil) {
			/* none memory */
			in_event->fReturn = SLIM_E_GENERIC;
			return SLIM_E_GENERIC;
		}
		slim_memcpy(self->fWBuf, in_event->fData.fWriteData.fBuf, in_event->fData.fWriteData.fLen);
		self->fWBufLen = in_event->fData.fWriteData.fLen;
	}
	ret = slimTCPCanReadWritePeer(self->fDesc, in_rw);
	if (in_rw & ret) {
		in_event->fReturn = SLIM_E_OK;
	} else {
		in_event->fReturn = SLIM_E_IOSLEEP;
	}
	return ret;
}

/*
  	>= 0:				number of read bytes
	SLIM_E_WOULDBLOCK:	no data is available
	SLIM_E_IOSLEEP:		no data is available(can sleep)
	SLIM_E_GENERIC:		other error
*/
static slim_int
TPluginStream_TCPRead(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int read_result;
	slim_int desc;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	desc = self->fDesc;
	if (desc == -1) {
		in_event->fReturn = SLIM_E_GENERIC;
		return SLIM_E_GENERIC;
	}

	if (in_event->fEvent.fId == SLIM_TCPWRAP_EVENT_READ) {
		read_result = slimTCPReadPeer(desc, in_event->fData.fReadData.fBuf, in_event->fData.fReadData.fLen);
	} else {
		if (self->fRBufLen >= SLIM_PLUGIN_STREAM_READ_MAX) {
			/* return read buffer data len  */
			read_result = self->fRBufLen;
		} else {
			read_result = slimTCPReadPeer(desc, self->fRBuf + self->fRBufLen, SLIM_PLUGIN_STREAM_READ_MAX - self->fRBufLen);
			if (read_result > 0) {
				self->fRBufLen += read_result;
				read_result = self->fRBufLen;
			}
		}
	}
	in_event->fReturn = read_result;
	return read_result;
}
/*
  	>= 0:			number of written bytes
	SLIM_E_WOULDBLOCK:	no data is written
	SLIM_E_IOSLEEP:		no data is written(can sleep)
	SLIM_E_GENERIC:		other error
*/
static slim_int
TPluginStream_TCPWrite(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int write_result;
	slim_int desc;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	desc = self->fDesc;
	if (desc == -1) {
		in_event->fReturn = SLIM_E_GENERIC;
		return SLIM_E_GENERIC;
	}
	/* write from buffer */
	if (self->fWBuf != slim_nil && self->fWBufLen > 0) {
		write_result = slimTCPWritePeer(desc, self->fWBuf, self->fWBufLen);
		if (write_result >= 0) {
			if (write_result < self->fWBufLen) {
				slim_memmove(self->fWBuf, self->fWBuf + write_result, self->fWBufLen - write_result);
				self->fWBufLen = self->fWBufLen - write_result;
			} else if(write_result == self->fWBufLen) {
				slim_memory_free(self->fWBuf);
				self->fWBuf = slim_nil;
				self->fWBufLen = 0;
			} else {
				SLIM_ASSERT(slim_false);
			}
		} else if (write_result != SLIM_E_IOSLEEP && write_result != SLIM_E_WOULDBLOCK) {
			write_result = SLIM_E_GENERIC;
		}
	} else {
		write_result = SLIM_E_GENERIC;
	}
	in_event->fReturn = write_result;
	return write_result;

}

static void
TPluginStream_SecureClose(TPluginStream *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);
	if (self->fSSL) {
		TSSL_Delete(self->fSSL);
		self->fSSL = slim_nil;
	}
	TPluginStream_TCPClose(self, in_event);
}

static slim_bool
PluginStream_SSLServerCertConfirmCallback(TSSL in_ssl, slim_int in_verify_result, TCertList in_list, slim_opaque in_aux)
{
	return TBrowser_PostServerCertConfirmDialog((TBrowser *)in_aux, in_ssl, in_verify_result, in_list);
}

static slim_bool
PluginStream_SSLClientCertSelectCallback(TSSL in_ssl, TClientCertList in_list, slim_opaque in_aux)
{
	return TBrowser_PostClientCertSelectDialog((TBrowser *)in_aux, in_ssl, in_list);
}

static slim_int
TPluginStream_StartSecure(TPluginStream *self, TTCPWrapEvent *in_event)
{
	TBrowser *browser;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

 	browser = NPN_Browser(self->fPlugin);
	self->fSSL = SSL_New(&browser->fSSLClass, SLIM_SSL_FLAG_CONN_V3TLS/*Ugh! direct*/, TFixedString_Lock(self->fConnectHost), self->fPort);
	TFixedString_Unlock(self->fConnectHost);
	if (self->fSSL == slim_nil) {
		return SLIM_E_NOMEM;
	}
	if(browser->fSSLClass.fServerCertConfirmProc){
		TSSL_SetServerCertConfirmProc(self->fSSL, PluginStream_SSLServerCertConfirmCallback, (slim_opaque)browser);
	}
	if(browser->fSSLClass.fClientCertSelectProc){
		TSSL_SetClientCertSelectProc(self->fSSL, PluginStream_SSLClientCertSelectCallback, (slim_opaque)browser);
	}
	TSSL_SetFd(self->fSSL, self->fDesc);	
	return SLIM_E_OK;
}

static slim_int
TPluginStream_EndSecure(TPluginStream *self, TTCPWrapEvent *in_event)
{
	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	TSSL_Write(self->fSSL, slim_nil, 0);
	return SLIM_E_OK;
}

static slim_int
TPluginStream_Handshake(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int ret;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	ret = TSSL_ConnectProgress(self->fSSL);
	switch (ret) {
	case SLIM_E_OK:
	case SLIM_E_NOMEM:
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_IOSLEEP:
		break;
	case SLIM_SSL_E_EOF:
		if (TSSL_IsRecvCloseNotify(self->fSSL)) {
			ret = SLIM_E_GENERIC;
		} else {
			ret = SLIM_E_GENERIC;
		}
		break;
	case SLIM_SSL_E_TLS_INTOLERANT:
	case SLIM_SSL_E_TCP_READ:
	case SLIM_SSL_E_TCP_WRITE:
	default:
		ret = SLIM_E_GENERIC;
		break;
	}
	return ret;
}

/*
  	>= 0:				number of read bytes
	SLIM_E_WOULDBLOCK:	no data is available
	SLIM_E_IOSLEEP:		no data is available(can sleep)
	SLIM_E_GENERIC:		other error
*/
static slim_int
TPluginStream_SecureRead(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int read_result;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);

	if (self->fDesc == -1) {
		in_event->fReturn = SLIM_E_GENERIC;
		return SLIM_E_GENERIC;
	}

	if (in_event->fEvent.fId == SLIM_TCPWRAP_EVENT_READ) {
		read_result = TSSL_Read(self->fSSL, in_event->fData.fReadData.fBuf, in_event->fData.fReadData.fLen);
	} else {
		if (self->fRBufLen >= SLIM_PLUGIN_STREAM_READ_MAX) {
			/* return read buffer data len  */
			read_result = self->fRBufLen;
		} else {
			read_result = TSSL_Read(self->fSSL, self->fRBuf + self->fRBufLen, SLIM_PLUGIN_STREAM_READ_MAX - self->fRBufLen);
			if (read_result > 0) {
				self->fRBufLen += read_result;
				read_result = self->fRBufLen;
			}
		}
	}
	if(read_result == SLIM_SSL_E_EOF) {
		read_result = 0;
	} else if(read_result < 0){
		read_result = SLIM_E_GENERIC;
	}
	in_event->fReturn = read_result;
	return read_result;
}
/*
  	>= 0:			number of written bytes
	SLIM_E_WOULDBLOCK:	no data is written
	SLIM_E_IOSLEEP:		no data is written(can sleep)
	SLIM_E_GENERIC:		other error
*/
static slim_int
TPluginStream_SecureWrite(TPluginStream *self, TTCPWrapEvent *in_event)
{
	slim_int write_result;

	SLIM_ASSERT(self && in_event);
	SLIM_ASSERT(self->fDesc != -1);
	
	if (self->fDesc == -1) {
		in_event->fReturn = SLIM_E_GENERIC;
		return SLIM_E_GENERIC;
	}
	/* write from buffer */
	if (self->fWBuf != slim_nil && self->fWBufLen > 0) {
		write_result = TSSL_Write(self->fSSL, self->fWBuf, self->fWBufLen);
		if (write_result >= 0) {
			if (write_result < self->fWBufLen) {
				slim_memmove(self->fWBuf, self->fWBuf + write_result, self->fWBufLen - write_result);
				self->fWBufLen = self->fWBufLen - write_result;
			} else if(write_result == self->fWBufLen) {
				slim_memory_free(self->fWBuf);
				self->fWBuf = slim_nil;
				self->fWBufLen = 0;
			} else {
				SLIM_ASSERT(slim_false);
			}
		} else if (write_result != SLIM_E_IOSLEEP && write_result != SLIM_E_WOULDBLOCK) {
			write_result = SLIM_E_GENERIC;
		}
	} else {
		write_result = SLIM_E_GENERIC;
	}
	in_event->fReturn = write_result;
	return write_result;

}

/*==============================================*/
/* 外部API										*/
/*==============================================*/
/*----------------------------------------------*/
/* New											*/
/*----------------------------------------------*/
SLIM_API slim_int
PluginStream_New(NPP in_plugin, TPluginStream **out_stream)
{
	TPluginStream *self;

	SLIM_DP(("[TWP][I] PluginStream_New"));

	/*--- Parameter Check ----------------------*/
	if ((!in_plugin)  || (!out_stream)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] PluginStream_New"));
		return SLIM_E_GENERIC;
	}

	/*--- Data Initialize ----------------------*/
	self = slim_memory_zeroalloc(sizeof(TPluginStream));
	if (!self) {
		SLIM_DP(("***ERROR*** [TWP] zeroalloc error"));
		SLIM_DP(("[TWP][O] PluginStream_New"));
		return SLIM_E_NOMEM;
	}

	self->fPlugin = in_plugin;
	self->fStateMachine = TCPWrapStateMachine_New(self);
	if (!self->fStateMachine) {
		SLIM_DP(("***FATAL*** [TWP] TCPWrapStateMachine_New error"));
		SLIM_DP(("[TWP][O] PluginStream_Open"));
		slim_memory_free(self);
		return SLIM_E_NOMEM;
	}
	*out_stream = self;

	SLIM_DP(("[TWP][O] PluginStream_New"));

	return SLIM_E_OK;
}

/*----------------------------------------------*/
/* Delete										*/
/*----------------------------------------------*/
SLIM_API void
TPluginStream_Delete(TPluginStream *self)
{
	SLIM_DP(("[TWP][I] TPluginStream_Delete"));

	if (TTCPWrapStateMachine_IsRunning(self->fStateMachine)) {
		/* If statemachine is running, the PluginStream must have a live socket. */
		TPluginStream_Disconnect(self);
	}
	TTCPWrapStateMachine_Delete(self->fStateMachine);
	if (self->fWBuf != slim_nil) {
		slim_memory_free(self->fWBuf);
	}
	slim_memory_free(self);

	SLIM_DP(("[TWP][O] TPluginStream_Delete"));
}

/*----------------------------------------------*/
/* Connect										*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginStream_Connect(TPluginStream *self,
	slim_char *in_host_name,	/* host name of a server*/
	slim_int in_host_name_len,	/* string length of host name.*/
	slim_int in_port,			/* port number */
	slim_bool in_isSecure)		/* specify slim_true to secure connection*/
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TTCPWrapEvent event;						/* event					*/
	TPluginManager *pluginmgr = slim_nil;
	slim_bool is_sm_running;

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] PluginStream_Connect"));
#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *host_name;
		host_name = slim_memory_zeroalloc(in_host_name_len + 1);
		if (host_name) {
			slim_memcpy(host_name, in_host_name, in_host_name_len);
			SLIM_DP(("[TWP]in_host_name=\"%s\",in_host_name_len=%d", host_name, in_host_name_len));
			slim_memory_free(host_name);
		}
	}
#endif

	is_sm_running = TTCPWrapStateMachine_IsRunning(self->fStateMachine);
	if (is_sm_running) {
		event.fEvent.fId = SLIM_TCPWRAP_EVENT_CHECK_AVAIL;
		event.fReturn = (slim_int)slim_false;
		TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);
		if ((slim_bool)event.fReturn) {
			SLIM_DP(("[TWP] Socket is alive"));
			SLIM_DP(("[TWP][O] TPluginStream_Connect"));
			return SLIM_E_OK;
		} else {
			event.fEvent.fId = SLIM_TCPWRAP_EVENT_ABORT;
			TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);
		}
	}

	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret != SLIM_TPM_E_OK) || (!pluginmgr)) {
		SLIM_DP(("***FATAL*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		SLIM_DP(("[TWP][O] PluginStream_Open"));
		return SLIM_E_GENERIC;
	}

	/* set tcpwrapper table */
	self->fIsSecure = in_isSecure;
	if (in_isSecure) {
		self->fTable.fOpenProc = TPluginStream_TCPOpen;
		self->fTable.fCloseProc = TPluginStream_SecureClose;
		self->fTable.fStartConnectProc = TPluginStream_StartConnect;
		self->fTable.fStartResolveProc = TPluginStream_StartResolving;
		self->fTable.fResolveProc = TPluginStream_Resolve;
		self->fTable.fCanReadWriteProc = TPluginStream_TCPCanReadWrite;
		self->fTable.fReadProc = TPluginStream_SecureRead;
		self->fTable.fWriteProc = TPluginStream_SecureWrite;
		self->fTable.fConnectProc = TPluginStream_TCPConnect;
		self->fTable.fStartSecureProc = TPluginStream_StartSecure;
		self->fTable.fEndSecureProc = TPluginStream_EndSecure;
		self->fTable.fHandshakeProc =TPluginStream_Handshake;
	} else {
		self->fTable.fOpenProc = TPluginStream_TCPOpen;
		self->fTable.fCloseProc = TPluginStream_TCPClose;
		self->fTable.fStartConnectProc = TPluginStream_StartConnect;
		self->fTable.fStartResolveProc = TPluginStream_StartResolving;
		self->fTable.fCanReadWriteProc = TPluginStream_TCPCanReadWrite;
		self->fTable.fResolveProc = TPluginStream_Resolve;
		self->fTable.fConnectProc = TPluginStream_TCPConnect;
		self->fTable.fReadProc = TPluginStream_TCPRead;
		self->fTable.fWriteProc = TPluginStream_TCPWrite;
	}
	self->fRBufLen = 0;
	self->fWBufLen = 0;
	self->fWBuf = slim_nil;
	self->fDNSTicket = -1;
	self->fDesc = -1;
	self->fIsWaitConnect = slim_false;

	/*--- PluginManager Regist ---------*/
	ret = TPluginManager_RegisterNotify(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self, (slim_opaque)self, TTCPWrap_CallBack);
	if (ret != SLIM_TPM_E_OK) {
		SLIM_DP(("***ERROR*** [TWP] RegisterNotify error ret=%d", ret));
		goto error_exit;
	}

	if (!is_sm_running) {
		TTCPWrapStateMachine_Run(self->fStateMachine);
	}
	SLIM_ASSERT(TTCPWrapStateMachine_IsRunning(self->fStateMachine));

	/*--- Stream Connect -----------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_CONNECT;
	event.fData.fConnectData.fHostName = in_host_name;
	event.fData.fConnectData.fHostNameLen = in_host_name_len;
	event.fData.fConnectData.fPort = in_port;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	if (event.fReturn == SLIM_E_OK) {
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_GENERIC;
		goto error_exit;
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]result=%d,ret=%d", event.fReturn, ret));
	SLIM_DP(("[TWP][O] PluginStream_Connect"));

   return ret;
error_exit:
	TPluginStream_Disconnect(self);
	return ret;
}

/*----------------------------------------------*/
/* Disconnect									*/
/*----------------------------------------------*/
SLIM_API void
TPluginStream_Disconnect(TPluginStream *self)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TTCPWrapEvent event;						/* event					*/
	TPluginManager *pluginmgr = slim_nil;

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] TPluginStream_Disconnect"));

	/*--- Parameter Check ----------------------*/
	if (!self) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Close"));
		return;
	}

	/*--- PluginManager UnRegist ---------------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret == SLIM_TPM_E_OK) && (pluginmgr)) {
		ret = TPluginManager_UnRegisterNotify(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self);
		if (ret == SLIM_TPM_E_OK) {
			SLIM_DP(("[TWP] UnRegisterNotify self success ret=%d"));
		}

		ret = TPluginManager_UnRegisterNotify(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self->fDesc);
		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("***FATAL*** [TWP] UnRegisterNotify error ret=%d", ret));
		}
	} else {
		SLIM_DP(("***ERROR*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
	}

	/*--- Stream Close -------------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_DISCONNECT;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	/*--- Finish Statemachine----------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_FINISH;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	SLIM_DP(("[TWP]result=%d", event.fReturn));
	SLIM_DP(("[TWP][O] TPluginStream_Close"));

    return;
}

/*----------------------------------------------*/
/* Read											*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginStream_Read(TPluginStream *self,
                   slim_byte *out_buf,
                   slim_int in_len)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TTCPWrapEvent event;						/* event					*/

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] TPluginStream_Read"));
	SLIM_DP(("[TWP]in_len=%d", in_len));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (out_buf == slim_nil) || (in_len == 0)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Read"));
		return SLIM_E_GENERIC;
	}

	if(self->fRBufLen > 0){
		if (in_len >= self->fRBufLen) {
			slim_memcpy(out_buf, self->fRBuf, self->fRBufLen);
			ret = self->fRBufLen;
			self->fRBufLen = 0;
		} else {
			slim_memcpy(out_buf, self->fRBuf, in_len);
			ret = in_len;
			self->fRBufLen = self->fRBufLen - in_len;
			slim_memmove(self->fRBuf, self->fRBuf + in_len, self->fRBufLen);
		}
		return ret;
	}

	/*--- Stream Read --------------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_READ;
	event.fData.fReadData.fBuf = out_buf;
	event.fData.fReadData.fLen = in_len;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	if (event.fReturn >= 0) {
		ret = event.fReturn;
	} else if ((event.fReturn == SLIM_E_WOULDBLOCK) || (event.fReturn == SLIM_E_IOSLEEP)) {
		ret = SLIM_E_IOSLEEP;
	} else {
		ret = SLIM_E_GENERIC;
	}

	/*------------------------------------------*/

	SLIM_DP(("[TWP]result=%d,ret=%d", event.fReturn, ret));
	SLIM_DP(("[TWP][O] TPluginStream_Read"));

    return ret;
}

/*----------------------------------------------*/
/* Write										*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginStream_Write(TPluginStream *self,
                    slim_byte *in_buf,
                    slim_int in_len)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TTCPWrapEvent event;						/* event					*/

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] TPluginStream_Write"));
	SLIM_DP(("[TWP]in_len=%d", in_len));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_buf == slim_nil) || (in_len <= 0)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Write"));
		return 0;
	}

	/*--- Stream Write -------------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_WRITE;
	event.fData.fWriteData.fBuf = in_buf;
	event.fData.fWriteData.fLen = in_len;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	if (event.fReturn > 0) {
		ret = event.fReturn;
	} else if ((event.fReturn == SLIM_E_WOULDBLOCK) || (event.fReturn == SLIM_E_IOSLEEP)) {
		ret = SLIM_E_IOSLEEP;
	} else if(event.fReturn == SLIM_E_FOUND){
		ret = SLIM_E_FOUND;
	} else {
		ret = SLIM_E_GENERIC;
	}

	/*------------------------------------------*/

	SLIM_DP(("[TWP]result=%d,ret=%d", event.fReturn, ret));
	SLIM_DP(("[TWP][O] TPluginStream_Write"));

    return ret;
}

/*----------------------------------------------*/
/* Abort										*/
/*----------------------------------------------*/
SLIM_API void
TPluginStream_Abort(TPluginStream *self,
                    slim_int in_operation)
{
	TTCPWrapEvent event;						/* event					*/

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] TPluginStream_Abort"));
	SLIM_DP(("[TWP]in_operation=%d", in_operation));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_operation >= SLIM_PLUGIN_OPERATION_MAX)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Abort"));
		return;
	}

	/*--- Stream Abort -------------------------*/
	event.fEvent.fId = SLIM_TCPWRAP_EVENT_ABORT;
	event.fData.fAbortData.fOperation = in_operation;
	TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);

	if (self->fWBuf != slim_nil) {
		slim_memory_free(self->fWBuf);
		self->fWBuf = slim_nil;
		self->fWBufLen = 0;
	}

	/*------------------------------------------*/

	SLIM_DP(("[TWP]result=%d", event.fReturn));
	SLIM_DP(("[TWP][O] TPluginStream_Abort"));

    return;
}

SLIM_API slim_int
TPluginStream_Progress_start(TPluginStream *self,
                        slim_int in_interval)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TPluginManager *pluginmgr = slim_nil;

	SLIM_DP(("[TWP][I] TPluginStream_Progress_start"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_interval <= 0)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Progress_start"));
		return SLIM_E_INVAL;
	}

	/*--- Progress Start -----------------------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret == SLIM_TPM_E_OK) && (pluginmgr != slim_nil)) {
		ret = TPluginManager_RegisterProgress(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self->fDesc, in_interval);

		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("***FATAL*** [TWP] RegisterProgress error ret=%d", ret));
			ret = SLIM_E_GENERIC;
		}
	} else {
		SLIM_DP(("***ERROR*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		ret = SLIM_E_GENERIC;
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]ret=%d", ret));
	SLIM_DP(("[TWP][O] TPluginStream_Progress_start"));

    return ret;
}

SLIM_API slim_int
TPluginStream_Progress_stop(TPluginStream *self)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TPluginManager *pluginmgr = slim_nil;

	SLIM_DP(("[TWP][I] TPluginStream_Progress_stop"));

	/*--- Parameter Check ----------------------*/
	if (self == slim_nil) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Progress_stop"));
		return SLIM_E_INVAL;
	}

	/*--- Progress stop ------------------------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret == SLIM_TPM_E_OK) && (pluginmgr != slim_nil)) {
		ret = TPluginManager_UnRegisterProgress(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self->fDesc);

		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("***FATAL*** [TWP] RegisterProgress error ret=%d", ret));
			ret = SLIM_E_GENERIC;
		}
	} else {
		SLIM_DP(("***ERROR*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		ret = SLIM_E_GENERIC;
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]ret=%d", ret));
	SLIM_DP(("[TWP][O] TPluginStream_Progress_stop"));

    return ret;
}

SLIM_API slim_int
TPluginStream_ResolverProgress_start(TPluginStream *self,
                        slim_int in_interval)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TPluginManager *pluginmgr = slim_nil;

	SLIM_DP(("[TWP][I] TPluginStream_Progress_start"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_interval <= 0)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Progress_start"));
		return SLIM_E_INVAL;
	}

	/*--- Progress Start -----------------------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret == SLIM_TPM_E_OK) && (pluginmgr != slim_nil)) {
		ret = TPluginManager_RegisterProgress(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self, in_interval);

		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("***FATAL*** [TWP] RegisterProgress error ret=%d", ret));
			ret = SLIM_E_GENERIC;
		}
	} else {
		SLIM_DP(("***ERROR*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		ret = SLIM_E_GENERIC;
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]ret=%d", ret));
	SLIM_DP(("[TWP][O] TPluginStream_Progress_start"));

    return ret;
}

SLIM_API slim_int
TPluginStream_ResolverProgress_stop(TPluginStream *self)
{
	slim_int ret = SLIM_E_OK;					/* return code				*/
	TPluginManager *pluginmgr = slim_nil;

	SLIM_DP(("[TWP][I] TPluginStream_Progress_stop"));

	/*--- Parameter Check ----------------------*/
	if (self == slim_nil) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_Progress_stop"));
		return SLIM_E_INVAL;
	}

	/*--- Progress stop ------------------------*/
	ret = Browser_GetTPMInstance(self->fPlugin, &pluginmgr);
	if ((ret == SLIM_TPM_E_OK) && (pluginmgr != slim_nil)) {
		ret = TPluginManager_UnRegisterProgress(pluginmgr, SLIM_TPM_MODULETYPE_TCPWRAPPER, (slim_int)self);

		if (ret != SLIM_TPM_E_OK) {
			SLIM_DP(("***FATAL*** [TWP] RegisterProgress error ret=%d", ret));
			ret = SLIM_E_GENERIC;
		}
	} else {
		SLIM_DP(("***ERROR*** [TWP] GetTPMInstanc error ret=%d,pluginmgr=%d", ret, pluginmgr));
		ret = SLIM_E_GENERIC;
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]ret=%d", ret));
	SLIM_DP(("[TWP][O] TPluginStream_Progress_stop"));

    return ret;
}

SLIM_API slim_bool
TPluginStream_EventNotify(TPluginStream *self,
                          slim_int in_eventcode,
                          slim_int in_subcode,
						  slim_opaque in_arg)
{
	slim_bool ret = slim_true;
	TNSPlugin_Instance *tns_instance = slim_nil;
	TAWSEvent event;

	slim_memset(&event, 0x0, sizeof(TAWSEvent));

	SLIM_DP(("[TWP][I] TPluginStream_EventNotify"));
	SLIM_DP(("[TWP]in_eventcode=%d,in_subcode=%d", in_eventcode, in_subcode));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_eventcode < 0) || (in_eventcode >= SLIM_PLUGIN_EVENT_MAX) || (in_subcode < 0)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		SLIM_DP(("[TWP][O] TPluginStream_EventNotify"));
		return slim_false;
	}

	/*--- Event Notify -------------------------*/
	event.fType = SLIM_TPM_EVENTTYPE_NOTIFIER;
	event.fX = self->fDesc;
	event.fY = 0;
	event.fModifiers = (slim_int)self->fPlugin;
	event.fKeyCode = in_eventcode;
	event.fKeyChar = in_subcode;

	tns_instance =  (TNSPlugin_Instance *)(((NPP)(self->fPlugin))->ndata);
	ret = TNSPlugin_HandleEvent2(tns_instance->fNSPlugin, tns_instance->fNPInstancePix, (void *)&event, slim_false);
	/*------------------------------------------*/

	SLIM_DP(("[TWP]ret=%d", ret));
	SLIM_DP(("[TWP][O] TPluginStream_EventNotify"));

    return ret;
}

/*==============================================*/
/* 内部API										*/
/*==============================================*/
/*----------------------------------------------*/
/* CallBack										*/
/*----------------------------------------------*/
slim_bool
TTCPWrap_CallBack(slim_opaque in_pluginstream,
                  TAWSEvent *in_event)
{
	slim_bool ret = slim_true;					/* return code				*/
	TTCPWrapEvent event;						/* event					*/
	TPluginStream *self;
	slim_int eventID[] = {SLIM_TCPWRAP_EVENT_CONNECT_NOTIFY,
						  SLIM_TCPWRAP_EVENT_READ_NOTIFY,
						  SLIM_TCPWRAP_EVENT_WRITE_NOTIFY};

	slim_memset(&event, 0x0, sizeof(TTCPWrapEvent));

	SLIM_DP(("[TWP][I] TTCPWrap_CallBack"));
	SLIM_DP(("[TWP]in_pluginstream=%d,in_event=%d", in_pluginstream, in_event));

	/*--- Parameter Check ----------------------*/
	if ((in_pluginstream == slim_nil) || (in_event == slim_nil)) {
		SLIM_DP(("***FATAL*** [TWP] param error"));
		return slim_false;
	}

	/*--- CallBack -----------------------------*/
	self = (TPluginStream *)in_pluginstream;

	switch (in_event->fType) {
	case SLIM_TPM_EVENTTYPE_NOTIFIER:
		if ((in_event->fKeyCode >= 0) && (in_event->fKeyCode < SLIM_PLUGIN_EVENT_MAX)) {
			SLIM_DP(("[TWP]NOTIFIER: EventID:%s, SubCode:%d", ((in_event->fKeyCode == 0)?"CONNECT":((in_event->fKeyCode == 1)?"READ":"WRITE")), in_event->fKeyChar));
			event.fEvent.fId = eventID[in_event->fKeyCode];
			event.fData.fNotifyData.fEventCode = in_event->fKeyCode;
			event.fData.fNotifyData.fSubCode = in_event->fKeyChar;
		} else {
			SLIM_DP(("***FATAL*** [TWP] param error"));
			ret = slim_false;
		}
		break;
	case SLIM_TPM_EVENTTYPE_PROGRESS:
		SLIM_DP(("[TWP]PROGRESS"));
		event.fEvent.fId = SLIM_TCPWRAP_EVENT_PROGRESS;
		break;
	default :
		SLIM_DP(("***FATAL*** [TWP] param error"));
		ret = slim_false;
		break;
	}

	if (ret) {
		TTCPWrapStateMachine_Dispatch(self->fStateMachine, &event);
	}
	/*------------------------------------------*/

	SLIM_DP(("[TWP]result=%d,ret=%d", event.fReturn, ret));
	SLIM_DP(("[TWP][O] TTCPWrap_CallBack"));

    return ret;
}

/*==============================================*/
/* Debug用API									*/
/*==============================================*/
#ifdef	SLIM_CONFIG_DEBUG

#endif	/* SLIM_CONFIG_DEBUG */

/*----------------------------------------------*/

#endif	/* SLIM_CONFIG_USE_TCPWRAPPER			*/
