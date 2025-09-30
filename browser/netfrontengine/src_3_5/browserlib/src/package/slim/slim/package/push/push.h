/*
	push.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUSH_H
#define SLIM_PUSH_H

#include <slim/libxml.h>

SLIM_BEGIN_C_LINKAGE

#ifndef SLIM_CONFIG_DISABLE_HTTPD
#define SLIM_CONFIG_USE_HTTPD
#define SLIM_CONFIG_USE_ENTITYHANDLER
#endif

typedef struct TWAPHandlers_ TWAPHandlers;
struct TWAPHandlers_ {
	TXMLContentHandler *fContentHandler;
	TXMLErrorHandler *fErrorHandler;
	TXMLLexicalHandler *fLexicalHandler;
	TWBXMLTokenResolver *fResolver;
};

typedef struct TWAPHandlerHolder_ TWAPHandlerHolder;
struct TWAPHandlerHolder_{
	slim_int fID;
	slim_pix fHandlers;
};

#define TDBTree TTree

typedef struct TWAPHandlerDB_ TWAPHandlerDB;
struct TWAPHandlerDB_ {
	TDBTree fTree;
};




typedef struct iTWAPReader_ **TWAPReader;
typedef struct iTWAPReader_ iTWAPReader;

typedef struct TWAPReaderClass_ TWAPReaderClass;

struct TWAPReaderClass_ {
	TWAPHandlerDB fDB;
	TTextXMLReaderClass fTextReaderClass;
	TXMLTokenizerClass fTokenizerClass;

	TBinaryXMLReaderClass fBinaryReaderClass;
	TWBXMLTokenizerClass fWBXMLTokenizerClass;
};

enum {
	SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED,
	SLIM_E_WAP_CONTENT_TYPE_SI,
	SLIM_E_WAP_CONTENT_TYPE_SL,
	SLIM_E_WAP_CONTENT_TYPE_BOOT,
	SLIM_E_WAP_CONTENT_TYPE_GENERAL,
	SLIM_E_WAP_CONTENT_TYPE_CUSTOM,
	SLIM_E_WAP_CONTENT_TYPE_SIC,
	SLIM_E_WAP_CONTENT_TYPE_SLC,
    SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE,
	SLIM_E_WAP_CONTENT_TYPE_SIA,
	SLIM_E_WAP_CONTENT_TYPES
};

enum {
	SLIM_E_WAP_CONTENT_STATE_NOCONTENT,
	SLIM_E_WAP_CONTENT_STATE_NOTIFY_WAIT,
	SLIM_E_WAP_CONTENT_STATE_SETCONTENT,
	SLIM_E_WAP_CONTENT_STATE_GUESS,
	SLIM_E_WAP_CONTENT_STATE_END_GUESS,
	SLIM_E_WAP_CONTENT_STATE_PREPARE_PARSE,
	SLIM_E_WAP_CONTENT_STATE_PARSE,
	SLIM_E_WAP_CONTENT_STATE_END_PARSE,
	SLIM_E_WAP_CONTENT_STATE_DONE,
	SLIM_E_WAP_CONTENT_STATE_FINALIZE,
	SLIM_E_WAP_CONTENT_STATE_ERROR
};

typedef slim_int (*WAPReaderNotifyStateProc)(TWAPReader self, slim_int in_state, slim_opaque in_userdata);

struct iTWAPReader_{
	TWAPReaderClass *fClass;
	union {
		TXMLReader uReader;
		TTextXMLReader uText;
		TBinaryXMLReader uBinary;
	} fXMLReader;
	TXMLReaderInput fInput;
	slim_vhandle fContent;
	slim_int fLen;
	slim_bool fEod;
	slim_int fCharset;
	slim_int fState;
	slim_int fNextState;
	slim_int fHandlerID;
	slim_pix fHandlersPix;
	TFixedString fParam;
	WAPReaderNotifyStateProc fNotifyStateProc;
	TXMLReaderCallbacks *fCallBacks;
	slim_bool fBinary;
	slim_opaque fUserData;
};

typedef struct TPushContent_ TPushContent;
struct TPushContent_ {
	slim_vhandle fContent;
	slim_int fLen;
	slim_bool fEod;
	slim_int fCharset;
	slim_int fID;
	TFixedString fParam;
};


typedef void (*WakeUpProc)(slim_opaque in_aux);
typedef struct TPushHandler_ TPushHandler;

#define PUSH_QUEUE_SIZE 8

struct TPushHandler_ {
	TPushContent fContentQueue[PUSH_QUEUE_SIZE];
	slim_int fQueuePos;
	TWAPReader fReader;
	WakeUpProc fWakeUpCallback;
	slim_opaque fWakeUpCallbackAux;

	/* classes */
	TWAPReaderClass fWAPReaderClass;
};


