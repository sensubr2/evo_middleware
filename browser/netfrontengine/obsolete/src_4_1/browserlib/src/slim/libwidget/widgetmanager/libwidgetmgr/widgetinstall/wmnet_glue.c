/*
 * wmnet_glue.c
 * Copyright (C) 2003-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#include <slim/libcore.h>
#include <slim/libinet.h>
#include <slim/ssl/ssl.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wmnet_glue.h>
#include <slim/widget/widgetmanager/libwidgetmgr/widgetinstall.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define WMNET_ASSERT(x)  SLIM_ASSERT(x)

/* Memory Control */
#ifdef JAM_TEST
#define jam_handle_alloc(size)        (TJltUnitTest_HandleAlloc(JltUnitTest_GetInstance(), (size)))
#define jam_handle_lock(h)            (TJltUnitTest_HandleLock(JltUnitTest_GetInstance(), (h)))
#define jam_handle_unlock(h)          (TJltUnitTest_HandleUnlock(JltUnitTest_GetInstance(), (h)))
#define jam_handle_locate(h)          (TJltUnitTest_HandleLocate(JltUnitTest_GetInstance(), (h)))
#define jam_handle_unlocate(h)        (TJltUnitTest_HandleUnlocate(JltUnitTest_GetInstance(), (h)))
#define jam_handle_free(h)            (TJltUnitTest_HandleFree(JltUnitTest_GetInstance(), (h)))
#define jam_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define jam_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define jam_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define jam_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define jam_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define jam_vhandle_free(h)           (slim_vhandle_free((h)))
#define jam_memory_alloc(size)        (TJltUnitTest_Malloc(JltUnitTest_GetInstance(), (size)))
#define jam_memory_realloc(ptr, size) (TJltUnitTest_Realloc(JltUnitTest_GetInstance(), (ptr), (size)))
#define jam_memory_free(ptr)          (TJltUnitTest_Free(JltUnitTest_GetInstance(), (ptr)))
#define jam_memory_zeroalloc(size)    (TJltUnitTest_ZeroMalloc(JltUnitTest_GetInstance(), (size)))
#else  /* !defined JAM_TEST */
#define jam_handle_alloc(size)        (slim_handle_alloc((size)))
#define jam_handle_lock(h)            (slim_handle_lock((h)))
#define jam_handle_unlock(h)          (slim_handle_unlock((h)))
#define jam_handle_locate(h)          (slim_handle_locate((h)))
#define jam_handle_unlocate(h)        (slim_handle_unlocate((h)))
#define jam_handle_free(h)            (slim_handle_free((h)))
#define jam_vhandle_alloc(size)       (slim_vhandle_alloc((size)))
#define jam_vhandle_lock(h)           (slim_vhandle_lock((h)))
#define jam_vhandle_unlock(h)         (slim_vhandle_unlock((h)))
#define jam_vhandle_locate(h)         (slim_vhandle_locate((h)))
#define jam_vhandle_unlocate(h)       (slim_vhandle_unlocate((h)))
#define jam_vhandle_free(h)           (slim_vhandle_free((h)))
#define jam_memory_alloc(size)        (slim_memory_alloc((size)))
#define jam_memory_realloc(ptr, size) (slim_memory_realloc((ptr), (size)))
#define jam_memory_free(ptr)          (slim_memory_free((ptr)))
#define jam_memory_zeroalloc(size)    (slim_memory_zeroalloc((size)))
#endif /* !defined JAM_TEST */

/* **************************************************************** */
/* Config                                                           */
/* **************************************************************** */
#define WMNET_WAIT_MILLIS  500
#define WMNET_MIN_TIME_LIMIT  28000

/* #define WMNET_CONFIG_USE_SERIAL 1 */ /* not implemented yet */
#ifdef WMNET_CONFIG_USE_SERIAL
#define WMNET_CONFIG_MAX_RETRY  5
#endif /* WMNET_CONFIG_USE_SERIAL */

#define WMNET_MAX_URL_LEN (1024)
#define WMNET_MAX_SECURITY_DOMAIN_LEN (64)

slim_bool
WMNet_CIOContext_Initialize(WMNetCIOContext out_c, WMNetCIOContext in_c, 
                            slim_int owner);

void
WMNet_CIOContext_Finalize(WMNetCIOContext in, slim_int owner);


/* **************************************************************** */
/* wmnet_redirect_t                                                 */
/* **************************************************************** */
typedef struct wmnet_redirect_reply_t {
  THTTPChannel fChannel;
  slim_int fMethod;
  TURLString fURL;
} wmnet_redirect_reply_t;


/* **************************************************************** */
/* wmnet_https_reply_t                                              */
/* **************************************************************** */
typedef struct wmnet_https_reply_t {
  TSSL fSSL;
  slim_opaque fAux;
  union {
    struct {
      TClientCertList fClientCertList;
    } client;
    struct {
      TCertList fCertList;
      slim_int fVerifyResult;
    } server;
  } u;
} wmnet_https_reply_t;


/* **************************************************************** */
/* wmnet_command_t                                                  */
/* **************************************************************** */
typedef struct wmnet_command_t {
  TWMNet fSelf;
  slim_int (*fCommandProc)(TWMNet self);
} wmnet_command_t;

static slim_int TWMNet_Rewait(TWMNet self);

#define TWMNetClass_AppendCommand(_cls, _self, _proc) \
do { \
  wmnet_command_t _cmd; \
  _cmd.fSelf = (_self); \
  _cmd.fCommandProc = (_proc); \
  TSpecList_Append(&(_cls)->fCommandList, &_cmd); \
} while (0)

#define TWMNetClass_MakeEmptyCommand(_cls) \
  TSpecList_MakeEmpty(&(_cls)->fCommandList)


/* **************************************************************** */
/* TWMNetClass                                                      */
/* **************************************************************** */
struct TWMNetClass_ {
  iWMNetCIOContext  fContext;
  TSpecList    fCommandList;
  /*TJam        *fJam;*/
  /*TJamTimer    fTimer;*/
  slim_bool      fPause;
  slim_bool      fSSLCacheFromBrowser;
};

#define WMNetClass_Alloc() ((TWMNetClass *)jam_memory_alloc(sizeof(TWMNetClass)))
#define TWMNetClass_Free(self) jam_memory_free(self)
#define TWMNetClass_Bzero(self) slim_memset(self, 0, sizeof(TWMNetClass))


/* **************************************************************** */
/* TWMNet                                                           */
/* **************************************************************** */
typedef struct iTWMNet_ {
  TWMNetClass     *fClass; /* not nil */
  TContentRequest   fRequest;
  TContent          fContent; /* {TWMNet:TContent:THTTPChannel}={1:1:1} */
  TCertList         fCertList;
  slim_int            fOffset;
  slim_int            fFlag; /* WMNET_FLAG_XXXX */
  WMNet_NotifyProc fNotifyProc;
  slim_opaque        fNotifyAux;
  WMNet_HttpsConfirmProc fHttpsConfirmProc;
  slim_opaque        fHttpsConfirmAux;
  WMNet_RedirectConfirmProc fRedirectConfirmProc;
  slim_opaque        fRedirectConfirmAux;
  slim_int            fOriginalStatusCode;
  slim_int            fWholeTimeout;
  slim_int            fMIMEType;
  slim_int            fSizeLimit;
  slim_int            fOperation; /* WMNET_OP_XXXX */
  wmnet_https_reply_t *fHttpsReply; /* not nil during SSL dialog */
#ifdef WMNET_CONFIG_USE_SERIAL
  slim_int            fRetryCount;
#endif /* WMNET_CONFIG_USE_SERIAL */
} iTWMNet;

#define TWMNet_Alloc() ((TWMNet)jam_handle_alloc(sizeof(iTWMNet)))
#define TWMNet_Free(self) jam_handle_free(self)
#define TWMNet_Lock(self) ((iTWMNet *)jam_handle_lock(self))
#define TWMNet_Unlock(self) jam_handle_unlock(self)
#define TWMNet_Locate(self) ((iTWMNet *)jam_handle_locate(self))
#define TWMNet_Unlocate(self) jam_handle_unlocate(self)

#define WMNET_FLAG_IgnoreContentType      0x00001
#define WMNET_FLAG_EnableRedirect         0x00002
#define WMNET_FLAG_EnableCheckSizeLimit   0x00004
#define WMNET_FLAG_DenyRelativeRedirect   0x00008
#define WMNET_FLAG_SSLTerminated          0x10000
#define WMNET_FLAG_NeedAuthDialog         0x20000

#define iTWMNet_CheckFlag(i, x) \
(WMNET_FLAG_##x == ((i)->fFlag & WMNET_FLAG_##x))
#define iTWMNet_SetFlag(i, x, v) (void)((i)->fFlag = \
(v) ? ((i)->fFlag | WMNET_FLAG_##x) : ((i)->fFlag & ~WMNET_FLAG_##x))

static void
wmnet_channel_enable_ssl_proc(THTTPChannel channel, slim_int enable);

/* **************************************************************** */
/* TWMNetClass_ImportAuthCache                                      */
/* **************************************************************** */
static void
TWMNetClass_ImportAuthCache(TWMNetClass *cls, TWMNetSession *in_session)
{
#ifdef JLT_CONFIG_PD_FOMA
  TFixedString host;
  slim_int port;
  THTTPStreamClass *strm_cls;
  TString path = slim_nil, user = slim_nil, pass = slim_nil, realm = slim_nil, 
    challenge = slim_nil;
  slim_split_ss ss[SLIM_SPLITURL_SPLITS];
  slim_pix pix;
  slim_char *dir, *dir_tail;
  slim_int dir_len;

  if (!in_session || !(in_session->fURL && 0 < in_session->fURLLen)
      || SLIM_HTTP_AUTH_TARGET_PAGE != in_session->fAuthTarget) {
    return;
  }
  slim_split_url_ss(in_session->fURL, in_session->fURLLen, ss);
  host = FixedString_NewSS(ss[SLIM_SPLITURL_HOST].s, 
                           ss[SLIM_SPLITURL_HOST].len);
  if (!host) {
    goto bailout;
  }
  dir = ss[SLIM_SPLITURL_PATH].s;
  dir_len = ss[SLIM_SPLITURL_PATH].len;
  dir_tail =  dir + ss[SLIM_SPLITURL_PATH].len - 1;
  while (SLIM_C('/') != *dir_tail) {
    dir_tail--, dir_len--;
  }
  path = String_NewSS(dir, dir_len);
  if (!path) {
    goto bailout;
  }
  if (in_session->fUser && 0 < in_session->fUserLen) {
    user = String_NewSS(in_session->fUser, in_session->fUserLen);
  } else {
    user = String_NewCS(SLIM_T(""));
  }
  if (!user) {
    goto bailout;
  }
  if (in_session->fPass && 0 < in_session->fPassLen) {
    pass = String_NewSS(in_session->fPass, in_session->fPassLen);
  } else {
    pass = String_NewCS(SLIM_T(""));
  }
  if (!pass) {
    goto bailout;
  }
  if (in_session->fRealm && 0 < in_session->fRealmLen) {
    realm = String_NewSS(in_session->fRealm, in_session->fRealmLen);
  } else {
    realm = String_NewCS(SLIM_T(""));
  }
  if (!realm) {
    goto bailout;
  }
  if (in_session->fChallenge && 0 < in_session->fChallengeLen) {
    challenge = String_NewSS(in_session->fChallenge,in_session->fChallengeLen);
    if (!challenge) {
      goto bailout;
    }
#if 0 /* for debug */
  } else if (SLIM_HTTP_AUTH_TYPE_BASIC == in_session->fAuthType) {
    slim_char s[256];
    slim_int offset = 0;
    slim_memcpy(&s[offset], SLIM_T("realm=\""), 7);
    offset += 7;
    slim_memcpy(&s[offset], in_session->fRealm, in_session->fRealmLen);
    offset += in_session->fRealmLen;
    slim_memcpy(&s[offset], SLIM_T("\""), 2); /* includes NULL */
    challenge = String_NewSS(s, offset + 1); /* !includes NULL */
#endif
  } else {
    challenge = String_NewCS(SLIM_T(""));
  }

  strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  if (0 < ss[SLIM_SPLITURL_PORT].len) {
    port = slim_ss_atoui(ss[SLIM_SPLITURL_PORT].s, ss[SLIM_SPLITURL_PORT].len, 
                         slim_nil, slim_nil);
  } else if (slim_ss_istreq_cs(ss[SLIM_SPLITURL_SCHEME].s,
                               ss[SLIM_SPLITURL_SCHEME].len,
                               SLIM_T("https:"))) {
    port = strm_cls->fHTTPSPort;
  } else {
    port = strm_cls->fHTTPPort;
  }

  pix = THTTPAuthCache_SetUserPassX
    (&strm_cls->fAuthCache, SLIM_HTTP_AUTH_TARGET_PAGE, in_session->fAuthType,
     host, port, user, pass, path, realm, challenge, slim_true, slim_true);

  if (pix && in_session->fNonce && 0 < in_session->fNonceLen) {
    slim_split_ss nonce;
    nonce.s = in_session->fNonce;
    nonce.len = in_session->fNonceLen;
    THTTPAuthCache_SetNextNonce(&strm_cls->fAuthCache, pix, &nonce);
  }
  return;

 bailout:
  if (host) {
    TFixedString_Delete(host);
  }
  if (user) {
    TString_Delete(user);
  }
  if (pass) {
    TString_Delete(pass);
  }
  if (realm) {
    TString_Delete(realm);
  }
#endif /* JLT_CONFIG_PD_FOMA */
}

/* **************************************************************** */
/* TWMNetClass_SSLSession_Clear                                     */
/* **************************************************************** */
static void
TWMNetClass_SSLSession_Clear(TSSLSession *self)
{
	if (self->fKey.fServerName) {
		TString_Delete((TFixedString)self->fKey.fServerName);
	}
	if (self->fRecord.fCertList) {
		slim_handle_free(self->fRecord.fCertList);
	}
	slim_memset(self, 0, sizeof(TSSLSession));
}

/* **************************************************************** */
/* TWMNetClass_SSLSession_Deserialize                               */
/* **************************************************************** */
static slim_int
TWMNetClass_SSLSession_Deserialize(TSSLSession *self, slim_byte *in_buf, slim_int in_buf_len)
{
	slim_char *ptr = in_buf;
	slim_int len;
	slim_handle hdl;
	slim_char *buf;

	/* ServerName Length */
	len = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* ServerName */
	self->fKey.fServerName = (TString)String_NewSS(ptr, len);
	ptr += len;

	/* ServerPort */
	self->fKey.fServerPort = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* MajorVersion / MinorVersion */
	self->fRecord.fMajorVersion = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);
	self->fRecord.fMinorVersion = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* SessionID Length / SessionID */
	len = SLIM_SSL_MAX_SESSION_ID_LEN;
	slim_memcpy(self->fRecord.fSessionID, ptr, len);
	ptr += len;
	self->fRecord.fSessionIDLen = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* CipherSuite */
	len = sizeof(TSSLCipherSuite);
	slim_memcpy(&self->fRecord.fCipherSuite, ptr, len);
	ptr += len;

	/* CertListLen */
	len = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* CertList */
	self->fRecord.fCertListLen = len ;
	hdl = slim_handle_alloc(len);
	buf = slim_handle_locate(hdl);
	slim_memcpy(buf, ptr, len);
	ptr += len;
	slim_handle_unlocate(hdl);
	self->fRecord.fCertList = hdl;

	/* CertVerifyResult */
	self->fRecord.fCertVerifyResult = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);

	/* Union:V2Secret/V3Secret */
	len = sizeof(self->fRecord.u);
	slim_memcpy(&self->fRecord.u, ptr, len);
	ptr += len;

#ifdef SLIM_CONFIG_SSL_DEBUG
	/* StatRefCnt/StatHitCnt */
	self->fStatRefCnt = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);
	self->fStatHitCnt = SLIM_PEEK_32_NE_UA(ptr);
	ptr += sizeof(slim_int);
