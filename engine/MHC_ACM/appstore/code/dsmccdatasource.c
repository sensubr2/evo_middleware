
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
*  Task/Module Name    :  Module to handle dsmcc realted operations for AppStore
*  File Name           :  dsmccdatasource.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Module to handle dsmcc realted operations for AppStore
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

#ifdef FEATURE_APPSTORE

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "api_ieng.h"

#include "apiofs.h"

#include "appinfo.h"
#include "datasource.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************************************************/
#define APPDSMCCDATASRC_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

typedef struct _dataSourceNode{
	DSMCCDataSource* source;
	ULONG numRecordsToReturn;
	struct _dataSourceNode* next;
}DataSourceNode;

typedef DataSourceNode DataSourceList;

static DataSourceList* DataSourceOpenQueue = NULL;  /* Should be protected by a mutex if accessed from multiple contexts */

static DSMCCDataSource* f_openDataSource = NULL;

extern STATUS ProcessXMLData(AppInfoList** list,UBYTE* xmlData);
extern BOOLEAN PAIT_checkVersion(UBYTE* paitData);
extern void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength);

void AcquireDSMCCFile(void);

static void TuneToService(UBYTE* dvbURL)
{
	SalTuneRequestData data;
	EPGE_ENTRY_DBG(("TuneToService"));
	data.type = REQUEST_SERVICE_TUNE;
	data.client = CLIENT_DSMCC_DATASOURCE;
	data.dvbUrl = APIMalloc(strlen((const char *)dvbURL)+1);
	strcpy((char *)data.dvbUrl,(const char *)dvbURL);
	SAL_RequestService((SalRequestData*)&data);
	EPGE_EXIT_DBG(("TuneToService"));
}

void AcquireDSMCCFile()
{
	SalFileAcquireRequestData reqData;
	if(DataSourceOpenQueue != NULL)
	{
		DSMCCDataSource* source = DataSourceOpenQueue->source;
		UBYTE* fileName = source->startFile;
		EPGE_ENTRY_DBG(("AcquireDSMCCFile"));

		source->state = DSMCC_DS_STATE_ACQUIRING_FILE;
		reqData.type = REQUEST_ACQUIRE_DSMCC_FILE;
		reqData.client = CLIENT_DSMCC_DATASOURCE;
		reqData.fileName = APIMalloc(strlen((const char *)fileName)+1);
		strcpy((char *)reqData.fileName,(const char *)fileName);
		SAL_RequestService((SalRequestData*)&reqData);
	}
	else
	{
		EPGE_DBG(("AcquireDSMCCFile->cannot make file acquire request as DataSourceOpenQueue is NULL"));
	}
	EPGE_EXIT_DBG(("AcquireDSMCCFile"));
}

