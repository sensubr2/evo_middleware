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
*  Task/Module Name    :  Catalog management releated functions
*  File Name           :  appcatalog_client.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Catalog management releated functions at the client process
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "type.h"

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT

#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "string.h"

#include "api_cmm.h"
#include "api_ieng.h"
#include "apiinit.h"

#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "applog.h"
#include "downloadmanager.h"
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


#define FEATURE_HTTPDOWNLOAD_NOT_SUPPORTED 2

/************************************************/
#define APPCATALOG_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

extern STATUS GetStoredPAITVersion(UBYTE* version);
extern void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);

static BOOLEAN checkPAITVersion(void);

static CATALOGEVENTHANDLER f_catalogeventhandler_function = NULL;
static CATALOGEVENTHANDLER f_localcatalogeventhandler_function = NULL;
static BOOLEAN f_transactionmode = TRUE;

static STATUS catalogEventHandler(ULONG event, void* payload);
static STATUS setLocalCatalogEventHandler(CATALOGEVENTHANDLER eventhandler);

STATUS AppCatalog_Create(AppCatalog** catalog, ULONG maxSources)
{
	AppCatalog* appCatalog;

	EPGE_ENTRY_DBG(("AppCatalog_Create"));
	EPGE_DBG(("AppCatalog_Create: num sources = %d",maxSources));
	if(!maxSources)
	{
		EPGE_DBG(("AppCatalog_Create: maxSources = 0"));
		*catalog = NULL;
		return ERROR;
	}

	appCatalog = APIMalloc(sizeof(AppCatalog));
	if(!appCatalog)
	{
		EPGE_DBG(("AppCatalog_Create: memory allocation for Catalog failed"));
		*catalog = NULL;
		return ERROR;
	}

	appCatalog->sources= APIMalloc(maxSources*sizeof(DataSource*));
	if(!appCatalog->sources)
	{
		EPGE_DBG(("AppCatalog_Create: memory allocation for Catalog source failed"));
		*catalog = NULL;
		APPCATALOG_FREE(appCatalog);
		return ERROR;
	}
	memset(appCatalog->sources,0,maxSources*sizeof(DataSource*));
	appCatalog->numSources= 0;
	appCatalog->maxSources = maxSources;
	appCatalog->index.sourceIndex = -1;
	appCatalog->index.offset = -1;
	appCatalog->pageSize = 5; /* default page size - 5 */
	appCatalog->currentPageData = NULL;
	appCatalog->numPageElements = 0;
	appCatalog->totalRecords = 0;
	appCatalog->state = CATALOG_STATE_IDLE;
	memset(&appCatalog->appCatalogFilterParam, 0, sizeof(appCatalogFilter));
	*catalog = appCatalog;
	EPGE_EXIT_DBG(("AppCatalog_Create"));
	return OK;
}


STATUS AppCatalog_Destroy(AppCatalog* catalog)
{
	ULONG i;

	EPGE_ENTRY_DBG(("AppCatalog_Destroy"));

	if(!catalog)	return ERROR;

	if(catalog->state == CATALOG_STATE_IDLE)
	{
		for(i=0;i<catalog->numPageElements;i++)
		{
			AppInfo_Destroy(catalog->currentPageData[i]);
		}
		APPCATALOG_FREE(catalog->currentPageData);
		for(i=0;i<catalog->numSources;i++)
		{
			EPGE_DBG(("AppCatalog_Destroy, source type = %d",catalog->sources[i]->type));
			switch(catalog->sources[i]->type)
			{
				case DATASOURCE_DSMCC:
					DSMCCDataSource_Destroy((DSMCCDataSource*)catalog->sources[i]);
					break;
				case DATASOURCE_LOCAL:
					LocalDataSource_Close();
					APPCATALOG_FREE(catalog->sources[i]);
					break;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
				case DATASOURCE_HTTP:
					HTTPDataSource_Destroy((HTTPDataSource*)catalog->sources[i]);
					break;
#endif
				default:
					EPGE_DBG(("AppCatalog_Destroy: invalid source type - %d", catalog->sources[i]->type));
					break;
			}
		}
		APPCATALOG_FREE(catalog->sources);
		APPCATALOG_FREE(catalog);
	}
	else
	{
		EPGE_DBG(("AppCatalog_Destroy: Deferring destroy"));
		catalog->state = CATALOG_STATE_ZOMBIE;
	}

	EPGE_EXIT_DBG(("AppCatalog_Destroy"));

	return OK;
}