#endif /* SLIM_CONFIG_SSL_DEBUG */

	if (((slim_int)ptr - (slim_int)in_buf) > in_buf_len) {
		TWMNetClass_SSLSession_Clear(self);
		return -1;
	}

	return (slim_int)ptr - (slim_int)in_buf;
}

/* **************************************************************** */
/* TWMNetClass_ImportSSLSessionCache                                */
/* **************************************************************** */
static void
TWMNetClass_ImportSSLSessionCache(TWMNetClass *cls,
                                   slim_byte *in_session, 
                                   slim_int in_session_len)
{
  TSSLSession session;
  TSSLSessionCache *sslcache = &cls->fContext.fSSLClass->fSessionCache;

  if (!in_session || in_session_len <= 0) {
    return;
  }
  if (0 < TWMNetClass_SSLSession_Deserialize(&session, in_session, in_session_len)) {
    cls->fSSLCacheFromBrowser = slim_true;
    TSpecList_Prepend(&sslcache->fBase, &session);
  } 
}


/* **************************************************************** */
/* wmnet_channel_current_length                                     */
/* **************************************************************** */
static slim_int 
wmnet_channel_current_length(THTTPChannel channel)
{
  iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
  slim_int current_len = 
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
    (ichannel->fStream && 0 == (XXX_WM_SLIM_HTTP_STREAM_FLAG_ENCODED 
                                & THTTPStream_GetFlag(ichannel->fStream)))
    ? THTTPStream_GetEntityLength(ichannel->fStream) : 
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION  */
    XXX_WM_iTHTTPChannel_GetSpec(ichannel, CurrentLength);
  THTTPChannel_Unlocate(channel);
  return current_len;
}


/* **************************************************************** */
/* wmnet_channel_origin_length                                      */
/* **************************************************************** */
static slim_int 
wmnet_channel_origin_length(THTTPChannel channel)
{
  iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
  slim_int origin_len = 
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
    (ichannel->fStream && 0 == (XXX_WM_SLIM_HTTP_STREAM_FLAG_ENCODED 
                                & THTTPStream_GetFlag(ichannel->fStream)))
    ? THTTPStream_GetContentLength(ichannel->fStream) :
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
    XXX_WM_iTHTTPChannel_GetSpec(ichannel, OriginLength);
  THTTPChannel_Unlocate(channel);
  return origin_len;
}


/* **************************************************************** */
/* wmnet_channel_content                                            */
/* **************************************************************** */
static slim_vhandle
wmnet_channel_content(THTTPChannel channel)
{
  slim_vhandle content_vh;
  iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
  content_vh = XXX_WM_iTHTTPChannel_GetSpec(ichannel, Content);
  THTTPChannel_Unlocate(channel);
  return content_vh;
}


/* **************************************************************** */
/* wmnet_redirect_reply                                             */
/* **************************************************************** */
static void
wmnet_redirect_reply(slim_int in_reply_arg)
{
  wmnet_redirect_reply_t *reply_arg = (wmnet_redirect_reply_t *)in_reply_arg;
  WMNET_ASSERT( in_reply_arg );
  if (reply_arg) { /* ZZZ I am afraid of a crash by removing this */
    THTTPChannel_ConfirmRedirectDialog(reply_arg->fChannel, 
                                       reply_arg->fMethod, 
                                       reply_arg->fURL);
    TURLString_Delete(reply_arg->fURL);
    jam_memory_free(reply_arg);
  }
}


/* **************************************************************** */
/* wmnet_redirect_is_relative_path                                  */
/* **************************************************************** */
static slim_bool
wmnet_redirect_is_relative_path(THTTPChannel in_channel)
{
  /* 
   * 2005/10/26 irie
   * doja_std-4133 
   * to reject relative path in location header 
   * code is copied from step3 GPRS3_RedirectCallback()
   * core-bug canditate : in_new_url is absolute URL 
   *                      when Location header URL is relative
   */
  slim_split_ss url_ss[SLIM_SPLITURL_SPLITS];
  slim_split_ss ss[3];
  slim_int header_len;
  slim_vhandle header;
  slim_byte *pheader;
  iTHTTPChannel *ichannel = THTTPChannel_Lock(in_channel);
  slim_bool retval = slim_false;

  header_len = THTTPStream_GetResponseHeaderLength(ichannel->fStream);
  header = THTTPStream_GetResponseHeader(ichannel->fStream);
  pheader = slim_vhandle_lock(header);
  SLIM_ASSERT(pheader != slim_nil);
  SLIM_SPLIT_SS_SET(ss[0], pheader, header_len);
  if (slim_inet_split_header_id(ss, SLIM_HTTPHDR_LOCATION)) {
    slim_split_url_ss(ss[1].s, ss[1].len, url_ss);
    /* scheme check (might have to keep even after core-bug is fixed) */
    retval = (!slim_ss_istreq_cs(url_ss[SLIM_SPLITURL_SCHEME].s, 
                                 url_ss[SLIM_SPLITURL_SCHEME].len, 
                                 SLIM_T("http:"))
              && !slim_ss_istreq_cs(url_ss[SLIM_SPLITURL_SCHEME].s, 
                                    url_ss[SLIM_SPLITURL_SCHEME].len, 
                                    SLIM_T("https:")) );
  }
  slim_vhandle_unlock(header);
  THTTPChannel_Unlock(in_channel);
  return retval;
}


/* **************************************************************** */
/* wmnet_redirect_cb                                                */
/* **************************************************************** */
static slim_int
wmnet_redirect_cb(THTTPChannel in_channel, slim_int in_status_code, 
                   slim_int in_content_by, slim_int in_method, 
                   TURLString in_url, TURLString in_new_url, 
                   slim_opaque in_aux)
{
  /*TJam *jam;*/
  TWMNet self;
  iTWMNet *iself;
  wmnet_redirect_reply_t *reply_arg;
  slim_int retval;
  
  /*jam = ((TWMNetClass *)in_aux)->fJam;*/
  self = (TWMNet) THTTPChannel_Locate(in_channel)->fUserData;
  THTTPChannel_Unlocate(in_channel);
  iself = TWMNet_Lock(self);
  if (iTWMNet_CheckFlag(iself, EnableRedirect)) {
    if (iTWMNet_CheckFlag(iself, DenyRelativeRedirect)
        && wmnet_redirect_is_relative_path(in_channel)) {
      retval = SLIM_HTTP_E_REDIRECT_FORMAT;
      goto bailout;
    }
    reply_arg = 
      (wmnet_redirect_reply_t *)jam_memory_alloc(sizeof(wmnet_redirect_reply_t));
    if (!reply_arg) {
      retval = SLIM_E_NOMEM;
      goto bailout;
    }
    reply_arg->fChannel = in_channel;
    reply_arg->fMethod = in_method;
    reply_arg->fURL = URLString_NewUS(in_new_url);
    WMNET_ASSERT( slim_nil != reply_arg->fURL );
    if (iself->fRedirectConfirmProc 
        && !(*iself->fRedirectConfirmProc)(iself->fRedirectConfirmAux, 
                                           wmnet_redirect_reply, 
                                           (slim_int)reply_arg, in_status_code)) {
      TURLString_Delete(reply_arg->fURL);
      jam_memory_free(reply_arg);
      retval = SLIM_E_GENERIC;
    }
    retval = SLIM_E_OK;
  } else {
    retval = SLIM_HTTP_E_REDIRECT_CANCELED;
  }
 bailout:
  TWMNet_Unlock(self);
  return retval;
}


/* **************************************************************** */
/* wmnet_channel_notify                                             */
/* **************************************************************** */
static void
wmnet_channel_notify(THTTPChannel channel, slim_int result)
{
  iTHTTPChannel *ichannel;
  TWMNet self;

  ichannel = THTTPChannel_Lock(channel);
  self = (TWMNet)ichannel->fUserData;
  SLIM_DP(("[wmnet] STATUS: notify ch=%x self=%x result=%d", 
             channel, self, result));

  if (TWMNet_NULL != self) {
    iTWMNet *iself;
    slim_int rescode, errcode;
    slim_bool notify;
    
    iself = TWMNet_Lock(self);
    rescode = TContent_StatusCode(iself->fContent);
    errcode = XXX_WM_TContentSpec_ErrorCode(ichannel->fContentSpec);
/*    SLIM_DP(("[wmnet] STATUS: notify: res=%d err=%d(%s)", rescode, 
               errcode, dbg_slim_http_error(errcode))); LATER */
    notify = (iself->fNotifyProc) ? slim_true : slim_false ;
    if (WMNET_RESULT_CLOSED == result) {
      /* fixes jvlite2_we-744: notify inflated (2005/09/18 harasima) */
      if (ichannel->fLastSentState < SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED
          && SLIM_POLL_DONE == ichannel->fResult && notify) {
        (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, 
                              WMNET_RESULT_OK_CONTENT, rescode);
      }
      /* fixes EXTpr09355 (2004/10/22 harasima) */
      if (1 == iself->fClass->fContext.fChannelClass->fHTTPStreams) {
/*        jvSetUIGuidancePeer(JV_UIGUIDANCE_LOADING, JV_UIGUIDANCE_STATE_OFF); LATER
        jvNotifyStatePeer_HTTP_STOPPED(); */
        if (SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
/*          jvNotifyStatePeer_HTTPS_STOPPED();*/
        }
      }
      if (iself->fHttpsReply) {
        /*
         * Since SSL close could happen during HTTPS confirm dialog,
         * set nil not to access fSSL. (2005/08/03 harasima)
         */
        iself->fHttpsReply->fSSL = slim_nil; 
      }
      ichannel->fUserData = (slim_opaque)TWMNet_NULL;
      if (SLIM_E_OK != errcode) {
        switch (errcode) {
        case SLIM_HTTP_E_REDIRECT_CANCELED:
        case SLIM_HTTP_E_REDIRECT_FORMAT:
        case SLIM_CONTENT_E_TOOMANYREDIRECT: /* doja_std-4133 */
          result = WMNET_RESULT_CLOSED;
          break;
        case SLIM_HTTP_E_AUTH_UNKNOWN:
          result = WMNET_RESULT_AUTH_UNKNOWN; 
          break;
        case SLIM_HTTP_E_SSL_CONNECT:
        case SLIM_HTTP_E_SSL_HANDSHAKE:
        case SLIM_HTTP_E_SSL_READ:
        case SLIM_HTTP_E_SSL_WRITE:
          if (iTWMNet_CheckFlag(iself, SSLTerminated)) {
            result = WMNET_RESULT_SSL_TERMINATED; 
          } else {
            result = WMNET_RESULT_SSL_ERROR; 
          }
          break;
        case SLIM_HTTP_E_DNS_TIMEDOUT:
        case SLIM_HTTP_E_REQTIMEDOUT:
        case SLIM_HTTP_E_RSPTIMEDOUT: 
          if (SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID &&
              SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING <= ichannel->fLastSentState) {
            result = WMNET_RESULT_SSL_ERROR;
          } else {
            if (errcode == SLIM_HTTP_E_REQTIMEDOUT) {
              result = WMNET_RESULT_REQUEST_TIMEOUT;
            } else {
              result = WMNET_RESULT_ERROR;
            }
          }
          break;
        default:
          result = WMNET_RESULT_ERROR;
        }
      /*
       * doja_std-3027(DJ15NonTCK J022_0302_0202):
       * when 301/302 is notified at recv_header(), jaminstall calls close(),
       * but do not have to notify again. (2004/09/28 harasima)
       * doja_std-3069:
       * i fixed not to notify error twice time at doja_std-3027, 
       * but it must apply only for redirect error. (2004/10/24 harasima)
       * When error happened after redirection, the error must be notified 
       * without fail. (2005/08/16 shibata/makise)
       */
      } else if (wmnet_status_redirect(rescode) 
                 && iTWMNet_CheckFlag(iself, EnableRedirect)) {
        notify = slim_false;
      } 
    } else if (SLIM_HTTP_E_AUTH_UNKNOWN == errcode) {
      /* fixes doja_std-3552 (2005/01/12 harasima) */
      result = WMNET_RESULT_AUTH_UNKNOWN; 
    }
    if (!iTWMNet_CheckFlag(iself, NeedAuthDialog)
        && (iTHTTPChannel_IsWaitforRedirectDialog(ichannel)
            || iTHTTPChannel_IsRedirect(ichannel))) {
      if (WMNET_RESULT_CLOSED == result) {
        /*
         * Since this channel will be released in TContentSpec_Reopen,
         * we need re-bind TWMNet and THTTPChannel and THTTPStream later
         * (2004/06/12 harasima)
         */
        TWMNetClass_AppendCommand(iself->fClass, self, TWMNet_Rewait);
        iself->fOriginalStatusCode = rescode;
        SLIM_DP(("[wmnet] STATUS: notify: rewait later"));
      }
      notify = slim_false; /* whenever a channel is redirecting, donot notify */
    }
    if (notify) {
      (*iself->fNotifyProc)(iself->fNotifyAux,(slim_int)self, result, rescode);
    }
    TWMNet_Unlock(self);
  }
  THTTPChannel_Unlock(channel);
}


