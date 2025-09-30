/*
	slim_ssl.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#ifndef SLIM_CONFIG_CRYPT_USE_MD5
#error "Please define SLIM_CONFIG_CRYPT_USE_MD5"
#endif
#ifndef SLIM_CONFIG_CRYPT_USE_SHA1
#error "Please define SLIM_CONFIG_CRYPT_USE_SHA1"
#endif

/*===========================
	CipherSuite Preference
 ===========================*/

SLIM_PRIVATE SLIM_ROM TSSLCipherSuite cSlim_SSL2CipherSuitePref[] = {
#ifndef SLIM_CONFIG_SSL_EXPORT
	SLIM_SSL2_CS_RSA_RC4_128_MD5,
#ifdef SLIM_CONFIG_CRYPT_USE_RC2
	SLIM_SSL2_CS_RSA_RC2_128_MD5,
#endif
#ifdef SLIM_CONFIG_CRYPT_USE_DES
	SLIM_SSL2_CS_RSA_DES_56_MD5,
#endif
#ifdef SLIM_CONFIG_CRYPT_USE_DES3
	SLIM_SSL2_CS_RSA_3DES_168_MD5,
#endif
#endif
	SLIM_SSL2_CS_RSA_RC4_40_MD5,
#ifdef SLIM_CONFIG_CRYPT_USE_RC2
	SLIM_SSL2_CS_RSA_RC2_40_MD5
#endif
};

SLIM_PRIVATE SLIM_ROM TSSLCipherSuite cSlim_SSL3CipherSuitePref[] = {
#ifndef SLIM_CONFIG_SSL_EXPORT
#ifdef SLIM_CONFIG_CRYPT_USE_AES
	SLIM_TLS1_CS_RSA_AES_128_SHA,
#endif
	SLIM_TLS1_CS_RSA_CAMELLIA_128_SHA,
	SLIM_SSL3_CS_RSA_RC4_128_MD5,
	SLIM_SSL3_CS_RSA_RC4_128_SHA,
#ifdef SLIM_CONFIG_CRYPT_USE_DES
	SLIM_SSL3_CS_RSA_DES_56_SHA,
#endif
#ifdef SLIM_CONFIG_CRYPT_USE_DES3
	SLIM_SSL3_CS_RSA_3DES_168_SHA,
#endif
#ifdef SLIM_CONFIG_CRYPT_USE_AES
	SLIM_TLS1_CS_RSA_AES_256_SHA,
#endif 
	SLIM_TLS1_CS_RSA_CAMELLIA_256_SHA,
#endif
	SLIM_SSL3_CS_RSA_RC4_40_MD5,
#ifdef SLIM_CONFIG_CRYPT_USE_RC2
	SLIM_SSL3_CS_RSA_RC2_40_MD5,
#endif
#ifdef SLIM_CONFIG_CRYPT_USE_DES
	SLIM_SSL3_CS_RSA_DES_40_SHA
#endif
};



/*===================
	SSL State Proc
 ===================*/