/* SL Related */

enum {
	SLIM_E_SL_LOW,
	SLIM_E_SL_HIGH,
	SLIM_E_SL_CACHE
};

typedef struct TSLContentHandlerClass_ TSLContentHandlerClass;
typedef struct TSLContentHandler_ TSLContentHandler;

typedef void (*SLCallbackProc)(TSLContentHandler *self, slim_char *in_s, slim_int in_len, slim_int in_type);

struct TSLContentHandlerClass_{
	TXMLContentHandlerClass fBase;
	SLCallbackProc fCallback;
};

struct TSLContentHandler_{
	TXMLContentHandler fBase;
};

#define TSLContentHandler_Tidy(self) ((void*)0)
#define TSLContentHandler_GetUserData(self) TXMLContentHandler_GetUserData(&(self)->fBase)

#define TSLContentHandler_Class(self) ((TSLContentHandlerClass*)(self)->fBase.fClass)


/* WBXML support of SL */
typedef struct TSLTokenResolver_ TSLTokenResolver;
typedef struct TSLTokenResolverClass_ TSLTokenResolverClass;


struct TSLTokenResolverClass_ {
	TWBXMLTokenResolverClass fBase;
};

struct TSLTokenResolver_ {
	TWBXMLTokenResolver fBase;
};

void TSLTokenResolver_Init(TSLTokenResolver *self, TSLTokenResolverClass *in_class, slim_opaque in_userdata);
void SLTokenResolver_Initialize(TSLTokenResolverClass *in_class);
void SLTokenResolver_Finalize(TSLTokenResolverClass *in_class);



/* SI related */



typedef struct TSIManager_ TSIManager;
typedef struct TSIContentHandlerClass_ TSIContentHandlerClass;
typedef struct TSIContentHandler_ TSIContentHandler;

typedef struct TSIItemTree_ TSIItemTree;
typedef TTreeVisit TSIItemVisit;
typedef TTreeTraverse TSIItemTraverse;
typedef struct TSIItem_ TSIItem;
typedef struct TSIList_ TSIList;
typedef TListVisit TSIListVisit;


typedef void (*SIReadyNotifyProc)(TSIManager *self, slim_pix in_pix, slim_opaque in_userdata);
typedef void (*SIActivateProc)(TSIManager *self, slim_pix in_pix, TSIItem *in_item, slim_opaque in_userdata);

struct TSIItemTree_ {
	TTree fBase;
};

struct TSIList_ {
	TSpecList fBase;
};

struct TSIContentHandlerClass_{
	TXMLContentHandlerClass fBase;
};

struct TSIContentHandler_{
	TXMLContentHandler fBase;
	TSIManager *fSIManager;
};


struct TSIManager_ {
	TSIContentHandlerClass fHandlerClass;
	TSIContentHandler fHandler;
	TSIList fItemList;
	SIReadyNotifyProc fNotifyProc;
	SIActivateProc fActivateProc;
	slim_opaque fUserData;
};

#define TSIManager_GetUserData(self) ((self)->fUserData)

struct TSIItem_{
	TSIItemTree fTree;
	slim_pix fCurrentPix;
	slim_pix fIndicationPix;
	slim_vhandle fContentString;
	slim_int fContentStringLen;
};

enum {
	SLIM_E_SI_UNKNOWN,
	SLIM_E_SI_SI,
	SLIM_E_SI_INDICATION,
	SLIM_E_SI_INFO,
	SLIM_E_SI_ITEM
};