/* **************************************************************** */
/* wmnet_check_cert                                                 */
/* **************************************************************** */
static void
wmnet_check_cert(iTHTTPChannel *ichannel)
{
  TWMNet self;
  iTWMNet *iself;
  iTHTTPStream *ihstrm;

  ihstrm = THTTPStream_Lock(ichannel->fStream);
  if (!ihstrm || !iTHTTPStream_IsSSL(ihstrm)) {
    goto bailout;
  }
  self = (TWMNet)ichannel->fUserData;
  if (!self) {
    goto bailout;
  }
  iself = TWMNet_Lock(self);
  iself->fCertList = XXX_WM_iTHTTPChannel_GetSpec(ichannel, CertList);
#ifdef JV_DEBUG
/*  {
    TJamCert cert = TJamCert_Create(iself->fCertList);
    if (cert) TJamCert_Dispose(cert);
  } */
#endif
  WMNET_ASSERT( slim_nil != iself->fCertList );
  wmnet_channel_enable_ssl_proc(ichannel->fSelf, 0);
  TWMNet_Unlock(self);
 bailout:
  THTTPStream_Unlock(ichannel->fStream);
}


/* **************************************************************** */
/* wmnet_recv_header_cb                                             */
/* **************************************************************** */
static slim_int
wmnet_recv_header_cb(iTHTTPChannel *ichannel, slim_int err, slim_opaque aux)
{
  if (iTHTTPChannel_IsWaitforAuthDialog(ichannel)) {
    /*
     * fixes immediate connection failure at basic authentification
     * (2004/12/07 harasima)
     */
    iTHTTPChannel_SetWaitforAuthDialog(ichannel, slim_false);
    THTTPStream_ResumeTimer(ichannel->fStream);
  }
  if (iTHTTPChannel_IsAuthRetry(ichannel)) {
    /* 
     * feedback from s60, fixes DJ15NonTCK J221_0203_0302:
     * if it skips a content, jaminstall will be notified CLOSED && -1 and 
     * cannot show an auth dialog. jaminstall can show an auth dialog 
     * if it is notified CLOSED && 401 by NOT skipping content.
     * (2004/07/23 harasima)
     */
    iTHTTPChannel_SetSkipContent(ichannel, slim_false);
  } 
  if (iTHTTPChannel_IsRedirect(ichannel)) {
    /*
     * fixes DJ25NonTCK J03_0209_0302: 
     * if redirect_reply is called directly inside redirect_cb, even 
     * THTTPChannel_ConfirmRedirectDialog() disables WAITFOR_REDIRECT_DIALOG
     * and enables REDIRECT flag, iTHTTPChannel_CheckRedirect() overwrites 
     * WAITFOR_REDIRECT_DIALOG enable so we have to adjust this inconsistency.
     * (2004/08/25 harasima)
     */
    iTHTTPChannel_SetWaitforRedirectDialog(ichannel, slim_false);
    THTTPStream_ResumeTimer(ichannel->fStream);
  }
  wmnet_check_cert(ichannel);
  wmnet_channel_notify(ichannel->fSelf, WMNET_RESULT_OK_HEADER); 
  return SLIM_E_OK;
}

#if 0 /* LATER */
/* **************************************************************** */
/* wmnet_whole_timeout_cb                                           */
/* **************************************************************** */
static void
wmnet_whole_timeout_cb(TJamTimer *self, slim_opaque in_channel)
{
  wmnet_channel_notify((THTTPChannel)in_channel, WMNET_RESULT_WHOLE_TIMEOUT);
}

/* **************************************************************** */
/* wmnet_set_whole_timeout_limit                                    */
/* **************************************************************** */
static void
wmnet_set_whole_timeout_limit(iTWMNet *iself, THTTPChannel channel)
{
  if (0 < iself->fWholeTimeout) {
    /* Timing on sending SYN (approx.) */
    SLIM_ASSERT(! jamutil_timer_is_started(&iself->fClass->fTimer));
    jamutil_timer_set_callback(&iself->fClass->fTimer, 
                               wmnet_whole_timeout_cb, (slim_opaque)channel);
    jamutil_timer_start(&iself->fClass->fTimer, iself->fWholeTimeout);
  }
}
#endif 

/* **************************************************************** */
/* wmnet_https_confirm_reply                                        */
/* **************************************************************** */
static void
wmnet_https_confirm_reply(slim_int in_reply_arg, 
                           slim_int in_type, slim_bool in_ret)
{
  wmnet_https_reply_t *reply_arg = (wmnet_https_reply_t *)in_reply_arg;
  WMNET_ASSERT( in_reply_arg );
  if (reply_arg) { /* ZZZ I am afraid of a crash by removing this */
    iTWMNet *iself;
    iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
    if (slim_nil == iself) {
      WMNET_ASSERT( 0 ); /* ZZZ a caller shall NOT reply twice! */
      return;
    }
    iTWMNet_SetFlag(iself, SSLTerminated, slim_false);
    if ((~SLIM_CERT_WARNING_ERR_MASK) & reply_arg->u.server.fVerifyResult) {
      in_ret = slim_false;
    } else if (!in_ret) {
      iTWMNet_SetFlag(iself, SSLTerminated, slim_true);
    }
    iself->fHttpsReply = slim_nil;
    TWMNet_Unlocate((TWMNet)reply_arg->fAux);
    if (slim_nil != reply_arg->fSSL) {
      TSSL_ServerCertConfirm(reply_arg->fSSL, 
                             reply_arg->u.server.fVerifyResult, in_ret);
    }
    jam_memory_free(reply_arg);
  }
}


/* **************************************************************** */
/* wmnet_https_confirm_cb                                           */
/* **************************************************************** */
static slim_bool
wmnet_https_confirm_cb(TSSL in_ssl, slim_int in_verify_result, 
                        TCertList in_list, slim_opaque in_aux)
{
  iTWMNet *iself;
  slim_int type;
  wmnet_https_reply_t *reply_arg;
  WMNet_HttpsConfirmProc confirm_proc;
  slim_opaque confirm_aux;

  WMNET_ASSERT( in_aux );

  if (0 == in_verify_result) {
    return slim_true;
  } else if (SLIM_CERT_E_BASIC_CONSTRAINTS & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED;
  } else if (SLIM_CERT_E_KEY_USAGE & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED;
  } else if (SLIM_CERT_E_VERIFY & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_VERIFY_ERROR;
  } else if (SLIM_CERT_E_TRUST & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_CERT_INVALID;
  } else if ((~SLIM_CERT_WARNING_ERR_MASK) & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED;
  } else if (SLIM_CERT_E_NOISSUER & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_NOISSUER;
  } else if (SLIM_CERT_E_INVALID_CN & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_INVALID_CN;
  } else if (SLIM_CERT_E_ROOT_EXPIRED & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_ROOT_EXPIRED;
  } else if (SLIM_CERT_E_EXPIRED & in_verify_result) {
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_EXPIRED;
  } else {
    WMNET_ASSERT( 0 );
    type = WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED;
  }
  reply_arg = (wmnet_https_reply_t *)jam_memory_alloc(sizeof(wmnet_https_reply_t));
  if (slim_nil == reply_arg) {
    return slim_false;
  }
  reply_arg->fSSL = in_ssl;
  reply_arg->fAux = in_aux;
  reply_arg->u.server.fCertList = in_list;
  
  iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
  iself->fHttpsReply = reply_arg;
  confirm_proc = iself->fHttpsConfirmProc;
  confirm_aux = iself->fHttpsConfirmAux;
  TWMNet_Unlocate((TWMNet)reply_arg->fAux);
  
  reply_arg->u.server.fVerifyResult = in_verify_result;
  if (!confirm_proc || !(*confirm_proc)(confirm_aux, 
                                        wmnet_https_confirm_reply,
                                        (slim_int)reply_arg, (slim_int)type)) {
    iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
    iself->fHttpsReply = slim_nil;
    TWMNet_Unlocate((TWMNet)reply_arg->fAux);
    jam_memory_free(reply_arg);
    return slim_false;
  }
  return slim_true;
}


/* **************************************************************** */
/* wmnet_https_cilent_cert_check                                    */
/* **************************************************************** */
static slim_int
wmnet_https_client_cert_check(TClientCertList in_list, slim_int in_index)
{
#ifdef JLT_CONFIG_PD_FOMA
  TCertList path;
  slim_int retval;

  /*
   * ZZZ UIM Version Check => should be CIOContext customize proc.
   * Pop up is not displayed, if UIM version is not version 2. 
   */
  /*
   * cf. ImD Part6(Wording) 4.2.6 SSL
   * cf. ImD Part10(SSL) 6.5.4 Error Messages
   */
  if (TClientCertList_Length(in_list) <= 0) {
    return WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_NO_CERT;
  }
  /* 
   * cf. package/foma2/package/slim_browser_foma2
   * TClientCertList_FOMA2_Check
   */
  path = TClientCertList_CertPath(in_list, in_index);
  retval = TClientCertList_VerificationResults(in_list, in_index);
  if (0 != (~(SLIM_CERT_E_TRUST|SLIM_CERT_E_EXPIRED|SLIM_CERT_E_ROOT_EXPIRED)
            & retval)) {
    return WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED;
  }
  if (0 != (SLIM_CERT_E_TRUST & retval) &&
      0 != (SLIM_CERT_E_TRUST & TCertList_VerificationResults(path, 0))) {
    return WIDGET_DOWNLOADER_HTTPS_CONFIRM_NONE; /* untrusted client cert */
  }
  if (0 != (SLIM_CERT_E_EXPIRED & retval)) {
    int i = TCertList_Length(path);
    while (0 < --i) {
      if (0 != (SLIM_CERT_E_EXPIRED & TCertList_VerificationResults(path, i)))
        return WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_ROOT_EXPIRED;
    }
    return WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_EXPIRED;
  }
  /* disabled root cert or other cases going to send a client cert */
  return WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_REQUESTED;
#endif /* JLT_CONFIG_PD_FOMA */
  return WIDGET_DOWNLOADER_HTTPS_CONFIRM_NONE;
}

/* **************************************************************** */
/* wmnet_https_client_cert_pin2_abort                               */
/* **************************************************************** */
static void
wmnet_https_client_cert_pin2_abort(void *id, slim_int in_type)
{
  wmnet_https_reply_t *reply_arg = (wmnet_https_reply_t *)id;
  WMNetCIOContext c;
  if (reply_arg) {
    iTWMNet *iself;
    iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
    iself->fHttpsReply = slim_nil;
    c = &iself->fClass->fContext;
    TWMNet_Unlocate((TWMNet)reply_arg->fAux);
    if (c->fPIN2AbortProc) {
      (*c->fPIN2AbortProc)(c->fPIN2InputAux, in_type);
    }
    jam_memory_free(reply_arg);
  }
}

/* **************************************************************** */
/* wmnet_https_client_cert_pin2_reply                               */
/* **************************************************************** */
static void
wmnet_https_client_cert_pin2_reply(void *id, slim_int index)
{
  wmnet_https_reply_t *reply_arg = (wmnet_https_reply_t *)id;
  WMNET_ASSERT( id );
  if (reply_arg) { /* ZZZ I am afraid of a crash by removing this */
    if (reply_arg->fSSL) {
      if (0 <= index) {
        /* shows client authenticating dialog message */
        iTWMNet *iself;
        iself = TWMNet_Lock((TWMNet)reply_arg->fAux);
        if (iself->fNotifyProc) {
          (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)reply_arg->fAux, 
                                WMNET_RESULT_SSL_CLIENT_AUTHENTICATING, 0);
        }
        TWMNet_Unlock((TWMNet)reply_arg->fAux);
      }
      if (SLIM_SSL_CLIENT_CERT_SEL_REJECT == index) {
        iTWMNet *iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
        iTWMNet_SetFlag(iself, SSLTerminated, slim_true);
        TWMNet_Unlocate((TWMNet)reply_arg->fAux);
      }
      TSSL_ClientCertSelect(reply_arg->fSSL, index);
    }
    wmnet_https_client_cert_pin2_abort(reply_arg, 0);
  }
}


/* **************************************************************** */
/* wmnet_https_client_cert_select_reply                             */
/* **************************************************************** */
static void
wmnet_https_client_cert_select_reply(slim_int id, slim_int type, 
                                      slim_bool yesno)
{
  wmnet_https_reply_t *reply_arg = (wmnet_https_reply_t *)id;
  WMNET_ASSERT( id );
  if (reply_arg) { /* ZZZ I am afraid of a crash by removing this */
    slim_int index;
    iTWMNet *iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
    iself->fHttpsReply = reply_arg;
    TWMNet_Unlocate((TWMNet)reply_arg->fAux);
    switch (type) {
    case WIDGET_DOWNLOADER_HTTPS_CONFIRM_NONE:
      index = SLIM_SSL_CLIENT_CERT_SEL_CANCEL;
      break;
    case WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_NO_CERT:
      index = (yesno) ? SLIM_SSL_CLIENT_CERT_SEL_CANCEL 
        : SLIM_SSL_CLIENT_CERT_SEL_REJECT;
      if (!yesno) {
        iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
        iTWMNet_SetFlag(iself, SSLTerminated, slim_true);
        TWMNet_Unlocate((TWMNet)reply_arg->fAux);
      }
      break;
    case WIDGET_DOWNLOADER_HTTPS_CONFIRM_SESSION_FAILED:
      index = SLIM_SSL_CLIENT_CERT_SEL_REJECT;
      break;
    default:
      index = 0;
    }
    if (0 <= index) {
      if (yesno) { /* yes && has valid index */
        iTWMNet* iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
        WMNetCIOContext c = &(iself->fClass->fContext);
        TWMNet_Unlocate((TWMNet)reply_arg->fAux);
        if (c->fPIN2InputProc) { 
          if (0 == (*c->fPIN2InputProc)(c->fPIN2InputAux, (void *)id,
                                        wmnet_https_client_cert_pin2_reply)) {
            return; /* PIN2 started; wait at pin2_reply */
          }
          /* no specification; salvage PIN2 failure? */
          index = SLIM_SSL_CLIENT_CERT_SEL_CANCEL;
        }
      } else { /* no && has valid index */
        /* cf. ImD Part10(SSL) 6.5.4 Error Messages */
        if (WIDGET_DOWNLOADER_HTTPS_CONFIRM_CLIENT_REQUESTED == type) {
          /* disabled root cert or other cases going to send a client cert */
          index = SLIM_SSL_CLIENT_CERT_SEL_CANCEL;
        } else {
          iTWMNet *iself = TWMNet_Locate((TWMNet)reply_arg->fAux);
          iTWMNet_SetFlag(iself, SSLTerminated, slim_true);
          TWMNet_Unlocate((TWMNet)reply_arg->fAux);
          index = SLIM_SSL_CLIENT_CERT_SEL_REJECT; /* others */
        }
      }
    }
    wmnet_https_client_cert_pin2_reply((void *)id, index);
  }
}