slim_int
iTSSL_HandleState(iTSSL *iself)
{
	switch (iself->fState) {
	case SLIM_SSL_ST_NOT_INITIALIZED:
		return iTSSL_SelectVersion(iself);
	case SLIM_SSL_ST_INITIALIZED:
		return iTSSL_SelectHelloFormat(iself);
	case SLIM_SSL3_ST_CLIENT_HELLO_PACK:
		return iTSSL3_ClientHello_Pack(iself);
	case SLIM_SSL3_ST_CLIENT_HELLO_SEND:
		return iTSSL3_ClientHello_Send(iself);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	case SLIM_SSL3_ST_V2CLIENT_HELLO_PACK:
		return iTSSL3_V2ClientHello_Pack(iself);
	case SLIM_SSL3_ST_V2CLIENT_HELLO_SEND:
		return iTSSL3_V2ClientHello_Send(iself);
#endif
	case SLIM_SSL3_ST_SERVER_HELLO_RECV:
		return iTSSL3_ServerHello_Receive(iself);
	case SLIM_SSL3_ST_SERVER_HELLO_UNPACK:
		return iTSSL3_ServerHello_Unpack(iself);
	case SLIM_SSL3_ST_SERVER_CERT_RECV:
		return iTSSL3_ServerCertificate_Receive(iself);
	case SLIM_SSL3_ST_SERVER_CERT_UNPACK:
		return iTSSL3_ServerCertificate_Unpack(iself);
	case SLIM_SSL3_ST_SERVER_RSP_RECV_A:
		return iTSSL3_ServerResponse_Receive(iself);
	case SLIM_SSL3_ST_SERVER_KEY_EXCH_UNPACK:
		return iTSSL3_ServerKeyExchange_Unpack(iself);
	case SLIM_SSL3_ST_SERVER_RSP_RECV_B:
		return iTSSL3_ServerResponse_Receive(iself);
	case SLIM_SSL3_ST_CERT_REQ_UNPACK:
		return iTSSL3_CertificateRequest_Unpack(iself);
	case SLIM_SSL3_ST_SERVER_HELLO_DONE_RECV:
		return iTSSL3_ServerResponse_Receive(iself);
	case SLIM_SSL3_ST_CLIENT_CERT_SELECT:
		return iTSSL3_ClientCertificate_Select(iself);
	case SLIM_SSL3_ST_CLIENT_CERT_PACK:
		return iTSSL3_ClientCertificate_Pack(iself);
	case SLIM_SSL3_ST_CLIENT_CERT_SEND:
		return iTSSL3_ClientCertificate_Send(iself);
	case SLIM_SSL3_ST_CLIENT_KEY_EXCH_PMS:
		return iTSSL3_ClientKeyExchange_PMS(iself);
	case SLIM_SSL3_ST_CLIENT_KEY_EXCH_PACK:
		return iTSSL3_ClientKeyExchange_Pack(iself);
	case SLIM_SSL3_ST_CLIENT_KEY_EXCH_SEND:
		return iTSSL3_ClientKeyExchange_Send(iself);
	case SLIM_SSL3_ST_GENERATE_KEY:
		return iTSSL3_GenerateKey(iself);
	case SLIM_SSL3_ST_CERT_VERIFY_PACK:
		return iTSSL3_CertificateVerify_Pack(iself);
	case SLIM_SSL3_ST_CERT_VERIFY_SEND:
		return iTSSL3_CertificateVerify_Send(iself);
	case SLIM_SSL3_ST_CH_CIPHER_SPEC_SEND:
		return iTSSL3_ChCipherSpec_Send(iself);
	case SLIM_SSL3_ST_CLIENT_FINISHED_PACK:
		return iTSSL3_ClientFinished_Pack(iself);
	case SLIM_SSL3_ST_CLIENT_FINISHED_SEND:
		return iTSSL3_ClientFinished_Send(iself);
	case SLIM_SSL3_ST_CH_CIPHER_SPEC_RECV:
		return iTSSL3_ChCipherSpec_Receive(iself);
	case SLIM_SSL3_ST_SERVER_FINISHED_RECV:
		return iTSSL3_ServerFinished_Receive(iself);
	case SLIM_SSL3_ST_SERVER_FINISHED_UNPACK:
		return iTSSL3_ServerFinished_Unpack(iself);
	case SLIM_SSL3_ST_ALERT_PACK:
		return iTSSL3_Alert_Pack(iself);
	case SLIM_SSL3_ST_ALERT_SEND:
		return iTSSL3_Alert_Send(iself);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	case SLIM_SSL2_ST_CLIENT_HELLO_PACK:
		return iTSSL2_ClientHello_Pack(iself);
	case SLIM_SSL2_ST_CLIENT_HELLO_SEND:
		return iTSSL2_ClientHello_Send(iself);
	case SLIM_SSL2_ST_SERVER_HELLO_RECV:
		return iTSSL2_ServerHello_Receive(iself);
	case SLIM_SSL2_ST_SERVER_HELLO_UNPACK:
		return iTSSL2_ServerHello_Unpack(iself);
	case SLIM_SSL2_ST_CLIENT_MKEY_PACK:
		return iTSSL2_ClientMasterKey_Pack(iself);
	case SLIM_SSL2_ST_CLIENT_MKEY_SEND:
		return iTSSL2_ClientMasterKey_Send(iself);
	case SLIM_SSL2_ST_GENERATE_KEY:
		return iTSSL2_GenerateKey(iself);
	case SLIM_SSL2_ST_CLIENT_FINISH_PACK:
		return iTSSL2_ClientFinish_Pack(iself);
	case SLIM_SSL2_ST_CLIENT_FINISH_SEND:
		return iTSSL2_ClientFinish_Send(iself);
	case SLIM_SSL2_ST_SERVER_VERIFY_RECV:
		return iTSSL2_ServerVerify_Receive(iself);
	case SLIM_SSL2_ST_SERVER_VERIFY_UNPACK:
		return iTSSL2_ServerVerify_Unpack(iself);
	case SLIM_SSL2_ST_SERVER_RSP_RECV_A:
		return iTSSL2_ServerResponse_Receive(iself);
	case SLIM_SSL2_ST_REQ_CERT_UNPACK:
		return iTSSL2_RequestCertificate_Unpack(iself);
	case SLIM_SSL2_ST_SERVER_RSP_RECV_B:
		return iTSSL2_ServerResponse_Receive(iself);
	case SLIM_SSL2_ST_SERVER_FINISH_UNPACK:
		return iTSSL2_ServerFinish_Unpack(iself);
	case SLIM_SSL2_ST_CLIENT_CERT_SELECT:
		return iTSSL2_ClientCertificate_Select(iself);
	case SLIM_SSL2_ST_CLIENT_CERT_PACK:
		return iTSSL2_ClientCertificate_Pack(iself);
	case SLIM_SSL2_ST_CLIENT_CERT_SEND:
		return iTSSL2_ClientCertificate_Send(iself);
	case SLIM_SSL2_ST_ALERT_PACK:
		return iTSSL2_Alert_Pack(iself);
	case SLIM_SSL2_ST_ALERT_SEND:
		return iTSSL2_Alert_Send(iself);
#endif
	case SLIM_SSL_ST_DONE:
		return iTSSL_Done(iself);
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}



/*=============================
	SSL Session Cache Method
 =============================*/

/*----------
	Local
 ----------*/

#define TSSLSessionCache_Length(self)				TSpecList_Length(&(self)->fBase)

#define TSSLSessionCache_Next(self, pix)			TSpecList_Next(&(self)->fBase, pix)
#define TSSLSessionCache_Prev(self, pix)			TSpecList_Prev(&(self)->fBase, pix)
#define TSSLSessionCache_First(self)				TSpecList_First(&(self)->fBase)
#define TSSLSessionCache_Last(self)					TSpecList_Last(&(self)->fBase)

#define TSSLSessionCache_BeginVisit(self, visit)	TSpecList_BeginVisit(&(self)->fBase, slim_pix_nil, visit)
#define TSSLSessionCache_EndVisit(self, visit)		TSpecList_EndVisit(&(self)->fBase, visit)
#define TSSLSessionCache_VisitFirst(self, visit)	TSpecList_VisitFirst(&(self)->fBase, visit)
#define TSSLSessionCache_VisitLast(self, visit)		TSpecList_VisitLast(&(self)->fBase, visit)
#define TSSLSessionCache_VisitPrev(self, visit)		TSpecList_VisitPrev(&(self)->fBase, visit)
#define TSSLSessionCache_VisitNext(self, visit)		TSpecList_VisitNext(&(self)->fBase, visit)

#define TSSLSessionCache_IsFull(self)	((self)->fLimitSessions <= TSSLSessionCache_Length(self))

#ifdef SLIM_CONFIG_MULTITHREAD
#define SLIM_SSL_SESS_MUTEX_INIT(self)		{(self)->fMutex = slim_nil;}
#define SLIM_SSL_SESS_MUTEX_FIN(self)		{(self)->fMutex = slim_nil;}
#define SLIM_SSL_SESS_MUTEX_LOCK(self)		{if ((self)->fMutex) { SLIM_LOG_FUNCENTER(Mutex, Lock, (self)->fMutex, ("")); slimMutexLockPeer((self)->fMutex); SLIM_LOG_FUNCEXIT((""));} }
#define SLIM_SSL_SESS_MUTEX_UNLOCK(self)	{if ((self)->fMutex) { SLIM_LOG_FUNCENTER(Mutex, Unlock, (self)->fMutex, ("")); slimMutexUnlockPeer((self)->fMutex); SLIM_LOG_FUNCEXIT((""));} }
#else
#define SLIM_SSL_SESS_MUTEX_INIT(self)		{}
#define SLIM_SSL_SESS_MUTEX_FIN(self)		{}
#define SLIM_SSL_SESS_MUTEX_LOCK(self)		{}
#define SLIM_SSL_SESS_MUTEX_UNLOCK(self)	{}
#endif /* SLIM_CONFIG_MULTITHREAD */


static void
TSSLSessionCache_DeleteSession(TSSLSessionCache *self, slim_pix in_pix)
{
	TSSLSession *session;

	SLIM_ENTER(TSSLSessionCache_DeleteSession);
	SLIM_ASSERT(in_pix != slim_pix_nil);

	SLIM_SSL_DEBUG_SESS_NOTIFY_DELETE(self, in_pix);

	session = TSSLSessionCache_LocateItem(self, in_pix);
	if (session->fRecord.fCertList)
		slim_handle_free(session->fRecord.fCertList);
	if (session->fKey.fServerName)
		TString_Delete(session->fKey.fServerName);
	TSSLSessionCache_UnlocateItem(self, in_pix);

	TSpecList_Remove(&self->fBase, in_pix);
}


static slim_pix
TSSLSessionCache_NewSession(TSSLSessionCache *self, TString in_server_name, slim_int in_server_port)
{
	slim_pix pix;
	TSSLSession session;

	SLIM_ENTER(TSSLSessionCache_NewSession);

	if (TSSLSessionCache_IsFull(self)) {
		/* try to remove */
		pix = TSSLSessionCache_Last(self);
		if (pix == slim_pix_nil) {
			SLIM_SSL_DP(self->fClass, ("TSSLSessionCache_NewSession() : no more space"));
			return slim_pix_nil;
		}

		TSSLSessionCache_DeleteSession(self, pix);
	}

	slim_memset(&session, 0, sizeof(TSSLSession));

	session.fKey.fServerName = String_NewTS(in_server_name);
	if (session.fKey.fServerName == slim_nil)
		return slim_pix_nil;
	session.fKey.fServerPort = in_server_port;

	pix = TSpecList_Prepend(&self->fBase, &session);
	if (pix == slim_pix_nil) {
		TString_Delete(session.fKey.fServerName);
		return slim_pix_nil;
	}

#ifdef SLIM_CONFIG_SSL_DEBUG
	{
		slim_char *server_name;
		server_name = TString_Lock(in_server_name);
		SLIM_SSL_DP(self->fClass, ("TSSLSessionCache_NewSession() : Name = %s, Port = %d", server_name, in_server_port));
		TString_Unlock(in_server_name);
	}
#endif /* SLIM_CONFIG_SSL_DEBUG */

	SLIM_SSL_DEBUG_SESS_NOTIFY_NEW(self, pix);

	return pix;
}

static slim_pix
TSSLSessionCache_Find(TSSLSessionCache *self, TString in_name, slim_int in_port)
{
	slim_pix pix = slim_pix_nil;
	TSSLSession *session;
	TListVisit visit;

	SLIM_ENTER(TSSLSessionCache_Find);
	SLIM_ASSERT(in_name != slim_nil);

	if (TSSLSessionCache_BeginVisit(self, &visit)) {
		session = TSSLSessionCache_VisitFirst(self, &visit);
		while (session) {
			if (session->fKey.fServerPort == in_port &&
				TString_EqualTS(session->fKey.fServerName, in_name)) {
				/* find */
				pix = visit.fIndex;
				if (pix != TSSLSessionCache_First(self)) {
					/* move first */
					SLIM_SSL_DP(self->fClass, ("TSSLSessionCache_Find() : move first this session"));
					TSpecList_Unchain(&self->fBase, pix);
					TSpecList_ChainFirst(&self->fBase, pix);
				}

#ifdef SLIM_CONFIG_SSL_DEBUG
				{
					slim_char *name;
					name = TString_Lock(in_name);
					SLIM_SSL_DP(self->fClass, ("TSSLSessionCache_Find() : Name = %s, Port = %d", name, in_port));
					TString_Unlock(in_name);
				}
#endif /* SLIM_CONFIG_SSL_DEBUG */

				break;
			}
			session = TSSLSessionCache_VisitNext(self, &visit);
		}
		TSSLSessionCache_EndVisit(self, &visit);
	}

	return pix;
}


#ifdef SLIM_CONFIG_MULTITHREAD
static void
TSSLSessionCache_SetMutex(TSSLSessionCache *self, slim_opaque in_mutex)
{
	SLIM_ENTER(TSSLSessionCache_SetMutex);

	self->fMutex = in_mutex;
}
#endif /* SLIM_CONFIG_MULTITHREAD */


/*--------
	API
 --------*/

static void
TSSLSessionCache_Clear(TSSLSessionCache *self)
{
	slim_pix pix;

	SLIM_ENTER(TSSLSessionCache_Clear);

	if (!self->fInitialized)
		return;

	SLIM_SSL_SESS_MUTEX_LOCK(self);

	for (;;) {
		pix = TSSLSessionCache_First(self);
		if (pix == slim_pix_nil)
			break;
		TSSLSessionCache_DeleteSession(self, pix);
	}

	SLIM_SSL_SESS_MUTEX_UNLOCK(self);
}

static slim_bool
TSSLSessionCache_Initialize(TSSLSessionCache *self, TSSLClass *in_class)
{
	slim_bool ok;

	SLIM_ENTER(TSSLSessionCache_Initialize);

	SLIM_SSL_SESS_MUTEX_INIT(self);

	self->fClass = in_class;
	self->fLimitSessions = SLIM_SSL_LIMIT_SESSIONS;
	ok = TSpecList_Initialize(&self->fBase, sizeof(TSSLSession));
	if (!ok) {
		SLIM_SSL_SESS_MUTEX_FIN(self);
	}
	self->fInitialized = ok;

	return ok;
}

static void
TSSLSessionCache_Finalize(TSSLSessionCache *self)
{
	SLIM_ENTER(TSSLSessionCache_Finalize);

	if (!self->fInitialized)
		return;

	TSSLSessionCache_Clear(self);

	SLIM_SSL_SESS_MUTEX_FIN(self);

	TSpecList_Finalize(&self->fBase);
	self->fInitialized = slim_false;
}

static slim_int
TSSLSessionCache_Store(TSSLSessionCache *self, TSSLSessionDBKey *in_key, TSSLSessionDBRecord *in_record)
{
	slim_pix pix;
	slim_handle list;
	TSSLSession *session;

	SLIM_ASSERT(self->fInitialized);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_record != slim_nil);

	SLIM_SSL_SESS_MUTEX_LOCK(self);

	list = slim_handle_alloc(in_record->fCertListLen);
	if (list == slim_nil) {
		SLIM_SSL_SESS_MUTEX_UNLOCK(self);
		return SLIM_E_NOMEM;
	}

	slim_memcpy(slim_handle_locate(list), slim_handle_locate(in_record->fCertList), in_record->fCertListLen);
	slim_handle_unlocate(in_record->fCertList);
	slim_handle_unlocate(list);

	pix = TSSLSessionCache_Find(self, in_key->fServerName, in_key->fServerPort);
	if (pix == slim_pix_nil) {
		pix = TSSLSessionCache_NewSession(self, in_key->fServerName, in_key->fServerPort);
		if (pix == slim_pix_nil) {
			slim_handle_free(list);
			SLIM_SSL_SESS_MUTEX_UNLOCK(self);
			return SLIM_E_NOMEM;
		}
	}

	session = TSSLSessionCache_LocateItem(self, pix);
	if (session->fRecord.fCertList != slim_nil)
		slim_handle_free(session->fRecord.fCertList);
	session->fRecord = *in_record;
	session->fRecord.fCertList = list;
	TSSLSessionCache_UnlocateItem(self, pix);

	SLIM_SSL_DEBUG_SESS_NOTIFY_VERSION(self, pix);
	SLIM_SSL_DEBUG_SESS_NOTIFY_CIPHERSUITE(self, pix);
	SLIM_SSL_DEBUG_SESS_NOTIFY_USE(self, pix);
	SLIM_SSL_DEBUG_SESS_NOTIFY_CERT_VERIF_RESULT(self, pix);

	SLIM_SSL_SESS_MUTEX_UNLOCK(self);

	return SLIM_E_OK;
}

static slim_int
TSSLSessionCache_Fetch(TSSLSessionCache *self, TSSLSessionDBKey *in_key, TSSLSessionDBRecord *out_record)
{
	slim_pix pix;
	slim_handle list;
	TSSLSession *session;

	SLIM_ASSERT(self->fInitialized);
	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(out_record != slim_nil);

	SLIM_SSL_SESS_MUTEX_LOCK(self);

	pix = TSSLSessionCache_Find(self, in_key->fServerName, in_key->fServerPort);
	if (pix == slim_pix_nil) {
		SLIM_SSL_SESS_MUTEX_UNLOCK(self);
		return SLIM_E_NOTFOUND;
	}

	TSSLSessionCache_IncStatRefCnt(self, in_key->fServerName, in_key->fServerPort);

	session = TSSLSessionCache_LockItem(self, pix);
	SLIM_ASSERT(session->fRecord.fCertList != slim_nil);
	list = slim_handle_alloc(session->fRecord.fCertListLen);
	if (list != slim_nil) {
		slim_memcpy(slim_handle_locate(list), slim_handle_locate(session->fRecord.fCertList), session->fRecord.fCertListLen);
		slim_handle_unlocate(session->fRecord.fCertList);
		slim_handle_unlocate(list);
		*out_record = session->fRecord;
		out_record->fCertList = list;
	}
	TSSLSessionCache_UnlockItem(self, pix);

	SLIM_SSL_SESS_MUTEX_UNLOCK(self);

	return (list != slim_nil ? SLIM_E_OK : SLIM_E_NOMEM);
}