enum {
	SLIM_E_SI_ATTR_UNKNOWN,
	SLIM_E_SI_ATTR_HREF,
	SLIM_E_SI_ATTR_SI_ID,
	SLIM_E_SI_ATTR_CREATED,
	SLIM_E_SI_ATTR_SI_EXPIRES,
	SLIM_E_SI_ATTR_ACTION
};

enum {
	SLIM_E_SI_ACTION_UNDEFINED = 0,
	SLIM_E_SI_ACTION_NONE,
	SLIM_E_SI_ACTION_LOW,
	SLIM_E_SI_ACTION_MEDIUM,
	SLIM_E_SI_ACTION_HIGH,
	SLIM_E_SI_ACTION_DELETE,
	SLIM_E_SI_ACTIONS
};


#define SI_ELEMENT_COMMON \
	slim_int fID


typedef struct TSIAttrItem_ TSIAttrItem;
typedef struct TSIAttributes_ TSIAttributes;

struct TSIAttrItem_{
	slim_int fID;
	slim_offlen fValue;
};

struct TSIAttributes_{
	slim_int fAttrNum;
	TSIAttrItem fAttrs[1]; /* variable length*/
};


typedef union TSIBox_ TSIBox;
typedef struct TSIBox_SI_  TSIBox_SI;
typedef struct TSIBox_Element_ TSIBox_Element;
typedef struct TSIBox_Indication_ TSIBox_Indication;
typedef struct TSIBox_Info_ TSIBox_Info;
typedef struct TSIBox_Item_ TSIBox_Item;



struct TSIBox_Element_{
	SI_ELEMENT_COMMON;
};
struct TSIBox_SI_{
	SI_ELEMENT_COMMON;
};
struct TSIBox_Indication_{
	SI_ELEMENT_COMMON;
	slim_offlen fContentOfflen;
	slim_pix fAttrs;
};
struct TSIBox_Info_{
	SI_ELEMENT_COMMON;
};
struct TSIBox_Item_{
	SI_ELEMENT_COMMON;
};




union TSIBox_{
	TSIBox_Element uElement;
	TSIBox_SI uSI;
	TSIBox_Indication uIndication;
	TSIBox_Info uInfo;
	TSIBox_Item uItem;
};

#define TSIItem_IndicationPix(self)  ((self)->fIndicationPix)
#define TSIItem_LockContentString(self, off) ((slim_char*)slim_vhandle_lock((self)->fContentString)+(off))
#define TSIItem_UnlockContentString(self) slim_vhandle_unlock((self)->fContentString)

#define TSIItemTree_LockItem(self,pix) (TTree_LockItem(&(self)->fBase,(pix)))
#define TSIItemTree_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fBase,(pix)))
#define TSIItem_LockItem(self,pix) TSIItemTree_LockItem(&(self)->fTree,pix) 
#define TSIItem_UnlockItem(self,pix) TSIItemTree_UnlockItem(&(self)->fTree,pix) 

#ifdef SLIM_CONFIG_DEBUG
void TSIItem_DebugDump(TSIItem *self);
#endif


#define TSIList_Length(list)		(TSpecList_Length(&(list)->fBase))
#define TSIList_First(list)		(TSpecList_First(&(list)->fBase))
#define TSIList_Next(list, pix)		(TSpecList_Next(&(list)->fBase,(pix)))
#define TSIList_LockItem(list, pix)	((TSIItem *)(TSpecList_LockItem(&(list)->fBase, (pix))))
#define TSIList_UnlockItem(list, pix)			(TSpecList_UnlockItem(&(list)->fBase, (pix)))
#define TSIList_LocateItem(list, pix)			((TSIItem *)(TSpecList_LocateItem(&(list)->fBase, (pix))))
#define TSIList_UnlocateItem(list, pix)		(TSpecList_UnlocateItem(&(list)->fBase, (pix)))
#define TSIList_BeginVisit(list, pix, visit)	(TSpecList_BeginVisit(&(list)->fBase, (pix), (visit)))
#define TSIList_EndVisit(list, visit)			(TSpecList_EndVisit(&(list)->fBase, (visit)))
#define TSIList_VisitFirst(list, visit)		((TSIItem *)(TSpecList_VisitFirst(&(list)->fBase, (visit))))
#define TSIList_VisitNext(list, visit)		((TSIItem *)(TSpecList_VisitNext(&(list)->fBase, (visit))))