/* **************************************************************** */
/* wmnet_https_cilent_cert_select_cb                                */
/* **************************************************************** */
static slim_bool
wmnet_https_client_cert_select_cb(TSSL in_ssl, TClientCertList in_list, 
                                   slim_opaque in_aux)
{
  TWMNetClass *cls;
  iTWMNet *iself;
  slim_int type;
  wmnet_https_reply_t *reply_arg;
  WMNet_HttpsConfirmProc confirm_proc;
  slim_opaque confirm_aux;

  reply_arg = (wmnet_https_reply_t *)jam_memory_alloc(sizeof(wmnet_https_reply_t));
  if (slim_nil == reply_arg) {
    return slim_false;
  }
  reply_arg->fSSL = in_ssl;
  reply_arg->fAux = in_aux;
  reply_arg->u.client.fClientCertList = in_list;
  iself = TWMNet_Locate((TWMNet)in_aux);
  cls = iself->fClass;
  iself->fHttpsReply = reply_arg;
  confirm_proc = iself->fHttpsConfirmProc;
  confirm_aux = iself->fHttpsConfirmAux;
  TWMNet_Unlocate((TWMNet)in_aux);
  type= wmnet_https_client_cert_check(reply_arg->u.client.fClientCertList, 0);
  if (!confirm_proc || !(*confirm_proc)(confirm_aux, 
                                        wmnet_https_client_cert_select_reply,
                                        (slim_int)reply_arg, (slim_int)type)) {
    TWMNet_Locate((TWMNet)reply_arg->fAux)->fHttpsReply = slim_nil;
    TWMNet_Unlocate((TWMNet)reply_arg->fAux);
    jam_memory_free(reply_arg);
    return slim_false;
  }
  return slim_true;
}


/* **************************************************************** */
/* wmnet_https_private_key_encrypt_reply                            */
/* **************************************************************** */
static void
wmnet_https_private_key_encrypt_reply(void *in_id, 
                                       slim_byte *in_buf, slim_int in_len)
{
  if (in_buf) {
    TSSL_PrivateKeyEncrypt((TSSL)in_id, in_buf, in_len, SLIM_E_OK);
  } else {
    TSSL_PrivateKeyEncrypt((TSSL)in_id, slim_nil, 0, SLIM_E_GENERIC);
  }
}


/* **************************************************************** */
/* wmnet_https_private_key_encrypt_cb                               */
/* **************************************************************** */
static slim_bool
wmnet_https_private_key_encrypt_cb(TSSL in_ssl, 
                                    slim_byte *in_key, slim_int in_key_len, 
                                    slim_byte *in_buf, slim_int in_len, 
                                    slim_opaque in_aux)
{
  WMNetCIOContext c = &((TWMNetClass *)in_aux)->fContext;
  if (c->fPrivateKeyEncryptProc) {
    slim_int retval = (*c->fPrivateKeyEncryptProc)
      (c->fPrivateKeyEncryptAux, (void *)in_ssl, in_key, in_key_len, 
       in_buf, in_len, wmnet_https_private_key_encrypt_reply);
    return (0 == retval);
  }
  return slim_false;
}


#if ( 40 <= JLT_CONFIG_DOJA )
/* **************************************************************** */
/* wmnet_https_disconnect_background_abort                          */
/* **************************************************************** */
static void
wmnet_https_disconnect_background_abort(TWMNet self, slim_int in_type)
{
  if (self) {
    iTWMNet *iself = TWMNet_Locate(self);
    WMNetCIOContext c = &iself->fClass->fContext;
    TWMNet_Unlocate(self);
    if (c->fDisconnectSSLAbortProc) {
      (*c->fDisconnectSSLAbortProc)(c->fDisconnectSSLAux, in_type);
    }
  }
}

/* **************************************************************** */
/* wmnet_https_disconnect_background_reply                          */
/* **************************************************************** */
static void
wmnet_https_disconnect_background_reply(void *id, slim_int in_type)
{
  TWMNet self = (TWMNet)id;
  WMNET_ASSERT( id );
  if (self) { /* ZZZ I am afraid of a crash by removing this */
    THTTPChannel channel;
    iTWMNet *iself = TWMNet_Locate(self);
    TContent content = iself->fContent;
    WMNET_ASSERT( SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
    TWMNet_Unlocate(self);
    channel = XXX_WM_TContent_HTTPChannel(content);
    if (0 == in_type) {
      iTHTTPChannel *ichannel;
      /* dummy dialog flag off */
      ichannel = THTTPChannel_Locate(channel);
      iTHTTPChannel_SetWaitforPostDialog(ichannel, slim_false);
      THTTPChannel_Unlocate(channel);
      wmnet_https_disconnect_background_abort(self, 0);
    } else {
      wmnet_channel_notify(channel, WMNET_RESULT_SSL_MT_COMPETITION);
    }
  }
}


/* **************************************************************** */
/* wmnet_https_confirm_disconnect_background_reply                  */
/* **************************************************************** */
static void
wmnet_https_confirm_disconnect_background_reply(slim_int id,
                                                 slim_int type,
                                                 slim_bool yesno)
{
  TWMNet self = (TWMNet)id;
  WMNET_ASSERT( id );
  if (self) { /* ZZZ I am afraid of a crash by removing this */
    THTTPChannel channel;
    iTWMNet *iself = TWMNet_Locate(self);
    TContent content = iself->fContent;
    WMNET_ASSERT( SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
    TWMNet_Unlocate(self);
    channel = XXX_WM_TContent_HTTPChannel(content);
    if (yesno) {
      WMNetCIOContext c;
      iself = TWMNet_Locate(self);
      c = &iself->fClass->fContext;
      TWMNet_Unlocate(self);
      if (c->fDisconnectSSLProc) {
        (*c->fDisconnectSSLProc)(c->fDisconnectSSLAux, (void *)self, 
                                 wmnet_https_disconnect_background_reply);
      } else {
        wmnet_channel_notify(channel, WMNET_RESULT_SSL_MT_COMPETITION);
      }
    } else {
      wmnet_channel_notify(channel, WMNET_RESULT_SSL_MT_COMPETITION);
    }
  }
}


/* **************************************************************** */
/* wmnet_https_disconnect_background                                */
/* **************************************************************** */
static slim_bool
wmnet_https_disconnect_background(TWMNet self)
{
  slim_int value;
  iTWMNet *iself;
  TJam *jam;
  TContent content;
  THTTPChannel channel;
  WMNet_HttpsConfirmProc confirm_proc;
  slim_opaque confirm_aux;

  value = jvSysGetAttributePeer(JV_SYS_ATTR_SSL);
  iself = TWMNet_Locate(self);
  if (JV_SYS_STATUS_UNCONNECT == value 
      || iself->fClass->fSSLCacheFromBrowser) {
    TWMNet_Unlocate(self);
    return slim_true;
  }
  content = iself->fContent;
  jam = iself->fClass->fJam;
  confirm_proc = iself->fHttpsConfirmProc;
  confirm_aux = iself->fHttpsConfirmAux;
  WMNET_ASSERT( SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
  TWMNet_Unlocate(self);
  channel = XXX_WM_TContent_HTTPChannel(content);
  if (confirm_proc 
      && (*confirm_proc)(confirm_aux, 
                         wmnet_https_confirm_disconnect_background_reply,
                         (slim_int)self, 
                         WIDGET_DOWNLOADER_HTTPS_CONFIRM_DISCONNECT_BACKGROUND)) {
    iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
    /* dummy dialog flag on */
    iTHTTPChannel_SetWaitforPostDialog(ichannel, slim_true);
    THTTPChannel_Unlocate(channel);
    return slim_true;
  }
  return slim_false;
}
#endif /* 40 <= JLT_CONFIG_DOJA */


/* **************************************************************** */
/* wmnet_auth_cb                                                    */
/* **************************************************************** */
static slim_int 
wmnet_auth_cb(THTTPChannel channel, slim_int target, slim_int type, 
               slim_split_ss *challenge_ss, slim_split_ss *realm_ss, 
               TURLString url, TFixedString host, slim_int port, 
               slim_opaque aux)
{
  slim_int retval;
  TString user, pass;
  TWMNet self;

  user = String_NewCS(SLIM_T("")); 
  pass = String_NewCS(SLIM_T("")); 
  if (!user || !pass) {
    retval = SLIM_E_NOMEM;
    goto bailout;
  }
  /* register empty user/pass into THTTPAuthCach, and set actual ones later */
  THTTPChannel_ConfirmAuthDialogX
    (channel, type, target, challenge_ss, realm_ss, user, pass,
     host, port, slim_false, slim_false);
  retval = SLIM_E_OK;

  self = (TWMNet) THTTPChannel_Locate(channel)->fUserData;
  THTTPChannel_Unlocate(channel);
  if (self) {
    iTWMNet *iself = TWMNet_Locate(self);
    iTWMNet_SetFlag(iself, NeedAuthDialog, 1);
    TWMNet_Unlocate(self);
  }
 bailout:
  if (user) {
    TString_Delete(user);
  }
  if (pass) {
    TString_Delete(pass);
  }
  return retval; 
}


/* **************************************************************** */
/* wmnet_channel_check_whole_timeout                                */
/* **************************************************************** */
static void
wmnet_channel_check_whole_timeout(THTTPChannel channel)
{
  TWMNet self;
  iTWMNet *iself;
  iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
  self = (TWMNet)ichannel->fUserData;
  THTTPChannel_Unlocate(channel);
  iself = TWMNet_Lock(self);
  TWMNet_Unlock(self);
}


/* **************************************************************** */
/* wmnet_channel_enable_ssl_proc                                    */
/* **************************************************************** */
static void
wmnet_channel_enable_ssl_proc(THTTPChannel channel, slim_int enable)
{
  iTWMNet *iself;
  iTHTTPChannel *ichannel;

  WMNET_ASSERT( slim_nil != channel );
  ichannel = THTTPChannel_Lock(channel);
  WMNET_ASSERT( slim_nil != ichannel->fUserData );
  iself = TWMNet_Lock((TWMNet)ichannel->fUserData);
  if (/*JAM_START_MODE_TCK != TJam_StartMode(iself->fClass->fJam) LATER */1 
      && SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
  
    iTHTTPStream *istream = THTTPStream_Locate(ichannel->fStream);
    TSSL ssl = XXX_WM_iTHTTPStream_SSL(istream);
    THTTPStream_Unlocate(ichannel->fStream);
    if (slim_nil != ssl) {
      if (0 != enable) {
        TSSL_SetServerCertConfirmProc(ssl, wmnet_https_confirm_cb, 
                                      ichannel->fUserData);
        TSSL_SetClientCertSelectProc(ssl, wmnet_https_client_cert_select_cb, 
                                     ichannel->fUserData);
      } else {
        TSSL_SetServerCertConfirmProc(ssl, slim_nil, slim_nil);
        TSSL_SetClientCertSelectProc(ssl, slim_nil, slim_nil);
      }
    }
  }
  TWMNet_Unlock((TWMNet)ichannel->fUserData);
  THTTPChannel_Unlock(channel);
}


/* **************************************************************** */
/* wmnet_channel_check_size_limit                                   */
/* **************************************************************** */
static void
wmnet_channel_check_size_limit(THTTPChannel channel)
{
  TWMNet self;
  iTWMNet *iself;
  iTHTTPChannel *ichannel = THTTPChannel_Locate(channel);
  self = (TWMNet)ichannel->fUserData;
  THTTPChannel_Unlocate(channel);
  iself = TWMNet_Lock(self);
  if (TContentSpec_IsAborted(TContent_ContentSpec(iself->fContent)) 
      && iTWMNet_CheckFlag(iself, EnableCheckSizeLimit) 
      && iself->fSizeLimit < wmnet_channel_current_length(channel)) {
    /*
     * Check if content size exceeds it's max size.
     * Ugh!: we should check content size again here since
     * SLIM_CONTENT_E_SIZEOVER is not set at this timing. 
     */
    wmnet_channel_notify(channel, WMNET_RESULT_SIZE_OVER);
  }
  TWMNet_Unlock(self);
}


/* **************************************************************** */
/* wmnet_state_changed_cb                                           */
/* **************************************************************** */
static slim_bool
wmnet_state_changed_cb(
#if ( CIO_CONTEXT_NMCS_VERSION < 2012 )
                        THTTPChannel channel, 
#else /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
                        THTTPStream stream, 
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
                        TURLString url, slim_int state, slim_opaque aux)
{
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
  THTTPChannel channel;
  if (slim_nil == aux) {
    return slim_true;
  }
  channel = (THTTPChannel)aux;
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */

#ifdef JV_DEBUG
  {
    slim_char *s = TURLString_Locate(url);
    SLIM_DP(("[wmnet] STATUS: state_changed: self=%x url=%s state=%d(%s)",
               channel, s, state, dbg_slim_http_state(state)));
    TURLString_Unlocate(url);
  }
#endif
  switch (state) {
  case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING:
    /*
     * foma04_2nd-5281; initiating handshaking means keep-alive off.
     * cf. i-modeImDPart10(SSL)v1.3.0 6.8 page transition image
     */
    /*jvSetUIGuidancePeer(JV_UIGUIDANCE_SECURE, JV_UIGUIDANCE_STATE_OFF);*/
    wmnet_channel_enable_ssl_proc(channel, 1);
    wmnet_channel_notify(channel, WMNET_RESULT_SSL_HANDSHAKING);
    break;
  case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED:
/*   jvSetUIGuidancePeer(JV_UIGUIDANCE_SECURE, JV_UIGUIDANCE_STATE_ON);*/
    wmnet_channel_enable_ssl_proc(channel, 0);
    break;
  case SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED:
    wmnet_channel_notify(channel, WMNET_RESULT_OK_CONTENT);
    wmnet_channel_check_whole_timeout(channel);
    break;
  case SLIM_HTTP_STREAM_ST_DELETE:
    wmnet_channel_check_size_limit(channel);
    wmnet_channel_notify(channel, WMNET_RESULT_CLOSED);
    break;
  }
  return slim_true;
}


/* **************************************************************** */
/* wmnet_close_all_content                                          */
/* **************************************************************** */
static void
wmnet_close_all_content(TContentClass *cls)
{
  slim_pix pix;
#if ( CIO_CONTEXT_NMCS_VERSION < 2012 )
  pix = TObjectList_First(&cls->fList);
  while (pix) {
    TContentSpec spec = TObjectList_GetItem(&cls->fList, pix);
    pix = TObjectList_Next(&cls->fList, pix);
    XXX_WM_TContentSpec_Abort(spec);
  }
#else /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
  pix = TContentSpecList_FirstItem(&cls->fContentSpecList);
  while (pix) {
    TContentSpec spec;
    XXX_WM_TContentSpecList_GetItem(&cls->fContentSpecList, pix, &spec);
    pix = TContentSpecList_NextItem(&cls->fContentSpecList, pix);
    XXX_WM_TContentSpec_Abort(spec);
  }
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
}


/* **************************************************************** */
/* TWMNetClass_Start                                                */
/* **************************************************************** */
static slim_bool
TWMNetClass_Start(TWMNetClass *cls)
{
  THTTPChannelClass *ch_cls;
  THTTPStreamClass *strm_cls;
  TSSLClass *ssl_cls;
  

  ch_cls = cls->fContext.fChannelClass;
  strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  ssl_cls = cls->fContext.fSSLClass;

  /* THTTPChannelClass */
#if ( CIO_CONTEXT_NMCS_VERSION < 2012 )
  HTTPChannel_SetStreamStateCallback(ch_cls, wmnet_state_changed_cb, slim_nil);
#endif /* CIO_CONTEXT_NMCS_VERSION < 2012 */
  HTTPChannel_SetHeaderReceivedCallback(ch_cls, wmnet_recv_header_cb, slim_nil);
  HTTPChannel_SetAuthCallback(ch_cls, wmnet_auth_cb, slim_nil);
  HTTPChannel_SetEnableAuthCallback(ch_cls, slim_true);
  HTTPChannel_SetRedirectCallback(ch_cls, wmnet_redirect_cb, (slim_opaque)cls);
  HTTPChannel_SetEnableRedirectCallback(ch_cls, slim_true);

  /* THTTPStreamClass */
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
  HTTPStream_SetNotifyStateProc(strm_cls, wmnet_state_changed_cb, 
                                (slim_opaque)slim_nil);
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */

  /* fixes doja_std-3553 (2005/01/12 harasima) */
  HTTPStream_SetHTTP11OverProxy(strm_cls, slim_true);
  HTTPStream_SetSendProxyKeepAlive(strm_cls, slim_false);

  /* cf. wmnet_channel_wait */
  ssl_cls->fServerCertConfirmProc = slim_nil;
  ssl_cls->fServerCertConfirmAux  = slim_nil;
  ssl_cls->fClientCertSelectProc  = slim_nil;
  ssl_cls->fClientCertSelectAux   = slim_nil;

  /* TSSLClass */
  if (/*JAM_START_MODE_TCK == TJam_StartMode(cls->fJam) LATER */0) {
    /* TCK mode does not expect a user interraction (2004/01/08 harasima) */
    ssl_cls->fPrivateKeyEncryptProc = slim_nil;
    ssl_cls->fPrivateKeyEncryptAux  = slim_nil;
  } else {
    ssl_cls->fPrivateKeyEncryptProc = wmnet_https_private_key_encrypt_cb;
    ssl_cls->fPrivateKeyEncryptAux  = (slim_opaque)cls;
  }

  /* TWMNetClass */
/* TWMNetClass_SetOption(cls, TJam_GetNetOpt(cls->fJam)); TEMPORARY*/
  
  return slim_true;
}


/* **************************************************************** */
/* TWMNetClass_Stop                                                 */
/* **************************************************************** */
static void
TWMNetClass_Stop(TWMNetClass *cls)
{
  TWMNetClass_MakeEmptyCommand(cls);

}


/* **************************************************************** */
/* TWMNetClass_SetResolver                                          */
/* **************************************************************** */
static slim_int
TWMNetClass_SetResolver(TWMNetClass *cls, TWMNetOption *opt)
{
  slim_ip_addr ip1, ip2;
  TDNS *dns;
#ifdef JV_DEBUG
  slim_char buf[32];
#endif

  if (opt->prim_dns && 0 < opt->prim_dns_len) {
    if (!slim_inet_read_netaddr(opt->prim_dns, opt->prim_dns_len, &ip1)) {
      return WMNET_RETVAL_ERROR;
    }
#ifdef JV_DEBUG
	/*jv_memcpy(buf, opt->prim_dns, opt->prim_dns_len);
    buf[opt->prim_dns_len] = JAM_C('\0'); */
    SLIM_DP(("[wmnet] STATUS: set dns1: %s", buf));
#endif
  }
  if (opt->second_dns && 0 < opt->second_dns_len) {
    if (!slim_inet_read_netaddr(opt->second_dns, opt->second_dns_len, &ip2)) {
      return WMNET_RETVAL_ERROR;
    }
#ifdef JV_DEBUG
    /*jv_memcpy(buf, opt->second_dns, opt->second_dns_len);
    buf[opt->second_dns_len] = JAM_C('\0');*/
    SLIM_DP(("[wmnet] STATUS: set dns2: %s", buf));
#endif
  }
  dns = &cls->fContext.fChannelClass->fStreamClass.fDNS;
  if ((opt->prim_dns && 0 < opt->prim_dns_len) ||
      (opt->second_dns && 0 < opt->second_dns_len)) {
    TDNS_SetServer(dns, &ip1, &ip2);
    TDNS_SetDNSPort(dns, SLIM_DNS_PORT);
  }
  return WMNET_RETVAL_OK;
}


/* **************************************************************** */
/* TWMNetClass_SetProxy                                             */
/* **************************************************************** */
static slim_int
TWMNetClass_SetProxy(TWMNetClass *cls, TWMNetOption *opt)
{
  slim_bool ret;
  THTTPStreamClass *strm_cls;
  TFixedString host;

  if (opt->proxy_host_len <= 0)
    return WMNET_RETVAL_OK;
  strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  host = FixedString_NewSS(opt->proxy_host, opt->proxy_host_len);
  if (host == slim_nil)
    return WMNET_RETVAL_ERROR;
  ret = HTTPStream_SetProxy(strm_cls, host, opt->proxy_http_port, opt->proxy_https_port, slim_nil);
  TFixedString_Delete(host);
  if (!ret)
    return WMNET_RETVAL_ERROR;
  HTTPStream_SetUseProxy(strm_cls, slim_true);
  cls->fContext.proxy_host       = opt->proxy_host;
  cls->fContext.proxy_host_len   = opt->proxy_host_len;
  cls->fContext.proxy_http_port  = opt->proxy_http_port;
  cls->fContext.proxy_https_port = opt->proxy_https_port;

  return WMNET_RETVAL_OK;
}

/* **************************************************************** */
/* TWMNetClass_SetDefaultTimeout                                    */
/* **************************************************************** */
static slim_int
TWMNetClass_SetDefaultTimeout(TWMNetClass *cls, slim_int in_timeout)
{
  /* 
   * disable http time limit check by -1 due to proceed TCK on localhost
   * (2004/02/21 harasima) 
   * -1 fails MIDP20a-TCK HttpsConnection:open 
   * (2004/02/24 harasima) 
   */
  THTTPStreamClass *strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  slim_int timeout = SLIM_MAX(WMNET_MIN_TIME_LIMIT, in_timeout);
  SLIM_DP(("[wmnet] STATUS: SetDefaultTimeout: timeout=%d in_timeout=%d", 
             timeout, in_timeout));
  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_CONNECT] = timeout;
  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_READ] = timeout;
  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_WRITE] = timeout;
  return WMNET_RETVAL_OK;
}