static void
TSSLSessionCache_Delete(TSSLSessionCache *self, TSSLSessionDBKey *in_key)
{
	slim_pix pix;

	SLIM_ASSERT(self->fInitialized);

	SLIM_SSL_SESS_MUTEX_LOCK(self);

	pix = TSSLSessionCache_Find(self, in_key->fServerName, in_key->fServerPort);
	if (pix != slim_pix_nil)
		TSSLSessionCache_DeleteSession(self, pix);

	SLIM_SSL_SESS_MUTEX_UNLOCK(self);
}


slim_int
TSSLSessionCache_LimitSessions(TSSLSessionCache *self)
{
	slim_int limit;

	if (!self->fInitialized)
		return 0;

	SLIM_SSL_SESS_MUTEX_LOCK(self);
	limit = self->fLimitSessions;
	SLIM_SSL_SESS_MUTEX_UNLOCK(self);

	return limit;
}


void
TSSLSessionCache_SetLimitSessions(TSSLSessionCache *self, slim_int in_limit)
{
	if (!self->fInitialized)
		return;

	SLIM_SSL_SESS_MUTEX_LOCK(self);
	self->fLimitSessions = in_limit;
	SLIM_SSL_SESS_MUTEX_UNLOCK(self);
}


/*----------
	Debug
 ----------*/
#ifdef SLIM_CONFIG_SSL_DEBUG

void
TSSLSessionCache_IncStatRefCnt(TSSLSessionCache *self, TString in_name, slim_int in_port)
{
	slim_pix pix;
	TSSLSession *session;
	
	if (!self->fInitialized)
		return;

	SLIM_SSL_SESS_MUTEX_LOCK(self);
	pix = TSSLSessionCache_Find(self, in_name, in_port);
	if (pix != slim_pix_nil) {
		session = TSSLSessionCache_LocateItem(self, pix);
		session->fStatRefCnt++;
		TSSLSessionCache_UnlocateItem(self, pix);
		SLIM_SSL_DEBUG_SESS_NOTIFY_STAT(self, pix);
	}
	SLIM_SSL_SESS_MUTEX_UNLOCK(self);
}


void
TSSLSessionCache_IncStatHitCnt(TSSLSessionCache *self, TString in_name, slim_int in_port)
{
	slim_pix pix;
	TSSLSession *session;
	
	if (!self->fInitialized)
		return;

	SLIM_SSL_SESS_MUTEX_LOCK(self);
	pix = TSSLSessionCache_Find(self, in_name, in_port);
	if (pix != slim_pix_nil) {
		session = TSSLSessionCache_LocateItem(self, pix);
		session->fStatHitCnt++;
		TSSLSessionCache_UnlocateItem(self, pix);
		SLIM_SSL_DEBUG_SESS_NOTIFY_STAT(self, pix);
	}
	SLIM_SSL_SESS_MUTEX_UNLOCK(self);
}

#endif /* SLIM_CONFIG_SSL_DEBUG */



/*=====================
	SSL Class Method
 =====================*/

/*----------
	Local
 ----------*/

/* prototype */
static TSSL TSSL_NextInstance(TSSL self);
static void TSSL_SetNextInstance(TSSL self, TSSL in_next);
static slim_int TSSL_Timeout(TSSL self);


static slim_bool
slim_ssl_currenttime(slim_time *out_time, slim_opaque in_aux)
{
	return slim_time_currenttime(out_time);
}


static void
SSL_AddInstance(TSSLClass *in_class, TSSL in_instance)
{
	if (in_class->fLastInstance == slim_nil) {
		SLIM_SSL_DP(in_class, ("SSL_AddInstance : add instance first, 0x%.8x", in_instance));
		in_class->fFirstInstance = in_instance;
		in_class->fLastInstance = in_instance;
	} else {
		SLIM_SSL_DP(in_class, ("SSL_AddInstance : add instance last, 0x%.8x, 0x%.8x", in_class->fLastInstance, in_instance));
		TSSL_SetNextInstance(in_class->fLastInstance, in_instance);
		in_class->fLastInstance = in_instance;
	}
}


static TSSL
SSL_RemoveInstance_(TSSLClass *in_class, TSSL in_instance)
{
	TSSL cur, prev, next;

	cur = in_class->fFirstInstance;
	prev = slim_nil;

	while (cur) {
		next = TSSL_NextInstance(cur);
		if (cur == in_instance) {
			if (prev) {
				SLIM_SSL_DP(in_class, ("SSL_RemoveInstance : remove instance, 0x%.8x, 0x%.8x, 0x%.8x", prev, cur, next));
				TSSL_SetNextInstance(prev, next);
			} else {
				SLIM_SSL_DP(in_class, ("SSL_RemoveInstance : remove instance first, 0x%.8x, 0x%.8x", cur, next));
				in_class->fFirstInstance = next;
			}

			if (in_class->fLastInstance == cur) {
				SLIM_SSL_DP(in_class, ("SSL_RemoveInstance : last, 0x%.8x -> 0x%.8x", in_class->fLastInstance, prev));
				in_class->fLastInstance = prev;
			}

			return cur;
		}
		prev = cur;
		cur = next;
	}

	return slim_nil;
}


static void
SSL_RemoveInstance(TSSLClass *in_class, TSSL in_instance)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	SSL_RemoveInstance_(in_class, in_instance);
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


static void
SSL_DeleteAllInstance(TSSLClass *in_class)
{
	TSSL instance;

	while (in_class->fFirstInstance) {
		instance = SSL_RemoveInstance_(in_class, in_class->fFirstInstance);	/* without mutex */
		if (instance)
			TSSL_Delete(instance);
	}
}


/*--------
	API
 --------*/

/*
	in_mem_buf is copied by TMemDBS_Initialise().
	Therefore caller need to free in_mem_buf.
*/
SLIM_API slim_bool
SSL_Initialize(TSSLClass *in_class, slim_int in_random_seed)
{
	enum {
		SLIM_SSL_INIT_ST_NONE,
		SLIM_SSL_INIT_ST_RANDOM,
		SLIM_SSL_INIT_ST_ROM_STORE,
		SLIM_SSL_INIT_ST_MEM_STORE,
		SLIM_SSL_INIT_ST_SESSION_CACHE,
		SLIM_SSL_INIT_ST_DONE
	} init_st;

	slim_int i;
	TCertDB *db;

	SLIM_ENTER(SSL_Initialize);

	init_st = SLIM_SSL_INIT_ST_NONE;
	db = &in_class->fCertDB;

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);

	/*== Initialize objects ==*/
	if (!TCryptRandom_Initialize(&in_class->fRandomGenerator, in_random_seed))
		goto fail;
	init_st = SLIM_SSL_INIT_ST_RANDOM;

	if (!TRomCertStore_Initialize(&in_class->fRomCertStore, SLIM_SSL_ROMSTORE_LIMIT_RECORDS))
		goto fail;
	init_st = SLIM_SSL_INIT_ST_ROM_STORE;

	if (!TMemCertStore_Initialize(&in_class->fMemCertStore, SLIM_SSL_MEMSTORE_LIMIT_RECORDS))
		goto fail;
	init_st = SLIM_SSL_INIT_ST_MEM_STORE;

	if (!TSSLSessionCache_Initialize(&in_class->fSessionCache, in_class))
		goto fail;
	init_st = SLIM_SSL_INIT_ST_SESSION_CACHE;

	TCertDB_Initialize(db);

	in_class->fSessionDB.fUserData = (slim_opaque)&in_class->fSessionCache;
	in_class->fSessionDB.fStoreProc = (TSSLSessionDBStoreProc)TSSLSessionCache_Store;
	in_class->fSessionDB.fFetchProc = (TSSLSessionDBFetchProc)TSSLSessionCache_Fetch;
	in_class->fSessionDB.fDeleteProc = (TSSLSessionDBDeleteProc)TSSLSessionCache_Delete;
	in_class->fSessionDB.fClearProc = (TSSLSessionDBClearProc)TSSLSessionCache_Clear;
	in_class->fSessionDB.fUnregisterProc = (TSSLSessionDBUnregisterProc)TSSLSessionCache_Finalize;

	in_class->fFirstInstance = in_class->fLastInstance = slim_nil;

	/*== Register certificate store ==*/
	TCertDB_RegisterStore(db, SLIM_CERT_STORE_TYPE_ROM, &in_class->fRomCertStore.fBase);
	TCertDB_RegisterStore(db, SLIM_CERT_STORE_TYPE_MEM, &in_class->fMemCertStore.fBase);

	/*== Set default values ==*/
	in_class->fFlag = (SLIM_SSL_DEFAULT_CONN_MODE | SLIM_SSL_DEFAULT_OPTION_FLAG);
	in_class->fCertCheckFlag = SLIM_SSL_DEFAULT_CERT_CHECK_FLAG;
	in_class->fCertLimitLen = SLIM_SSL_CERT_LIMIT_LEN;
	in_class->fCertChainLimitLen = SLIM_SSL_CERT_CHAIN_LIMIT_LEN;
	in_class->fTimeLimit[SLIM_SSL_TIMER_EVENT_CLIENT_HELLO] = SLIM_SSL_TIME_LIMIT_CLIENT_HELLO;
	in_class->fTimeLimit[SLIM_SSL_TIMER_EVENT_V3_CLIENT_FINISHED] = SLIM_SSL_TIME_LIMIT_V3_CLIENT_FINISHED;
	in_class->fTimeLimit[SLIM_SSL_TIMER_EVENT_V2_CLIENT_FINISH] = SLIM_SSL_TIME_LIMIT_V2_CLIENT_FINISH;
	in_class->fTimeLimit[SLIM_SSL_TIMER_EVENT_NO_CLIENT_CERT] = SLIM_SSL_TIME_LIMIT_NO_CLIENT_CERT;
	in_class->fTimeLimit[SLIM_SSL_TIMER_EVENT_CLIENT_CERT] = SLIM_SSL_TIME_LIMIT_CLIENT_CERT;
	for (i = 0; i < SLIM_ARRAYSIZE(cSlim_SSL2CipherSuitePref); ++i)
		in_class->fCipherSuitePref.fV2List[i] = (TSSLCipherSuite)cSlim_SSL2CipherSuitePref[i];
	for (i = 0; i < SLIM_ARRAYSIZE(cSlim_SSL3CipherSuitePref); ++i)
		in_class->fCipherSuitePref.fV3List[i] = (TSSLCipherSuite)cSlim_SSL3CipherSuitePref[i];
	in_class->fCipherSuitePref.fV2Size = SLIM_ARRAYSIZE(cSlim_SSL2CipherSuitePref);
	in_class->fCipherSuitePref.fV3Size = SLIM_ARRAYSIZE(cSlim_SSL3CipherSuitePref);

	in_class->fCertListVerifyProc = slim_nil;
	in_class->fCertListVerifyAux  = slim_nil;

	in_class->fServerCertConfirmProc = slim_nil;
	in_class->fClientCertSelectProc  = slim_nil;
	in_class->fPrivateKeyEncryptProc = slim_nil;
	in_class->fServerCertConfirmAux  = slim_nil;
	in_class->fClientCertSelectAux   = slim_nil;
	in_class->fPrivateKeyEncryptProc = slim_nil;
	in_class->fPrivateKeyEncryptAux  = slim_nil;

	in_class->fCurrentTimeProc = slim_ssl_currenttime;
	in_class->fCurrentTimeAux = slim_nil;

	in_class->fDeleteCallback = slim_nil;
	in_class->fDeleteCallbackAux = slim_nil;

	in_class->fNotifyStateProc = slim_nil;
	in_class->fNotifyStateAux = slim_nil;

	in_class->fTCPReadPeer = SLIM_SSL_DEFAULT_TCP_READ_PEER;
	in_class->fTCPWritePeer = SLIM_SSL_DEFAULT_TCP_WRITE_PEER;

	in_class->fHandleStateProc = iTSSL_HandleState;

	TCertDBManager_Initialize(&in_class->fCertDBManager, &in_class->fCertDB);