/* WBXML support of SI */
typedef struct TSITokenResolver_ TSITokenResolver;
typedef struct TSITokenResolverClass_ TSITokenResolverClass;


struct TSITokenResolverClass_ {
	TWBXMLTokenResolverClass fBase;
};

struct TSITokenResolver_ {
	TWBXMLTokenResolver fBase;
};

void TSITokenResolver_Init(TSITokenResolver *self, TSITokenResolverClass *in_class, slim_opaque in_userdata);
void SITokenResolver_Initialize(TSITokenResolverClass *in_class);
void SITokenResolver_Finalize(TSITokenResolverClass *in_class);






/* TSIManager API */
slim_bool TSIManager_Initialize(TSIManager *self, SIReadyNotifyProc in_proc, SIActivateProc in_activate_proc, slim_opaque in_userdata);
void TSIManager_Finalize(TSIManager *self);
void TSIManager_Activate(TSIManager *self, slim_pix in_pix);
void TSIManager_DeleteItem(TSIManager *self, slim_pix in_pix);



#define TSIManager_Length(self) TSIList_Length(&(self)->fItemList)
#define TSIManager_First(self) TSIList_First(&(self)->fItemList)
#define TSIManager_Next(self, pix) TSIList_Next(&(self)->fItemList, pix)
#define TSIManager_LockItem(self, pix) TSIList_LockItem(&(self)->fItemList, pix)
#define TSIManager_UnlockItem(self, pix) TSIList_UnlockItem(&(self)->fItemList, pix)
#define TSIManager_LocateItem(self, pix) TSIList_LocateItem(&(self)->fItemList, pix)
#define TSIManager_UnlocateItem(self, pix) TSIList_UnlocateItem(&(self)->fItemList, pix)
#define TSIManager_BeginVisit(self, pix, visit) TSIList_BeginVisit(&(self)->fItemList, pix, visit)
#define TSIManager_EndVisit(self, visit) TSIList_EndVisit(&(self)->fItemList, visit)
#define TSIManager_VisitFirst(self, visit) TSIList_VisitFirst(&(self)->fItemList, visit)
#define TSIManager_VisitNext(self, visit) TSIList_VisitNext(&(self)->fItemList, visit)

#define TSIManager_ContentHandler(self)  ((TXMLContentHandler*)&(self)->fHandler)

#ifdef SLIM_CONFIG_DEBUG
/* skelton related(just for test) see slim_sample_skel.c */
#define STD_ID_E_SKELTON (SLIM_E_WAP_CONTENT_TYPE_GENERAL+1)
#endif

#ifdef SLIM_CONFIG_USE_HTTPD
/* vhandle string */
typedef struct TVHandleString_ TVHandleString;
struct TVHandleString_ {
	slim_vhandle fHandle;
	slim_int fLen;
};

#define TVHandleString_LockVHandleString(self, off) (((slim_char*)slim_vhandle_lock((self)->fHandle))+(off))
#define TVHandleString_LocateVHandleString(self, off) (((slim_char*)slim_vhandle_locate((self)->fHandle))+(off))
#define TVHandleString_UnlockVHandleString(self, off) (slim_vhandle_unlock((self)->fHandle))
#define TVHandleString_UnlocateVHandleString(self, off) (slim_vhandle_unlocate((self)->fHandle))
#define TVHandleString_Length(self) ((self)->fLen)
slim_bool TVHandleString_WriteContentString(TVHandleString *self, slim_char *in_s, slim_int in_len);



#include <slim/libnf.h>

#define SLIM_HTTPD_MAX_STREAMS 4
#define SLIM_HTTPD_DEFAULT_PORT 4445

#define SLIM_HTTPD_STREAM_READ_CHUNK 1024
#define SLIM_HTTPD_STREAM_WRITE_CHUNK 1024

#define SLIM_TKID_HPDRQST_NOTFOUND (SLIM_TOKEN_HPDRQST_ENUMS + 1)