/* **************************************************************** */
/* TWMNetClass_SetOption                                            */
/* **************************************************************** */
slim_int
TWMNetClass_SetOption(TWMNetClass *cls, TWMNetOption *opt)
{
  slim_int retval;

  WMNET_ASSERT( slim_nil != cls );
  if (slim_nil == opt) {
    return WMNET_RETVAL_OK;
  }
  if (/*JAM_START_MODE_TCK == TJam_StartMode(cls->fJam)*/0) {/* LATER */
    retval = TWMNetClass_SetDefaultTimeout(cls, opt->http_timeout);
    if (WMNET_RETVAL_OK != retval) {
      return retval;
    }
  }
  retval = TWMNetClass_SetResolver(cls, opt);
  if (WMNET_RETVAL_OK != retval) {
    return retval;
  }
  retval = TWMNetClass_SetProxy(cls, opt);
  if (WMNET_RETVAL_OK != retval) {
    return retval;
  }
  TWMNetClass_ImportSSLSessionCache
    (cls, opt->session.fSSLSession, opt->session.fSSLSessionLen);
  TWMNetClass_ImportAuthCache(cls, &opt->session);
  return WMNET_RETVAL_OK;
}

/* **************************************************************** */
/* TWMNetClass_SetTimeout                                           */
/* **************************************************************** */
void
TWMNetClass_SetTimeout(TWMNetClass *cls, slim_int in_connect, slim_int in_request, slim_int in_response)
{
  THTTPStreamClass *strm_cls = &cls->fContext.fChannelClass->fStreamClass;

  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_CONNECT] = in_connect;
  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_READ] = in_request;
  strm_cls->fTimeLimit[SLIM_HTTP_STREAM_TMEV_WRITE] = in_response;
}

/* **************************************************************** */
/* TWMNetClass_SetUserAgent                                         */
/* **************************************************************** */
slim_int
TWMNetClass_SetUserAgent(TWMNetClass *cls, slim_char *agent, slim_int len)
{
  THTTPStreamClass *strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  if (strm_cls->fUserAgent) {
    TFixedString_Delete(strm_cls->fUserAgent);
  }
  strm_cls->fUserAgent = FixedString_NewSS(agent, len);
  return WMNET_RETVAL_OK;
}


/* **************************************************************** */
/* TWMNetClass_SetDefaultHeaders                                    */
/* **************************************************************** */
slim_int
TWMNetClass_SetDefaultHeaders(TWMNetClass *cls, slim_char *header, slim_int len)
{
  THTTPStreamClass *strm_cls = &cls->fContext.fChannelClass->fStreamClass;
  if (strm_cls->fDefaultHeaders) {
    TString_Delete(strm_cls->fDefaultHeaders);
  }
  strm_cls->fDefaultHeaders = String_NewSS(header, len);
  return WMNET_RETVAL_OK;
}


/* **************************************************************** */
/* TWMNetClass_ClearSSLSessionCache                                 */
/* **************************************************************** */
void
TWMNetClass_ClearSSLSessionCache(TWMNetClass *cls)
{
  if (cls && cls->fContext.fSSLClass) {
    SSL_ClearSessionCache(cls->fContext.fSSLClass);
  }
}


/* **************************************************************** */
/* TWMNet_Open                                                      */
/* **************************************************************** */
TWMNet
TWMNet_Open(TWMNetClass *cls, slim_char *in_url, slim_int url_len, 
             slim_int operation)
{
  TWMNet self;
  iTWMNet *iself;
  TURLString ref = slim_nil;
  TURLString url = slim_nil;
  slim_int retval = SLIM_E_GENERIC;

  if (operation < WMNET_OP_ADF || WMNET_OPERATIONS <= operation) {
    return TWMNet_NULL;
  }
  self = TWMNet_Alloc();
  if (TWMNet_NULL == self) {
    return TWMNet_NULL;
  }
  iself = TWMNet_Lock(self);
  slim_memset(iself, 0, sizeof(iTWMNet));
  iself->fOperation = operation;

  ref = URLString_NewSS(SLIM_T(""), 0);
  if (!ref) {
    goto bailout;
  }
  url = URLString_NewSS(in_url, url_len);
  if (!url) {
    goto bailout;
  }
#ifdef JV_DEBUG
  {
    slim_char *s = TURLString_Locate(url);
    SLIM_DP(("[wmnet] STATUS: Open: url=%s", s));
    TURLString_Unlocate(url);
  }
#endif

  retval = XXX_WM_TContentRequest_InitializeUS
    (&iself->fRequest, SLIM_CONTENT_BY_USER, 
     SLIM_HTTP_METHOD_GET, url, ref, cls->fContext.fContentClass, slim_nil);
#if 0 /* <- do not validate! */
  /* 
   * Enabling this block consumes memory nonsensically.
   * Because most of downloaded data is save in Java's media related class
   * and we have to give SLIM C-heap room for Java as much as we could.
   * At that time, consuming SLIM memory by cache is nonsense. 
   * But DoCoMo request to remove "Pragma: no-cache" header field, we have
   * to use TContentSpec_DoNotCache instead. (2005/01/06 harasima)
   */
  if (JAM_START_MODE_TCK == TJam_StartMode(cls->fJam))
    /* not only TCK, JAM always does not refer cache (2004/02/12 harasima) */
    TContentRequest_SetCacheMode(&iself->fRequest, SLIM_CONTENT_CACHE_NOCACHE);
#endif
  iself->fClass = cls;
 bailout:
  TWMNet_Unlock(self);
  if (ref) {
    TURLString_Delete(ref);
  }
  if (url) {
    TURLString_Delete(url);
  }
  /* succeeded */
  if (SLIM_E_OK == retval && TWMNetClass_Start(cls)) {
    return self;
  } 
  /* failed */
  TWMNet_Free(self);
  return TWMNet_NULL;
}


/* **************************************************************** */
/* TWMNet_Close                                                     */
/* **************************************************************** */
void
TWMNet_Close(TWMNet self)
{
  iTWMNet *iself;

  SLIM_DP(("[wmnet] STATUS: Close: self=%x", self));
  iself = TWMNet_Lock(self); /* must lock */
  TContentRequest_Finalize(&iself->fRequest);
  if (iself->fContent) {
    TContent_Abort(iself->fContent); /* memory alloc may happen */
    TContent_Close(iself->fContent);
  }
#ifdef WMNET_CONFIG_MAKE_CERTLIST 
  if (iself->fCertList) {
    TCertList_Delete(iself->fCertList);
  }
#endif /* !WMNET_CONFIG_MAKE_CERTLIST */
  if (iself->fHttpsReply) {
    wmnet_https_client_cert_pin2_abort(iself->fHttpsReply, 1);
  }
  TWMNetClass_Stop(iself->fClass);
  TWMNet_Unlock(self);
  TWMNet_Free(self);
}