static void SendCatalogEvent(DSMCCDataSource* ds, ApplicationInfo** appInfos, ULONG elements)
{
	CatalogPageData pageData;
	EPGE_ENTRY_DBG(("SendCatalogEvent"));

	pageData.catalog = ds->catalog;
	pageData.appInfo = appInfos;
	pageData.length = elements;
#ifdef FEATURE_NGBH_SUPPORT
	pageData.reqHandle = pageData.catalog->client_handle;
#endif	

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

static UBYTE OpenNextDSFromQueue(void)
{
	DataSourceNode* node;
	UBYTE status;

	if(DataSourceOpenQueue)
	{
		node = DataSourceOpenQueue;
		DataSourceOpenQueue = DataSourceOpenQueue->next;
		APPDSMCCDATASRC_FREE(node);
		if(DataSourceOpenQueue)
		{
			TuneToService(DataSourceOpenQueue->source->DVBURL);
			DataSourceOpenQueue->source->state = DSMCC_DS_STATE_TUNING;
			status = TRUE;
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

static BOOLEAN f_delayAcquisition = FALSE;

STATUS DSMCCDATASOurce_GetDelayAcquisitionStatus(BOOLEAN *delayStatus)
{
    *delayStatus = f_delayAcquisition;
    return OK;
}

STATUS DSMCCDATASOurce_SetDelayeAcquisitionStatus(BOOLEAN status)
{
    f_delayAcquisition = status;
    return OK;
}

STATUS DSMCCDataSource_HandleDSMCCTimeOut()
{
    if(DataSourceOpenQueue != NULL)
    {
        if(DataSourceOpenQueue->source != NULL)
        {
            if((DataSourceOpenQueue->source->state == DSMCC_DS_STATE_TUNING) || 
                (DataSourceOpenQueue->source->state == DSMCC_DS_STATE_ZOMBIE))
            {
                DataSourceOpenQueue->source->state = DSMCC_DS_STATE_IDLE;
                SendCatalogEvent(DataSourceOpenQueue->source,NULL,0);
                OpenNextDSFromQueue();
            }
            else
            {
                EPGE_DBG(("Not interested in this notification!!!!"));
            }
        }
        else
        {
            EPGE_DBG(("There is no open catalog in queue!!!"));
        }
    }
    else
    {
        EPGE_DBG(("DataSourceOpenQueue is NULL"));
    }
    return OK;
}

STATUS DSMCCDataSource_HandleSALReply(SalReplyData* respData)
{
	SalTuneReplyData* tuneRespData;
	SalFileAcquireReplyData* dsmccRespData;
	AppInfoList* list;
	DSMCCDataSource* source;
	ULONG length;
	
	EPGE_ENTRY_DBG(("DSMCCDataSource_HandleSALReply"));

	if(DataSourceOpenQueue != NULL)
	{
		if(DataSourceOpenQueue->source != NULL)
		{
			source = DataSourceOpenQueue->source;
			switch(respData->type)
			{
				case REQUEST_SERVICE_TUNE:

					tuneRespData = (SalTuneReplyData*)respData;
					switch(source->state)
					{
						case DSMCC_DS_STATE_ZOMBIE:
							source->state = DSMCC_DS_STATE_IDLE;
							SendCatalogEvent(source,NULL,0);
							DSMCCDataSource_Destroy(source);
							OpenNextDSFromQueue();
							break;

						case DSMCC_DS_STATE_TUNING:
							if(tuneRespData->status == FALSE)
							{
								source->state = DSMCC_DS_STATE_IDLE;
								SendCatalogEvent(source,NULL,0);
								OpenNextDSFromQueue();
							}
							else
							{
							    BOOLEAN srgstatus = FALSE;
							    SAL_GetSRGStatus(&srgstatus);
								/* The happy scenario */
								if((srgstatus == TRUE) || (strncmp((const char *)source->startFile, "file:/", 6) == 0))
								{
								    AcquireDSMCCFile();
								}
								else
								{
								    EPGE_DBG(("SRG CB hasn't come yet!!!! Wait fot for it!!!!!"));
								    f_delayAcquisition = TRUE;
								}
							}
							break;

						default:
							/* Spurious tune/file acquire notifications, don't take the bait */
							break;
					}
					break;

				case REQUEST_ACQUIRE_DSMCC_FILE:

					dsmccRespData = (SalFileAcquireReplyData*)respData;

					switch(source->state)
					{
						case DSMCC_DS_STATE_ZOMBIE:
							SendCatalogEvent(source,NULL,0);
							source->state = DSMCC_DS_STATE_IDLE;
							DSMCCDataSource_Destroy(source);
							OpenNextDSFromQueue();
							break;

						case DSMCC_DS_STATE_ACQUIRING_FILE:
						    	f_delayAcquisition = FALSE;
							if(dsmccRespData->status == FALSE)
							{
								source->state = DSMCC_DS_STATE_IDLE;
								SendCatalogEvent(source,NULL,0);
								OpenNextDSFromQueue();
							}
							else
							{
								if(strcmp((const char *)source->DVBURL,"dvb://0.0.0/") != 0)
								{
									if(PAIT_checkVersion(dsmccRespData->fileData))
									{
										EPGE_DBG(("Not saving carouseled pait, version same as stored pait version."));
									}
									else
									{
										PAIT_storePAITXml(dsmccRespData->fileData,dsmccRespData->fileLength);
									}
								}
	    							else
	    							{
	    							    EPGE_DBG(("requested PAIT is from STB... No need of saving onto flash..."));
	    							}
								ProcessXMLData(&list, dsmccRespData->fileData);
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
								source->state = DSMCC_DS_STATE_IDLE;
#ifndef FEATURE_NGBH_SUPPORT		/*SARATH : Modified for NGB-H. We want all the appinfos in one page*/						
								if(DataSourceOpenQueue->numRecordsToReturn != 0)
								{
									/* Read will send events to catalog */
									DSMCCDataSource_Read(source,0,DataSourceOpenQueue->numRecordsToReturn);
								}
#else								
								DSMCCDataSource_Read(source, 0, length);
#endif								
								OpenNextDSFromQueue();

							}
							break;

						default:
							/* Spurious tune/file acquire notifications, don't take the bait */
							break;
					}
					break;
				default:
					/* Do nothing */
					break;
			}
		}
	}
	EPGE_EXIT_DBG(("DSMCCDataSource_HandleSALReply"));
	return OK;
}

STATUS DSMCCDataSource_Create(DSMCCDataSource** ds, UBYTE* uri)
{
	UBYTE i=0;
	EPGE_ENTRY_DBG(("DSMCCDataSource_Create"));

	*ds = APIMalloc(sizeof(DSMCCDataSource));
	if(!(*ds))
	{
		*ds = NULL;
		return ERROR;
	}
	memset(*ds,0,sizeof(DSMCCDataSource));
	(*ds)->type = DATASOURCE_DSMCC;
	(*ds)->state = DSMCC_DS_STATE_IDLE;

	if(strncmp((const char *)uri,"dvb://",6) == 0)
	{
		i = 6;	/* Make i point beyond protocol field so that I can look for '/' charcter */

		/* Seperate the DVB URL and file name */
		while(uri[i])
		{
			if((uri[i] - '/') == 0)
				break;
			i++;
		}

		if(strlen((const char *)uri) > i)
		{
			 /* Found a file name to copy to */
			strncpy((char *)(*ds)->DVBURL,(const char *)uri,i+1);
			(*ds)->DVBURL[i+1] = 0;
			strncpy((char *)(*ds)->startFile,(const char *)(uri + i+1),strlen((const char *)uri) - i);
			(*ds)->startFile[strlen((const char *)uri) - i] = 0;
		}
		EPGE_EXIT_DBG(("DSMCCDataSource_Create"));
		return OK;
	}
	else
	{
		APPDSMCCDATASRC_FREE(*ds);
		*ds = NULL;
		EPGE_EXIT_DBG(("DSMCCDataSource_Create"));
		return ERROR;
	}
}

STATUS DSMCCDataSource_Open(DSMCCDataSource* ds, ULONG numRecordsToReturn)
{
	DataSourceNode* tempNode;
	DataSourceNode* node = APIMalloc(sizeof(DataSourceNode));
	EPGE_ENTRY_DBG(("DSMCCDataSource_Open"));

	node->source = ds;
	node->numRecordsToReturn = numRecordsToReturn;
	node->next = NULL;
    node->source->state=DSMCC_DS_STATE_IDLE;

	if(DataSourceOpenQueue == NULL)
	{
		DataSourceOpenQueue = node;
		TuneToService(DataSourceOpenQueue->source->DVBURL);
		node->source->state = DSMCC_DS_STATE_TUNING;
	}
	else
	{	/* There is already a request in progress, queue this up */
		tempNode = DataSourceOpenQueue;
		while(tempNode->next)
			tempNode = tempNode->next;
		tempNode->next = node;
	}
	f_openDataSource = ds;
	EPGE_EXIT_DBG(("DSMCCDataSource_Open"));
	return OK;
}

STATUS DSMCCDataSource_Destroy(DSMCCDataSource* ds)
{
	EPGE_ENTRY_DBG(("DSMCCDataSource_Destroy"));
	if(ds->state == DSMCC_DS_STATE_IDLE)
	{
		AppInfoList_Destroy(&(ds->cache));
		AppInfoList_Destroy(&(ds->filteredCache));
		APPDSMCCDATASRC_FREE(ds);
	}
	else
	{
		ds->state = DSMCC_DS_STATE_ZOMBIE;
	}
	EPGE_EXIT_DBG(("DSMCCDataSource_Destroy"));
	return OK;
}

STATUS DSMCCDataSource_Size(DSMCCDataSource* ds, ULONG* length)
{
	EPGE_ENTRY_DBG(("DSMCCDataSource_Size"));
	if(ds)
	{
		*length = ds->numRecords;
	}
	EPGE_EXIT_DBG(("DSMCCDataSource_Size"));
	return OK;
}

/* Reads the page and sends page event to catalog */
STATUS DSMCCDataSource_Read(DSMCCDataSource* ds,LONG startRecordIndex, ULONG numRecords)
{
	ULONG i=0,elements = 0,length;
	ApplicationInfo* appInfo;
	ApplicationInfo** appInfos;
	STATUS status = OK;
	AppInfoList* appCache = NULL;
	ListError filterStatus = LIST_EMPTY;
	EPGE_ENTRY_DBG(("DSMCCDataSource_Read"));

	if(!ds)
	{
		appInfos = NULL;
		length = 0;
		return ERROR;
	}
	if(startRecordIndex <0)
	{
		appInfos = NULL;
		length = 0;
		status = ERROR;
		goto send_notification;
	}
	
	if(ds->catalog->appCatalogFilterParam.filterSet)
	{
		EPGE_DBG(("appCatalogFilter set - Search/Sort the appcatalog"));
		if(NULL == ds->filteredCache)
		{
			AppInfoList_Create(&(ds->filteredCache));

			filterStatus = AppInfoList_FilterElements(DS_DSMCC, &ds->catalog->appCatalogFilterParam);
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
		length = 0;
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

	if(status == OK)
	{
		SendCatalogEvent(ds,appInfos,elements);
	}
	else
	{
		SendCatalogEvent(ds,NULL,0);
	}
	if((startRecordIndex + numRecords) >= ds->numRecords)
	{
	    CatalogPageData pageData;
        pageData.catalog = ds->catalog;
        if(status == OK)
        {
            pageData.appInfo = appInfos;
            pageData.length = elements;
        }
        else
        {
            pageData.appInfo = NULL;
            pageData.length = 0;
        }
	    AppCatalog_SendEvent(EV_APPCATALOG_PAGE_END,pageData);
	}
	EPGE_EXIT_DBG(("DSMCCDataSource_Read"));
	return OK;
}


AppInfoList** DSMCCDataSource_GetCache(void)
{
	return &f_openDataSource->cache;
}

AppInfoList** DSMCCDataSource_GetFilteredCache(void)
{
	return &f_openDataSource->filteredCache;
}

STATUS DSMCCDataSource_DestroyFilteredCache(DSMCCDataSource* ds)
{
	EPGE_ENTRY_DBG(("DSMCCDataSource_DestroyFilteredCache"));
	AppInfoList_Destroy(&(ds->filteredCache));
	EPGE_EXIT_DBG(("DSMCCDataSource_DestroyFilteredCache"));

	return OK;
}

STATUS DSMCCDATASOurce_shutdown(void)
{
	DataSourceNode* node;
	f_delayAcquisition = FALSE;
	while(DataSourceOpenQueue != NULL)
	{
		node = DataSourceOpenQueue;
		if(node->source != NULL)
		{
			node->source->state = DSMCC_DS_STATE_IDLE;
			if(node->source->catalog != NULL)
			{
				node->source->catalog->state = CATALOG_STATE_IDLE;
			}
		}

		DataSourceOpenQueue = DataSourceOpenQueue->next;
		APPDSMCCDATASRC_FREE(node);

	}
	return OK;
}


DsmccDSState DSMCCDataSource_getCurentState()
{
    DsmccDSState state = DSMCC_DS_STATE_IDLE; 
    if(DataSourceOpenQueue != NULL)
    {
        state = DataSourceOpenQueue->source->state;
    }
    return state;
}


/* following methods moved to parsepait.c  - 
DSMCCDATASource_updatePaitVersionCheckStatus
checkPAITVersion
storePAITXml */

#ifdef ACM_CUNIT_TESTING
DataSourceList** Test_getDataSourceOpenQueue()
{
	return &DataSourceOpenQueue;
}

DSMCCDataSource** Test_getOpenDataSource()
{
	return &f_openDataSource;
}

#endif/*ACM_CUNIT_TESTING*/

#endif /*FEATURE_APPSTORE*/