enum {
	SLIM_HTTPD_STREAM_ST_DORMANT,
	SLIM_HTTPD_STREAM_ST_REQ_WAITING,
	SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVING,
	SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVED,
	SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVING,
	SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVED,
	SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVING,
	SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVED,
	SLIM_HTTPD_STREAM_ST_RSP_CREATING,
	SLIM_HTTPD_STREAM_ST_RSP_SENDING,
	SLIM_HTTPD_STREAM_ST_RSP_SENT,
	SLIM_HTTPD_STREAM_ST_CLOSE,
	SLIM_HTTPD_STREAM_STS
};

typedef struct THTTPDStream_ THTTPDStream;
typedef struct THTTPDRequestLine_ THTTPDRequestLine;
typedef struct THTTPDRequestHeader_ THTTPDRequestHeader;
typedef struct THTTPDRequest_ THTTPDRequest;
typedef struct THTTPDResponseCreator_ THTTPDResponseCreator;
typedef struct THTTPDResponse_ THTTPDResponse;





struct THTTPDResponseCreator_{
	TString fResponse;
	slim_int fLen;
	TFixedString fTerminalId;  /* you mustn't free! */
};


struct THTTPDRequestLine_ {
	slim_offlen fOfflen;
	THTTPDRequestInfo *fInfo;
};

struct THTTPDRequestHeader_ {
	slim_offlen fWhole;
	slim_int fBOL;
	slim_int fContentLength;
	slim_offlen fAppId;
	slim_offlen fInitiator;
	slim_char fCPITag[4];
};

enum {
	SLIM_E_REQ_GENERAL,
	SLIM_E_REQ_SUCCESS,
	SLIM_E_REQ_CPI_INVALID
};

struct THTTPDRequest_ {
	THTTPDRequestLine *fRequestLine;
	THTTPDRequestHeader *fHeader;
	slim_int fStatusCode;
	slim_offlen fEntity;
	slim_int fEntitySize; /* ContentLength: */
};

struct THTTPDResponse_ {
	THTTPDResponseCreator fCreator;
	THTTPDRequest *fRequest;
};


/* almost the same as THTTPStreamTimer */
typedef struct THTTPDStreamTimer_ THTTPDStreamTimer;
struct THTTPDStreamTimer_ {
	slim_int fEventType;
	slim_int fBaseTick;
};


/* check the ret val in some state only */
typedef slim_int (*HTTPDStreamNotifyStateProc)(THTTPDStream *self, slim_int in_type, slim_opaque in_userdata);

struct THTTPDStream_{
	TStream *fStream;
	slim_int fState;
	slim_int fCursor;
	slim_int fSent;
	TVHandleString fHandleString;
	slim_char fBuf[SLIM_HTTPD_STREAM_READ_CHUNK]; /* for IO_SLEEP */
	slim_int fBufLen;
	THTTPDStreamTimer fTimer;
	THTTPDRequest *fRequest;
	THTTPDResponse *fResponse;
	HTTPDStreamNotifyStateProc fProc;
	slim_opaque fUserData;
};


slim_bool THTTPDStream_Initialize(THTTPDStream *self);
void THTTPDStream_Finalize(THTTPDStream *self);
slim_int THTTPDStream_ReceiveRequest(THTTPDStream *self, slim_int *out_sleep);
slim_int THTTPDStream_SendResponse(THTTPDStream *self, slim_int *out_sleep);
void THTTPDStream_Start(THTTPDStream *self, TStream *in_stream);

#define THTTPDStream_LockVHandleString(self, off) TVHandleString_LockVHandleString(&(self)->fHandleString, (off))
#define THTTPDStream_LocateVHandleString(self, off) TVHandleString_LocateVHandleString(&(self)->fHandleString, (off))
#define THTTPDStream_UnlockVHandleString(self) TVHandleString_UnlockVHandleString(&(self)->fHandleString, (off))
#define THTTPDStream_UnlocateVHandleString(self) TVHandleString_UnlocateVHandleString(&(self)->fHandleString, (off))
#define THTTPDStream_Length(self) TVHandleString_Length(&(self)->fHandleString)
#define THTTPDStream_RestLength(self) (THTTPDStream_Length(self) - (self)->fCursor)
#define THTTPDStream_WriteContentString(self, buf, len) (TVHandleString_WriteContentString(&(self)->fHandleString, (buf), (len)))
#define THTTPDStream_Initiator(self)  ((self)->fRequest->fHeader->fInitiator)