/* **************************************************************** */
/* TWMNet_SetAuthInfo                                               */
/* **************************************************************** */
void
TWMNet_SetAuthInfo(TWMNet self,
                    slim_char *user, slim_int user_len, 
                    slim_char *pass, slim_int pass_len)
{
  iTWMNet *iself;
  slim_pix pix;
  THTTPStreamClass *strm_cls;

  iself = TWMNet_Lock(self);
  strm_cls = &iself->fClass->fContext.fChannelClass->fStreamClass;
  /* find target page cache */
  pix = HTTPStream_FindAuthInfoPix
    (strm_cls, SLIM_HTTP_AUTH_TARGET_PAGE, iself->fRequest.fURL, 
     strm_cls->fProxyHost, strm_cls->fProxyHTTPPort, slim_nil, slim_nil);
  if (!pix) {
    /* find target proxy cache */
    pix = HTTPStream_FindAuthInfoPix
      (strm_cls, SLIM_HTTP_AUTH_TARGET_PROXY, iself->fRequest.fURL, 
       strm_cls->fProxyHost, strm_cls->fProxyHTTPPort, slim_nil, slim_nil);
  }
  if (pix) {
    /* cf. slim/libinet/slim_http_auth.c::THTTPAuthCache_UpdateUserPass */
    THTTPAuthInfo *info;
    TString user_s = slim_nil, pass_s = slim_nil;
    if (user && 0 < user_len) {
      user_s = String_NewSS((slim_char *)user, (slim_int)user_len);
    } else {
      user_s = String_NewCS(SLIM_T(""));
    }
    if (pass && 0 < pass_len) {
      pass_s = String_NewSS((slim_char *)pass, (slim_int)pass_len);
    } else {
      pass_s = String_NewCS(SLIM_T(""));
    }
    info = XXX_WM_THTTPAuthCache_LocateInfo(&strm_cls->fAuthCache, pix);
    if (info->fUser && user_s) {
      TString_Delete(info->fUser);
      info->fUser = user_s;
    }
    if (info->fPass && pass_s) {
      TString_Delete(info->fPass);
      info->fPass = pass_s;
    }
    XXX_WM_THTTPAuthCache_UnlocateInfo(&strm_cls->fAuthCache, pix);
  }
  TWMNet_Unlock(self);
}


/* **************************************************************** */
/* TWMNet_SetPostData                                               */
/* **************************************************************** */
slim_int
TWMNet_SetPostData(TWMNet self, slim_byte *data, slim_int data_len)
{
  iTWMNet *iself;

  iself = TWMNet_Lock(self);
  if (iself->fRequest.fPostData) {
    TString_Delete(iself->fRequest.fPostData);
    iself->fRequest.fPostData = slim_nil;
  }
  iself->fRequest.fMethod = SLIM_HTTP_METHOD_POST;
  /* 
   * n.b. SLIM_CONTENT_POST_MULTIPART cannot set data at once since NF3.3
   * cf. slim/libinet/util/slim_inet_postdata.c (2005/08/01 harasima)
   */
  TContentRequest_SetPostDataSS(&iself->fRequest, SLIM_CONTENT_POST_PLAINTEXT,
                                data, data_len);
  TWMNet_Unlock(self);
  return WMNET_RETVAL_OK;
}


/* **************************************************************** */
/* TWMNet_EnableRedirect                                            */
/* **************************************************************** */
void
TWMNet_EnableRedirect(TWMNet self, slim_bool enable)
{
  iTWMNet *iself;
  
  iself = TWMNet_Locate(self);
  iTWMNet_SetFlag(iself, EnableRedirect, enable);
  TWMNet_Unlocate(self);
}

/* **************************************************************** */
/* TWMNet_SetMaxRedirect                                            */
/* **************************************************************** */
void
TWMNet_SetMaxRedirect(TWMNet self, slim_int max)
{
  iTWMNet *iself;
  iself = TWMNet_Lock(self);
  Content_SetMaxRedirect(iself->fClass->fContext.fContentClass, max);
  TWMNet_Unlock(self);
}

/* **************************************************************** */
/* TWMNet_IgnoreContentType                                         */
/* **************************************************************** */
void
TWMNet_IgnoreContentType(TWMNet self, slim_bool ignore)
{
  iTWMNet *iself;
  
  iself = TWMNet_Locate(self);
  iTWMNet_SetFlag(iself, IgnoreContentType, ignore);
  TWMNet_Unlocate(self);
}


/* **************************************************************** */
/* WMNet_MIMETypeToSlim                                             */
/* **************************************************************** */
static slim_int
WMNet_MIMETypeToSlim(slim_int in_mime_type)
{
  switch (in_mime_type) {
#ifdef JLT_CONFIG_PD_STEP3
  case JAM_MIME_APPLICATION_X_JAM:
    return SLIM_MIME_APPLICATION_X_JAM;
  case JAM_MIME_APPLICATION_X_SDF:
    return SLIM_MIME_APPLICATION_X_SDF;
  case JAM_MIME_APPLICATION_JAVA_ARCHIVE:
  case JAM_MIME_APPLICATION_X_JAVA:
    return SLIM_MIME_APPLICATION_X_JAVA;
#endif /* JLT_CONFIG_PD_STEP3 */
  default:
    return SLIM_MIME_UNKNOWN;
  }
}

/* **************************************************************** */
/* TWMNet_EnableCheckSizeLimit                                      */
/* **************************************************************** */
void
TWMNet_EnableCheckSizeLimit(TWMNet self, slim_int in_mime_type, 
                             slim_int in_size)
{
  iTWMNet *iself;

  iself = TWMNet_Locate(self);
  iTWMNet_SetFlag(iself, EnableCheckSizeLimit, slim_true);
  iself->fMIMEType = WMNet_MIMETypeToSlim(in_mime_type);
  iself->fSizeLimit = in_size;
  TWMNet_Unlocate(self);
}


/* **************************************************************** */
/* TWMNet_DenyRelativeRedirect                                      */
/* **************************************************************** */
void
TWMNet_DenyRelativeRedirect(TWMNet self, slim_bool deny)
{
  iTWMNet *iself;

  iself = TWMNet_Locate(self);
  WMNET_ASSERT( iTWMNet_CheckFlag(iself, EnableRedirect) );
  iTWMNet_SetFlag(iself, DenyRelativeRedirect, deny);
  TWMNet_Unlocate(self);
}


/* **************************************************************** */
/* wmnet_channel_wait                                               */
/* **************************************************************** */
static void
wmnet_channel_wait(THTTPChannel channel, TWMNet self)
{
  iTHTTPChannel *ichannel;
  
  /* SLIM_DP(("[wmnet] STATUS: wait: ch=%x self=%x", channel, self)); */
  ichannel = THTTPChannel_Locate(channel);
  ichannel->fUserData = (slim_opaque)self;
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
  if (ichannel->fStream) {
    iTHTTPStream *istream = THTTPStream_Locate(ichannel->fStream);
    istream->fNotifyStateAux = (slim_opaque)channel;
    THTTPStream_Unlocate(ichannel->fStream);
  }
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
  THTTPChannel_Unlocate(channel);
  /* jvlite2_we-450 (2005/07/07 harasima) */
  wmnet_channel_enable_ssl_proc(channel, 1); 
}


/* **************************************************************** */
/* TWMNet_EnsurePreference                                          */
/* **************************************************************** */
static void
iTWMNet_EnsurePreference(iTWMNet *iself)
{
  THTTPChannel channel;

  if (iTWMNet_CheckFlag(iself, IgnoreContentType)) {
    TContent_SetContentType(iself->fContent, SLIM_MIME_UNKNOWN);
  }
  if (iTWMNet_CheckFlag(iself, EnableCheckSizeLimit)) {
    Content_RegisterSizeLimit(iself->fClass->fContext.fContentClass, 
                              iself->fMIMEType, iself->fSizeLimit);
    TContent_SetContentType(iself->fContent, iself->fMIMEType);
  }
  /*
   * TContentRequest_SetCacheMode at CIOHttp_Open appends "Pragma: no-cache"
   * header and DoCoMo request to remove it. Our intention is to save memory
   * by disabling cache and it can be do by follows. (2005/01/06 harasima)
   */
  TContentSpec_DoNotCache(XXX_WM_TContent_ContentSpec(iself->fContent));
  if (SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
      || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
    /*
     * avoid "Loss of Service" at download when cache is enabled in browser 
     * (2005/06/27 harasima)
     */
    channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
    iTHTTPChannel_SetValidating(THTTPChannel_Locate(channel), slim_false);
    THTTPChannel_Unlocate(channel);
  }
}


