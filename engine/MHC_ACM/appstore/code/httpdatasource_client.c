/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Module to handle http realted operations for AppStore
*  File Name           :  httpdatasource.c
*  Author              :  brijum
*  Originated          :
*
*  Description         :  Module to handle http realted operations for AppStore
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/



#include "string.h"
#include "type.h"

#if (defined FEATURE_APPSTORE && defined FEATURE_APPSTORE_HTTPDOWNLOAD)
#ifdef FEATURE_NGBH_SUPPORT

#include "apitype.h"
#include "api_ffs.h"
#include "api_ieng.h"

#include "apiofs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "applog.h"

#if 0

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
#endif


#define EPGE_DBG(params)
#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_ERROR_DBG(params)



/************************************************/
#define APPHTTPDATASRC_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

/* duplicate of code in dsmccdatasource.c */
typedef struct _dataSourceNode{
	HTTPDataSource* source;
	ULONG numRecordsToReturn;
	struct _dataSourceNode* next;
}DataSourceNode;

typedef DataSourceNode HttpDataSourceList;

extern BOOLEAN PAIT_checkVersion(UBYTE* paitData);
extern void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength);
extern STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);

static HttpDataSourceList* HttpDataSourceOpenQueue = NULL;  /* Should be protected by a mutex if accessed from multiple contexts */

static HTTPDataSource* f_openDataSource = NULL;

#if 0  /* moved to parsepait.c */
static void storePAITXml(UBYTE* httpFileData, ULONG fileLength);
#endif

static STATUS RequestHttpFile(UBYTE* httpURL);
static UBYTE OpenNextDSFromQueue(void);
static void SendCatalogEvent(HTTPDataSource* ds, ApplicationInfo** appInfos, ULONG elements);