#ifdef SLIM_CONFIG_SSL_DEBUG
	in_class->fDebugPrintfProc = slim_nil;
	in_class->fDebugSockNotifyProc = slim_nil;
	in_class->fDebugSessNotifyProc = slim_nil;
	in_class->fDebugAlrtNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_SSL_DEBUG */

	SLIM_FROM_POP();

	SLIM_SSL_MUTEX_INIT(in_class);

	return slim_true;

fail:
	switch (init_st) {
	case SLIM_SSL_INIT_ST_MEM_STORE:
		TMemCertStore_Finalize(&in_class->fMemCertStore);
	case SLIM_SSL_INIT_ST_ROM_STORE:
		TRomCertStore_Finalize(&in_class->fRomCertStore);
	case SLIM_SSL_INIT_ST_RANDOM:
		TCryptRandom_Finalize(&in_class->fRandomGenerator);
	default:
		break;
	}

	SLIM_FROM_POP();
	return slim_false;
}


SLIM_API void
SSL_Finalize(TSSLClass* in_class)
{
	SLIM_ENTER(SSL_Finalize);

	SLIM_SSL_MUTEX_FIN(in_class);

	TCertDBManager_Finalize(&in_class->fCertDBManager);
	SSL_DeleteAllInstance(in_class);
	SSL_RegisterSessionDB(in_class, slim_nil, slim_nil);	/* unregister */
	TCertDB_Finalize(&in_class->fCertDB);
	TMemCertStore_Finalize(&in_class->fMemCertStore);
	TRomCertStore_Finalize(&in_class->fRomCertStore);
	TCryptRandom_Finalize(&in_class->fRandomGenerator);
}


SLIM_API slim_int
SSL_OpenCertDB(TSSLClass *in_class, TCertList *out_list)
{
	slim_int result;
	TCertDBManager *mgr;
	TCertList list;

	SLIM_ENTER(SSL_OpenCertDB);

	SLIM_SSL_MUTEX_LOCK(in_class);

	mgr = &in_class->fCertDBManager;

	if (out_list == slim_nil) {
		SLIM_ASSERT(slim_false);
		SLIM_SSL_MUTEX_UNLOCK(in_class);
		return SLIM_E_GENERIC;
	}

	result = TCertDBManager_OpenDB(mgr, SLIM_CERTSTORE_OPENMODE_RW);
	if (result != SLIM_E_OK) {
		SLIM_SSL_MUTEX_UNLOCK(in_class);
		return result;
	}

	result = TCertDBManager_MakeCertList(mgr, SLIM_CERT_TYPEFLAG_CERT, slim_true, &list);
	if (result != SLIM_E_OK) {
		TCertDBManager_CloseDB(mgr);
		SLIM_SSL_MUTEX_UNLOCK(in_class);
		return result;
	}

	*out_list = list;

	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return SLIM_E_OK;
}