STATUS AppCatalog_AddSource(AppCatalog* catalog, UBYTE* URI)
{
	DSMCCDataSource* dsmccsource = NULL;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
	HTTPDataSource* httpsource = NULL;
#endif
	DataSource *localDataSource = NULL ,*dataSource = NULL;
	UBYTE tempstr[512] = {0};
	STATUS status_ret = ERROR;

	EPGE_ENTRY_DBG(("AppCatalog_AddSource"));
	if(strncmp((const char *)URI,"dvb://",6) == 0)
	{
		EPGE_DBG(("AppCatalog_AddSource, source type DSMCC"));
		/*if(checkPAITVersion())
		{
			EPGE_DBG(("No change in pait version, modifying url to read stored pait.xml"));
			strcpy((char *)tempstr, "dvb://0.0.0/file:/STB_FFS/PAIT/pait.xml");
			status_ret = DSMCCDataSource_Create(&dsmccsource,tempstr);
		}
		else*/
		{
			status_ret = DSMCCDataSource_Create(&dsmccsource,URI);
		}

		dsmccsource->catalog = catalog;
		dataSource = (DataSource*)dsmccsource;
	}
	if(strncmp((const char *)URI,"http://",7) == 0)
	{
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
		EPGE_DBG(("AppCatalog_AddSource, source type HTTP"));

		status_ret = HTTPDataSource_Create(&httpsource,URI);
		EPGE_DBG(("HTTPDataSource_Create returned %d", status_ret));
		
		if(httpsource != NULL)
		{
			httpsource->catalog = catalog;
		}
		dataSource = (DataSource*)httpsource;
#else
		EPGE_DBG(("AppCatalog_AddSource: HTTP source not supported"));
		status_ret = FEATURE_HTTPDOWNLOAD_NOT_SUPPORTED;
#endif
	}
	else if(strncmp((const char *)URI,"file:///",8) == 0)
	{
		EPGE_DBG(("AppCatalog_AddSource, source type LOCAL"));
		localDataSource = APIMalloc(sizeof(DataSource));
		localDataSource->type = DATASOURCE_LOCAL;
		localDataSource->catalog = catalog;
		dataSource = localDataSource;

		status_ret = OK;
	}
	/*This case will handle both default catalog (from EPG filelist "file:/pait.xml" )
	and copy of last saved transient catalog ("file:/STB_FFS/PAIT/pait.xml")*/
	else if(strncmp((const char *)URI, "file:/", 6) == 0)
	{
		EPGE_DBG(("AppCatalog_AddSource, source type DSMCC"));
		strcpy((char *)tempstr, "dvb://0.0.0/");
		strcat((char *)tempstr,(const char *)URI);
		DSMCCDataSource_Create(&dsmccsource,tempstr);
		dsmccsource->catalog = catalog;
		dataSource = (DataSource*)dsmccsource;

		status_ret = OK;
	}
	else
	{
		EPGE_DBG(("AppCatalog_AddSource -  invalid URI"));
	}

	if(catalog->index.sourceIndex == -1)
	{
		catalog->index.sourceIndex = 0;
		catalog->index.offset = 0;
	}

	if(status_ret == OK)
	{
		catalog->sources[catalog->numSources] = dataSource;
		catalog->numSources++;
	}
	
	EPGE_EXIT_DBG(("AppCatalog_AddSource"));
		return status_ret;
}


