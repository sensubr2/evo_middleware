/*
 * wmnet_glue.h
 * Copyright (C) 2003-2005 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#ifndef WMNET_GLUE_H_PRIVATE
#define WMNET_GLUE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* copied from wmnet.h start */
typedef struct TWMNetClass_ TWMNetClass;
#define TWMNetClass_NULL ((TWMNetClass *)0)

typedef slim_handle wmnet_t;
#define WMNET_ID_NULL ((slim_int)slim_nil)

typedef void (*WMNet_NotifyProc)(slim_opaque in_arg, slim_int in_download_id, 
								  slim_int in_result, slim_int in_status_code);

enum {
	JAM_MIME_UNKNOWN = -1,
	JAM_MIME_APPLICATION_X_JAM = 0,
	JAM_MIME_APPLICATION_X_SDF,
	JAM_MIME_APPLICATION_JAVA_ARCHIVE,
	JAM_MIME_APPLICATION_X_JAVA,
	JAM_MIMES
};

enum {
	WMNET_RESULT_ERROR          = -1,
	WMNET_RESULT_WHOLE_TIMEOUT  = -2,
	WMNET_RESULT_AUTH_UNKNOWN   = -3,
	WMNET_RESULT_AUTH_INCORRECT = -4,
	/* if a user select "no" at SSL confirmation dialog */
	WMNET_RESULT_SSL_TERMINATED = -5, 
	/* other SSL errors */
	WMNET_RESULT_SSL_ERROR      = -6, 
	WMNET_RESULT_SSL_MT_COMPETITION = -7,
	WMNET_RESULT_SIZE_OVER      = -8,
	WMNET_RESULT_REQUEST_TIMEOUT = -9,

	WMNET_RESULT_BLOCKED = 0,
	WMNET_RESULT_SSL_HANDSHAKING, /* TWMNet_GetCert() is not available at this result */
	WMNET_RESULT_SSL_CLIENT_AUTHENTICATING,
	WMNET_RESULT_OK_HEADER,
	WMNET_RESULT_OK_CONTENT,
	WMNET_RESULT_CLOSED,
	WMNET_RESULTS
};

enum {
	WMNET_OP_ADF,
	WMNET_OP_JAR,
	WMNET_OP_POST,
	WMNET_OP_SDF,
	WMNET_OP_SDF_CHECK,
	WMNET_OP_PAY_NOTIFY,
	WMNET_OP_BAD_CONTENT_NOTIFY,
	WMNET_OPERATIONS
};
#define wmnet_status_need_authentication(status_code) \
(401 == (status_code) || 407 == (status_code))
#define wmnet_status_error(status_code) \
(400 <= (status_code))
#define wmnet_status_redirect(status_code) \
(300 <= (status_code) && 400 > (status_code))
/* copied from wmnet.h end */

/* copied from jam.h start */
typedef struct TWMNetSession_ TWMNetSession;
struct TWMNetSession_ {
	slim_char *fURL;
	slim_int   fURLLen;
	slim_byte  *fSSLSession;
	slim_int   fSSLSessionLen;
	slim_int   fAuthTarget;
	slim_int   fAuthType;
	slim_char *fUser;
	slim_int   fUserLen;
	slim_char *fPass;
	slim_int   fPassLen;
	slim_char *fRealm;
	slim_int   fRealmLen;
	slim_char *fChallenge;
	slim_int   fChallengeLen;
	slim_char *fNonce;
	slim_int   fNonceLen;
};

typedef struct TWMNetOption_ TWMNetOption;
struct TWMNetOption_ {
	slim_char *proxy_host;
	slim_int	 proxy_host_len;
	slim_int	 proxy_http_port;
	slim_int	 proxy_https_port;
	slim_int   http_timeout;
	slim_char *proxy_user;
	slim_int   proxy_user_len;
	slim_char *proxy_pass;
	slim_int   proxy_pass_len;
	slim_char *prim_dns;
	slim_int	 prim_dns_len;
	slim_char *second_dns;
	slim_int	 second_dns_len;
	TWMNetSession session;
};
/* copied from jam.h end */

/* co from ciocontext start */

enum {
  CIO_CONTEXT_OWNER_NOBODY = 0,
  CIO_CONTEXT_OWNER_BROWSER,
  CIO_CONTEXT_OWNER_JAM,
  CIO_CONTEXT_OWNER_CIO,
  CIO_CONTEXT_OWNERS
};

typedef void (*CIOPIN2InputReply)(void *reply_id, slim_int index);
typedef void (*CIOPrivateKeyEncryptReply)(void *reply_id, 
                                          slim_byte *buf, slim_int len);
