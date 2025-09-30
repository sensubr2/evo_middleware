/*
	pushstd.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUSH_STD_H
#define SLIM_PUSH_STD_H

SLIM_BEGIN_C_LINKAGE

#ifndef SLIM_CONFIG_DISABLE_HTTPD
#define SLIM_CONFIG_USE_HTTPD
#endif

/* TPushCommand related */

/* fCommandID */
enum {
	SLIM_PUSHCMD_NOTIFY_NONE = 0, /* */

	SLIM_PUSHCMD_NOTIFY_ARRIVAL,
	SLIM_PUSHCMD_NOTIFY_DELETED,
	SLIM_PUSHCMD_NOTIFY_CONNECTION_STATE,
	SLIM_PUSHCMD_NOTIFY_ERROR,
	SLIM_PUSHCMD_NOTIFY_ARRIVAL_EXTERNAL,
	SLIM_PUSHCMD_NOTIFY_TYPES,
	SLIM_PUSHCMD_OEM = 100,
	SLIM_PUSHCMD_USER = 200
};

#if 0
enum {
	SLIM_MAILER_STATE_START = 0,
	SLIM_MAILER_STATE_DONE,
	SLIM_MAILER_STATE_STATES
};

struct TPushCommand_State_ {
	slim_int fState;
};
typedef struct TPushCommand_State_ TPushCommand_State;
#endif

/* SLIM_PUSHCMD_NOTIFY_ARRIVAL */

struct TPushCommand_NotifyArrival_ {
	slim_pix fPix;
};
typedef struct TPushCommand_NotifyArrival_ TPushCommand_NotifyArrival;

/* SLIM_PUSHCMD_NOTIFY_DELETED */

struct TPushCommand_NotifyDeleted_ {
	slim_pix fPix; /* slim_pix_nil == 0 : Arrival Mail is deleted */
};
typedef struct TPushCommand_NotifyDeleted_ TPushCommand_NotifyDeleted;

/* SLIM_PUSHCMD_NOTIFY_CONNECTION_STATE */

struct TPushCommand_NotifyConnectionState_ {
	slim_int  fState;
};
typedef struct TPushCommand_NotifyConnectionState_ TPushCommand_NotifyConnectionState;

enum {
	SLIM_PUSH_CONNECTION_ST_OPEN_REQ, /* not use yet */
	SLIM_PUSH_CONNECTION_ST_OPEN_OK,
	SLIM_PUSH_CONNECTION_ST_CLOSE,
	SLIM_PUSH_CONNECTION_STS
};

/* SLIM_PUSHCMD_NOTIFY_ERROR */

struct TPushCommand_Error_ {
	slim_int fErrorType;
	slim_int fErrorCode;
	slim_int fErrorParam;
};
typedef struct TPushCommand_Error_ TPushCommand_Error;

/* fErrorType */
enum {
	SLIM_PUSH_ERROR_TYPE_GENERAL = 0,
	SLIM_PUSH_ERROR_TYPE_COM,
	SLIM_PUSH_ERROR_TYPE_DATA,
	SLIM_PUSH_ERROR_TYPES
};

/* fErrorCode */
enum {
	SLIM_MAILER_ERROR_NOMEMORY = 0,
	SLIM_MAILER_ERROR_OPEN,
	SLIM_MAILER_ERROR_READ,
	SLIM_MAILER_ERROR_WRITE,
	SLIM_MAILER_ERRORS
};

/* SLIM_PUSHCMD_NOTIFY_ARRIVAL_EXTERNAL */

struct TPushCommand_NotifyArrivalExternal_ {
	slim_handle fBody;
	slim_int fLength;
	slim_int fType;
	slim_int fCharset;
};
typedef struct TPushCommand_NotifyArrivalExternal_ TPushCommand_NotifyArrivalExternal;

typedef union TPushReply_ TPushReply;
union TPushReply_ {
	slim_int dummy; /* Ugh! */
};

#if 0
struct TPushCommand_OEM_ {
	void *fCommand;
	slim_bool (*fReplyProc)(TPush *self, TPushCommand *in_cmd, TPushReply *in_reply);
	void (*fTidyProc)(TPushCommand *in_cmd);
};
typedef struct TPushCommand_OEM_ TPushCommand_OEM;
#endif