/* handles the response from service access layer for service requests made wrt PAIT acquisition */
#if 0
STATUS HTTPDataSource_HandleSALReply(SalReplyData* respData)
{
	SalFileAcquireReplyData* httpRespData = NULL;
	AppInfoList* list = NULL;
	HTTPDataSource* source = NULL;
	ULONG length = 0;
	STATUS status_ret = OK;
	
	
	EPGE_ENTRY_DBG(("HTTPDataSource_HandleSALReply"));

	if(respData != NULL)
	{
		if(HttpDataSourceOpenQueue != NULL)
		{
			if(HttpDataSourceOpenQueue->source != NULL)
			{
				source = HttpDataSourceOpenQueue->source;

			EPGE_DBG(("HTTPDataSource_HandleSALReply -respData->type - %d", respData->type));
			switch(respData->type)
			{
				case REQUEST_ACQUIRE_HTTP_FILE:
				{
					EPGE_DBG(("HTTPDataSource_HandleSALReply -REQUEST_ACQUIRE_HTTP_FILE"));
					httpRespData = (SalFileAcquireReplyData*)respData;

					switch(source->state)
					{
						case HTTP_DS_STATE_ZOMBIE:
							EPGE_DBG(("HTTPDataSource_HandleSALReply -HTTP_DS_STATE_ZOMBIE"));
							SendCatalogEvent(source,NULL,0);
							source->state = HTTP_DS_STATE_IDLE;
							HTTPDataSource_Destroy(source);
							OpenNextDSFromQueue();
							break;

						case HTTP_DS_STATE_ACQUIRING_FILE:
							EPGE_DBG(("HTTPDataSource_HandleSALReply -HTTP_DS_STATE_ACQUIRING_FILE: status = %d", httpRespData->status));
							if(httpRespData->status == FALSE)
							{
								source->state = HTTP_DS_STATE_IDLE;
								SendCatalogEvent(source,NULL,0);
								OpenNextDSFromQueue();
							}
							else
							{
								if(PAIT_checkVersion(httpRespData->fileData))
								{
									EPGE_DBG(("Not saving carouseled pait, version same as stored pait version."));
								}
								else
								{
									PAIT_storePAITXml(httpRespData->fileData,httpRespData->fileLength);
								}
								ProcessXMLData(&list, httpRespData->fileData);
								
								{
									/*Post START_CATALOG notification now*/
									CatalogPageData pageData;
									pageData.catalog = source->catalog;
									pageData.appInfo = NULL;
									pageData.length = 0;
									AppCatalog_SendEvent(EV_APPCATALOG_PAGE_START,pageData);
								}
								
								source->cache = list;
								AppInfoList_GetNumElements(list,&length);
								source->numRecords = length;
								source->state = HTTP_DS_STATE_IDLE;
								if(HttpDataSourceOpenQueue->numRecordsToReturn != 0)
								{
									/* Read will send events to catalog */
									HTTPDataSource_Read(source,0,HttpDataSourceOpenQueue->numRecordsToReturn);
								}
								OpenNextDSFromQueue();

							}
							break;

							default:
								/* Spurious tune/file acquire notifications, don't take the bait */
								EPGE_DBG(("\nSpurious tune/file acquire notifications, don't take the bait\n"));
								break;
						}
						break;
					}
					default:
						/* Do nothing */
						EPGE_DBG(("\ndefault\n"));
						break;
				}
			}
		}
	}
	else
	{
		EPGE_DBG(("invalid reply data"));
		status_ret = ERROR;
	}
	EPGE_EXIT_DBG(("HTTPDataSource_HandleSALReply"));
	return status_ret;
}
#endif
/* initializes the data source structure with the states and url */
STATUS HTTPDataSource_Create(HTTPDataSource** ds, UBYTE* uri)
{
	UBYTE len = 0;
	EPGE_ENTRY_DBG(("HTTPDataSource_Create"));

	*ds = APIMalloc(sizeof(HTTPDataSource));
	
	if(!(*ds))
	{
		*ds = NULL;
		return ERROR;
	}
	
	memset(*ds,0,sizeof(HTTPDataSource));
	(*ds)->type = DATASOURCE_HTTP;
	(*ds)->state = HTTP_DS_STATE_IDLE;

	if((strncmp((const char *)uri,"http://",7) == 0))
	{
		/* Found a file name to copy to */
		len = strlen((const char *)uri);

		if(len < MAX_URLLENGTH)
		{
			strncpy((char *)(*ds)->httpURL,(const char *)uri,len);
			(*ds)->httpURL[len] = 0;
			/* eg -  (*ds)->httpURL - http://10.201.73.4/PAIT.xml*/
			EPGE_DBG(("http url - %s\n", (*ds)->httpURL));
			
			EPGE_EXIT_DBG(("HTTPDataSource_Create"));
			return OK;
		}
		else
		{
			EPGE_DBG(("URI length beyond bounds!!!!"));
			return ERROR;
		}
	}
	else
	{
		APPHTTPDATASRC_FREE(*ds);
		*ds = NULL;
		EPGE_EXIT_DBG(("HTTPDataSource_Create"));
		return ERROR;
	}
}



/* start the http download */
#if 0
STATUS HTTPDataSource_Open(HTTPDataSource* ds, ULONG numRecordsToReturn)
{
	STATUS status = ERROR;
	DataSourceNode* tempNode = NULL;
	DataSourceNode* node = NULL;
	EPGE_ENTRY_DBG(("HTTPDataSource_Open"));

	node = APIMalloc(sizeof(DataSourceNode));

	if(node != NULL)
	{
		node->source = ds;
		node->numRecordsToReturn = numRecordsToReturn;
		node->next = NULL;

		if(HttpDataSourceOpenQueue == NULL)
		{
			HttpDataSourceOpenQueue = node;
			/* ofs request for http file */
			status = RequestHttpFile(HttpDataSourceOpenQueue->source->httpURL);
			
			node->source->state = HTTP_DS_STATE_ACQUIRING_FILE;
		}
		else
		{	/* There is already a request in progress, queue this up */
			tempNode = HttpDataSourceOpenQueue;
			while(tempNode->next)
				tempNode = tempNode->next;
			tempNode->next = node;
			status = OK;
		}
		f_openDataSource = ds;
	}
	else
	{
		EPGE_DBG(("data source node malloc failed !!!!"));
	}
	
	EPGE_EXIT_DBG(("HTTPDataSource_Open"));
	return status;
}