#if 0
STATUS AppCatalog_Open(AppCatalog* catalog)
{
	DataSource* source;
	ULONG numInvalidApps = 0;
	STATUS status = ERROR;

	EPGE_ENTRY_DBG(("AppCatalog_Open"));
	if(!catalog) return ERROR;

	if(catalog->index.sourceIndex != -1)
	{
		source = catalog->sources[catalog->index.sourceIndex];
		if(source)
		{
			EPGE_DBG(("AppCatalog_Open, source type = %d",source->type));
			switch(source->type)
			{
				case DATASOURCE_DSMCC:
					status = DSMCCDataSource_Open((DSMCCDataSource*)source,catalog->pageSize);
					catalog->state = CATALOG_STATE_WORKING;
					break;
				case DATASOURCE_LOCAL:
				    status = LocalDataSource_Open();
					if(status == LOCAL_DATASOURCE_OK)
					{
                    	{
                    	    /*Post START_CATALOG notification now*/
                    	    CatalogPageData pageData;
                            pageData.catalog = source->catalog;;
                            pageData.appInfo = NULL;
                            pageData.length = 0;
                    	    AppCatalog_SendEvent(EV_APPCATALOG_PAGE_START,pageData);
                    	}

                    	
    					LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
    					EPGE_DBG(("number of Invalid Apps [%d]", numInvalidApps));
    					catalog->index.offset += numInvalidApps;
    					catalog->state = CATALOG_STATE_WORKING;
    					LocalDataSource_Close();
    				}
    				else if((status == LOCAL_DATASOURCE_ALREADY_OPEN)||
    					(status == LOCAL_DATASOURCE_NO_APP_IN_DATABASE))
    				{
    				    LocalDataSource_Close();
    				    status = ERROR;
    				}
    				else
    				{
    				    status = ERROR;
    				}
					break;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
				case DATASOURCE_HTTP:
				
                     status = HTTPDataSource_Open((HTTPDataSource*)source,catalog->pageSize);
					if(status ==  OK)
					{
				    		catalog->state = CATALOG_STATE_WORKING;
					}
				    break;
#endif
				default:
					EPGE_DBG(("AppCatalog_Open: invalid source type"));
					break;
			}
		}
	}
	EPGE_EXIT_DBG(("AppCatalog_Open"));
	return status;
}


STATUS AppCatalog_AcquireCurrentPage(AppCatalog* catalog)
{
	DataSource* source;
	CatalogPageData pageData;
	ULONG numInvalidApps = 0;

	EPGE_ENTRY_DBG(("AppCatalog_AcquireCurrentPage"));
	if(!catalog)	return ERROR;

	if(catalog->currentPageData)
	{
		pageData.catalog = catalog;
		pageData.appInfo = catalog->currentPageData;
		pageData.length = catalog->numPageElements;

		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_ACQUIRED,pageData);
		catalog->state = CATALOG_STATE_WORKING;
	}
	else
	{
		if(catalog->index.sourceIndex != -1)
		{
			source = catalog->sources[catalog->index.sourceIndex];
			EPGE_DBG(("AppCatalog_AcquireCurrentPage, source type = %d",source->type));
			switch(source->type)
			{
				case DATASOURCE_DSMCC:
					/** Need to make sure we dont step past the current DS size;
					*	If we do, we shd get remaining records from next source
					*	This should be properly designed for catalog with multiple sources
					*	Right now, assuming catalog has only one source
					*/
					DSMCCDataSource_Read((DSMCCDataSource*)source,catalog->index.offset,catalog->pageSize);
					catalog->state = CATALOG_STATE_WORKING;
					break;
				case DATASOURCE_LOCAL:
					LocalDataSource_Open();
					LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
					EPGE_DBG(("number of Invalid Apps [%d]", numInvalidApps));
					catalog->index.offset += numInvalidApps;
					catalog->state = CATALOG_STATE_WORKING;
					break;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
				case DATASOURCE_HTTP:
					break;
#endif
				default:
					EPGE_DBG(("AppCatalog_AcquireCurrentPage: invalid source type"));
					break;
			}
		}
	}
	EPGE_EXIT_DBG(("AppCatalog_AcquireCurrentPage"));
	return OK;
}