struct TPushCommand_ {
	slim_int fCommandID;
	slim_int fSubType;
	union {
		TPushCommand_NotifyArrival NotifyArrival;
		TPushCommand_NotifyDeleted NotifyDeleted;
		TPushCommand_NotifyConnectionState NotifyConnectionState;
		TPushCommand_Error Error;
		TPushCommand_NotifyArrivalExternal NotifyArrivalExternal;
		/* TPushCommand_OEM OEM; */
	} u;
};
typedef struct TPushCommand_ TPushCommand;

/* TPushCmdQueue */

struct TPushCmdQueue_ {
	TSpecList      fRealQueue;
	TPushCommand fReserved;
	slim_bool      fUseReserved;
};
typedef struct TPushCmdQueue_ TPushCmdQueue;

/* TPushStore related */

#define PUSH_STORE_MAX_FILE_NUM 50

typedef struct TPushStoreItem_ TPushStoreItem;
struct TPushStoreItem_{
	slim_int fMimeID;
};

typedef struct TPushStore_ TPushStore;
struct TPushStore_ {
	TPushStoreItem fDataTable[PUSH_STORE_MAX_FILE_NUM];
	slim_int fDataNum;
	slim_int fCurDesc;
	slim_int fCurID;
	slim_byte *fCurData;
	slim_int fCurDataLen;
	slim_int fWrittenLen;
	slim_int fState;
	slim_opaque fUserData;
};


/* TPushStandard related */

/* Config */
#define SLIM_PUSHSTD_MAX_CUSTOM_SIZE  (50 * 1024)
#define SLIM_PUSHSTD_MAX_SI_SIZE      (20 * 1024)
#define SLIM_PUSHSTD_MAX_SL_SIZE      (20 * 1024)
#define SLIM_PUSHSTD_MAX_MMS_MESSAGE_SIZE (20 * 1024)

struct TPushStandardList_ {
	TSpecList fBase;
};
typedef struct TPushStandardList_ TPushStandardList;
typedef TListVisit TPushStandardListVisit;



/* TPushStandard related */
typedef struct TPushStandard_ TPushStandard;
typedef union TPushStandardItem_ TPushStandardItem;

typedef slim_int (*PushStandardNotifyStateProc)(TPushStandard *self, slim_int int_state, slim_opaque in_userdata);	

enum {
	SLIM_PUSHSTD_NOTIFY_STOREFULL,
	SLIM_PUSHSTD_NOTIFYS
};

struct TPushStandard_ {
	TPushStandardList fItemList;
	slim_int fMaxItem;
	TSIManager fSIManager;
	TSLContentHandlerClass fSLHandlerClass;
	TSLContentHandler fSLHandler;
	TSITokenResolverClass fSITokenResolverClass;
	TSITokenResolver fSITokenResolver;
	TSLTokenResolverClass fSLTokenResolverClass;
	TSLTokenResolver fSLTokenResolver;
	TPushStore fStore;
	TPush fPush;
	SIReadyNotifyProc fSIUserNotifyProc;
	SLCallbackProc fSLUserCallback;
	PushStandardNotifyStateProc fNotifyStateProc;
	slim_pix fCurPix;
	slim_bool fLoading;
	slim_opaque fUserData;
	TPushCmdQueue fCmdQueue;
};


typedef struct TPushStandardCommonItem_ TPushStandardCommonItem;
struct TPushStandardCommonItem_ {
	slim_int fID; /* storage index */
	slim_int fMimeID;
	slim_int fCharset;
	slim_bool fLoaded;
	TFixedString fFrom;
	slim_time fArrivalTime;
	slim_int  fFlag; /* may be we should move this field to PushStore(for persistency) */
};

#define SLIM_PUSHSTD_ITEM_FLAG_READ 1

typedef struct TPushStandardSLItem_ TPushStandardSLItem;
struct TPushStandardSLItem_ {
	TPushStandardCommonItem fBase;
	slim_int fAction;
	TURLString fURL;
};

typedef struct TPushStandardSIItem_ TPushStandardSIItem;
struct TPushStandardSIItem_ {
	TPushStandardCommonItem fBase;
	slim_pix fPix; /* do not use this pix now */
	TURLString fURL;
	TString fSubject;
	TString fFrom;
	TFixedString fSIID;
	slim_time fCreated;
	slim_time fExpire;
	slim_int fAction;
};