#endif

STATUS HTTPDataSource_Destroy(HTTPDataSource* ds)
{
	STATUS status_ret = ERROR;
	
	EPGE_ENTRY_DBG(("HTTPDataSource_Destroy"));
	if(ds != NULL)
	{
	if(ds->state == HTTP_DS_STATE_IDLE)
	{
			if(ds->cache != NULL)
		AppInfoList_Destroy(&(ds->cache));
			if(ds->filteredCache != NULL)
		AppInfoList_Destroy(&(ds->filteredCache));
		APPHTTPDATASRC_FREE(ds);
	}
	else
	{
		ds->state = HTTP_DS_STATE_ZOMBIE;
	}
		status_ret = OK;
	}
	else
	{
		EPGE_DBG(("invalid datasource"));
		status_ret = ERROR;
	}
	EPGE_EXIT_DBG(("HTTPDataSource_Destroy"));
	return status_ret;
}

/*STATUS HTTPDataSource_Size(HTTPDataSource* ds, ULONG* length)
{
	EPGE_ENTRY_DBG(("HTTPDataSource_Size"));
	if(ds)
	{
		*length = ds->numRecords;
	}
	EPGE_EXIT_DBG(("HTTPDataSource_Size"));
	return OK;
}*/

/* Reads the page and sends page event to catalog */
STATUS HTTPDataSource_Read(HTTPDataSource* ds,LONG startRecordIndex, ULONG numRecords)
{
	ULONG i=0;
	ULONG elements = 0;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo** appInfos = NULL;
	STATUS status = OK;
	AppInfoList* appCache = NULL;
	ListError filterStatus = LIST_EMPTY;
	EPGE_ENTRY_DBG(("HTTPDataSource_Read"));

	if(!ds)
	{
		appInfos = NULL;
		return ERROR;
	}
	if(startRecordIndex <0)
	{
		appInfos = NULL;
		status = ERROR;
		goto send_notification;
	}
#if 0 /*SARATH: No filters as of now.. will be enabled if required.*/	
	if(ds->catalog->appCatalogFilterParam.filterSet)
#endif
	if(0)
	{
		EPGE_DBG(("appCatalogFilter set - Search/Sort the appcatalog"));
		if(NULL == ds->filteredCache)
		{
			AppInfoList_Create(&(ds->filteredCache));

			filterStatus = AppInfoList_FilterElements(DS_HTTP, &ds->catalog->appCatalogFilterParam);
			if((LIST_ERROR == filterStatus) || (LIST_NULL == filterStatus))
			{
				EPGE_DBG(("AppInfoList_FilterElements List ERROR/NULL. Using cache instead of filteredCache. ListError = %d", filterStatus));
				appCache = ds->cache;
			}
			else
			{
				appCache = ds->filteredCache;
			}
		}
		else
		{
			appCache = ds->filteredCache;
		}
	}
	else
	{
		EPGE_DBG(("appCatalogFilter is not set"));
		appCache = ds->cache;
	}

	for(i=0;i< numRecords && i<ds->numRecords;i++)
	{
		AppInfoList_GetElementAtIndex(appCache,startRecordIndex+i+1,&appInfo);
		if(appInfo)	elements++;
		else			break;
	}

	if(!elements)
	{
		appInfos = NULL;
		status = ERROR;
		goto send_notification;
	}

	appInfos = APIMalloc(sizeof(ApplicationInfo*)*(elements));

	if(!appInfos)
	{
		status = ERROR;
		goto send_notification;
	}

	AppInfoList_SetCurrentPointerIndex(appCache, startRecordIndex+1);

	for(i=0;i<elements;i++)
	{
		AppInfoList_GetCurrentElement(appCache,&(appInfos[i]));
		AppInfoList_IncrementCurrentPointer(appCache);
	}

send_notification:

//	if((startRecordIndex + numRecords) >= ds->numRecords) /*SARATH: Assume TRUE alwasy for NGB_H*/
	{
	    CatalogPageData pageData;
        pageData.catalog = ds->catalog;
        if(status == OK)
        {
            pageData.appInfo = appInfos;
            pageData.length = elements;
    		AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, &pageData);
        }
        else
        {
            pageData.appInfo = NULL;
            pageData.length = 0;
    		AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_NOT_ACQUIRED, &pageData);
        }
	}
	EPGE_EXIT_DBG(("HTTPDataSource_Read"));
	return OK;
}