/* Request Related */
/* request line */
slim_int THTTPDRequestLine_Receiving(THTTPDRequestLine *self, slim_char *in_s, slim_int in_len);
slim_int THTTPDRequestLine_Received(THTTPDRequestLine *self, slim_char *in_cont_str);
#define THTTPDRequestLine_Off(self) ((self)->fOfflen.off)
#define THTTPDRequestLine_Len(self) ((self)->fOfflen.len)

/* request */
#define THTTPDRequest_Header(self) ((self)->fHeader)
#define THTTPDRequest_HeaderOff(self) (THTTPDRequest_Header(self)->fWhole.off)
#define THTTPDRequest_HeaderLen(self) (THTTPDRequest_Header(self)->fWhole.len)
#define THTTPDRequest_Line(self) ((self)->fRequestLine)
#define THTTPDRequest_LineOff(self) (THTTPDRequestLine_Off(THTTPDRequest_Line(self)))
#define THTTPDRequest_LineLen(self) (THTTPDRequestLine_Len(THTTPDRequest_Line(self)))
#define THTTPDRequest_RequestLineReceiving(self, s, len) (THTTPDRequestLine_Receiving((self)->fRequestLine, (s), (len)))
#define THTTPDRequest_RequestLineReceived(self, s) (THTTPDRequestLine_Received((self)->fRequestLine, (s)))
#define THTTPDRequest_Status(self) ((self)->fStatusCode)
#define THTTPDRequest_EntityOff(self) ((self)->fEntity.off)
#define THTTPDRequest_EntityLen(self) ((self)->fEntity.len)

THTTPDRequest *HTTPDRequest_New(void);
void THTTPDRequest_Delete(THTTPDRequest *self);
void THTTPDRequest_Initialize(THTTPDRequest *self, THTTPDRequestLine *in_line, THTTPDRequestHeader *in_header);
void THTTPDRequest_Finalize(THTTPDRequest *self);
slim_bool THTTPDRequest_Reset(THTTPDRequest *self);
void THTTPDRequest_StartHeader(THTTPDRequest *self, slim_int in_off);
void THTTPDRequest_StartEntity(THTTPDRequest *self, slim_int in_off);
slim_int THTTPDRequest_HeaderReceiving(THTTPDRequest *self, slim_char *in_s, slim_int in_len);
slim_int THTTPDRequest_HeaderReceived(THTTPDRequest *self);
slim_int THTTPDRequest_EntityReceiving(THTTPDRequest *self, slim_char *in_s, slim_int in_len);
slim_int THTTPDRequest_EntityReceived(THTTPDRequest *self);
slim_int THTTPDRequest_Type(THTTPDRequest *self);

/* response */
THTTPDResponse *HTTPDResponse_New(void);
void THTTPDResponse_Delete(THTTPDResponse *self);
slim_bool THTTPDResponse_Initialize(THTTPDResponse *self);
void THTTPDResponse_Finalize(THTTPDResponse *self);
slim_bool THTTPDResponse_Reset(THTTPDResponse *self);
slim_int THTTPDResponse_CreateResponse(THTTPDResponse *self);
slim_int THTTPDResponse_Length(THTTPDResponse *self);
slim_char* THTTPDResponse_Lock(THTTPDResponse *self);
void THTTPDResponse_Unlock(THTTPDResponse *self);
void THTTPDResponse_SetRequest(THTTPDResponse *self, THTTPDRequest *in_request);
void THTTPDResponse_SetTerminalIdFS(THTTPDResponse *self, TFixedString in_fs);
#endif

/* entity related */
#ifdef SLIM_CONFIG_USE_ENTITYHANDLER
#include <slim/package/mime/libmime.h>

enum {
	SLIM_E_HTTPDENTITY_DORMANT,
	SLIM_E_HTTPDENTITY_START,
	SLIM_E_HTTPDENTITY_PARSING,
	SLIM_E_HTTPDENTITY_PARSED,
	SLIM_E_HTTPDENTITY_POSTING,
	SLIM_E_HTTPDENTITY_POSTED,
	SLIM_E_HTTPDENTITY_ERROR
};