STATUS AppCatalog_AcquireNextPage(AppCatalog* catalog)
{
	DataSource* source;
	ULONG numInvalidApps = 0;
	EPGE_ENTRY_DBG(("AppCatalog_AcquireNextPage"));

	if(!catalog)	return ERROR;

	catalog->index.offset += catalog->pageSize;

	if(catalog->index.sourceIndex != -1)
	{
		source = catalog->sources[catalog->index.sourceIndex];
		EPGE_DBG(("AppCatalog_AcquireNextPage, source type = %d",source->type));
		switch(source->type)
		{
			case DATASOURCE_DSMCC:
				/** Need to make sure we dont step past the current DS size;
				*	If we do, we shd get remaining records from next source
				*	This should be properly designed for catalog with multiple sources
				*	Right now, assuming catalog has only one source
				*/
				DSMCCDataSource_Read((DSMCCDataSource*)source,catalog->index.offset,catalog->pageSize);
				catalog->state = CATALOG_STATE_WORKING;
				break;
			case DATASOURCE_LOCAL:
				LocalDataSource_Open();
				LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
				EPGE_DBG(("number of Invalid Apps [%d]", numInvalidApps));
				catalog->index.offset += numInvalidApps;
				catalog->state = CATALOG_STATE_WORKING;
				break;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
				case DATASOURCE_HTTP:
					break;
#endif
				default:
					EPGE_DBG(("AppCatalog_AcquireNextPage: invalid source type"));
					break;
		}
	}
	EPGE_EXIT_DBG(("AppCatalog_AcquireNextPage"));
	return OK;
}

STATUS AppCatalog_AcquirePrevPage(AppCatalog* catalog)
{
	DataSource* source;
	ULONG numInvalidApps = 0;
	EPGE_ENTRY_DBG(("AppCatalog_AcquirePrevPage"));

	if(!catalog)	return ERROR;

	catalog->index.offset -= catalog->pageSize;

	if(catalog->index.sourceIndex != -1)
	{
		source = catalog->sources[catalog->index.sourceIndex];
		EPGE_DBG(("AppCatalog_AcquirePrevPage, source type = %d",source->type));
		switch(source->type)
		{
			case DATASOURCE_DSMCC:
				/** Need to make sure we dont step past the current DS size;
				*	If we do, we shd get remaining records from next source
				*	This should be properly designed for catalog with multiple sources
				*	Right now, assuming catalog has only one source
				*/
				DSMCCDataSource_Read((DSMCCDataSource*)source,catalog->index.offset,catalog->pageSize);
				catalog->state = CATALOG_STATE_WORKING;
				break;
			case DATASOURCE_LOCAL:
				LocalDataSource_Open();
				LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
				EPGE_DBG(("number of Invalid Apps [%d]", numInvalidApps));
				catalog->index.offset += numInvalidApps;
				catalog->state = CATALOG_STATE_WORKING;
				break;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
			case DATASOURCE_HTTP:
				break;
#endif
			default:
				EPGE_DBG(("AppCatalog_AcquirePrevPage: invalid source type"));
				break;
		}
	}
	EPGE_EXIT_DBG(("AppCatalog_AcquirePrevPage"));
	return OK;
}
#endif


STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData)
{
	EPGE_ENTRY_DBG(("AppCatalog_SendEvent"));
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, &pageData);
	EPGE_DBG(("AppCatalog_SendEvent , event = %d",event));
	EPGE_EXIT_DBG(("AppCatalog_SendEvent"));
	return OK;
}
#if 0
STATUS AppCatalog_SetPageSize(AppCatalog* catalog, ULONG pageSize)
{
	EPGE_ENTRY_DBG(("AppCatalog_SetPageSize"));
	catalog->pageSize = pageSize;
	EPGE_DBG(("AppCatalog_SetPageSize , pageSize = %d",pageSize));
	EPGE_EXIT_DBG(("AppCatalog_SetPageSize"));
	return OK;
}

#endif
STATUS AppCatalog_SetFilter(AppCatalog* catalog, appCatalogFilter* filterparam)
{
	DataSource* source = NULL;
	ULONG numInvalidApps = 0;

	EPGE_ENTRY_DBG(("AppCatalog_SetFilter"));

	if(!catalog)	return ERROR;

	if(catalog->index.sourceIndex != -1)
	{
		source = catalog->sources[catalog->index.sourceIndex];

		/* filter has already been set before. Overriding it */
		if((catalog->appCatalogFilterParam.filterSet)/* && (catalog->state == CATALOG_STATE_WORKING)*/)
		{	
			if((filterparam->searchFilter != 0) || ( filterparam->sortType != 0))
			{
				catalog->appCatalogFilterParam.searchFilter = filterparam->searchFilter;
				catalog->appCatalogFilterParam.sortType = filterparam->sortType;

				EPGE_DBG(("AppCatalog_SetFilter: search filter = %d, sort type = %d",
				                   catalog->appCatalogFilterParam.searchFilter, 
				                   catalog->appCatalogFilterParam.sortType));
			}
			else
			{
				catalog->appCatalogFilterParam.filterSet = FALSE;
				EPGE_DBG(("AppCatalog_SetFilter: no filter set. get all items"));
			}

			
			EPGE_DBG(("AppCatalog_SetFilter, source type = %d",source->type));
			
			switch(source->type)
			{
				case DATASOURCE_DSMCC:
					DSMCCDataSource_DestroyFilteredCache((DSMCCDataSource*)source);
					if(((DSMCCDataSource*)source)->cache != NULL)
					{
						DSMCCDataSource_Read((DSMCCDataSource*)source,catalog->index.offset,catalog->pageSize);
					}
					catalog->state = CATALOG_STATE_WORKING;
					break;
				case DATASOURCE_LOCAL:
					LocalDataSource_Open();
					LocalDataSource_DestroyFilteredCache((LocalDataSource*)source);
					LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
					catalog->index.offset += numInvalidApps;
					catalog->state = CATALOG_STATE_WORKING;
					break;
				default:
					EPGE_DBG(("Invalid datasource"));
					break;
			}
		}
		else /* filter set for the first time */
		{
			if((filterparam->searchFilter!= 0) || ( filterparam->sortType != 0))
			{
				catalog->appCatalogFilterParam.filterSet = TRUE;
				catalog->appCatalogFilterParam.searchFilter = filterparam->searchFilter;
				catalog->appCatalogFilterParam.sortType = filterparam->sortType;

				EPGE_DBG(("AppCatalog_SetFilter: search filter = %d, sort type = %d",
				                   catalog->appCatalogFilterParam.searchFilter, 
				                   catalog->appCatalogFilterParam.sortType));
			}
			else
			{
				EPGE_DBG(("AppCatalog_SetFilter: no filter set. get all items"));
			}
			
		}
	}
		
	EPGE_EXIT_DBG(("AppCatalog_SetFilter"));
	return OK;
}

#if 0
/* This method can be called by the appllication for downloading the PAIT and all the 
     dowloadable apps on the PAIT */