typedef void (*CIODisconnectSSLReply)(void *reply_id, slim_int index);

typedef struct iWMNetCIOContext {
  slim_int                     fOwner;
  struct cio_context_lock      *fLock;
  struct TDataArena_           *fDataArena;
  struct TMIMEInfoClass_       *fMIMEInfClass;
  struct TURLSchemeInfoClass_  *fSchmInfClass;
  struct THTTPChannelClass_    *fChannelClass; 
  struct TSSLClass_            *fSSLClass;
  struct TContentClass_        *fContentClass; 
  struct TFilepChannelClass_   *fFilepClass;

  void *fCustomAux;
  slim_bool (*fCustomInitializeProc)(void *fCustomAux, 
                                   struct iWMNetCIOContext *self);
  void (*fCustomFinalizeProc)(void *fCustomAux, struct iWMNetCIOContext *self);
  slim_bool (*fCustomLockProc)(void *fCustomAux, struct iWMNetCIOContext *self);
  void (*fCustomUnlockProc)(void *fCustomAux, struct iWMNetCIOContext *self);

  void *fPIN2InputAux;
  slim_int (*fPIN2InputProc)(void *fPIN2InputAux, void *in_reply_id, 
                             CIOPIN2InputReply in_reply);
  slim_int (*fPIN2AbortProc)(void *fPIN2InputAux, slim_int in_type);

  void *fDisconnectSSLAux;
  slim_int (*fDisconnectSSLProc)(void *fDisconnectSSLAux, void *in_reply_id, 
                                 CIODisconnectSSLReply in_reply);
  slim_int (*fDisconnectSSLAbortProc)(void *fDisconnectSSLAux, 
                                      slim_int in_type);

  void *fPrivateKeyEncryptAux;
  slim_int (*fPrivateKeyEncryptProc)(void *fPrivateKeyEncryptAux, 
                                     void *in_reply_id, 
                                     slim_byte *in_key, slim_int in_key_len,
                                     slim_byte *in_buf, slim_int in_buf_len,
                                     CIOPrivateKeyEncryptReply in_reply);

  slim_char                      *proxy_host;
  slim_int                        proxy_host_len;
  slim_int                        proxy_http_port;
  slim_int                        proxy_https_port;
} iWMNetCIOContext;


/*
 * A macro name starts with XXX_ means obsoleted in SLIM, but 
 * CIO/WMNET still need them. We should request these functions
 * for SLIM standard (2005/08/03 harasima)
 */

#ifdef SLIM_BUILDING_LIBRARIES
  #ifdef SLIM_CONFIG_CC_STRUCTALIGN_LOG
    #ifdef SLIM_HTTP_FLAG_ENABLE_REDIRECT_CALLBACK
      #define CIO_CONTEXT_NMCS_VERSION 3309 /* NMCS3.3 + CoreSP9 */
    #else
      #define CIO_CONTEXT_NMCS_VERSION 3300 /* NMCS3.3? */
    #endif
  #else
    #define CIO_CONTEXT_NMCS_VERSION 2012 /* HARP2.0.12? */
  #endif
#else
  #ifdef TContentSpec_ErrorCode
    #define CIO_CONTEXT_NMCS_VERSION 2010 /* HARP2.0.10 */
  #else
    #define CIO_CONTEXT_NMCS_VERSION 2006 /* HARP2.0.6 */
  #endif
#endif

#if    ( 2006 == CIO_CONTEXT_NMCS_VERSION )
#define XXX_WM_TContent_ContentSpec(o)  ((TContentSpec) \
(slim_handle_peek_handle((o), SLIM_OFFSETOF(iTContent, fContentSpec))))
#define XXX_WM_TContent_HTTPChannel(o)  ((THTTPChannel) \
(TContent_GetPtr((o), SLIM_OFFSETOF(iTContentSpec, fContentChannel))))
#define XXX_WM_TContentSpec_ErrorCode(o) \
(TContentSpec_GetInt((o), SLIM_OFFSETOF(iTContentSpec, fErrorCode)))
#define XXX_WM_TContentRequest_InitializeUS(o,f,m,u,r,c,x) \
(TContentRequest_InitializeUS(o,f,m,u,r,c))
#define XXX_WM_TContentSpec_Abort(o)  (TContentSpec_Abort(o))
#define XXX_WM_Content_Count(c)  (TObjectList_Length(&((c)->fList)))
#define XXX_WM_iTHTTPChannel_GetSpec(o,f)  ((o)->fCoreSpec.f##f)
#define XXX_WM_TString_SeekFormat  TString_SeekFormat 

