/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems
*
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name 	   	:  MHC_ACM
*  Task/Module Name	    :  Service access layer for AppStore
*  File Name		   	:  serviceaccesslayer.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Service access layer for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _APP_SERVICEACCESSLAYER_H_
#define _APP_SERVICEACCESSLAYER_H_

#ifdef FEATURE_APPSTORE

typedef enum{
	REQUEST_SERVICE_TUNE,
	REQUEST_ACQUIRE_DSMCC_FILELIST,
	REQUEST_ACQUIRE_DSMCC_FILE,
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD	
	REQUEST_ACQUIRE_HTTP_FILE,
#endif
	REQUEST_SERVICE_SELECT_COMPONENT
}RequestType;

typedef enum _requestClient{
	CLIENT_DSMCC_DATASOURCE,
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
	CLIENT_HTTP_DATASOURCE,
#endif
	CLIENT_DOWNLOADMANAGER,
	CLIENT_SAL,
	CLIENT_NONE
}RequestClient;

typedef struct _salRequestData{
	RequestType type;
	RequestClient client;
}SalRequestData;

typedef struct _salReplyData{
	RequestType type;
	BYTE status;
	ULONG errorcode;
}SalReplyData;

typedef struct _salSelectComponentRequestData{
	RequestType type;
	RequestClient client;
	UBYTE component_tag;
}SalSelectComponentRequestData;

typedef struct _salTuneRequestData{
	RequestType type;
	RequestClient client;
	UBYTE* dvbUrl;
}SalTuneRequestData;

typedef struct _salfileAcquireRequestData{
	RequestType type;
	RequestClient client;
	UBYTE* fileName;
}SalFileAcquireRequestData;

typedef struct _salDsmccfileListAcquireRequestData{
	RequestType type;
	RequestClient client;
	UBYTE*	rootPath;
}SalDSMCCFileListAcquireRequestData;

typedef struct _salTuneReplyData{
	RequestType type;
	BYTE status;
}SalTuneReplyData;

typedef struct _salDsmccfileListAcquireReplyData{
	RequestType type;
	BYTE status;
	UBYTE*	dsmccBase;
	UBYTE** fileName;
	ULONG 	numFileNames;
}SalDSMCCFileListAcquireReplyData;

typedef struct _salfileAcquireReplyData{
	RequestType type;
	BYTE status;
	ULONG errorcode;
	UBYTE* fileName;
	UBYTE* fileData;
	ULONG fileLength;
}SalFileAcquireReplyData;


typedef struct _salOFSRequestData{
	UBYTE* filename;
	OBJ_TAG objecttag;
	RequestType fileRequestType;
}SalOFSRequestData;

STATUS SAL_RequestService(SalRequestData* reqData);
STATUS SAL_SRGRespHandler(ULONG event,void * payload);
STATUS SAL_ComponentStatusHandler(ULONG event,void * payload);
STATUS SAL_SignalStatusHandler(ULONG event,void * payload);

STATUS DSMCCDataSource_HandleSALReply(SalReplyData* respData);
STATUS DownloadManager_SalReplyHandler(SalReplyData* respData);

#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
STATUS HTTPDataSource_HandleSALReply(SalReplyData* respData);
BOOLEAN SAL_isURIValid(UBYTE* URI);
#endif


#ifdef ACM_CUNIT_TESTING
STATUS TestOFSResponseHandler(ULONG event, void* payload);
STATUS TestSAL_ServiceRequestHandler(ULONG event, void* payload);
STATUS TestSAL_ParseHex(UBYTE **ppURL);
STATUS TestSAL_UpdateCachedComponentTag(UBYTE *dvb_url);
void set_f_lastRequestingClient(RequestClient client);
void set_f_salOfsRequestData(void);
void set_f_salOfsRequestData_nonXML(void);
void set_f_ofs_url(void);
void set_f_ofs_url_Invalid(void);
void set_f_cached_component_tag(int tag);
void set_f_DownLoadReqdForNullRootPath(int val);
void set_f_rootPath(int val);
#endif

OBJ_TAG SAL_GetFileObjectTag(void);

STATUS AppStoreEventHandler(ULONG event, void *payload);

void SAL_NotifyDownloadStatus(ULONG event, AppDownloadList* appDownloadInfo);

STATUS SAL_GetSRGStatus(BOOLEAN *status);
STATUS SAL_shutdown(void);

#endif /*FEATURE_APPSTORE*/
#endif