SLIM_API void
SSL_CloseCertDB(TSSLClass *in_class, TCertList in_list)
{
	SLIM_ENTER(SSL_CloseCertDB);

	SLIM_ASSERT(in_list != slim_nil);

	SLIM_SSL_MUTEX_LOCK(in_class);
	TCertList_Delete(in_list);
	TCertDBManager_CloseDB(&in_class->fCertDBManager);
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


void
SSL_SetCertListVerifyProc(TSSLClass *in_class, TSSLCertListVerifyProc in_proc, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fCertListVerifyProc = in_proc;
	in_class->fCertListVerifyAux = in_aux;
	SLIM_SSL_MUTEX_LOCK(in_class);
}


SLIM_API void
SSL_SetServerCertConfirmProc(TSSLClass *in_class, TSSLServerCertConfirmProc in_confirm_proc, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fServerCertConfirmProc = in_confirm_proc;
	in_class->fServerCertConfirmAux = in_aux;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


SLIM_API void
SSL_SetClientCertSelectProc(TSSLClass *in_class, TSSLClientCertSelectProc in_select_proc, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fClientCertSelectProc = in_select_proc;
	in_class->fClientCertSelectAux = in_aux;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


SLIM_API void
SSL_SetPrivateKeyEncryptProc(TSSLClass *in_class, TSSLPrivateKeyEncryptProc in_proc, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fPrivateKeyEncryptProc = in_proc;
	in_class->fPrivateKeyEncryptAux = in_aux;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


void
SSL_SetCurrentTimeProc(TSSLClass *in_class, TSSLCurrentTimeProc in_time_proc, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fCurrentTimeProc = in_time_proc;
	in_class->fCurrentTimeAux = in_aux;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


void
SSL_SetDeleteCallback(TSSLClass *in_class, TSSLDeleteCallback in_callback, slim_opaque in_aux)
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fDeleteCallback = in_callback;
	in_class->fDeleteCallbackAux = in_aux;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


SLIM_API void
SSL_SetNotifyStateProc(TSSLClass *in_class, TSSLNotifyStateProc in_proc, slim_opaque in_aux)
{
	in_class->fNotifyStateProc = in_proc;
	in_class->fNotifyStateAux = in_aux;
}


SLIM_API slim_int
SSL_Timeout(TSSLClass *in_class)
{
	TSSL instance;
	slim_int timeout, time;

	SLIM_SSL_MUTEX_LOCK(in_class);

	timeout = SLIM_INT_MAX;
	instance = in_class->fFirstInstance;

	while (instance != slim_nil) {
		time = TSSL_Timeout(instance);
		if (timeout > time)
			timeout = time;
		instance = TSSL_NextInstance(instance);
	}

	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return (timeout < 0 ? 0 : timeout);
}


slim_int
SSL_Flag(TSSLClass *in_class, slim_int in_mask)
{
	slim_int flag;

	SLIM_ENTER(SSL_Flag);

	SLIM_SSL_MUTEX_LOCK(in_class);
	flag = SLIM_SSL_FLAG(in_class->fFlag, in_mask);
	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return flag;
}


SLIM_API void
SSL_SetFlag(TSSLClass *in_class, slim_int in_flag, slim_bool in_on)
{
	SLIM_ENTER(SSL_SetFlag);

	SLIM_SSL_MUTEX_LOCK(in_class);
	SLIM_SSL_SET_FLAG(in_class->fFlag, in_flag, in_on);
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


slim_int
SSL_CertCheckFlag(TSSLClass *in_class)
{
	slim_int flag;

	SLIM_ENTER(SSL_CertCheckFlag);

	SLIM_SSL_MUTEX_LOCK(in_class);
	flag = in_class->fCertCheckFlag;
	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return flag;
}


void
SSL_SetCertCheckFlag(TSSLClass *in_class, slim_int in_flag, slim_bool in_on)
{
	SLIM_ENTER(SSL_SetCertCheckFlag);

	SLIM_SSL_MUTEX_LOCK(in_class);
	SLIM_SSL_SET_FLAG(in_class->fCertCheckFlag, in_flag, in_on);
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


slim_int
SSL_CertChainLimitLen(TSSLClass *in_class)
{
	slim_int len;

	SLIM_ENTER(SSL_CertChainLimitLen);

	SLIM_SSL_MUTEX_LOCK(in_class);
	len = in_class->fCertChainLimitLen;
	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return len;
}


SLIM_API void
SSL_SetCertChainLimitLen(TSSLClass *in_class, slim_int in_len)
{
	SLIM_ENTER(SSL_SetCertChainLimitLen);

	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fCertChainLimitLen = in_len;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


slim_int
SSL_TimeLimit(TSSLClass *in_class, slim_int in_event)
{
	slim_int limit;

	SLIM_ENTER(SSL_TimeLimit);

	SLIM_SSL_MUTEX_LOCK(in_class);
	limit = in_class->fTimeLimit[in_event];
	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return limit;
}


SLIM_API void
SSL_SetTimeLimit(TSSLClass *in_class, slim_int in_event, slim_int in_limit)
{
	SLIM_ENTER(SSL_SetTimeLimit);

	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fTimeLimit[in_event] = in_limit;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


void
SSL_CipherSuitePref(TSSLClass *in_class, TSSLCipherSuitePref *out_pref)
{
	SLIM_ENTER(SSL_CipherSuitePref);

	SLIM_SSL_MUTEX_LOCK(in_class);
	slim_memcpy(out_pref, &in_class->fCipherSuitePref, sizeof(TSSLCipherSuitePref));
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


SLIM_API void
SSL_SetCipherSuitePref(TSSLClass *in_class, TSSLCipherSuitePref *in_pref)
{
	SLIM_ENTER(SSL_SetCipherSuitePref);

	SLIM_SSL_MUTEX_LOCK(in_class);
	slim_memcpy(&in_class->fCipherSuitePref, in_pref, sizeof(TSSLCipherSuitePref));
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


slim_int
SSL_CertLimitLen(TSSLClass *in_class)
{
	slim_int limit;

	SLIM_ENTER(SSL_CertLimitLen);

	SLIM_SSL_MUTEX_LOCK(in_class);
	limit = in_class->fCertLimitLen;
	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return limit;
}


SLIM_API void
SSL_SetCertLimitLen(TSSLClass *in_class, slim_int in_limit)
{
	SLIM_ENTER(SSL_SetCertLimitLen);

	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fCertLimitLen = in_limit;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


slim_int
SSL_LimitSessions(TSSLClass *in_class)
{
	SLIM_ENTER(SSL_LimitSessions);

	return TSSLSessionCache_LimitSessions(&in_class->fSessionCache);
}


void
SSL_SetLimitSessions(TSSLClass *in_class, slim_int in_limit)
{
	SLIM_ENTER(SSL_SetLimitSessions);

	TSSLSessionCache_SetLimitSessions(&in_class->fSessionCache, in_limit);
}


SLIM_API void
SSL_ClearSessionCache(TSSLClass *in_class)
{
	SLIM_ENTER(SSL_ClearSessionCache);

	if (in_class->fSessionDB.fClearProc != slim_nil)
		(*in_class->fSessionDB.fClearProc)(in_class->fSessionDB.fUserData);
}


void
SSL_SetHandleStateProc(TSSLClass *in_class, TSSLStateProc in_proc)
{
	SLIM_ENTER(SSL_SetHandleStateProc);

	if (in_proc == slim_nil)
		return;

	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fHandleStateProc = in_proc;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}


SLIM_API slim_int
SSL_RegisterSessionDB(TSSLClass *in_class, TSSLSessionDB *in_db, TSSLSessionDB *out_old)
{
	TSSLSessionDB db;

	SLIM_ENTER(SSL_RegisterSessionDB);

	if (in_db != slim_nil) {
		if (in_db->fStoreProc == slim_nil ||
			in_db->fFetchProc == slim_nil ||
			in_db->fDeleteProc == slim_nil ||
			in_db->fClearProc == slim_nil)
			return SLIM_E_INVAL;
	}

	db = in_class->fSessionDB;

	if (in_db != slim_nil)
		in_class->fSessionDB = *in_db;
	else
		slim_memset(&in_class->fSessionDB, 0, sizeof(TSSLSessionDB));

	if (db.fUnregisterProc != slim_nil)
		(*db.fUnregisterProc)(db.fUserData);

	return SLIM_E_OK;
}


SLIM_API slim_int
SSL_RegisterCertStore(TSSLClass *in_class, TCertStore *in_store)
{
	return TCertDB_RegisterStore(&in_class->fCertDB, SLIM_CERT_STORE_TYPE_EXT, in_store);
}


SLIM_API TSSL
SSL_New(TSSLClass *in_class, slim_int in_ssl_flag, slim_char *in_server_name, slim_int in_server_port)
{
	iTSSL *s;

	slim_int result;
	slim_bool full_duplex;

	slim_handle h = slim_nil;
	TSSLCipherContext h_ctx1 = slim_nil;
	TSSLCipherContext h_ctx2 = slim_nil;
	slim_vhandle r_buf = slim_nil;
	slim_vhandle w_buf = slim_nil;
	TString name = slim_nil;

	SLIM_ENTER(SSL_New);

	SLIM_SSL_MUTEX_LOCK(in_class);

	full_duplex = SLIM_SSL_CHECK_FLAG(in_ssl_flag, SLIM_SSL_FLAG_FULL_DUPLEX);

	SLIM_FROM_PUSH(SLIM_SSL_FROM_SSL);
	/* allocate handles and blocks */
	if ((h = slim_handle_zeroalloc(sizeof(iTSSL))) == slim_nil)
		goto error;
	if ((h_ctx1 = SSLCipherContext_New()) == slim_nil)
		goto error;
	if ((h_ctx2 = SSLCipherContext_New()) == slim_nil)
		goto error;
	if ((name = String_NewCS(in_server_name)) == slim_nil)
		goto error;
	if ((r_buf = slim_vhandle_alloc(SLIM_SSL_BUFFER_START_SIZE)) == slim_nil)
		goto error;
	if (full_duplex) {
		if ((w_buf = slim_vhandle_alloc(SLIM_SSL_BUFFER_START_SIZE)) == slim_nil)
			goto error;
	}

	s = slim_handle_lock(h);
	s->fClass = in_class;
	s->fNextInstance = slim_nil;
	s->fSelf = (TSSL)h;

	/* TCP Desc */
	s->fFd = -1;

	/* timer event */
	s->fTimerEvent = SLIM_SSL_TIMER_EVENT_NOTHING;

	/* name and port */
	s->fServerName = name;
	s->fServerPort = in_server_port;
	
	/* default state */
	s->fState = SLIM_SSL_ST_NOT_INITIALIZED;
	s->fStateFlag = SLIM_SSL_ST_FLAG_NONE;

	/* cipher context */
    s->fCWCipherCtx = h_ctx1;
    s->fSWCipherCtx = h_ctx2;
	
	/* buffer */
	s->fReadBuf.fHdl = r_buf;
	s->fWriteBuf.fHdl = (w_buf ? w_buf : r_buf);

	/* Handshake Message Digest */
	TMD_Initialize(&s->fHandshakeMessagesMD5, SLIM_CRYPT_MD_ALGO_MD5);
	TMD_Initialize(&s->fHandshakeMessagesSHA, SLIM_CRYPT_MD_ALGO_SHA1);

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Initialize(&s->fServerPublicKey);
#endif

	/* cert list verify hook */
	s->fCertListVerifyProc = in_class->fCertListVerifyProc;
	s->fCertListVerifyAux  = in_class->fCertListVerifyAux;

	/* server cert confirm proc */
	s->fServerCertConfirmProc = in_class->fServerCertConfirmProc;
	s->fServerCertConfirmAux  = in_class->fServerCertConfirmAux;

	/* client cert select proc */
	s->fClientCertSelectProc = in_class->fClientCertSelectProc;
	s->fClientCertSelectAux  = in_class->fClientCertSelectAux;

	/* private key encrypt proc */
	s->fPrivateKeyEncryptProc = in_class->fPrivateKeyEncryptProc;
	s->fPrivateKeyEncryptAux  = in_class->fPrivateKeyEncryptAux;

	/* current time proc */
	s->fCurrentTimeProc = in_class->fCurrentTimeProc;
	s->fCurrentTimeAux = in_class->fCurrentTimeAux;

	/* flag */
	if (SLIM_SSL_CHECK_FLAG(in_ssl_flag, SLIM_SSL_FLAG_CONN_MASK)) {
		s->fFlag = (SLIM_SSL_FLAG(in_ssl_flag, SLIM_SSL_FLAG_CONN_MASK) | 
					SLIM_SSL_FLAG(in_class->fFlag, SLIM_SSL_FLAG_OPT_MASK));
	} else {
		s->fFlag = in_class->fFlag;
	}
	SLIM_SSL_SET_FLAG(s->fFlag, SLIM_SSL_FLAG_FULL_DUPLEX, full_duplex);

	s->fHandleStateProc = in_class->fHandleStateProc;

	/* load session */
	result = iTSSL_LoadSession(s);
	if (result != SLIM_E_OK && result != SLIM_E_NOTFOUND) {
		slim_handle_unlock(h);
		goto error;
	}

	TCertDBManager_Initialize(&s->fCertDBManager, &in_class->fCertDB);

	slim_handle_unlock(h);
	SLIM_FROM_POP();

	SSL_AddInstance(in_class, (TSSL)h);

	SLIM_SSL_DP(in_class, ("SSL handshake state : SLIM_SSL_ST_NOT_INITIALIZED -- New"));
	SLIM_SSL_DP(in_class, ("SSL handshake state : Name = %s, Port = %d", in_server_name, in_server_port));

	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return (TSSL)h;

error:
	if (h)
		slim_handle_free(h);
	if (h_ctx1)
		TSSLCipherContext_Delete(h_ctx1);
	if (h_ctx2)
		TSSLCipherContext_Delete(h_ctx2);
	if (name)
		TString_Delete(name);
	if (r_buf)
		slim_vhandle_free(r_buf);
	if (w_buf)
		slim_vhandle_free(w_buf);

	SLIM_FROM_POP();

	SLIM_SSL_MUTEX_UNLOCK(in_class);

	return slim_nil;
}


/*----------
	Mutex
 ----------*/
#ifdef SLIM_CONFIG_MULTITHREAD

SLIM_API void
SSL_SetMutex(TSSLClass *in_class, 
			 slim_opaque in_mutex, slim_opaque in_cache_mutex, slim_opaque in_certdb_mutex)
{
	SLIM_ENTER(SSL_SetMutex);

	in_class->fMutex = in_mutex;
	TSSLSessionCache_SetMutex(&in_class->fSessionCache, in_cache_mutex);
	TCertDB_SetMutex(&in_class->fCertDB, in_certdb_mutex);
}

#endif /* SLIM_CONFIG_MULTITHREAD */


/*----------
	Debug
 ----------*/
#ifdef SLIM_CONFIG_SSL_DEBUG

SLIM_API void
SSL_SetDebugProc(TSSLClass *in_class, 
				 void (*in_printf_proc)(char *in_format, ...), 
				 void (*in_sock_notify_proc)(TSSLDebugSockNotify *in_notify), 
				 void (*in_sess_notify_proc)(TSSLDebugSessNotify *in_notify),
				 void (*in_alrt_notify_proc)(TSSLDebugAlrtNotify *in_notify))
{
	SLIM_SSL_MUTEX_LOCK(in_class);
	in_class->fDebugPrintfProc = in_printf_proc;
	in_class->fDebugSockNotifyProc = in_sock_notify_proc;
	in_class->fDebugSessNotifyProc = in_sess_notify_proc;
	in_class->fDebugAlrtNotifyProc = in_alrt_notify_proc;
	SLIM_SSL_MUTEX_UNLOCK(in_class);
}

#endif /* SLIM_CONFIG_SSL_DEBUG */



/*========================
	SSL Instance Method
 ========================*/

/*----------
	Local
 ----------*/

static TSSL
TSSL_NextInstance(TSSL self)
{
	iTSSL *iself;
	TSSL next_instance;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	next_instance = iself->fNextInstance;
	slim_handle_unlocate((slim_handle)self);

	return next_instance;
}


static void
TSSL_SetNextInstance(TSSL self, TSSL in_next)
{
	iTSSL *iself;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	iself->fNextInstance = in_next;
	slim_handle_unlocate((slim_handle)self);
}


static slim_int
TSSL_Timeout(TSSL self)
{
	iTSSL *iself;
	slim_int timeout = SLIM_INT_MAX;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	if (iself->fTimerEvent != SLIM_SSL_TIMER_EVENT_NOTHING) {
		SLIM_ASSERT(iself->fTimerEvent > SLIM_SSL_TIMER_EVENT_NOTHING);
		SLIM_ASSERT(iself->fTimerEvent < SLIM_SSL_TIMER_EVENTS);
		timeout = SSL_TimeLimit(iself->fClass, iself->fTimerEvent) - (slimGetTickCount() - iself->fStartTick);
		SLIM_SSL_DP(iself->fClass, ("TSSL_Timeout: Desc = %d, Event = %d, Timeout = %d", iself->fFd, iself->fTimerEvent, timeout));
	}
	slim_handle_unlocate((slim_handle)self);

	return timeout;
}


/*--------
	API
 --------*/

SLIM_API void
TSSL_Delete(TSSL self)
{
	iTSSL *iself;

	SLIM_ENTER(TSSL_Delete);

	iself = slim_handle_lock((slim_handle)self);

	SLIM_ASSERT(!SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));

	if (iself->fClass->fDeleteCallback)
		(*iself->fClass->fDeleteCallback)(self, iself->fClass->fDeleteCallbackAux);

	SSL_RemoveInstance(iself->fClass, self);	/* with mutex */

	TMD_Finalize(&iself->fHandshakeMessagesMD5);
	TMD_Finalize(&iself->fHandshakeMessagesSHA);

	/* server name */
	if (iself->fServerName)
		TString_Delete(iself->fServerName);

	/* cipher context */
	if (iself->fCWCipherCtx) {
		if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_CWCIPHERCTX_INITIALIZED)) {
			iTSSL_FinalizeCipherContext(iself, iself->fCWCipherCtx, &iself->fCurrentCWParams);
		}
		TSSLCipherContext_Delete(iself->fCWCipherCtx);
	}
	if (iself->fSWCipherCtx) {
		if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_SWCIPHERCTX_INITIALIZED)) {
			iTSSL_FinalizeCipherContext(iself, iself->fSWCipherCtx, &iself->fCurrentSWParams);
		}
		TSSLCipherContext_Delete(iself->fSWCipherCtx);
	}

	if (iself->fReadBuf.fHdl && iself->fReadBuf.fHdl != iself->fWriteBuf.fHdl)
		slim_vhandle_free(iself->fReadBuf.fHdl);
	if (iself->fWriteBuf.fHdl)
		slim_vhandle_free(iself->fWriteBuf.fHdl);

#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	TRSAPublicKey_Finalize(&iself->fServerPublicKey);
#endif
	if (iself->fCAList)
		slim_handle_free(iself->fCAList);
	if (iself->fServerCertList)
		TCertList_Delete(iself->fServerCertList);
	if (iself->fClientCertList)
		TCertList_Delete(iself->fClientCertList);
	if (iself->fClientCertSelectList)
		TClientCertList_Delete(iself->fClientCertSelectList);

	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_OPEN_CERTDB))
		TCertDBManager_CloseDB(&iself->fCertDBManager);

	TCertDBManager_Finalize(&iself->fCertDBManager);

	SLIM_SSL_DEBUG_SOCK_NOTIFY_DELETE(iself);

	slim_handle_unlock((slim_handle)self);

	slim_handle_free((slim_handle)self);
}


iTSSL *
TSSL_Lock(TSSL self)
{
	iTSSL *iself;

	iself = (iTSSL *)slim_handle_lock((slim_handle)self);
	iself->fReadBuf.fPtr = slim_vhandle_lock(iself->fReadBuf.fHdl);
	iself->fWriteBuf.fPtr = slim_vhandle_lock(iself->fWriteBuf.fHdl);

	return iself;
}


void
TSSL_Unlock(TSSL self)
{
	iTSSL *iself;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	slim_vhandle_unlock(iself->fReadBuf.fHdl);
	slim_vhandle_unlock(iself->fWriteBuf.fHdl);
	slim_handle_unlocate((slim_handle)self);
	slim_handle_unlock((slim_handle)self);
}


iTSSL *
TSSL_Locate(TSSL self)
{
	iTSSL *iself;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	iself->fReadBuf.fPtr = slim_vhandle_locate(iself->fReadBuf.fHdl);
	iself->fWriteBuf.fPtr = slim_vhandle_locate(iself->fWriteBuf.fHdl);

	return iself;
}


void
TSSL_Unlocate(TSSL self)
{
	iTSSL *iself;

	iself = (iTSSL *)slim_handle_locate((slim_handle)self);
	slim_vhandle_unlocate(iself->fReadBuf.fHdl);
	slim_vhandle_unlocate(iself->fWriteBuf.fHdl);
	slim_handle_unlocate((slim_handle)self);
	slim_handle_unlocate((slim_handle)self);
}


SLIM_API void
TSSL_SetFd(TSSL self, slim_int in_fd)
{
	iTSSL *s;

	s = TSSL_Locate(self);
	s->fFd = in_fd;
	SLIM_SSL_DEBUG_SOCK_NOTIFY_NEW(s);
	SLIM_SSL_DEBUG_SOCK_NOTIFY_STATE(s);
	TSSL_Unlocate(self);
}


void
TSSL_SetFlag(TSSL self, slim_int in_flag, slim_bool in_on)
{
	iTSSL *iself;

	iself = TSSL_Locate(self);
	SLIM_SSL_SET_FLAG(iself->fFlag, in_flag, in_on);
	TSSL_Unlocate(self);
}


slim_int
TSSL_GetFlag(TSSL self)
{
	slim_int flag;
	iTSSL *s;
	
	s = TSSL_Locate(self);
	flag = s->fFlag;
	TSSL_Unlocate(self);
	return flag;
}


slim_int
TSSL_StateFlag(TSSL self)
{
	slim_int flag;
	iTSSL *iself;

	iself = TSSL_Locate(self);
	flag = iself->fStateFlag;
	TSSL_Unlocate(self);

	return flag;
}


SLIM_API slim_int
TSSL_State(TSSL self)
{
	slim_int state;
	iTSSL *s;

	s = TSSL_Locate(self);
	state = s->fState;
	TSSL_Unlocate(self);
	return state;
}


/*
	slim_true  : sent or received an alert
	slim_false : no alert
*/
SLIM_API slim_bool
TSSL_Alert(TSSL self, TSSLAlert *out_alert)
{
	iTSSL *s;

	slim_bool result = slim_false;

	s = TSSL_Locate(self);
	if (s->fAlert.fDescription != SLIM_SSL_AD_NOTHING) {
		out_alert->fIsSent = s->fAlert.fIsSent;
		out_alert->fLevel = s->fAlert.fLevel;
		out_alert->fDescription = s->fAlert.fDescription;
		result = slim_true;
	}
	TSSL_Unlocate(self);

	return result;
}


SLIM_API void
TSSL_Version(TSSL self, TSSLVersion *out_version)
{
	iTSSL *iself;

	SLIM_ENTER(TSSL_Version);

	iself = TSSL_Locate(self);
	SLIM_ASSERT(iself->fState == SLIM_SSL_ST_DORMANT);
	out_version->fMajor = iself->fVersion.fMajor;
	out_version->fMinor = iself->fVersion.fMinor;
	TSSL_Unlocate(self);
}


SLIM_API void
TSSL_CipherSuite(TSSL self, TSSLCipherSuite *out_suite)
{
	iTSSL *iself;

	SLIM_ENTER(TSSL_CipherSuite);

	iself = TSSL_Locate(self);
	SLIM_ASSERT(iself->fState == SLIM_SSL_ST_DORMANT);
	*out_suite = iself->fCurrentSWParams.fCipherSuite;
	TSSL_Unlocate(self);
}


SLIM_API void
TSSL_SetServerCertConfirmProc(TSSL self, TSSLServerCertConfirmProc in_proc, slim_opaque in_aux)
{
	iTSSL *s;

	s = TSSL_Locate(self);
	s->fServerCertConfirmProc = in_proc;
	s->fServerCertConfirmAux  = in_aux;
	TSSL_Unlocate(self);
}


SLIM_API void
TSSL_SetClientCertSelectProc(TSSL self, TSSLClientCertSelectProc in_proc, slim_opaque in_aux)
{
	iTSSL *s;

	s = TSSL_Locate(self);
	s->fClientCertSelectProc = in_proc;
	s->fClientCertSelectAux  = in_aux;
	TSSL_Unlocate(self);
}


SLIM_API void
TSSL_SetPrivateKeyEncryptProc(TSSL self, TSSLPrivateKeyEncryptProc in_proc, slim_opaque in_aux)
{
	iTSSL *s;

	s = TSSL_Locate(self);
	s->fPrivateKeyEncryptProc = in_proc;
	s->fPrivateKeyEncryptAux  = in_aux;
	TSSL_Unlocate(self);
}


SLIM_API void
TSSL_SetCurrentTimeProc(TSSL self, TSSLCurrentTimeProc in_proc, slim_opaque in_aux)
{
	iTSSL *s;

	s = TSSL_Locate(self);
	s->fCurrentTimeProc = in_proc;
	s->fCurrentTimeAux = in_aux;
	TSSL_Unlocate(self);
}


SLIM_API slim_int
TSSL_Connect(TSSL self)
{
	slim_int status;

	SLIM_ENTER(TSSL_Connect);

	do {
		SLIM_LOG_FUNCENTER(TSSL, ConnectProgress, self, (""));
		status = TSSL_ConnectProgress(self);
		SLIM_LOG_FUNCEXIT(("res=%d", status));
	} while (status == SLIM_E_WOULDBLOCK);

	return status;
}


SLIM_API slim_int
TSSL_ConnectProgress(TSSL self)
{
	iTSSL *iself;
	slim_int prev_state;
	slim_int result = SLIM_E_WOULDBLOCK;

	SLIM_ENTER(TSSL_ConnectProgress);

	iself = TSSL_Lock(self);
	prev_state = iself->fState;
	if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_PANIC)) {
		result = iself->fAlertEcode;
		SLIM_ASSERT(result != SLIM_E_OK);
		SLIM_ASSERT(result != SLIM_E_WOULDBLOCK);
		SLIM_ASSERT(result != SLIM_E_IOSLEEP);
	} else if (SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG)) {
		result = SLIM_E_WOULDBLOCK;	/* Ugh!: should return SLIM_E_IOSLEEP? */
	} else {
		if (iself->fTimerEvent == SLIM_SSL_TIMER_EVENT_NOTHING || 
			SSL_TimeLimit(iself->fClass, iself->fTimerEvent) > slimGetTickCount() - iself->fStartTick) {
			SLIM_ASSERT(iself->fHandleStateProc != slim_nil);
			result = (*iself->fHandleStateProc)(iself);
		} else {
			SLIM_SSL_DEBUG_SOCK_NOTIFY_TIMER_TIMEDOUT(iself);
			result = SLIM_E_TIMEDOUT;
		}
	}
	if (iself->fClass->fNotifyStateProc != slim_nil && iself->fState != prev_state) {
		(*iself->fClass->fNotifyStateProc)(self, prev_state, iself->fState, iself->fClass->fNotifyStateAux);
	}
	TSSL_Unlock(self);

	/* 
		If iself->fState == DORMANT, return E_OK.
		If any errors have occured, return error-status.
		If iself->fState has progressed, return E_WOULDBLOCK.
	*/
	return result;
}


SLIM_API void
TSSL_ServerCertConfirm(TSSL self, slim_int in_verify_result, slim_bool in_confirm)
{
	slim_int alert, error;
	iTSSL *iself;
	
	iself = TSSL_Lock(self);

	SLIM_ASSERT(SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));

	if (!in_confirm) {
		/* set error code and alert description */
		if (in_verify_result & SLIM_CERT_E_DECODE) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_DECODE;
		} else if (in_verify_result & SLIM_CERT_E_BASIC_CONSTRAINTS) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_EXTENSION;
		} else if (in_verify_result & SLIM_CERT_E_KEY_USAGE) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_EXTENSION;
		} else if (in_verify_result & SLIM_CERT_E_SUBJ_ALT_NAME) {
			alert = SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE;
			error = SLIM_SSL_E_CERT_EXTENSION;
		} else if (in_verify_result & SLIM_CERT_E_BAD_CHAIN) {
			alert = SLIM_SSL_AD_CERTIFICATE_UNKNOWN;
			error = SLIM_SSL_E_CERT_VERIFY;
		} else if (in_verify_result & SLIM_CERT_E_VERIFY) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_VERIFY;
		} else if (in_verify_result & SLIM_CERT_E_UNSUPPORTED_EXTENSIONS) {
			alert = SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE;
			error = SLIM_SSL_E_CERT_EXTENSION;
		} else if (in_verify_result & SLIM_CERT_E_SIGN_ALGO) {
			alert = SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE;
			error = SLIM_SSL_E_CERT_VERIFY;
		} else if (in_verify_result & SLIM_CERT_E_NOISSUER) {
			alert = SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE;
			error = SLIM_SSL_E_CERT_NOISSUER;
		} else if (in_verify_result & SLIM_CERT_E_TRUST) {
			alert = SLIM_SSL_AD_UNSUPPORTED_CERTIFICATE;
			error = SLIM_SSL_E_CERT_VERIFY;
		} else if (in_verify_result & SLIM_CERT_E_ROOT_EXPIRED) {
			alert = SLIM_SSL_AD_CERTIFICATE_EXPIRED;
			error = SLIM_SSL_E_CERT_EXPIRED;
		} else if (in_verify_result & SLIM_CERT_E_INVALID_CN) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_VERIFY;
		} else if (in_verify_result & SLIM_CERT_E_EXPIRED) {
			alert = SLIM_SSL_AD_CERTIFICATE_EXPIRED;
			error = SLIM_SSL_E_CERT_EXPIRED;
		} else if (in_verify_result & SLIM_CERT_E_REVOKED) {
			alert = SLIM_SSL_AD_CERTIFICATE_REVOKED;
			error = SLIM_SSL_E_CERT_REVOKED;
		} else if (in_verify_result & SLIM_CERT_E_NOCRL) {
			alert = SLIM_SSL_AD_BAD_CERTIFICATE;
			error = SLIM_SSL_E_CERT_NOCRL;
		} else {
			alert = SLIM_SSL_AD_CERTIFICATE_UNKNOWN;
			error = SLIM_E_GENERIC;
		}
		if (iself->fVersion.fMajor == 3)
			(*iself->fAlertSet)(iself, alert, error);
		else
			(*iself->fAlertSet)(iself, SLIM_SSL_AD_V2_BAD_CERTIFICATE, error);
	} else {
		/* Set the flag, SLIM_SSL_FLAG_AUTHENTICATED_SERVER */
		SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_AUTHENTICATED_SERVER, slim_true);
		if (SLIM_SSL_CHECK_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_REMEMBER_CERT_ERR)) {
			/* authenticated, update acceptable verification result */
			iself->fCertVerifResult |= in_verify_result;
		}
	}

	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_false);

	TSSL_Unlock(self);
}