#define SLIM_ENTITY_LIST_SIZE 4
typedef struct THTTPDEntityHandler_ THTTPDEntityHandler;
struct THTTPDEntityHandler_ {
	slim_int fState;
	TMIMEDataClass fDataClass;
	TMIMEParser fParser;
	TMIMEData fData;
	TMIMEIterator fIterator;
	TVHandleStreamClass fVHandleStreamClass;
	TPushHandler *fPush;

	slim_handle fCurEntity;
	slim_int fCurEntityLen;
	slim_int fCurEntityOff;
	TFixedString fCurEntityParam;
	slim_handle  fEntities[SLIM_ENTITY_LIST_SIZE];
	slim_int     fEntityLens[SLIM_ENTITY_LIST_SIZE];
	TFixedString fEntityParams[SLIM_ENTITY_LIST_SIZE];
	slim_int fQueuePos;
	/* TFixedString fFrom;  ugh! */
};

slim_int THTTPDEntityHandler_PostEntity(THTTPDEntityHandler *self, slim_byte *in_byte, slim_int in_len, TFixedString in_param);
slim_bool THTTPDEntityHandler_Initialize(THTTPDEntityHandler *self, TPushHandler *in_handler);
void THTTPDEntityHandler_Finalize(THTTPDEntityHandler *self);
slim_int THTTPDEntityHandler_Progress(THTTPDEntityHandler *self);
#else

typedef struct THTTPDEntityHandler_ THTTPDEntityHandler;
struct THTTPDEntityHandler_ {
	slim_int fDummy;
};
#define THTTPDEntityHandler_PostEntity(self, in_byte, in_len, in_param) (SLIM_E_NOMEM)
#define THTTPDEntityHandler_Initialize(self, in_handler) (slim_true)
#define THTTPDEntityHandler_Finalize(self) ((void *) 0)
#define THTTPDEntityHandler_Progress(self) (SLIM_INT_MAX)
#endif



/* THTTPD related */
#ifdef SLIM_CONFIG_USE_HTTPD
typedef struct THTTPD_ THTTPD;

#define SLIM_THTTPD_TOTCP_POLL_INTERVAL 100
#define SLIM_THTTPD_TOTCP_CONNECT_TIMEOUT 5000

enum {
	SLIM_E_HTTPD_DORMANT,
	SLIM_E_HTTPD_BINDING,
	SLIM_E_HTTPD_LISTENING,
	SLIM_E_HTTPD_ACCEPTING,
	SLIM_E_HTTPD_ERROR
};


struct THTTPD_ {
	THTTPDStream fHTTPDStreams[SLIM_HTTPD_MAX_STREAMS];
	slim_int fState;
	slim_int fActiveNum;
	HTTPDStreamNotifyStateProc fNotifyStateProc;
	slim_opaque fUserData;
	TFixedString fTerminalId;
	
	/* TCP/IP related */
	slim_ip_addr fAddr;
	slim_int fPort;
	slim_int fListenDesc;
	TTCPStream fStreams[SLIM_HTTPD_MAX_STREAMS];
	TTCPStreamClass fTCPStreamClass;
	slim_int fAcceptInterval;

	/* TO/TCP related */
	slim_ip_addr fTOAddr;
	slim_int fTOPort;
	slim_int fTODesc;
	slim_int fTODomain;
	slim_int fStartTime;

	/* product related */
	TFixedString fCPITag;
};

slim_bool THTTPD_Initialize(THTTPD *self);
void THTTPD_Finalize(THTTPD *self);
slim_int THTTPD_Progress(THTTPD *self, slim_int *out_sleep);
slim_int THTTPD_StartListening(THTTPD *self);
slim_bool THTTPD_StartTOTCP(THTTPD *self, slim_int in_domain, slim_ip_addr *in_addr, slim_int in_port);
slim_bool THTTPD_SetTerminalIdSS(THTTPD *self, slim_char *in_s, slim_int in_len);
void THTTPD_SetNotifyStateProc(THTTPD *self, HTTPDStreamNotifyStateProc in_proc, slim_opaque in_userdata);
slim_bool THTTPD_SetAppID(THTTPD *self, slim_char *in_s, slim_int in_len);
#define THTTPD_SetAcceptCheckInterval(self, interval) ((self)->fAcceptInterval = (interval))
#define THTTPD_SetPort(self, port) ((self)->fPort = (port))
#define THTTPD_SetListenAddress(self, ipaddr) ((self)->fAddr = *(ipaddr))