/*AppInfoList** HTTPDataSource_GetCache(void)
{
	return &f_openDataSource->cache;
}*/

/*AppInfoList** HTTPDataSource_GetFilteredCache(void)
{
	return &f_openDataSource->filteredCache;
}*/

/*STATUS HTTPDataSource_DestroyFilteredCache(HTTPDataSource* ds)
{
	EPGE_ENTRY_DBG(("HTTPDataSource_DestroyFilteredCache"));
	AppInfoList_Destroy(&(ds->filteredCache));
	EPGE_EXIT_DBG(("HTTPDataSource_DestroyFilteredCache"));

	return OK;
}*/

STATUS HTTPDATASource_shutdown(void)
{
	DataSourceNode* node = NULL;
	while(HttpDataSourceOpenQueue != NULL)
	{
		node = HttpDataSourceOpenQueue;
		if(node->source != NULL)
		{
			node->source->state = HTTP_DS_STATE_IDLE;
			if(node->source->catalog != NULL)
			{
				node->source->catalog->state = CATALOG_STATE_IDLE;
			}
		}

		HttpDataSourceOpenQueue = HttpDataSourceOpenQueue->next;
		APPHTTPDATASRC_FREE(node);

	}
	return OK;
}


#if 0
/* make a request ton the sal for the http files for a specific application*/
static STATUS RequestHttpFile(UBYTE* httpURL)
{
	SalFileAcquireRequestData data = {0};
	STATUS ret_status = ERROR;
	
	EPGE_ENTRY_DBG(("RequestHttpFile"));
	data.type = REQUEST_ACQUIRE_HTTP_FILE;
	data.client = CLIENT_HTTP_DATASOURCE;
	data.fileName= APIMalloc(strlen((const char *)httpURL)+1);
	if(data.fileName != NULL)
	{
		strcpy((char *)data.fileName,(const char *)httpURL);
		SAL_RequestService((SalRequestData*)&data);

		APPHTTPDATASRC_FREE(data.fileName);
		ret_status = OK;
	}
	else
	{
		ret_status = ERROR;
	}
	EPGE_EXIT_DBG(("RequestHttpFile"));

	return ret_status;
}

static UBYTE OpenNextDSFromQueue(void)
{
	DataSourceNode* node = NULL;
	UBYTE status =FALSE;

	if(HttpDataSourceOpenQueue)
	{
		node = HttpDataSourceOpenQueue;
		HttpDataSourceOpenQueue = HttpDataSourceOpenQueue->next;
		APPHTTPDATASRC_FREE(node);
		if(HttpDataSourceOpenQueue)
		{
			status = RequestHttpFile(HttpDataSourceOpenQueue->source->httpURL);
			HttpDataSourceOpenQueue->source->state = HTTP_DS_STATE_ACQUIRING_FILE;
		}
		else
		{
			status = FALSE;
		}
	}
	else
	{
		status = FALSE;
	}
	return status;
}
#endif

static void SendCatalogEvent(HTTPDataSource* ds, ApplicationInfo** appInfos, ULONG elements)
{
	CatalogPageData pageData = {0};
	EPGE_ENTRY_DBG(("SendCatalogEvent"));

	pageData.catalog = ds->catalog;
	pageData.appInfo = appInfos;
	pageData.length = elements;

	if(appInfos == NULL)
	{
		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_NOT_ACQUIRED,pageData);
	}
	else
	{
		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_ACQUIRED,pageData);
	}
	EPGE_EXIT_DBG(("SendCatalogEvent"));
}
#endif /*FEATURE_NGBH_SUPPORT*/


#endif /*FEATURE_APPSTORE*/