SLIM_API void
TSSL_ClientCertSelect(TSSL self, slim_int in_index)
{
	iTSSL *iself;
	TClientCertList list;
	
	iself = TSSL_Lock(self);

	SLIM_ASSERT(SLIM_SSL_CHECK_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG));

	list = iself->fClientCertSelectList;
	iself->fClientCertSelectList = slim_nil;

	SLIM_ASSERT(list);

	if (0 <= in_index && in_index < TClientCertList_Length(list)) {
		iself->fClientCertList = TClientCertList_CertPath(list, in_index);
		TClientCertList_SetCertPath(list, in_index, slim_nil);
	} else  if (SLIM_SSL_CLIENT_CERT_SEL_DEFAULT == in_index )
	{
		/*select corresponding certificate - missing matching cert to queried server*/
		slim_int i;
		slim_int cert_count =  TClientCertList_Length(list);
		for (i = 0; i < cert_count; ++i)
		{
			if(SLIM_CERT_E_OK == TClientCertList_VerificationResults(list,i))
			{
				iself->fClientCertList = TClientCertList_CertPath(list, i);
				TClientCertList_SetCertPath(list, i, slim_nil);
				i = cert_count;
			}
		}
	}
	else	
		if (in_index == SLIM_SSL_CLIENT_CERT_SEL_CANCEL) {
		/* do nothing */
	} else {
		/* Ugh!: generic error??? */
		if (iself->fVersion.fMajor == 3) {
			(*iself->fAlertSet)(iself, SLIM_SSL_AD_HANDSHAKE_FAILURE, SLIM_E_GENERIC);
		} else {
			SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_PANIC, slim_true);
			iself->fAlertEcode = SLIM_E_GENERIC;
		}
	}

	TClientCertList_Delete(list);

	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_false);

	TSSL_Unlock(self);
}