union TPushStandardItem_ {
	TPushStandardCommonItem uCommonItem;
	TPushStandardSLItem uSLItem;
	TPushStandardSIItem uSIItem;
};


#define STANDARD_MAX_ITEM 50
#define ONE_FIELD_LEN 64
/* id mime-id flag Subject From */
#define STANDARD_ONELINE_SIZE (4+4+4+(ONE_FIELD_LEN * 2))

/* 
typedef struct TPushStandardRawAuxSI_ TPushStandardRawAuxSL;
struct TPushStandardRawAuxSL_ {
    ** No Aux Data **
};
*/

typedef struct TPushStandardRawAuxSI_ TPushStandardRawAuxSI;
struct TPushStandardRawAuxSI_ {
	slim_time fCreatedTime;
	slim_time fExpireTime;
	slim_char fSubject[ONE_FIELD_LEN + 1];
	slim_char fSIID[ONE_FIELD_LEN + 1];
};

typedef struct TPushStandardRawIndex_ TPushStandardRawIndex;
struct TPushStandardRawIndex_ {
	slim_int fID;
	slim_int fMimeID;
	slim_int fCharset;
	slim_int fUserData;
	slim_time fArrivalTime;
	slim_char fFrom[ONE_FIELD_LEN + 1];
	union {
		TPushStandardRawAuxSI uSI;
	} fAux;
};

/* TPushStandardItem common */
#define TPushStandardItem_StorageID(self) ((self)->uCommonItem.fID)
#define TPushStandardItem_MIMEID(self) ((self)->uCommonItem.fMimeID)
#define TPushStandardItem_From(self) ((self)->uCommonItem.fFrom)
#define TPushStandardItem_Flag(self) ((self)->uCommonItem.fFlag)
#define TPushStandardItem_SetFlag(self,flag, data) ((data) ? ((self)->uCommonItem.fFlag |= (flag)) : ((self)->uCommonItem.fFlag &= ~(flag)))

/* TPushStandardSIItem */
#define TPushStandardSIItem_ActionAttribute(self) ((self)->fAction)
#define TPushStandardSIItem_Charset(self) ((self)->fBase.fCharset)
#define TPushStandardSIItem_CreatedTime(self, out_time) (PushStandardSIItem_Time(&self->fCreated, out_time))
#define TPushStandardSIItem_ExpireTime(self, out_time) (PushStandardSIItem_Time(&self->fExpire, out_time))
#define TPushStandardSIItem_HasSIID(self) ((self)->fSIID != slim_nil && TFixedString_Length((self)->fSIID) > 0)
#define TPushStandardSIItem_LockSIID(self, out_siid) (*(out_siid) = TFixedString_Lock((self)->fSIID), TFixedString_Length((self)->fSIID))
#define TPushStandardSIItem_UnlockSIID(self) (TFixedString_Unlock((self)->fSIID))

/* TPushStandardSLItem */
#define TPushStandardSLItem_ActionAttribute(self) ((self)->fAction)
#define TPushStandardSLItem_HasURL(self) ((self)->fURL != slim_nil && TURLString_Length((self)->fURL) > 0)
#define TPushStandardSLItem_LockURL(self, out_url) (*(out_url) = TURLString_Lock((self)->fURL),TURLString_Length((self)->fURL))
#define TPushStandardSLItem_UnlockURL(self) (TURLString_Unlock((self)->fURL))
#define TPushStandardSLItem_Charset(self) ((self)->fBase.fCharset)

#define TPushStandard_NotifyStateProc(self)  ((self)->fNotifyStateProc)
#define TPushStandard_SetNotifyStateProc(self, proc) ((self)->fNotifyStateProc = (proc))

/* TPushStandard */
#define TPushStandard_PostContent(self, data, len, char_set, type, from) TPush_PostContent(&(self)->fPush, (data), (len), (char_set), (type), (from))
#define TPushStandard_SetUserData(self, val) ((self)->fUserData = (val))

#ifdef SLIM_CONFIG_DEBUG
void TPushStandard_DebugAllDump(TPushStandard *self);
#endif

SLIM_END_C_LINKAGE

#endif