/* **************************************************************** */
/* TWMNet_Rewait                                                    */
/* **************************************************************** */
static slim_int
TWMNet_Rewait(TWMNet self)
{
  iTWMNet *iself;
  THTTPChannel channel;

  iself = TWMNet_Lock(self);
  iTWMNet_EnsurePreference(iself);
  WMNET_ASSERT( SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
                 || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
  channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
  if (channel) {
    wmnet_channel_wait(channel, self);
  } else if (iself->fNotifyProc) {
    (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, WMNET_RESULT_ERROR,
                          iself->fOriginalStatusCode);
  }
  TWMNet_Unlock(self);
  return 0;
}

/* **************************************************************** */
/* TWMNet_ConnectAfterLinkup                                        */
/* **************************************************************** */
static slim_int
TWMNet_ConnectAfterLinkup(TWMNet self)
{
  slim_int retval = WMNET_RETVAL_OK;
  iTWMNet *iself;

  iself = TWMNet_Lock(self);
  WMNET_ASSERT( SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
                 || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
  /*
   * fixes jvlite2_we-450:
   * DONOT TContent_Progress here becase even TWMNet does NOT wait at a 
   * channel, notify_state_chaged_cb may be called when network condition 
   * is good. It depends on peer implementation and it does not happen 
   * step3 or FOMA, but NMCS PC Frontbed is crashed. (2005/07/07 harasima)
   */
  if (TContent_IsError(iself->fContent)) {
/*    slim_int errcode = TContent_ErrorCode(iself->fContent);
    SLIM_DP(("[wmnet] STATUS: ConnectAfterLinkup: err=%d(%s)", 
               errcode, dbg_slim_http_error(errcode))); LATER */
    retval = WMNET_RETVAL_ERROR;
  } else {
    THTTPChannel channel;
    iTHTTPChannel *ichannel;
    
/*    jvSetUIGuidancePeer(JV_UIGUIDANCE_LOADING, JV_UIGUIDANCE_STATE_ON);
    jvNotifyStatePeer_HTTP_STARTED();*/
    if (SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
/*      jvNotifyStatePeer_HTTPS_STARTED();*/
    }
    channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
    ichannel = THTTPChannel_Lock(channel);
    if (!ichannel->fStream) {
      slim_int sleep;
      retval = TContent_Progress(iself->fContent, &sleep);
      if (retval < 0 || !ichannel->fStream) {
        retval = WMNET_RETVAL_ERROR;
      }
    }
    THTTPStream_Unlock(channel);
    if (WMNET_RETVAL_ERROR == retval) {
      goto bailout;
    }
#endif /* 2012 <= CIO_CONTEXT_NMCS_VERSION */
#if ( 40 <= JLT_CONFIG_DOJA )
    if (SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID
        && !wmnet_https_disconnect_background(self)) {
      retval = WMNET_RETVAL_ERROR;
      goto bailout;
    }
#endif /* 40 <= JLT_CONFIG_DOJA */
    ichannel = THTTPChannel_Locate(channel);
    if (!ichannel->fUserData) {
      retval = WMNET_RETVAL_WOULDBLOCK;
    }
    THTTPChannel_Unlocate(channel);
    if (WMNET_RETVAL_WOULDBLOCK == retval) {
      wmnet_channel_wait(channel, self);
/*      wmnet_set_whole_timeout_limit(iself, channel); LATER*/
    }
  }
 bailout:
  if (WMNET_RETVAL_WOULDBLOCK != retval) {
    slim_int result = (WMNET_RETVAL_OK == retval) 
      ? WMNET_RESULT_CLOSED : WMNET_RESULT_ERROR;
    slim_int status_code = TContent_StatusCode(iself->fContent);
    if (iself->fNotifyProc) {
      (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, 
                            result, status_code);
    }
  }
  TWMNet_Unlock(self);
  return 0; /* busy */
}

#ifdef JAM_CONFIG_USE_FILEP
/* **************************************************************** */
/* TWMNet_Filep                                                     */
/* **************************************************************** */
static slim_int
TWMNet_Filep(TWMNet self)
{
  iTWMNet *iself;
  slim_int retval, sleep;

  iself = TWMNet_Lock(self);
  WMNET_ASSERT( SLIM_URL_SCHEME_FILEP == iself->fRequest.fSchemeID );
  do {
    retval = TContent_Progress(iself->fContent, &sleep);
  } while (SLIM_POLL_CONTINUE == retval);

  if (TContent_IsComplete(iself->fContent)) {
    if (iself->fNotifyProc) {
      (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, 
                            WMNET_RESULT_OK_HEADER, WMNET_HTTP_STATUS_OK);
      (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, 
                            WMNET_RESULT_OK_CONTENT, WMNET_HTTP_STATUS_OK);
    }
  } else {
    if (iself->fNotifyProc) {
      (*iself->fNotifyProc)(iself->fNotifyAux, (slim_int)self, 
                            WMNET_RESULT_ERROR, -1);
    }
  }
  TWMNet_Unlock(self);
  return retval;
}
#endif /* JAM_CONFIG_USE_FILEP */


/* **************************************************************** */
/* TWMNet_Connect                                                   */
/* **************************************************************** */
slim_int
TWMNet_Connect(TWMNet self,
                WMNet_NotifyProc notify_proc, 
                slim_opaque notify_aux,
                WMNet_HttpsConfirmProc https_confirm_proc, 
                slim_opaque https_confirm_aux,
                WMNet_RedirectConfirmProc redirect_confirm_proc, 
                slim_opaque redirect_confirm_aux)
{
  iTWMNet *iself;
  slim_int retval;

  iself = TWMNet_Lock(self);
#ifdef JV_DEBUG
  {
    slim_char *s = TURLString_Locate(iself->fRequest.fURL);
    SLIM_DP(("[wmnet] STATUS: Connect: url=%s", s));
    TURLString_Unlocate(iself->fRequest.fURL);
  }
#endif
  if (iself->fContent) {
    TContent_Abort(iself->fContent); /* memory alloc may happen */
    TContent_Close(iself->fContent);
  }
  retval = Content_Open(iself->fClass->fContext.fContentClass, 
                        &iself->fRequest, &iself->fContent);
  if (SLIM_E_OK == retval) {
    iTWMNet_EnsurePreference(iself);
    iself->fNotifyProc = notify_proc;
    iself->fNotifyAux = notify_aux;
    iself->fHttpsConfirmProc = https_confirm_proc;
    iself->fHttpsConfirmAux = https_confirm_aux;
    iself->fRedirectConfirmProc = redirect_confirm_proc;
    iself->fRedirectConfirmAux = redirect_confirm_aux;

    if (SLIM_URL_SCHEME_HTTPS != iself->fRequest.fSchemeID) {
/*	    jvSetUIGuidancePeer(JV_UIGUIDANCE_SECURE, JV_UIGUIDANCE_STATE_OFF);
	    jvNotifyStatePeer_HTTPS_STOPPED();*/
	}

    if (SLIM_URL_SCHEME_FILEP == iself->fRequest.fSchemeID) {
#ifdef JAM_CONFIG_USE_FILEP
      retval = WMNET_RETVAL_WOULDBLOCK;
      TJam_NotifyChangeStateFromSubModule(iself->fClass->fJam, 
                                          JAM_NOTIFY_STARTING, 
                                          JAM_NOTIFY_SENDER_WMNET);
      TWMNetClass_AppendCommand(iself->fClass, self, TWMNet_Filep);
#else /* !JAM_CONFIG_USE_FILEP */
      retval = WMNET_RETVAL_INVALID;
#endif /* !JAM_CONFIG_USE_FILEP */
      goto bailout;
    }
    WMNET_ASSERT( SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
                   || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
    retval = WMNET_RETVAL_WOULDBLOCK;
    TWMNetClass_AppendCommand(iself->fClass, self, 
                               TWMNet_ConnectAfterLinkup);
  } else {
    iself->fContent = slim_nil;
    retval = WMNET_RETVAL_ERROR;
  }

 bailout:
  TWMNet_Unlock(self);
  return retval;
}


/* **************************************************************** */
/* TWMNet_GetContentType                                            */
/* **************************************************************** */
slim_int 
TWMNet_GetContentType(TWMNet self, slim_char *out_type, slim_int in_len)
{
  iTWMNet *iself;
  slim_offlen offlen;

  offlen.len = 0;
  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  if (!TContent_FindHTTPHeaderByID(iself->fContent, 
                                   SLIM_TKID_HPHDR_Content_Type_, &offlen)) {
    goto bailout;
  }
  if (out_type) {
    TString header = TContent_HTTPHeader(iself->fContent);
    WMNET_ASSERT( header );
    offlen.len = SLIM_MIN(offlen.len, in_len);
    slim_memcpy(out_type, TString_Locate(header) + offlen.off, offlen.len);
    TString_Unlocate(header);
  }
 bailout:
  TWMNet_Unlock(self);
  return offlen.len;
}


/* **************************************************************** */
/* TWMNet_GetContentEncoding                                        */
/* **************************************************************** */
slim_int 
TWMNet_GetContentEncoding(TWMNet self)
{
  iTWMNet *iself;
  slim_offlen offlen;
  slim_int retval;
  TString header;
  slim_byte *buf;
  TCharSetInfo *info;

  retval = SLIM_CHARSET_UNKNOWN;
  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  if (!TContent_FindHTTPHeaderByID
      (iself->fContent, SLIM_TKID_HPHDR_Content_Encoding_, &offlen)) {
    goto bailout;
  }
  header = TContent_HTTPHeader(iself->fContent);
  WMNET_ASSERT( header );
  buf = TString_Locate(header);
  buf += offlen.off;
  info = CharSetInfo_Find(buf, offlen.len);
  TString_Unlocate(header);
  if (info) {
    retval = info->fBase.fID;
  }
 bailout:
  TWMNet_Unlock(self);
  return retval;
}


#ifdef JAM_CONFIG_MIDP_USE_DRM 
/* **************************************************************** */
/* TWMNet_GetHTTPHeader                                             */
/* **************************************************************** */
slim_int
TWMNet_GetHTTPHeader(TWMNet self, slim_char *out_header, slim_int in_len)
{
  iTWMNet *iself;
  slim_int len = 0;
  TString header;
  
  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  header = TContent_HTTPHeader(iself->fContent);
  if (!header) {
    goto bailout;
  }
  len = TString_Length(header);
  if (out_header) {
    SLIM_ASSERT(in_len == len);
    jv_memcpy(out_header, TString_Locate(header), in_len);
    TString_Unlocate(header);
  }
 bailout:
  TWMNet_Unlock(self);
  return len;
}

/* **************************************************************** */
/* TWMNet_GetHTTPEntity                                             */
/* **************************************************************** */
slim_int
TWMNet_GetHTTPEntity(TWMNet self, slim_char *out_entity, slim_int in_len)
{
  iTWMNet *iself;
  slim_vhandle entity_hdl;
  slim_char *entity;
  slim_int len = 0;
  
  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  entity_hdl = TContent_Content(iself->fContent);
  if (!entity_hdl) {
    goto bailout;
  }
  entity = (slim_char *)slim_vhandle_lock(entity_hdl);
  len = TContent_ContentLength(iself->fContent);
  if (out_entity) {
    SLIM_ASSERT(in_len == len);
  	jv_memcpy(out_entity, entity, in_len);
  }
  slim_vhandle_unlock(entity_hdl);
 bailout:
  TWMNet_Unlock(self);
  return len;
}
#endif /* JAM_CONFIG_MIDP_USE_DRM */


/* **************************************************************** */
/* TWMNet_GetContentLength                                          */
/* **************************************************************** */
slim_int 
TWMNet_GetContentLength(TWMNet self)
{
  iTWMNet *iself;
  slim_int content_len = -1;
  THTTPChannel channel;

  iself = TWMNet_Locate(self);
  if (!iself->fContent) {
    goto bailout;
  }
  if (SLIM_URL_SCHEME_HTTP != iself->fRequest.fSchemeID 
      && SLIM_URL_SCHEME_HTTPS != iself->fRequest.fSchemeID) {
    content_len = TContent_ContentLength(iself->fContent);
    goto bailout;
  }
  /*
   * Since WMNet_NotifyProc is called from wmnet_state_changed(), 
   * where slim_stream_http.c is not yet copied fCoreSpec 
   * from THTTPChannel to TContent, TContent is not reflected 
   * a latest state of THTTPChannel. Therefore, I have to peek
   * THTTPChannel inside istead of TContent_XXX (2003/12/25 harasima)
   */
  channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
  /*
   * OriginLength holds length retreived by Content-Length header:
   * available when it accesses directly or via Apache proxy.
   */
  content_len = wmnet_channel_origin_length(channel);
  if (content_len <= 0) {
    slim_int len = wmnet_channel_current_length(channel);
    if (0 < len) {
      /*
       * CurrentLength counts total chunked size:
       * availble when it access via DeleGate proxy that specifies 
       * "Transfer-Encoding: chunked"
       */
      content_len = len;
    }
  }
 bailout:
  TWMNet_Unlocate(self);
  SLIM_DP(("[wmnet] STATUS: ContentLength: %d", content_len));
  return content_len;
}
 

/*
 * @brief Returns current size downloaded.
 */
slim_int
TWMNet_GetCurrentSize(TWMNet self)
{
  iTWMNet *iself;
  slim_int current_len = -1;
  THTTPChannel channel;

  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  if (SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
      || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
    channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
    current_len = wmnet_channel_current_length(channel);
  } else {
    current_len = TContent_CurrentLength(iself->fContent);
  }
  WMNET_ASSERT( 0 <= current_len );
  current_len;
 bailout:
  TWMNet_Unlock(self);
  SLIM_DP(("[wmnet] STATUS: CurrentSize: %d", current_len));
  return current_len;
}

/* **************************************************************** */
/* TWMNet_GetAvailableSize                                          */
/* **************************************************************** */
slim_int 
TWMNet_GetAvailableSize(TWMNet self)
{
  iTWMNet *iself;
  slim_int current_len;

  iself = TWMNet_Lock(self);
  current_len = TWMNet_GetCurrentSize(self) - iself->fOffset;
  TWMNet_Unlock(self);
  return current_len;
}
 

/* **************************************************************** */
/* TWMNet_ReadContent                                               */
/* **************************************************************** */
slim_int
TWMNet_ReadContent(TWMNet self, slim_byte *out_buf, slim_int in_len)
{
  iTWMNet *iself;
  slim_char *content;
  slim_int content_len, retval = -1;

  iself = TWMNet_Lock(self);
  if (!iself->fContent) {
    goto bailout;
  }
  content_len = TWMNet_GetContentLength(self);
  if (content_len <= 0) {
    if (TContent_IsComplete(iself->fContent)) {
      retval = WMNET_RETVAL_EOF;
      goto bailout;
    }
    if (SLIM_E_OK == TContent_ErrorCode(iself->fContent)) {
      retval = WMNET_RETVAL_WOULDBLOCK;
    } else {
      retval = WMNET_RETVAL_IO_ERROR;
    }
    retval = WMNET_RETVAL_ERROR;
    goto bailout;
  }
  if (content_len <= iself->fOffset) {
    retval = WMNET_RETVAL_EOF;
    goto bailout;
  }
  content_len -= iself->fOffset;
  if (out_buf) {
    content_len = SLIM_MIN(in_len, content_len);
    if (0 < content_len) {
      slim_vhandle content_vh;
      if (SLIM_URL_SCHEME_HTTP == iself->fRequest.fSchemeID 
          || SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID) {
        THTTPChannel channel;
        channel = XXX_WM_TContent_HTTPChannel(iself->fContent);
        content_vh = wmnet_channel_content(channel);
      } else {
        content_vh = TContent_Content(iself->fContent);
      }
      content = (slim_byte *)slim_vhandle_locate(content_vh) + iself->fOffset;
      slim_memcpy(out_buf, content, content_len);
      slim_vhandle_unlocate(content_vh);
      iself->fOffset += content_len;
    }
  }
  retval = content_len;
 bailout:
  TWMNet_Unlock(self);
  SLIM_DP(("[wmnet] STATUS: ReadContent: retval=%d", retval));
  return retval;
}

#if 0 /* LATER */
/* **************************************************************** */
/* TWMNet_GetCert                                                   */
/* **************************************************************** */
TJamCert
TWMNet_GetCert(TWMNet self)
{
  iTWMNet *iself;
  TJamCert cert;

  iself = TWMNet_Lock(self);
  WMNET_ASSERT( SLIM_URL_SCHEME_HTTPS == iself->fRequest.fSchemeID );
  cert = TJamCert_Create(iself->fCertList);
  TWMNet_Unlock(self);
  return cert;
}
#endif

/* **************************************************************** */
/* TWMNet_IsSecure                                                  */
/* **************************************************************** */
slim_bool
TWMNet_IsSecure(TWMNet self)
{
  slim_bool retval;

  retval = (slim_nil != TWMNet_Locate(self)->fCertList);
  TWMNet_Unlocate(self);
  return retval;
}


/* **************************************************************** */
/* TWMNet_GetOriginalStatusCode                                     */
/* **************************************************************** */
slim_int
TWMNet_GetOriginalStatusCode(TWMNet self)
{
  slim_int retval;
  iTWMNet *iself;

  iself = TWMNet_Locate(self);
  retval = iself->fOriginalStatusCode;
  TWMNet_Unlocate(self);
  return retval;
}


/* **************************************************************** */
/* TWMNet_GetOriginalURL                                            */
/* **************************************************************** */
slim_int
TWMNet_GetOriginalURL(TWMNet self, slim_char *out_url, slim_int in_len)
{
  slim_int retval = -1;
  TURLString url;
  iTWMNet *iself;

  iself = TWMNet_Locate(self);
  if (!iself->fContent) {
    goto bailout;
  }
  url = TContent_OriginalURL(iself->fContent);
  if (!url) {
    goto bailout;
  }
  retval = TURLString_Length(url);
  if (out_url) {
    retval = SLIM_MIN(retval, in_len);
    slim_memcpy(out_url, TURLString_Locate(url), retval);
    TURLString_Unlocate(url);
  }
 bailout:
  TWMNet_Unlocate(self);
  return retval;
}


/* **************************************************************** */
/* TWMNet_GetURL                                                    */
/* **************************************************************** */
slim_int
TWMNet_GetURL(TWMNet self, slim_char *out_url, slim_int in_len)
{
  slim_int retval = -1;
  TURLString url;
  iTWMNet *iself;

  iself = TWMNet_Locate(self);
  if (!iself->fContent) {
    goto bailout;
  }
  url = TContent_URL(iself->fContent);
  if (!url) {
    goto bailout;
  }
  retval = TURLString_Length(url);
  if (out_url) {
    retval = SLIM_MIN(retval, in_len);
    slim_memcpy(out_url, TURLString_Locate(url), retval);
    TURLString_Unlocate(url);
  }
 bailout:
  TWMNet_Unlocate(self);
  return retval;
}


/* **************************************************************** */
/* TWMNet_SetWholeTimeout                                           */
/* **************************************************************** */
void
TWMNet_SetWholeTimeout(TWMNet self, slim_int in_timeout)
{
  iTWMNet *iself;

  /* This call is effective before call to TWMNet_Connect(). */
  iself = TWMNet_Locate(self);
  iself->fWholeTimeout = in_timeout;
  TWMNet_Unlocate(self);
}


/* **************************************************************** */
/* TWMNetClass_Initialize                                           */
/* **************************************************************** */
TWMNetClass *
TWMNetClass_New(/*TJam *in_jam, */struct iWMNetCIOContext *in_context)
{
  TWMNetClass *cls;
  
  if (in_context->fContentClass) {
    wmnet_close_all_content(in_context->fContentClass);
  }

  cls = WMNetClass_Alloc();
  if (TWMNetClass_NULL == cls) {
    return slim_nil;
  }
  TWMNetClass_Bzero(cls);
  cls->fSSLCacheFromBrowser = slim_false;

  if (!WMNet_CIOContext_Initialize(&cls->fContext, in_context, 
                                   CIO_CONTEXT_OWNER_JAM)) {
    goto bailout;
  }
  if (! TSpecList_Initialize(&cls->fCommandList, sizeof(wmnet_command_t))) {
    WMNet_CIOContext_Finalize(&cls->fContext, CIO_CONTEXT_OWNER_JAM);
    goto bailout;
  }

  return cls;

 bailout:
  TWMNetClass_Free(cls);
  return slim_nil;
}


/* **************************************************************** */
/* TWMNetClass_ProcessCommand                                       */
/* **************************************************************** */
static slim_int
TWMNetClass_ProcessCommand(TWMNetClass *cls)
{
  slim_int retval = SLIM_INT_MAX, sleep;
  TSpecList *list;
  slim_pix pix, pix_next;
  wmnet_command_t cmd;

  list = &cls->fCommandList;
  pix = TSpecList_First(list);
  while (pix) {
    TSpecList_GetItem(list, pix, &cmd);
    pix_next = TSpecList_Next(list, pix);
    TSpecList_Remove(list, pix);
    sleep = (cmd.fCommandProc)(cmd.fSelf);
    if (sleep < retval) {
      retval = sleep;
    }
    pix = pix_next;
  }
  return retval;
}


/* **************************************************************** */
/* TWMNetClass_CloseAllKeepAlive                                    */
/* **************************************************************** */
void
TWMNetClass_CloseAllKeepAlive(TWMNetClass *cls)
{
  if (cls && cls->fContext.fLock) {
    cls->fSSLCacheFromBrowser = slim_false;
    cls->fPause = slim_false;
    wmnet_close_all_content(cls->fContext.fContentClass);
    TWMNetClass_ProcessCommand(cls);
    TWMNetClass_Stop(cls);
    HTTPStream_CloseAllKeepAlive(&cls->fContext.fChannelClass->fStreamClass);
/*    jvSetUIGuidancePeer(JV_UIGUIDANCE_LOADING, JV_UIGUIDANCE_STATE_OFF);
    jvSetUIGuidancePeer(JV_UIGUIDANCE_SECURE, JV_UIGUIDANCE_STATE_OFF);
    jvNotifyStatePeer_HTTP_STOPPED();
    jvNotifyStatePeer_HTTPS_STOPPED(); */
  }
}


/* **************************************************************** */
/* TWMNetClass_Finalize                                             */
/* **************************************************************** */
void
TWMNetClass_Finalize(TWMNetClass *cls)
{
  WMNET_ASSERT( TWMNetClass_NULL != cls );
  if (cls) { /* ZZZ I am afraid of a crash by removing this */
    TWMNetClass_CloseAllKeepAlive(cls);
    TSpecList_Finalize(&cls->fCommandList);
    WMNet_CIOContext_Finalize(&cls->fContext, CIO_CONTEXT_OWNER_JAM);
    TWMNetClass_Free(cls);
  }
}


/* **************************************************************** */
/* TWMNetClass_Progress                                             */
/* **************************************************************** */
slim_int 
TWMNetClass_Progress(TWMNetClass *cls)
{
  slim_int retval, sleep, count;
  TContentClass *content_cls;

  content_cls = cls->fContext.fContentClass;
  count = XXX_WM_Content_Count(content_cls);
  if (count <= 0 || cls->fPause) {
    return SLIM_INT_MAX; /* can sleep/suspend */
  }

  sleep = Content_Progress(cls->fContext.fContentClass, &count);
  retval = sleep;
  sleep = SSL_Timeout(cls->fContext.fSSLClass);
  if (sleep < retval) {
    retval = sleep;
  }
  sleep = TWMNetClass_ProcessCommand(cls);
  if (sleep < retval) {
    retval = sleep;
  }
  return retval;
}


/* **************************************************************** */
/* TWMNetClass_Terminate                                            */
/* **************************************************************** */
void
TWMNetClass_Terminate(TWMNetClass *cls)
{
  WMNET_ASSERT( TWMNetClass_NULL != cls );
  if (cls) { /* ZZZ I am afraid of a crash by removing this */
    TWMNetClass_CloseAllKeepAlive(cls);
  }
/*  jvSetUIGuidancePeer(JV_UIGUIDANCE_LOADING, JV_UIGUIDANCE_STATE_OFF);
  jvSetUIGuidancePeer(JV_UIGUIDANCE_ONLINE, JV_UIGUIDANCE_STATE_OFF); */
#ifdef JLT_CONFIG_DOJA 
/*  jvSetUIGuidancePeer(JV_UIGUIDANCE_SECURE, JV_UIGUIDANCE_STATE_OFF);*/
#endif /*(JLT_CONFIG_DOJA) */
/*  jvNotifyStatePeer_HTTP_STOPPED();
  jvNotifyStatePeer_HTTPS_STOPPED(); */
}


/* **************************************************************** */
/* TWMNetClass_SetPause                                             */
/* **************************************************************** */
void
TWMNetClass_SetPause(TWMNetClass *cls, slim_bool in_pause)
{
  cls->fPause = in_pause; /* only for SDF? */
}

#if defined ( JLT_CONFIG_DOJA ) && ( 30 <= JLT_CONFIG_DOJA )
TCertDB *
TWMNetClass_ExportTrustedCertDB(TWMNetClass *cls)
{
  return &cls->fContext.fSSLClass->fCertDB;  /* Ugh!: break encapsulation */
}

void
TWMNetClass_DisposeTrustedCertDB(TWMNetClass *cls, TCertDB *in_db)
{
  /* do nothing */
}
#endif /* JLT_CONFIG_DOJA && 30 <= JLT_CONFIG_DOJA */


#if 1
#define CIO_CONTEXT_ASSERT(x)  SLIM_ASSERT(x)
#define CIO_CONTEXT_DP(x)      JV_DP(x)


/* **************************************************************** */
/* CIO_CONTEXT_TYPE_XXX                                             */
/* **************************************************************** */
#define CIO_CONTEXT_TYPE_ALLOC(ty) ((ty *)jam_memory_alloc(sizeof(ty)))
#define CIO_CONTEXT_TYPE_FREE(p,ty)  jam_memory_free(p)
#define CIO_CONTEXT_TYPE_BZERO(p,ty)  slim_memset(p,0,sizeof(ty))


slim_bool
WMNet_CIOContext_Initialize(WMNetCIOContext out_c, WMNetCIOContext in_c,
                            slim_int owner)
{
  out_c->fCustomAux = in_c->fCustomAux;
  out_c->fCustomInitializeProc = in_c->fCustomInitializeProc;
  out_c->fCustomFinalizeProc = in_c->fCustomFinalizeProc;
  out_c->fCustomLockProc = in_c->fCustomLockProc;
  out_c->fCustomUnlockProc = in_c->fCustomUnlockProc;
  out_c->fPIN2InputAux = in_c->fPIN2InputAux;
  out_c->fPIN2InputProc = in_c->fPIN2InputProc;
  out_c->fPIN2AbortProc = in_c->fPIN2AbortProc;
  out_c->fDisconnectSSLAux = in_c->fDisconnectSSLAux;
  out_c->fDisconnectSSLProc = in_c->fDisconnectSSLProc;
  out_c->fDisconnectSSLAbortProc = in_c->fDisconnectSSLAbortProc;
  out_c->fPrivateKeyEncryptAux = in_c->fPrivateKeyEncryptAux;
  out_c->fPrivateKeyEncryptProc = in_c->fPrivateKeyEncryptProc;

  if (in_c->fDataArena && in_c->fMIMEInfClass && in_c->fSchmInfClass 
      && in_c->fChannelClass && in_c->fSSLClass  && in_c->fContentClass) {
  }

  CIO_CONTEXT_ASSERT( CIO_CONTEXT_OWNER_NOBODY == in_c->fOwner );
  out_c->fOwner = owner;
  
  out_c->fDataArena = CIO_CONTEXT_TYPE_ALLOC(TDataArena);
  if (!out_c->fDataArena) {
    goto bailout;
  }
  if (!TDataArena_Initialize(out_c->fDataArena)) {
    goto bailout;
  }
  
  out_c->fMIMEInfClass = CIO_CONTEXT_TYPE_ALLOC(TMIMEInfoClass);
  if (!out_c->fMIMEInfClass) {
    goto bailout;
  }
  if (!MIMEInfo_Initialize(out_c->fMIMEInfClass, out_c->fDataArena)) {
    goto bailout;
  }
  
  out_c->fSchmInfClass = CIO_CONTEXT_TYPE_ALLOC(TURLSchemeInfoClass);
  if (!out_c->fSchmInfClass) {
    goto bailout;
  }
  if (!URLSchemeInfo_Initialize(out_c->fSchmInfClass, out_c->fDataArena)) {
    goto bailout;
  }
  
  out_c->fSSLClass = CIO_CONTEXT_TYPE_ALLOC(TSSLClass);
  if (!out_c->fSSLClass) {
    goto bailout;
  }
  if (!SSL_Initialize(out_c->fSSLClass, slimGetTickCountPeer())) {
    goto bailout;
  }
  
  out_c->fChannelClass = CIO_CONTEXT_TYPE_ALLOC(THTTPChannelClass);
  if (!out_c->fChannelClass) {
    goto bailout;
  }
  if (!HTTPChannel_Initialize(out_c->fChannelClass, out_c->fMIMEInfClass, 
                              out_c->fSchmInfClass)) {
    goto bailout;
  }
  HTTPStream_RegisterSSLClass(&out_c->fChannelClass->fStreamClass, 
                              out_c->fSSLClass);
  
  out_c->fFilepClass = CIO_CONTEXT_TYPE_ALLOC(TFilepChannelClass);
  if (!out_c->fFilepClass) {
    goto bailout;
  }
  if (!FilepChannel_Initialize(out_c->fFilepClass, out_c->fMIMEInfClass, 
                               out_c->fSchmInfClass)) {
    goto bailout;
  }

  out_c->fContentClass = CIO_CONTEXT_TYPE_ALLOC(TContentClass);
  if (!out_c->fContentClass) {
    goto bailout;
  }
  if (!Content_Initialize(out_c->fContentClass, slim_nil, (slim_opaque)slim_nil, 
                          out_c->fMIMEInfClass, out_c->fSchmInfClass)) {
    goto bailout;
  }
  Content_RegisterChannel(out_c->fContentClass, SLIM_URL_SCHEME_HTTP, 
                          (TContentChannelClass *)out_c->fChannelClass);
  Content_RegisterChannel(out_c->fContentClass, SLIM_URL_SCHEME_HTTPS, 
                          (TContentChannelClass *)out_c->fChannelClass);
  Content_RegisterChannel(out_c->fContentClass, SLIM_URL_SCHEME_FILEP, 
                          (TContentChannelClass *)out_c->fFilepClass);
  
  out_c->fLock = slim_nil;
  if (in_c->fCustomInitializeProc) {
    if (! (*in_c->fCustomInitializeProc)(in_c->fCustomAux, out_c)) {
      goto bailout;
    }
  }
  return slim_true;

 bailout:
  WMNet_CIOContext_Finalize(out_c, owner);
  return slim_false;
}


/* **************************************************************** */
/* WMNet_CIOContext_Finalize                                        */
/* **************************************************************** */
void
WMNet_CIOContext_Finalize(WMNetCIOContext in_c, slim_int owner)
{
  SLIM_ASSERT( in_c );
  if (!in_c) {
    return;
  }

  if (in_c->fCustomFinalizeProc) {
    (*in_c->fCustomFinalizeProc)(in_c->fCustomAux, in_c);
  }
  if (in_c->fContentClass) {
    Content_Finalize(in_c->fContentClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fContentClass, TContentClass);
  }
  if (in_c->fFilepClass) {
    FilepChannel_Finalize(in_c->fFilepClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fFilepClass, TFilepChannelClass);
  }
  if (in_c->fChannelClass) {
    HTTPChannel_Finalize(in_c->fChannelClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fChannelClass, THTTPChannelClass);
  }
  if (in_c->fSSLClass) {
    SSL_Finalize(in_c->fSSLClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fSSLClass, TSSLClass);
  }
  if (in_c->fSchmInfClass) {
    URLSchemeInfo_Finalize(in_c->fSchmInfClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fSchmInfClass, TURLSchemeInfoClass);
  }
  if (in_c->fMIMEInfClass) {
    MIMEInfo_Finalize(in_c->fMIMEInfClass);
    CIO_CONTEXT_TYPE_FREE(in_c->fMIMEInfClass, TMIMEInfoClass);
  }
  if (in_c->fDataArena) {
    TDataArena_Finalize(in_c->fDataArena);
    CIO_CONTEXT_TYPE_FREE(in_c->fDataArena, TDataArena);
  }
  CIO_CONTEXT_TYPE_BZERO(in_c, struct iWMNetCIOContext);
}

#if ( 2012 <= CIO_CONTEXT_NMCS_VERSION )
/* **************************************************************** */
/* XXX_WM_TContentSpec_Abort                                           */
/* **************************************************************** */
void
XXX_WM_TContentSpec_Abort(TContentSpec self)
{
  iTContentSpec *iself;
  iself = TContentSpec_Locate(self);
  iself->fRefCount += 1;
  iself->fAbortCount += 1;
  TContentSpec_Unlocate(self);
#if ( 2012 == CIO_CONTEXT_NMCS_VERSION )
  TContentSpec_UseX(self, -1, slim_true); /* Disuse */
#else
  TContentSpec_DisuseX(self, slim_true);
#endif
}
#endif

#endif

/* **************************************************************** */
/* TWMNetClass_SetDNSServer                                         */
/* **************************************************************** */
void
TWMNetClass_SetDNSServer(TWMNetClass *in_cls, slim_ip_addr *in_prim, slim_ip_addr *in_sec)
{
	THTTPStreamClass *stream_cls;

	SLIM_ASSERT(in_cls != slim_nil);
	SLIM_ASSERT(in_prim != slim_nil);
	SLIM_ASSERT(in_sec != slim_nil);
	SLIM_ASSERT(in_cls->fContext.fChannelClass != slim_nil);

	stream_cls = &in_cls->fContext.fChannelClass->fStreamClass;
	HTTPStream_SetDNSServer(stream_cls, in_prim, in_sec);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

/*
Local Variables:
mode: c
tab-width: 2
c-basic-offset: 2
indent-tabs-mode: nil
End:
*/