SLIM_API void
TSSL_PrivateKeyEncrypt(TSSL self, slim_byte *in_buf, slim_int in_len, slim_int in_result)
{
	iTSSL *iself;
	slim_byte *packer;

	iself = TSSL_Lock(self);

	SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_false);

	if (iself->fVersion.fMajor == 2) {
		/* SSLv2 */
		if (in_result == SLIM_E_OK) {
			if (iself->fWriteBuf.fOfs + iself->fWriteBuf.fLen + in_len > slim_vhandle_size(iself->fWriteBuf.fHdl)) {
				/* overflow */
				/* Ugh!: maximun length of record encrypted by stream cipher is about 32KB */
				SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_PANIC, slim_true);
				iself->fAlertEcode = SLIM_SSL_E_RECORD_LEN;
			}

			/* pack */
			packer = iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs + 4;
			slim_ssl_u16_to_ptr(packer, in_len);
			packer = iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs + iself->fWriteBuf.fLen;
			slim_memcpy(packer, in_buf, in_len);

			iself->fWriteBuf.fLen += in_len;
			iself->fWriteBuf.fCurLen = iself->fWriteBuf.fOfs + iself->fWriteBuf.fLen;
		} else {
			SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_PANIC, slim_true);
			iself->fAlertEcode = in_result;
		}
	} else {
		/* SSLv3.x */
		if (in_result == SLIM_E_OK) {
			if (iself->fWriteBuf.fCurLen + in_len + 6 > SLIM_SSL3_MAX_PLAIN_TXT_LEN) {
				/* overflow */
				(iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, SLIM_SSL_E_RECORD_LEN);
			}

			/* pack */
			packer = iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen + 1;

			slim_ssl_u24_to_ptr(packer, in_len + 2);
			packer += 3;
			slim_ssl_u16_to_ptr(packer, in_len);
			packer += 2;
			slim_memcpy(packer, in_buf, in_len);

			iTSSL3_HashHandshakeMessage(iself, iself->fWriteBuf.fPtr + iself->fWriteBuf.fCurLen, in_len + 6);

			iself->fWriteBuf.fLen = in_len + 6;
			iself->fWriteBuf.fCurLen += iself->fWriteBuf.fLen;
		} else {
			(*iself->fAlertSet)(iself, SLIM_SSL_AD_INTERNAL_ERROR, in_result);
		}
	}

	TSSL_Unlock(self);
}


/*
	Create server's chained list
*/
SLIM_API TCertList
TSSL_MakeServerCertList(TSSL self)
{
	iTSSL *iself;
	TCertList list;

	SLIM_ENTER(TSSL_MakeServerCertList);
	SLIM_ASSERT(self != slim_nil);

	iself = TSSL_Lock(self);

	if (iself->fState == SLIM_SSL_ST_DORMANT && 
		iself->fServerCertList != slim_nil) {
		list = TCertList_Clone(iself->fServerCertList);
	} else {
		/* fail to handshake or no server cert */
		list = slim_nil;
	}

	TSSL_Unlock(self);

	return list;
}


void
iTSSL_ClearSession(iTSSL *iself)
{
	SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_REUSE_SESSION, slim_false);
	iself->fSessionId.fLen = 0;
	iself->fCertVerifResult = SLIM_CERT_E_OK;
	if (iself->fServerCertList != slim_nil) {
		TCertList_Delete(iself->fServerCertList);
		iself->fServerCertList = slim_nil;
	}
}


slim_int
iTSSL_LoadSession(iTSSL *iself)
{
	slim_int err;
	slim_int version_flag;
	TCertList list;
	TSSLSessionDBKey key;
	TSSLSessionDBRecord *record;

	SLIM_INT_UNINITIALIZE(version_flag);

	SLIM_ENTER(iTSSL_LoadSession);

	if (iself->fClass->fSessionDB.fFetchProc == slim_nil)
		return SLIM_E_OK;

	record = slim_memory_zeroalloc(sizeof(*record));
	if (record == slim_nil)
		return SLIM_E_NOMEM;

	key.fServerName = iself->fServerName;
	key.fServerPort = iself->fServerPort;
	err = (*iself->fClass->fSessionDB.fFetchProc)(iself->fClass->fSessionDB.fUserData, &key, record);
	if (err != SLIM_E_OK) {
		slim_memory_free(record);
		return err;
	}

	err = SLIM_E_NOTFOUND;

	if (record->fMajorVersion == 0x03) {
		if (record->fMinorVersion == 0x00) {
			if (iTSSL_IsConnV3(iself)) {
				err = SLIM_E_OK;
				version_flag = SLIM_SSL_FLAG_CONN_V3;
			}
		} else {
			SLIM_ASSERT(record->fMinorVersion == 0x01);
			if (iTSSL_IsConnTLS(iself)) {
				err = SLIM_E_OK;
				version_flag = SLIM_SSL_FLAG_CONN_TLS;
			}
		}
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	} else {
		if (iTSSL_IsConnV2(iself)) {
			err = SLIM_E_OK;
			version_flag = SLIM_SSL_FLAG_CONN_V2;
		}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
	}

	if (err != SLIM_E_OK) {
		goto end;
	}

	if (record->fSessionIDLen <= 0) {
		/*
		 * Empty session ID.
		 * Don't reuse it.
		 */
		err = SLIM_E_NOTFOUND;
		goto end;
	}

	SLIM_ASSERT(iself->fServerCertList == slim_nil);
	list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
	if (list == slim_nil) {
		err = SLIM_E_NOMEM;
		goto end;
	}
	if (!TCertList_Deserialize(list, record->fCertList)) {
		TCertList_Delete(list);
		err = SLIM_E_NOMEM;
		goto end;
	}
	iself->fServerCertList = list;
	iself->fCertVerifResult = record->fCertVerifyResult;

	SLIM_SSL_DP(iself->fClass, ("iTSSL_LoadSession() : load session data to ssl socket"));

	slim_memcpy(iself->fSessionId.fData, record->fSessionID, record->fSessionIDLen);
	iself->fSessionId.fLen = record->fSessionIDLen;
	iself->fPendingSWParams.fCipherSuite = record->fCipherSuite;
	iself->fPendingCWParams.fCipherSuite = record->fCipherSuite;
	iself->fFlag = (iself->fFlag & ~SLIM_SSL_FLAG_CONN_MASK) | version_flag | SLIM_SSL_FLAG_REUSE_SESSION;

	if (record->fMajorVersion == 0x03) {
		slim_memcpy(iself->fMasterSecret.fData, record->u.V3.fMasterSecret, SLIM_SSL3_MS_SIZE);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	} else {
		slim_memcpy(iself->fMasterKey.fData, record->u.V2.fMasterKey, record->u.V2.fMasterKeyLen);
		iself->fMasterKey.fLen = record->u.V2.fMasterKeyLen;
		slim_memcpy(iself->fPendingCWParams.fIV.fData, record->u.V2.fKeyArg, record->u.V2.fKeyArgLen);
		iself->fPendingCWParams.fIV.fLen = record->u.V2.fKeyArgLen;
		iself->fPendingSWParams.fIV = iself->fPendingCWParams.fIV;
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
	}

end:
	slim_handle_free(record->fCertList);
	slim_memory_free(record);

	return err;
}