STATUS AppCatalog_Download(AppCatalog** catalog, UBYTE* paitURL, BOOLEAN transactionmode)
{
	STATUS status = ERROR;

	if(paitURL != NULL)
	{
		status = AppCatalog_Create(catalog, 1);

		if(OK == status)
		{
			status = AppCatalog_AddSource(*catalog, paitURL);
			if(OK == status)
			{
#if 0	/*SARATH:No auto download ..Downloading shuld be initiated by Application. for NGB*/		
				if(strncmp((const char *)paitURL,"file:///",8) != 0) /*If not file:///*/
				{
					setLocalCatalogEventHandler(catalogEventHandler);
				}
#endif
				
				status = AppCatalog_Open(*catalog);
				if(status != OK)
				{
					EPGE_DBG(("AppCatalog_Open for %s failed!!!", paitURL));
				}
				else
				{
					f_transactionmode = transactionmode;
				}
			}
			else
			{
				EPGE_DBG(("AppCatalog_AddSource for %s failed!!!", paitURL));
			}
		}
		else
		{
			EPGE_DBG(("AppCatalog_Create failed!!!"));
		}
	}
	else
	{
		EPGE_DBG(("AppCatalog_Download - invalid PAIT url !!"));
	}

	return status;
}
/* This method is invoked by the app to register for catalog download notifications  */
STATUS AppCatalog_SetEventHandler(CATALOGEVENTHANDLER eventhandler)
{
	f_catalogeventhandler_function =eventhandler;
	return OK;
}

/* this method is invoked locally to handle page events */
static STATUS setLocalCatalogEventHandler(CATALOGEVENTHANDLER eventhandler)
{
	f_localcatalogeventhandler_function = eventhandler;
	return OK;
}


/* the registered app handler is invoked by this handler to notify catalog download events */
STATUS AppCatalog_PageEventHandler(ULONG event, void* payload)
{
	ULONG i;
	CatalogPageData* pageData = (CatalogPageData*)payload;
	
	EPGE_ENTRY_DBG(("AppCatalog_PageEventHandler"));
	if(pageData->catalog->state == CATALOG_STATE_ZOMBIE)
	{
		EPGE_DBG(("Catalog state zombie, destroying the catalog"));
		pageData->catalog->state = CATALOG_STATE_IDLE;
		AppCatalog_Destroy(pageData->catalog);
		EPGE_EXIT_DBG(("AppCatalog_PageEventHandler"));
		return OK;
	}

	pageData->catalog->state = CATALOG_STATE_IDLE;

	if(pageData->appInfo)
	{
		if(pageData->appInfo != pageData->catalog->currentPageData)
		{
			if(pageData->catalog->currentPageData)
			{
				for(i=0;i<pageData->catalog->numPageElements;i++)
				{
					AppInfo_Destroy(pageData->catalog->currentPageData[i]);
				}
				APPCATALOG_FREE(pageData->catalog->currentPageData);
			}
			pageData->catalog->currentPageData = pageData->appInfo;
			pageData->catalog->numPageElements = pageData->length;
		}
	}

	if(f_catalogeventhandler_function != NULL)
	{
		f_catalogeventhandler_function(event, payload);
	}

	if(f_localcatalogeventhandler_function != NULL)
	{
		f_localcatalogeventhandler_function(event, payload);
	}
	
	
	EPGE_EXIT_DBG(("AppCatalog_PageEventHandler"));

	return OK;
}


/* This handler is registered by the ACM for recieveing the PAIT download notifications,
     The storable apps lsited in PAIT will be downloaded by ACM outside the control of the app 
     and downlooad status notified to the app */