#elif ( 2010 == CIO_CONTEXT_NMCS_VERSION )
#define XXX_WM_TContent_ContentSpec(o)  ((TContentSpec) \
(slim_handle_peek_handle((o), SLIM_OFFSETOF(iTContent, fContentSpec))))
#define XXX_WM_TContent_HTTPChannel(o)  ((THTTPChannel) \
(TContent_GetPtr((o), SLIM_OFFSETOF(iTContentSpec, fContentChannel))))
#define XXX_WM_TContentSpec_ErrorCode(o)  TContentSpec_ErrorCode(self)
#define XXX_WM_TContentRequest_InitializeUS(o,f,m,u,r,c,x) \
(TContentRequest_I18NInitializeUS(s,c,f,m,r,u,SLIM_CHARSET_US_ASCII,x))
#define XXX_WM_WM_TContentSpec_Abort(o)  (TContentSpec_Abort(o))
#define XXX_WM_Content_Count(c)  (TObjectList_Length(&((c)->fList)))
#define XXX_WM_iTHTTPChannel_GetSpec(o,f)  ((o)->fCoreSpec.f##f)
#define XXX_WM_TString_SeekFormat  TString_SeekFormat 

#elif ( 2012 == CIO_CONTEXT_NMCS_VERSION )
#define XXX_WM_TContent_ContentSpec(o)  (TContent_ContentSpec(o))
#define XXX_WM_TContent_HTTPChannel(o)  ((THTTPChannel) \
(TContentSpec_ContentChannel(TContent_ContentSpec((o)))))
#define XXX_WM_Content_Count(c)  (TSpecList_Length(&((c)->fContentSpecList.fList)))
#define XXX_WM_TContentSpec_ErrorCode(o)  (TContentSpec_ErrorCode(o))
#define XXX_WM_TContentRequest_InitializeUS(o,f,m,u,r,c,x) \
(TContentRequest_I18NInitializeUS(o,c,f,m,r,u,SLIM_CHARSET_US_ASCII,x))
#define XXX_WM_TContentSpec_Abort(o)  \
(TContentSpec_UseX((o),1,slim_true), TContentSpec_UseX((o),-1,slim_false))
#define XXX_WM_iTHTTPChannel_GetSpec(o,f) \
(TContentCoreSpec_##f(TContentSpec_CoreSpec((o)->fContentSpec)))
#define XXX_WM_TContentSpecList_GetItem(o,p,s) (*(s)=TContentSpecList_GetItem(o,p))
#define XXX_WM_TString_SeekFormat  TString_SeekFormat 

#elif ( 3300 <= CIO_CONTEXT_NMCS_VERSION )
#define XXX_WM_TContent_ContentSpec(o)  (TContent_ContentSpec(o))
#define XXX_WM_TContent_HTTPChannel(o)  ((THTTPChannel) \
(TContentSpec_ContentChannel(TContent_ContentSpec((o)))))
#define XXX_WM_Content_Count(c)  (TTree_Items(&((c)->fContentSpecList.fList)))
#define XXX_WM_TContentSpec_ErrorCode(o)  (TContentSpec_ErrorCode(o))
#define XXX_WM_TContentRequest_InitializeUS(o,f,m,u,r,c,x) \
(TContentRequest_I18NInitializeUS(o,c,f,m,r,u,SLIM_CHARSET_US_ASCII,x))
void XXX_WM_TContentSpec_Abort(struct iTContentSpec_ **self);
#define XXX_WM_iTHTTPChannel_GetSpec(o,f) \
(TContentCoreSpec_##f(TContentSpec_CoreSpec((o)->fContentSpec)))
#define XXX_WM_TContentSpecList_GetItem(o,p,s)  (TContentSpecList_GetItem(o,p,s))

#endif /* CIO_CONTEXT_NMCS_VERSION */

#define XXX_WM_iTHTTPStream_PStream(i) \
((i)->fClass->fStreamPool.fEntries[(i)->fStreamDesc].fPStream)
#define XXX_WM_iTHTTPStream_TCPDesc(i) \
((slim_int)XXX_WM_iTHTTPStream_PStream(i)->fTCPDesc)
#define XXX_WM_iTHTTPStream_SocketDesc(i) \
((i)->fClass->fStreamPool.fSocketDesc.fDesc[XXX_WM_iTHTTPStream_TCPDesc(i)])
#define XXX_WM_iTHTTPStream_SSL(i) \
(((i)->fStreamDesc < 0 || !XXX_WM_iTHTTPStream_PStream(i)) ? slim_nil : \
(XXX_WM_iTHTTPStream_SocketDesc(i).fSSL))

#define XXX_WM_THTTPAuthCache_LocateInfo(iself, pix) \
((THTTPAuthInfo *)TTree_LockItem(&(iself)->fBase, pix))
#define XXX_WM_THTTPAuthCache_UnlocateInfo(iself, pix) \
(TTree_UnlockItem(&(iself)->fBase, pix))

#define XXX_WM_SLIM_HTTP_STREAM_FLAG_ENCODED \
 (SLIM_HTTP_STREAM_FLAG_ENCODED_DEFLATE|SLIM_HTTP_STREAM_FLAG_ENCODED_GZIP)

#ifdef JV_DEBUG
extern slim_char *dbg_slim_http_state(slim_int state);
extern slim_char *dbg_slim_http_error(slim_int err);
extern slim_char *dbg_slim_mime(slim_int mime);
#endif /* JV_DEBUG */


#ifdef JLT_CONFIG_PD_FOMA
#include <cldc/doja/doja40_apppeer.h>
#define jvNotifyStatePeer_HTTP_STARTED() \
 (void)(appNotifyStatePeer(APP_ORIGINATOR_JAVA, APP_STATE_HTTP_STARTED, 0))
#define jvNotifyStatePeer_HTTP_STOPPED() \
 (void)(appNotifyStatePeer(APP_ORIGINATOR_JAVA, APP_STATE_HTTP_STOPPED, 0))
#define jvNotifyStatePeer_HTTPS_STARTED() \
 (void)(appNotifyStatePeer(APP_ORIGINATOR_JAVA, APP_STATE_HTTPS_STARTED, 0))
#define jvNotifyStatePeer_HTTPS_STOPPED() \
 (void)(appNotifyStatePeer(APP_ORIGINATOR_JAVA, APP_STATE_HTTPS_STOPPED, 0))
#else /* !JLT_CONFIG_PD_FOMA */
#define jvNotifyStatePeer_HTTP_STARTED()
#define jvNotifyStatePeer_HTTP_STOPPED()
#define jvNotifyStatePeer_HTTPS_STARTED()
#define jvNotifyStatePeer_HTTPS_STOPPED()
#endif /* !JLT_CONFIG_PD_FOMA */

/* copied from ciocontext.h end */

/* copied from libcldc.h start */

typedef struct iWMNetCIOContext   *WMNetCIOContext;

/* copied from libcldc.h end */


/* **************************************************************** */
/* WMNET_RETVAL_XXX                                                */
/* **************************************************************** */
enum {
  WMNET_RETVAL_OK           =  0,
  WMNET_RETVAL_EOF          =  0,
  WMNET_RETVAL_ERROR        = -1,
  WMNET_RETVAL_WOULDBLOCK   = -2,
  WMNET_RETVAL_IO_ERROR     = -3,
  WMNET_RETVAL_TIMEDOUT     = -4,
  WMNET_RETVAL_NOT_FOUND    = -5,
  WMNET_RETVAL_NO_MEMORY    = -6,
  WMNET_RETVAL_NO_RESOURCE  = -7,
  WMNET_RETVAL_NO_STORAGE   = -8,
  WMNET_RETVAL_INVALID      = -9,
  WMNET_RETVAL_END_OF_ENUM  = -10
};


/* **************************************************************** */
/* WMNet_XXXXConfirmProc                                           */
/* **************************************************************** */
typedef void (*WMNet_HttpsReplyProc)(slim_int in_reply_arg, 
									  slim_int in_type, 
									  slim_bool in_ret);
typedef slim_bool (*WMNet_HttpsConfirmProc)
	 (slim_opaque in_confirm_aux, WMNet_HttpsReplyProc in_reply,
	  slim_int in_reply_arg, slim_int in_type);

typedef void (*WMNet_RedirectReplyProc)(slim_int in_reply_arg);
typedef slim_bool (*WMNet_RedirectConfirmProc)
	 (slim_opaque in_confirm_aux, WMNet_RedirectReplyProc in_reply,
	  slim_int in_reply_arg, slim_int in_status_code);


/* **************************************************************** */
/* TWMNetClass                                                     */
/* **************************************************************** */
TWMNetClass *
TWMNetClass_New(/*TJam *in_jam, */struct iWMNetCIOContext *in_context);

void
TWMNetClass_Finalize(TWMNetClass *cls);

slim_int 
TWMNetClass_Progress(TWMNetClass *cls);

void
TWMNetClass_Terminate(TWMNetClass *cls);

/*
 * n.b. Since TCK uses same URL to fetch tests, using a proxy 
 * may remain last 404(not found) result in the proxy server.
 * To avoid this problem, set proxy_host as nil in your
 * package/harp/wireless/target/win32/frontbed.ini 
 * At that time, DNS configuration is necessary. 
 * (2003/01/08 harasima)
 */
slim_int
TWMNetClass_SetOption(TWMNetClass *cls, TWMNetOption *in_opt);

void
TWMNetClass_SetTimeout(TWMNetClass *cls, slim_int in_connect, slim_int in_request, slim_int in_response);

slim_int
TWMNetClass_SetUserAgent(TWMNetClass *cls, slim_char *in_s, slim_int len);

slim_int
TWMNetClass_SetDefaultHeaders(TWMNetClass *cls, slim_char *in_s, slim_int len);

void
TWMNetClass_ClearSSLSessionCache(TWMNetClass *cls);

void
TWMNetClass_SetPause(TWMNetClass *cls, slim_bool in_pause);

#if defined ( JLT_CONFIG_DOJA ) && ( 30 <= JLT_CONFIG_DOJA )
TCertDB *
TWMNetClass_ExportTrustedCertDB(TWMNetClass *cls);
void
TWMNetClass_DisposeTrustedCertDB(TWMNetClass *cls, TCertDB *in_db);
#endif /* defined JLT_CONFIG_DOJA && JLT_CONFIG_DOJA >= 30 */


/* **************************************************************** */
/* TWMNet                                                          */
/* **************************************************************** */
typedef slim_handle TWMNet;
#define TWMNet_NULL ((TWMNet)0)

TWMNet
TWMNet_Open(TWMNetClass *cls, slim_char *in_url, slim_int url_len, 
             slim_int operation);

void
TWMNet_Close(TWMNet self);

void
TWMNet_SetAuthInfo(TWMNet self, 
                    slim_char *user, slim_int user_len, 
                    slim_char *pass, slim_int pass_len);

slim_int
TWMNet_SetPostData(TWMNet self, slim_byte *data, slim_int data_len);

void
TWMNet_EnableRedirect(TWMNet self, slim_bool enable);

void
TWMNet_SetMaxRedirect(TWMNet self, slim_int max);

void
TWMNet_IgnoreContentType(TWMNet self, slim_bool ignore);

void
TWMNet_DenyRelativeRedirect(TWMNet self, slim_bool deny);

/*
 * n.b. MUST NOT call TWMNet_Close() in this notify proc 
 * (2003/01/08 harasima)
 */
slim_int
TWMNet_Connect(TWMNet self,
				WMNet_NotifyProc notify_proc, 
				slim_opaque notify_aux,
				WMNet_HttpsConfirmProc https_confirm_proc, 
				slim_opaque https_confirm_aux,
				WMNet_RedirectConfirmProc redirect_confirm_proc, 
				slim_opaque redirect_confirm_aux);

slim_int 
TWMNet_GetContentType(TWMNet self, slim_char *out_type, slim_int in_len);

#ifdef JAM_CONFIG_MIDP_USE_DRM
slim_int
TWMNet_GetHTTPHeader(TWMNet self, slim_char *out_type, slim_int in_len);

slim_int
TWMNet_GetHTTPEntity(TWMNet self, slim_char *out_entity, slim_int in_len);
#endif /* JAM_CONFIG_MIDP_USE_DRM */

slim_int 
TWMNet_GetContentLength(TWMNet self);

slim_int 
TWMNet_GetContentEncoding(TWMNet self);

slim_int
TWMNet_GetCurrentSize(TWMNet self);

slim_int 
TWMNet_GetAvailableSize(TWMNet self);

slim_int
TWMNet_ReadContent(TWMNet self, slim_byte *out_buf, slim_int in_len);

#if 0 /* LATER */
TJamCert
TWMNet_GetCert(TWMNet self);
#endif

slim_bool
TWMNet_IsSecure(TWMNet self);

slim_int
TWMNet_GetOriginalStatusCode(TWMNet self);

slim_int
TWMNet_GetOriginalURL(TWMNet self, slim_char *out_url, slim_int in_len);

slim_int
TWMNet_GetURL(TWMNet self, slim_char *out_url, slim_int in_len);

void
TWMNet_SetWholeTimeout(TWMNet self, slim_int in_timeout);

slim_bool
TWMNet_IsHttps(TWMNet self);

void
TWMNetClass_CloseAll(TWMNetClass *cls);

void
TWMNetClass_SetDNSServer(TWMNetClass *in_cls, slim_ip_addr *in_prim, slim_ip_addr *in_sec);

SLIM_END_C_LINKAGE

#endif /* WMNET_GLUE_H_PRIVATE */

/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/
