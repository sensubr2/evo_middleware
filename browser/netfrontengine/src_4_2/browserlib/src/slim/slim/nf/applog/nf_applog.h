/*
	public / nf_applog.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef NF_APPLOG_H_PUBLIC
#define NF_APPLOG_H_PUBLIC

#include <slim/slim.h>
#include <slim/nf/applog/nf_applog_queue.h>
#include <slim/nf/applog/pref0.h>
#include <slim/nf/applog/nf_applog_xml.h>

SLIM_BEGIN_C_LINKAGE

typedef slim_handle TAppLogBuffer;
typedef struct TAppLogManager_ TAppLogManager;/*forward decl*/

#define SLIM_APPLOG_DEFAULT_PREFERENCE_XML_PRE SLIM_T("<log><entry id='widget'><url>")
#define SLIM_APPLOG_DEFAULT_SERVER_URL SLIM_T("http://157.78.56.128/contents/latest/nf4/Widget/contents/ChunkPost/chunk_result.php")
#define SLIM_APPLOG_DEFAULT_PREFERENCE_XML_POST SLIM_T("</url></entry></log>")

enum {
	SLIM_APPLOG_MNGR_QUERY_UPDATE_START,
	SLIM_APPLOG_MNGR_NOTIFY_AUTH_NOTFOUND_ERROR,
	SLIM_APPLOG_MNGR_NOTIFY_BUFFER_ERROR,
	SLIM_APPLOG_MNGR_NOTIFY_HTTP_ERROR,
	SLIM_APPLOG_MNGR_NOTIFY_HTTP_STATUS_CODE_ERROR,
	SLIM_APPLOG_MNGR_NOTIFY_UPDATE_ABORTED,
	SLIM_APPLOG_MNGR_NOTIFY_UPDATE_END,
	SLIM_APPLOG_MNGR_NOTIFY_UPDATES
};

enum {
	SLIM_APPLOG_REQUEST_UPDATE_BY_APP = 0,
	SLIM_APPLOG_REQUEST_UPDATE_BY_ALERT_SIZE_OVER,
	SLIM_APPLOG_REQUEST_UPDATE_BY_MAX_SIZE,
	SLIM_APPLOG_REQUEST_UPDATE_BY_CONNECT_CHANCE,
	SLIM_APPLOG_REQUEST_UPDATE_BYS
};

enum {
	SLIM_APPLOG_DEBUG_INFO_PUTLOG,
	SLIM_APPLOG_DEBUG_INFO_GETLOG,
	SLIM_APPLOG_DEBUG_INFO_WRITELOG_TO_BUFFER,
	SLIM_APPLOG_DEBUG_INFO_BUFFER_TO_FILE,
	SLIM_APPLOG_DEBUG_INFO_SERVER_UPDATED
};

struct TAppLogNotifyInfo_QueryUpdate_ {
	slim_int fReason;
};
typedef struct TAppLogNotifyInfo_QueryUpdate_ TAppLogNotifyInfo_QueryUpdate;

struct TAppLogNotifyInfo_AuthNotFoundError_ {
	TURLString fURL;
};
typedef struct TAppLogNotifyInfo_AuthNotFoundError_ TAppLogNotifyInfo_AuthNotFoundError;

struct TAppLogNotifyInfo_HTTPError_ {
	TString fId;
	slim_int fErrorCode;
	TURLString fURL;
};
typedef struct TAppLogNotifyInfo_HTTPError_ TAppLogNotifyInfo_HTTPError;

struct TAppLogNotifyInfo_HTTPStatusCodeError_ {
	TString fId;
	slim_int fStatusCode;
	TURLString fURL;
};
typedef struct TAppLogNotifyInfo_HTTPStatusCodeError_ TAppLogNotifyInfo_HTTPStatusCodeError;

struct TAppLogNotifyInfo_ {
	slim_int fType;
	TAppLogManager *fAppLogManager;
	union {
		TAppLogNotifyInfo_QueryUpdate QueryUpdate;
		TAppLogNotifyInfo_AuthNotFoundError AuthNotFoundError;
		TAppLogNotifyInfo_HTTPError HTTPError;
		TAppLogNotifyInfo_HTTPStatusCodeError HTTPStatusCodeError;
	} u;
};
typedef struct TAppLogNotifyInfo_ TAppLogNotifyInfo;

typedef void (*AppLogManager_WakeupCallback)(slim_opaque in_aux);