#else
typedef struct THTTPD_ THTTPD;
struct THTTPD_ {
	slim_int fDummy;
};
#define THTTPD_Initialize(self) (slim_true)
#define THTTPD_Finalize(self) ((void*)0)
#define THTTPD_Progress(self, sleep) (*(sleep) = SLIM_INT_MAX, SLIM_POLL_DONE)

#endif

/* TPushDaemon */

#ifdef SLIM_CONFIG_USE_PUSHPEER
typedef struct TPushDaemon_ TPushDaemon;
typedef void PushDaemon_NotifyProc(TPushDaemon *self, slim_int in_type, slim_int in_charset, slim_char *in_buf, slim_int in_len, slim_opaque in_aux);
struct TPushDaemon_ {
	slim_int fDesc;
	PushDaemon_NotifyProc *fProc;
	slim_opaque fAux;
};
#define TPushDaemon_Initialize(self) ((self)->fDesc = -1,(self)->fProc = slim_nil,(self)->fAux = slim_nil,slim_true)
#define TPushDaemon_Finalize(self) TPushDaemon_Stop(self)
#define TPushDaemon_IsStarted(self) ((self)->fDesc != -1)
slim_bool TPushDaemon_Start(TPushDaemon *self);
void TPushDaemon_Stop(TPushDaemon *self);
slim_int TPushDaemon_Progress(TPushDaemon *self);
#define TPushDaemon_SetNotifyProc(self, in_proc, in_aux) ((self)->fProc = in_proc,(self)->fAux = in_aux)
#endif

/* TPush */
typedef struct TPush_ TPush;

struct TPush_ {
	THTTPD fHTTPD;
	THTTPDEntityHandler fEntityHandler;
#ifdef SLIM_CONFIG_USE_PUSHPEER
	TPushDaemon fPushDaemon;
#endif
	TPushHandler fPushHandler;
};

slim_bool TPush_Initialize(TPush *self, slim_opaque in_handler_userdata, WAPReaderNotifyStateProc in_proc);
void TPush_Finalize(TPush *self);
slim_int TPush_AllProgress(TPush *self, slim_int in_max_stay);
slim_bool TPush_PostSIR(TPush *self, slim_byte *in_data, slim_int in_len);
#define TPush_SetAcceptCheckInterval(self, inter) (THTTPD_SetAcceptCheckInterval(&(self)->fHTTPD, inter))
#define TPush_StartListening(self) THTTPD_StartListening(&(self)->fHTTPD)
#ifdef SLIM_CONFIG_USE_HTTPD
#define TPush_StartTOTCP(self, domain, addr, port) THTTPD_StartTOTCP(&(self)->fHTTPD, (domain), (addr), (port))
#define TPush_SetTerminalIdSS(self, s, len) THTTPD_SetTerminalIdSS(&(self)->fHTTPD, s, len)
#else
#define TPush_StartTOTCP(self, domain, addr, port) (slim_false)
#define TPush_SetTerminalIdSS(self, s, len) (slim_false)
#endif
#define TPush_PostContent(self, data, len, codec, id, from) TPushHandler_PostContent(&(self)->fPushHandler, (data), (len), (codec), (id), (from))
#define TPush_RegisterHandlers(self, in_content_handler, in_error_handler, in_lexical_handler, in_resolver_class, in_type, out_prev_pix) TPushHandler_RegisterHandlers(&(self)->fPushHandler, (in_content_handler), (in_error_handler), (in_lexical_handler), (in_resolver_class), (in_type), (out_prev_pix))
#define TPush_SetPort(self, port)  ((self)->fHTTPD.fPort = (port))
#define TPush_SetListenAddress(self, addr) ((self)->fHTTPD.fAddr = (*(addr)))

SLIM_END_C_LINKAGE

#endif