slim_int
iTSSL_SaveSession(iTSSL *iself)
{
	slim_int err;
	slim_handle list;
	TSSLSessionDBKey key;
	TSSLSessionDBRecord *record;

	SLIM_ENTER(iTSSL_SaveSession);

	if (iself->fClass->fSessionDB.fStoreProc == slim_nil)
		return SLIM_E_OK;

	record = slim_memory_alloc(sizeof(*record));
	if (record == slim_nil)
		return SLIM_E_NOMEM;

	list = TCertList_Serialize(iself->fServerCertList);
	if (list == slim_nil) {
		slim_memory_free(record);
		return SLIM_E_NOMEM;
	}


	SLIM_SSL_DP(iself->fClass, ("iTSSL_SaveSession() : save session"));

	record->fMajorVersion = iself->fVersion.fMajor;
	record->fMinorVersion = iself->fVersion.fMinor;
	slim_memcpy(record->fSessionID, iself->fSessionId.fData, iself->fSessionId.fLen);
	record->fSessionIDLen = iself->fSessionId.fLen;
	record->fCipherSuite = iself->fCurrentSWParams.fCipherSuite;
	if (iself->fVersion.fMajor == 0x03) {
		slim_memcpy(record->u.V3.fMasterSecret, iself->fMasterSecret.fData, SLIM_SSL3_MS_SIZE);
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
	} else {
		slim_memcpy(record->u.V2.fMasterKey, iself->fMasterKey.fData, iself->fMasterKey.fLen);
		record->u.V2.fMasterKeyLen = iself->fMasterKey.fLen;
		slim_memcpy(record->u.V2.fKeyArg, iself->fPendingCWParams.fIV.fData, iself->fPendingCWParams.fIV.fLen);
		record->u.V2.fKeyArgLen = iself->fPendingCWParams.fIV.fLen;
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
	}
	record->fCertList = list;
	record->fCertListLen = TCertList_SerializeSize(iself->fServerCertList);
	record->fCertVerifyResult = iself->fCertVerifResult;

	key.fServerName = iself->fServerName;
	key.fServerPort = iself->fServerPort;
	err = (*iself->fClass->fSessionDB.fStoreProc)(iself->fClass->fSessionDB.fUserData, &key, record);

	slim_handle_free(list);
	slim_memory_free(record);

	return err;
}


void
iTSSL_DeleteSession(iTSSL *iself)
{
	TSSLSessionDB *db;
	TSSLSessionDBKey key;

	db = &iself->fClass->fSessionDB;

	if (db->fDeleteProc == slim_nil)
		return;

	key.fServerName = iself->fServerName;
	key.fServerPort = iself->fServerPort;

	(*db->fDeleteProc)(db->fUserData, &key);
}

slim_int
iTSSL_VerifyCertList(iTSSL *iself, TCertList in_list)
{
	slim_int result;
	slim_char *server_name;
	slim_time time, *tm_ptr;
	slim_int check_flag;
	TCertDBManager *mgr;

	SLIM_ENTER(iTSSL_VerifyCertList);
	SLIM_ASSERT(TCertList_Length(in_list) > 0);

	mgr = &iself->fCertDBManager;
	check_flag = SSL_CertCheckFlag(iself->fClass);

	if (iself->fCurrentTimeProc)
		tm_ptr = ((*iself->fCurrentTimeProc)(&time, iself->fCurrentTimeAux) ? &time : slim_nil);
	else
		tm_ptr = slim_nil;

	server_name = TString_Lock(iself->fServerName);
	result = TCertDBManager_VerifyCertList(mgr, in_list, check_flag, server_name, tm_ptr);
	TString_Unlock(iself->fServerName); 

	if (iself->fCertListVerifyProc)
		result |= (*iself->fCertListVerifyProc)(in_list, iself->fCertListVerifyAux);

	return result;
}


slim_int
iTSSL_EncryptByPrivateKey(iTSSL *iself, TCertList in_list, 
						  slim_byte *in_buf, slim_int in_len, slim_byte *out_buf, slim_word *out_len)
{
	slim_opaque id;
	slim_int result;
	slim_int store_type;
	TCert *cert;
	TRSAPrivateKey pr_key;
	TCertFindInfo info;
	TCertStoreItem item;

	SLIM_ASSERT(TCertList_Type(in_list) == SLIM_CERTLIST_TYPE_CLIENT);
	SLIM_ASSERT(TCertList_CertType(in_list, 0) == SLIM_CERT_TYPE_CLIENT);

	slim_memset(&pr_key, 0, sizeof(TRSAPrivateKey));

	if (TCertList_BeginDecodeFirst(in_list, &cert) != SLIM_CERT_E_OK) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: no private key"));
		return SLIM_E_GENERIC;
	}

	info.fFrom = SLIM_CERT_TYPEFLAG_CLIENT;
	info.fKeyType = SLIM_CERT_KEYTYPE_CERT;
	info.fKey.uCert = cert;

	result = TCertDBManager_Find(&iself->fCertDBManager, &info, &store_type, &id);
	if (result != SLIM_E_OK) {
		if (result == SLIM_E_NOTFOUND)
			result = SLIM_E_GENERIC;
		goto end;
	}

	result = TCertDBManager_OpenItem(&iself->fCertDBManager, store_type, id, &item);
	if (result != SLIM_E_OK) {
		if (result == SLIM_E_NOTFOUND)
			result = SLIM_E_GENERIC;
		goto end;
	}

	if (item.fPrKey == slim_nil || item.fPrKeyLen <= 0) {
		SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: no private key"));
		result = SLIM_E_GENERIC;
	} 
#ifdef SLIM_CONFIG_CRYPT_USE_RSA
	else if ((item.fFlag & SLIM_CDBREC_FLAG_EXTRACTABLE_PRKEY) != 0) {
		TRSAPrivateKey_Initialize(&pr_key);
		if (!TRSAPrivateKey_Decode(&pr_key, item.fPrKey, item.fPrKeyLen)) {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: fail to decode private key"));
			result = SLIM_E_GENERIC;
		} else {
			if (TRSAPrivateKey_Encrypt(&pr_key, in_buf, in_len, out_buf, out_len) != SLIM_E_OK) {
				SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: fail to encrypt by private key"));
				result = SLIM_SSL_E_RSA;
			} else {
				result = SLIM_E_OK;
			}
		}
		TRSAPrivateKey_Finalize(&pr_key);
	} 
#endif
	else if (iself->fPrivateKeyEncryptProc != slim_nil) {
		/* callback */
		if ((*iself->fPrivateKeyEncryptProc)(iself->fSelf, item.fPrKey, item.fPrKeyLen, in_buf, in_len, iself->fPrivateKeyEncryptAux)) {
			SLIM_SSL_SET_FLAG(iself->fStateFlag, SLIM_SSL_ST_FLAG_WAIT_FOR_DIALOG, slim_true);
			result = SLIM_E_WOULDBLOCK;
		} else {
			SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: fail to callback"));
			result = SLIM_E_NOMEM;
		}
	} else {
		SLIM_SSL_DP(iself->fClass, ("iTSSL_EncryptByPrivateKey: no callback set..."));
		result = SLIM_E_GENERIC;
	}

	TCertDBManager_CloseItem(&iself->fCertDBManager, store_type, id, &item);

end:
	TCertList_EndDecode(in_list, cert);

	return result;
}


void
iTSSL_InitializeCipherContext(iTSSL *iself, TSSLCipherContext in_ctx, TSSLSecParams *in_params, slim_bool in_write)
{
	TSSLCipherAlgo cipher_algo;
	TSSLDigestAlgo digest_algo;
	slim_int md_algo;
	iTSSLCipherContext *cipher;
	TSymCipherInfo info;
	slim_bool ok;

	cipher_algo = TSSLCipherSuite_CipherAlgo(in_params->fCipherSuite);
	digest_algo = TSSLCipherSuite_DigestAlgo(in_params->fCipherSuite);

	info.fEncrypt = in_write;
	info.fKey = in_params->fCipherKey.fData;
	info.fKeyLen = in_params->fCipherKey.fLen;
	info.fIV = in_params->fIV.fData;
	info.fBlkSize = TSSLCipherAlgo_BlkSize(cipher_algo);

	cipher = TSSLCipherContext_Lock(in_ctx);

	/* Bulk Cipher */
	info.fAlgo = TSSLCipherAlgo_ID(cipher_algo);

	/* if send a unsupported cypher algorithm from server, 
	   don't call iTSSL3_ChangeReadCipherSpec().
	   Therefore TSymCipherInitialize() certainly return slim_true. */
	ok = TSymCipher_Initialize(&cipher->fBulkCipher, &info);
	SLIM_ASSERT(ok);

	/* MAC */
	md_algo = TSSLDigestAlgo_ID(digest_algo);
	if (md_algo != SLIM_CRYPT_MD_ALGO_NULL) {
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
		if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x01)		/* TLSv1 */
			TCryptHMAC_Initialize(&cipher->fMAC.uTLSv1, md_algo, in_params->fMACKey.fData, in_params->fMACKey.fLen);
		else if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x00)	/* SSLv3 */
			TSSLv3MAC_Initialize(&cipher->fMAC.uSSLv3, md_algo, in_params->fMACKey.fData, in_params->fMACKey.fLen);
#else
		if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x00)	/* SSLv3 */
			TSSLv3MAC_Initialize(&cipher->fMAC.uSSLv3, md_algo, in_params->fMACKey.fData, in_params->fMACKey.fLen);
#endif
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
		else {
			SLIM_ASSERT(iself->fVersion.fMajor == 0x02 && iself->fVersion.fMinor == 0x00);
			TSSLv2MAC_Initialize(&cipher->fMAC.uSSLv2, md_algo, info.fKey, info.fKeyLen);
		}
#endif /* SLIM_CONFIG_SSL_V2_SUPPORT */
	}

	TSSLCipherContext_Unlock(in_ctx);

	if (TSSLCipherAlgo_IsStream(cipher_algo))
		SLIM_SSL_SET_FLAG(iself->fFlag, SLIM_SSL_FLAG_OPT_AVOID_KNOWN_IV, slim_false);
}

void
iTSSL_FinalizeCipherContext(iTSSL *iself, TSSLCipherContext in_ctx, TSSLSecParams *in_params)
{
	TSSLDigestAlgo digest_algo;
	iTSSLCipherContext *cipher;

	digest_algo = TSSLCipherSuite_DigestAlgo(in_params->fCipherSuite);

	cipher = TSSLCipherContext_Lock(in_ctx);
	if (TSSLDigestAlgo_ID(digest_algo) != SLIM_CRYPT_MD_ALGO_NULL) {
#ifdef SLIM_CONFIG_CRYPT_USE_HMAC
		if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x01) {
			/* TLSv1 */
			TCryptHMAC_Finalize(&cipher->fMAC.uTLSv1);
		} else if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x00) {
			/* SSLv3 */
			TSSLv3MAC_Finalize(&cipher->fMAC.uSSLv3);
#else
		if (iself->fVersion.fMajor == 0x03 && iself->fVersion.fMinor == 0x00) {
				/* SSLv3 */
			TSSLv3MAC_Finalize(&cipher->fMAC.uSSLv3);
#endif
#ifdef SLIM_CONFIG_SSL_V2_SUPPORT
		} else {
			/* SSLv2 */
			TSSLv2MAC_Finalize(&cipher->fMAC.uSSLv2);
#endif
		}
	}
	TSymCipher_Finalize(&cipher->fBulkCipher);
	TSSLCipherContext_Unlock(in_ctx);
}

#endif /* SLIM_CONFIG_USE_SSL */