static STATUS catalogEventHandler(ULONG event, void* payload)
{
	CatalogPageData* pageData = (CatalogPageData*)payload;
	STATUS status = ERROR;
	ApplicationInfo **appInfo = NULL;
	ApplicationInfo* current_app;
	USHORT i = 0;
	USHORT number_of_apps = 0;
	USHORT download_count = 0;

	USHORT src_index = 0;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
	HTTPDataSource* datasource = NULL;
#endif

	AppInfoList* app_info_list = NULL;

	if(pageData != NULL)
	{
		switch(event)
		{
			case EV_APPCATALOG_PAGE_START:
				EPGE_DBG(("EV_APPCATALOG_PAGE_START"));
				break;
				
			case EV_APPCATALOG_PAGE_ACQUIRED:
				EPGE_DBG(("EV_APPCATALOG_PAGE_ACQUIRED"));

				setLocalCatalogEventHandler(NULL);

				src_index = pageData->catalog->index.sourceIndex;
				
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
				if(pageData->catalog->sources[src_index]->type == DATASOURCE_HTTP)
				{
					datasource = (HTTPDataSource*)pageData->catalog->sources[src_index];
					number_of_apps = datasource->numRecords;
					app_info_list = datasource->cache;
				}
#endif

				appInfo = APIMalloc(number_of_apps * sizeof(ApplicationInfo *));
					
				if(appInfo != NULL)
				{
					for(i = 0; i< number_of_apps; i++)
					{
						AppInfoList_GetElementAtIndex(app_info_list, i+1, &current_app);
						if(current_app->storageData.isRequired)
						{
							appInfo[download_count] = current_app;

							download_count++;
						}
					}	
				}

				EPGE_DBG(("number of apps to be downloaded - %d", download_count));
				
				status = DownloadManager_DownloadApps(appInfo, download_count, f_transactionmode);

				APPCATALOG_FREE(appInfo);
				
				break;

			case EV_APPCATALOG_PAGE_NOT_ACQUIRED:
				EPGE_DBG(("EV_APPCATALOG_PAGE_NOT_ACQUIRED"));
				break;

			case EV_APPCATALOG_PAGE_END:
				EPGE_DBG(("EV_APPCATALOG_PAGE_END"));
				break;

			default:
				EPGE_DBG(("invalid catalog event"));
				break;
		}
	}
	return OK;
}
/*Get the client configured PAIT profile ID*/
static UBYTE getPaitProfileID(void)
{
    UBYTE paitProfileID = PAIT_DEFAULT_PROFILE_ID;
    STATUS status = ERROR;  
    status = APPMGRInvokeOperation(APPMGR_CB_GET_PAIT_PROFILE_ID,&paitProfileID);
    EPGE_DBG(("getPaitProfileID status =%d paitProfileID =%d \n",status,paitProfileID));
     return paitProfileID;
}

/*returns TRUE if version from linkage descriptor found to be same as version of last saved copy of PAIT*/
static BOOLEAN checkPAITVersion(void)
{
	UBYTE storedVer = 0;
	BOOLEAN result = FALSE;
	APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA *linkageDescData = NULL;
	STATUS status = ERROR;

	linkageDescData = (APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA*)APIMalloc(sizeof(APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA));
	if(linkageDescData == NULL)
	{
		EPGE_DBG(("APIMalloc failed for versions."));
	}
	else
	{
		linkageDescData->version = 0;
		linkageDescData->paitAppID = getPaitProfileID();
		linkageDescData->paitLinkageDesType = PAIT_LINKAGE_TYPE;

		status = APPMGRInvokeOperation(APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR,linkageDescData);

		EPGE_DBG(("linkage desc status [%d], version [%d]",status,linkageDescData->version));
		if( status == OK)
		{
			status = GetStoredPAITVersion(&storedVer);
			if(status == OK && storedVer == linkageDescData->version)
			{
				EPGE_DBG(("versions are equal."));
				result = TRUE;
				PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_EQUAL);
			}
			else if (status == OK)
			{
				EPGE_DBG(("version is updated, performing ghost cleanup."));
				LocalDataSource_Open();
				LocalDataSource_DeleteOrphanFiles();
				LocalDataSource_Close();
				PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_NOT_EQUAL);
			}
		}
		APPCATALOG_FREE(linkageDescData);
	}
	return result;
}
#endif
#endif /*FEATURE_NGBH_SUPPORT*/


#endif /*FEATURE_APPSTORE*/