struct TAppLogManagerInitInfo_ {
	THTTPStreamClass *fHTTPStreamClass;
	AppLogManager_WakeupCallback fWakeupCallback;
	slim_opaque fWakeupCallbackAux;
};
typedef struct TAppLogManagerInitInfo_ TAppLogManagerInitInfo;

typedef struct iTAppLogManagerSendContext_** TAppLogManagerSendContext;
#define TAppLogManagerSendContext_Lock(self) slim_handle_lock((slim_handle)(self))
#define TAppLogManagerSendContext_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TAppLogManagerSendContext_Locate(self) slim_handle_locate((slim_handle)(self))
#define TAppLogManagerSendContext_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define AppLogManagerSendContext_New0(sz) ((TAppLogManagerSendContext)slim_handle_zeroalloc(sz))
#define TAppLogManagerSendContext_Delete0(self) (slim_handle_free((slim_handle)self))

typedef void (*AppLogManager_NotifyInfoCallback)(slim_opaque in_aux, TAppLogNotifyInfo *in_info);

struct TAppLogNotifyDebugInfo_ {
	slim_int fType;
	TAppLogQueueItem *fItem;
	slim_int fSeqNum;
	slim_bool fIsLastBlockCopyOfFile;
};
typedef struct TAppLogNotifyDebugInfo_ TAppLogNotifyDebugInfo;
typedef void (*AppLogManager_NotifyDebugInfoCallback)(TAppLogNotifyDebugInfo *in_info);

struct TAppLogManager_ {
	slim_int fState;
	slim_int fBlockSize;
	slim_int fRequestUpdateReason;
	THTTPStreamClass *fHTTPStreamClass;
	slim_int fFlag;/*SLIM_APPLOG_MNGR_FLAG_xxx*/
	HTTPStreamWakeUpCallbackProc fOriginalHTTPWakeup;
	slim_opaque fOriginalHTTPWakeupAux;
	AppLogManager_WakeupCallback fWakeupCallback;
	slim_opaque fWakeupCallbackAux;
	slim_pix fSendingEntryPix;
	TAppLogManagerSendContext fCtx;
	TAppLogManagerPref fPref;
	TAppLogQueue fQueue;
	TTree fTree;
	slim_pix fLogEntryRoot;
	TAppLogBuffer fPreSendBuf;
	TAppLogBuffer fSendBuf;
	TAppLogXMLTree fAppLogXMLTree;
	TAppLogXMLParser fAppLogXMLParser;
	TAppLogXMLParserClass fAppLogXMLParserClass;

	AppLogManager_NotifyInfoCallback fNotifyInfoCallback;
	slim_opaque fNotifyInfoCallbackAux;
	AppLogManager_NotifyDebugInfoCallback fNotifyDebugInfoCallback;
};

SLIM_API slim_bool TAppLogManager_Initialize(TAppLogManager *self, TAppLogManagerInitInfo *in_init_info);
SLIM_API void TAppLogManager_Finalize(TAppLogManager *self);
SLIM_API slim_int TAppLogManager_AddPreferenceXML(TAppLogManager *self, slim_char *in_buf, slim_int in_len);
SLIM_API slim_int TAppLogManager_Progress(TAppLogManager *self);
SLIM_API slim_int TAppLogManager_PutLog(TAppLogManager *self, slim_char *in_id, slim_byte *in_value, slim_int in_value_len);
SLIM_API void TAppLogManager_RequestUpdate(TAppLogManager *self, slim_int in_reason);
SLIM_API void TAppLogManager_SetNotifyInfoCallback(TAppLogManager *self, AppLogManager_NotifyInfoCallback in_callback, slim_opaque in_aux);
SLIM_API void TAppLogManager_ReplyToQueryUpdate(TAppLogManager *self, slim_bool in_ok);
SLIM_API void TAppLogManager_Abort(TAppLogManager *self);
SLIM_API void TAppLogManager_DoAbort(TAppLogManager *self);
SLIM_API void TAppLogManager_SetPref(TAppLogManager *self, TAppLogManagerPrefSet *in_set);
SLIM_API slim_int TAppLogManager_SetAuthInfo(TAppLogManager *self, slim_char *in_user_id, slim_char *in_pass, slim_char *in_url);
void TAppLogManager_SetNotifyDebugInfoCallback(TAppLogManager *self, AppLogManager_NotifyDebugInfoCallback in_callback);

#ifdef _DEBUG
#define SLIM_APPLOG_USE_UNITTEST
#endif

SLIM_END_C_LINKAGE

#endif/*NF_APPLOG_H_PUBLIC*/
