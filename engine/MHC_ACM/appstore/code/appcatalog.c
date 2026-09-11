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
*  File Name           :  appcatalog.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Catalog management releated functions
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
#include <stdio.h>
#include <time.h>
#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "string.h"

#include "xtv1_037.h"

#include "api_cmm.h"
#include "api_ieng.h"
#include "apiinit.h"

#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#include "appinfo.h"
#include "datasource.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "applog.h"
#include "downloadmanager.h"

#include "apiofs.h"
#include "api_ffs.h"
#include "ixml.h"
#include "ieng_cfg.h"
#include "apiprov.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define FEATURE_HTTPDOWNLOAD_NOT_SUPPORTED 2
#define DATE_STRING_BUFFER_SIZE 32
/* MIN_TPLIST_VERSION_INFO_BYTES: Conservative estimate for version info output.
   Format: "APP_X:-EPG Transponder List   Ver:-X.X   Size:-YYYYYY\n\tLast_updated_Time:-DDMMYYYY,HHMMSS Status:-X\n"
   Accounts for: fixed text (~60 chars), date_time string (32 chars max), 3 integers (up to 5 digits each),
   1 ULONG (up to 10 digits), plus margins for safety. */
#define MIN_TPLIST_VERSION_INFO_BYTES (150)
/* MIN_TPLIST_NOT_AVAILABLE_BYTES: Conservative estimate for "Not Available" message.
   Format: "APP_X:- EPG Transponder List   Ver:- Not Available \n "
   Accounts for: fixed text (~50 chars), 1 integer (up to 5 digits), plus safety margin. */
#define MIN_TPLIST_NOT_AVAILABLE_BYTES (70)
/************************************************/
#define APPCATALOG_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/
#define PAIT_LNB_TYPE_SUPERLNB  "superlnb"
#define PAIT_LNB_TYPE_UNIVERSAL "universal"
/************************************************/
static const UBYTE *f_appstore_diagnostics_info = (UBYTE *)
"***************** APPSTORE FEATURE INFO START *****************\n\
 PAIT version:- %d.0 \n";

extern STATUS GetStoredPAITVersion(UBYTE* version);
extern void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);

static UBYTE getPaitProfileID(void);
static BOOLEAN checkPAITVersion(void);

static CATALOGEVENTHANDLER f_catalogeventhandler_function = NULL;
static CATALOGEVENTHANDLER f_localcatalogeventhandler_function = NULL;
static BOOLEAN f_transactionmode = TRUE;
static CATALOGEVENTHANDLER f_catalogeventhandler_cache_function = NULL;

static STATUS catalogEventHandler(ULONG event, void* payload);
static STATUS setLocalCatalogEventHandler(CATALOGEVENTHANDLER eventhandler);
static void catalogCacheUpdateHandler(ULONG event, CatalogPageData* pageData);
static STATUS CreatePaitXMLbuffer_V2(ApplicationInfo **appInfo, UBYTE paitVersion, UBYTE * diaginfo_buffer, USHORT buffer_size, USHORT count);
static STATUS CreatePaitXMLbuffer(ApplicationInfo **appInfo, UBYTE paitVersion, UBYTE * diaginfo_buffer, USHORT buffer_size, USHORT count);
static STATUS GetPAITVersionInLinkageDesc(UBYTE *version);
static ULONG GetPaitXmlFileSize(void);
static void AppendTransponderListInfoToDiagBuffer(UBYTE *diaginfo_buffer, USHORT buffer_size, USHORT count, USHORT *copied_size);
static STATUS LoadPaitAppNode(IXML_Document **doc_out, IXML_Node **app_node_out);
extern STATUS ReadStoredPaitXmlData(UBYTE **xml_data, ULONG *xml_length);
extern IXML_Node *FindTranspondersNode(IXML_Node *app_node, const char *target_type);
extern IXML_Node *FindFirstTranspondersNode(IXML_Node *app_node);
extern IXML_Node *FindApplicationNode(IXML_Node *applications_node, UBYTE app_type, UBYTE app_id);
extern STATUS ExtractTransponderNames(IXML_Node *transponders_node, UBYTE *entry_point_names, USHORT entry_point_size, USHORT capacity, USHORT *out_count);
extern PAIT_TRNSPONDER_PARSE_STATUS ExtractTransponderTuningData(IXML_Node *transponders_node, SATELLITE_DELIVERY *default_entry_point, USHORT capacity);
extern STATUS ExtractTransponderDefaultIndex(IXML_Node *transponders_node, USHORT *default_index);

STATUS AppCatalog_Create(AppCatalog** catalog,ULONG maxSources)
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
	appCatalog->cacheUpdated = FALSE;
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
		if(checkPAITVersion())
		{
			EPGE_DBG(("No change in pait version, modifying url to read stored pait.xml"));
#ifdef APPSTORE_CONTENT_DIRECTORY
			strcpy((char *)tempstr, "dvb://0.0.0/file:/STB_FFS/store/PAIT/pait.xml");
#else
			strcpy((char *)tempstr, "dvb://0.0.0/file:/STB_FFS/PAIT/pait.xml");
#endif 
			status_ret = DSMCCDataSource_Create(&dsmccsource,tempstr);
		}
		else
		{
			status_ret = DSMCCDataSource_Create(&dsmccsource,URI);
		}

		dsmccsource->catalog = catalog;
		dataSource = (DataSource*)dsmccsource;
	}
	else if(strncmp((const char *)URI,"http://",7) == 0)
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

STATUS AppCatalog_Open(AppCatalog* catalog, ULONG requestID)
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
				
                     status = HTTPDataSource_Open((HTTPDataSource*)source,catalog->pageSize,requestID);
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

STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData)
{
	EPGE_ENTRY_DBG(("AppCatalog_SendEvent"));
	APISendSelfEvent(event,&pageData,sizeof(CatalogPageData));
	EPGE_DBG(("AppCatalog_SendEvent , event = %d",event));
	EPGE_EXIT_DBG(("AppCatalog_SendEvent"));
	return OK;
}

STATUS AppCatalog_SetPageSize(AppCatalog* catalog, ULONG pageSize)
{
	EPGE_ENTRY_DBG(("AppCatalog_SetPageSize"));
	catalog->pageSize = pageSize;
	EPGE_DBG(("AppCatalog_SetPageSize , pageSize = %d",pageSize));
	EPGE_EXIT_DBG(("AppCatalog_SetPageSize"));
	return OK;
}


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
#ifndef FEATURE_NGBH_SUPPORT	/*No auto download ..Downloading shuld be initiated by Application. for NGB*/		
				if(strncmp((const char *)paitURL,"file:///",8) != 0)
				{
					setLocalCatalogEventHandler(catalogEventHandler);
				}
#endif
				
				status = AppCatalog_Open(*catalog, 0);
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

/* This method is invoked by the appMgr to register for All catalog notifications  to update its local cache.*/
STATUS AppCatalog_SetEventCache(CATALOGEVENTHANDLER eventhandler)
{
	f_catalogeventhandler_cache_function = eventhandler;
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
	
	if(f_catalogeventhandler_cache_function != NULL && EV_APPCATALOG_PAGE_ACQUIRED == event
		&& !pageData->catalog->cacheUpdated)
	{
		if(DATASOURCE_LOCAL == pageData->catalog->sources[pageData->catalog->index.sourceIndex]->type)
		{
			EPGE_DBG(("DATASOURCE_LOCAL"));
			f_catalogeventhandler_cache_function(event, payload);
			/*pageData->catalog->cacheUpdated = TRUE;*/ /*Relying on client to get all pages.*/
		}
		else
		{
			catalogCacheUpdateHandler(event, pageData);
		}
	}

	if(f_catalogeventhandler_cache_function != NULL && EV_APPCATALOG_PAGE_NOT_ACQUIRED == event
		&& !pageData->catalog->cacheUpdated)
	{
		f_catalogeventhandler_cache_function(event, NULL);
	}
	
	EPGE_EXIT_DBG(("AppCatalog_PageEventHandler"));

	return OK;
}


static STATUS CreatePaitXMLbuffer(ApplicationInfo **appInfo, UBYTE paitVersion, UBYTE * diaginfo_buffer, USHORT buffer_size, USHORT count)
{
	USHORT					copied_size = 0U;
	USHORT					idx = 0;
	USHORT					total_size = 0;
	STATUS 					status = OK;
	UBYTE					nitVersion = 0;

	/* Fill the Pait version into diagnostics buffer.*/
	copied_size = snprintf( (char*)diaginfo_buffer, buffer_size, (char*)f_appstore_diagnostics_info,paitVersion);
	/* Get the Pait version from NIT Linkage Desc and if version is not available then show "No Information" in diagnostics.*/
	GetPAITVersionInLinkageDesc(&nitVersion);
	if (nitVersion == 0)
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size, " Linkage Desc PAIT version:- %s \n", "Not Available");
	}
	else
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size," Linkage Desc PAIT version:- %d.0 \n", nitVersion);
	}
	/* If Application info is NULL, the show Application Info:- Not Available, else display the Application details in Diagnostics*/
	if (appInfo != NULL)
	{
		for (idx = 0; idx < count; idx++)
		{
			total_size = total_size + appInfo[idx]->storageData.size;
		}
		copied_size += snprintf((char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size, 
			" Number of Apps downloaded:- %d  Total Size:- %d KB \n ", count, total_size);

		for (idx = 0; idx < count; idx++)
		{
			copied_size +=  
				snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size,"APP_%d:- %s   Ver:- %s   Size:- %ld KB \n ",
					idx+1, appInfo[idx]->editorialData.names[0].name, appInfo[idx]->version, appInfo[idx]->storageData.size);
		}
	}
	else
	{
		copied_size +=  
			snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size,
				" Application Info:- Not Available \n");
	}

	AppendTransponderListInfoToDiagBuffer(diaginfo_buffer, buffer_size, count, &copied_size);
	
	/* Add the Seperator character, to indicate End of the diagnostics info*/
	copied_size +=  
		snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size,
			"***************** APPSTORE FEATURE INFO END *******************\n");
	/*This condition is added to give a beep to caller for shortage of buffer size*/
	if(copied_size >= buffer_size)
	{
		EPGE_DBG((" CreatePaitXMLbuffer: Caller buffer size is less. Given size:%u string size:%u", buffer_size, copied_size));
	}

	return status;
}

static ULONG GetPaitXmlFileSize(void)
{
	UBYTE pait_file_name[MAX_FILENAME] = {0};
	ULONG pait_file_id = 0;
	ULONG pait_file_size = 0;
	FFS_ERROR ffs_status = FFS_ERR_OK;

#ifndef APPSTORE_CONTENT_DIRECTORY
	(void)snprintf((char *)pait_file_name, MAX_FILENAME, "%s/pait.xml",
		PAIT_FLASH_DIRECTORY_NAME);
#else
	(void)snprintf((char *)pait_file_name, MAX_FILENAME, "%spait.xml",
		PAIT_FLASH_DIRECTORY_NAME);
#endif

	ffs_status = APIFFS_Open((const UBYTE *)pait_file_name,
		O_RDONLY, 0, FALSE, &pait_file_id, 0);
	if (ffs_status == FFS_ERR_OK)
	{
		ffs_status = APIFFS_GetFileInfo(
			(const UBYTE *)pait_file_name, &pait_file_id, &pait_file_size);
		APIFFS_Close(pait_file_id);
		EPGE_DBG(("GetPaitXmlFileSize: PAIT file size [%lu] bytes, FFS status [%d]",
			pait_file_size, ffs_status));
	}
	else
	{
		EPGE_DBG(("GetPaitXmlFileSize: Failed to open PAIT file [%d]",
			ffs_status));
	}

	return pait_file_size;
}

static void AppendTransponderListInfoToDiagBuffer(UBYTE *diaginfo_buffer, USHORT buffer_size, USHORT count, USHORT *copied_size)
{
	STATUS tplist_status = ERROR;
	STATUS ansi_time_status = ERROR;
	STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tplist_version_info = {0};
	TPLIST_PAIT_APP_INFO tplist_app_info = {0};
	ANSI_TIME ansi_time_tm = {0};
	UBYTE date_time[DATE_STRING_BUFFER_SIZE] = {0};
	ULONG pait_file_size = 0;
	USHORT bytes_remaining = 0;
	size_t current_len = 0;

	/* Retrieve PAIT Transponder List version information for diagnostics */
	if (OK == CLIENT_GetTPListAppInfo(&tplist_app_info))
	{
		tplist_status = STORAGE_API_GetPAITTransponderListVersionInfo(
			&tplist_version_info);
		if ((tplist_status == OK) && (tplist_version_info.pait_version != 0))
		{
			ansi_time_status = ENGAPIAppBaseConvertAnsiTimeToAnsiTM(tplist_version_info.last_updated_time, &ansi_time_tm);
			if (ansi_time_status == OK)
			{
				/* In MJD date starts from 1900, hence 0 means year 1900 */
				/* in MJD the tm_mon field stay between 0 (January) and 11 (December).*/
				ansi_time_tm.tm_year += 1900;
				ansi_time_tm.tm_mon += 1;

				(void)snprintf((char *)date_time, DATE_STRING_BUFFER_SIZE,
					"%02d%02d%d,%02d%02d%02d",
					ansi_time_tm.tm_mday, ansi_time_tm.tm_mon, ansi_time_tm.tm_year,
					ansi_time_tm.tm_hour, ansi_time_tm.tm_min, ansi_time_tm.tm_sec);

				EPGE_DBG(("ENGAPIAppBaseConvertMJDToYYMMDDString: date: %s",date_time));
			}
			/* Get PAIT.xml file size */
			pait_file_size = GetPaitXmlFileSize();
			/* Transponder list version info is available, append with version details */
			current_len = strnlen((char *)diaginfo_buffer, buffer_size);
			if (current_len >= buffer_size)
			{
				EPGE_DBG(("AppendTransponderListInfoToDiagBuffer: Buffer is full or not properly NUL-terminated"));
			}
			else
			{
				bytes_remaining = buffer_size - current_len;
				/* Check if buffer has enough space to write version info without overflow */
				/* CreatePaitXMLbuffer() will update app info for count numbers. 
				   EPG transpoder info is count +1 */
				if (bytes_remaining >= MIN_TPLIST_VERSION_INFO_BYTES)
				{
					/* APP line with version and size in KB */
					*copied_size += snprintf((char *)(diaginfo_buffer + current_len), bytes_remaining,
						"APP_%d:-EPG Transponder  List Ver:-%d.%d  Size:-%lu bytes\n",
						count + 1, tplist_version_info.app_major_version,
						tplist_version_info.app_minor_version,
						pait_file_size);
					
					/* Update current_len and bytes_remaining */
					current_len = strnlen((char *)diaginfo_buffer, buffer_size);
					bytes_remaining = buffer_size - current_len;
					
					/* Last updated time and status */
					*copied_size += snprintf((char *)(diaginfo_buffer + current_len), bytes_remaining,
						" Last_updated_Time:-%s  Status:-%d\n",
						(char *)date_time, tplist_version_info.parse_status);
				}
				else
				{
					EPGE_DBG(("AppendTransponderListInfoToDiagBuffer: Insufficient buffer space for version info. Required:%d Available:%u",
						MIN_TPLIST_VERSION_INFO_BYTES, bytes_remaining));
				}
			}
		}
		else
		{
			/* Transponder list version info is not available, append "Not Available" message */
			current_len = strnlen((char *)diaginfo_buffer, buffer_size);
			if (current_len >= buffer_size)
			{
				EPGE_DBG(("AppendTransponderListInfoToDiagBuffer: Buffer is full or not properly NUL-terminated"));
			}
			else
			{
				bytes_remaining = buffer_size - current_len;
				/* Check if buffer has enough space to write "Not Available" message without overflow */
				if (bytes_remaining >= MIN_TPLIST_NOT_AVAILABLE_BYTES)
				{
					*copied_size += snprintf((char *)(diaginfo_buffer + current_len), bytes_remaining,
						"APP_%d:- EPG Transponder List   Ver:- "
						"Not Available \n ",
						count + 1);
				}
				else
				{
					EPGE_DBG(("AppendTransponderListInfoToDiagBuffer: Insufficient buffer space for not available message. Required:%d Available:%u",
						MIN_TPLIST_NOT_AVAILABLE_BYTES, bytes_remaining));
				}
			}
		}
	}
}

static errorCategory translateErrorCodeToErrorCategory(ULONG errorcode)
{
	errorCategory errCategory = {0,"NA"};

	if((errorcode >= ERR_OFS_INVALID_SCHEME) && (errorcode <= ERR_OFS_FEATURE_NOT_SUPPORTED))
	{
		errCategory.errorCategoryCode 		= TRANSPORT_PROTOCOL_ERROR_CODE;
		errCategory.errorCategoryString 	= TRANSPORT_PROTOCOL_ERROR_STR;
	}

	EPGE_DBG((" translateErrorCodeToErrorCategory: errorcode: %ld, errorCategoryCode:0x%x, errorCategoryString:%s \n", errorcode, errCategory.errorCategoryCode, errCategory.errorCategoryString ));

	return errCategory;
}

/*
New format (V2) to be displayed:

For Success Case
****************************************************
PAIT version in STB :- <version>
PAIT version in Linkage Descriptor :- <version>
Total number of Apps available in PAIT :- x
Download Session :- Success
Total Size :-  xxxx KB / xxxx KB
****************************************************
Downloaded App Details -
App_Name :- <Name>
 -Version :- <Version>
 -Size :- <in KB> 


For Failure Case
****************************************************
PAIT version in STB :- <version>
PAIT version in Linkage Descriptor :- <version>
Total number of Apps available in PAIT :- x
Download Session :- Fail
****************************************************
Failed App Details -
App_Name :- <Name>
 -Version :- <Version>
 -Failure reason  :- 0x0A (Tune Failure)

*/
static STATUS CreatePaitXMLbuffer_V2(ApplicationInfo **appInfo, UBYTE paitVersion, UBYTE * diaginfo_buffer, USHORT buffer_size, USHORT count)
{
	USHORT					copied_size = 0U;
	USHORT					idx = 0;
	USHORT					total_size = 0;
	STATUS 					status = OK;
	UBYTE					nitVersion = 0;
	BOOLEAN 				downloadSessionSuccess = TRUE;
	UBYTE 					storedVer = 0;
	errorCategory 			errCategory = {0};

	EPGE_DBG((" CreatePaitXMLbuffer_V2:  Given size:%u copied size:%u", buffer_size, copied_size));

	/* Add the Seperator character, to indicate Start of the diagnostics info*/
	copied_size =	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
				"****************************************************\n");

	status = GetStoredPAITVersion(&storedVer);
	if( status == OK)
	{
		EPGE_DBG((" CreatePaitXMLbuffer_V2:  GetStoredPAITVersion:%ld", storedVer));
	}

	if (storedVer == 0)
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size-copied_size, " PAIT version in STB :- %s \n", "Not Available");
	}
	else
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size-copied_size," PAIT version in STB :- %d.0 \n", storedVer);
	}
	
	/* Get the Pait version from NIT Linkage Desc and if version is not available then show "No Information" in diagnostics.*/
	status = GetPAITVersionInLinkageDesc(&nitVersion);
	if( status == OK)
	{
		EPGE_DBG((" CreatePaitXMLbuffer_V2:  GetPAITVersionInLinkageDesc:%ld", nitVersion));
	}
	
	if (nitVersion == 0)
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size-copied_size, " PAIT version in Linkage Descriptor :- %s \n", "Not Available");
	}
	else
	{
		copied_size += snprintf( (char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)),buffer_size-copied_size," PAIT version in Linkage Descriptor :- %d.0 \n", nitVersion);
	}
	
	/* If Application info is NULL, the show Application Info:- Not Available, else display the Application details in Diagnostics*/
	if (appInfo != NULL)
	{
		for (idx = 0; idx < count; idx++)
		{
			total_size = total_size + appInfo[idx]->storageData.size;
		}

		/* check if session has failed */
		for (idx = 0; idx < count; idx++)
		{
			if(appInfo[idx]->errorcode != 0 )
			{
				downloadSessionSuccess = FALSE;
				break;
			}
		}

		copied_size += snprintf((char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size, 
				" Total number of Apps available in PAIT :- %ld \n " , PAIT_getNumberOfAppsInPAIT());

			if(downloadSessionSuccess == TRUE)
			{
				int total_flash_memory_size = 0;
			#ifdef APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES
				total_flash_memory_size = APPSTORE_MAX_FLASH_MEMORY_ALLOCATED_KBYTES;
			#endif
				copied_size += snprintf((char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size, 
								" Download Session :- Success \n ");
	
				copied_size += snprintf((char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size, 
								" Total Size :-  %ld KB / %ld KB \n ", total_size, total_flash_memory_size);
				
				copied_size +=	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
							"****************************************************\n");				

				copied_size +=	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
								" Downloaded App Details - \n");
				
				for (idx = 0; idx < count; idx++)
				{
					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,"App_Name :- %s \n ",
							appInfo[idx]->editorialData.names[0].name);
					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size," -Version :- %s \n ",
							appInfo[idx]->version);
					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size," -Size :- %ld \n ",
							appInfo[idx]->storageData.size);
				}	
			}
			else
			{
				copied_size += snprintf((char*)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size, 
						" Download Session :- Fail \n ");

				/* Add the Seperator character, to indicate End of the diagnostics info*/
				copied_size +=	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
							"****************************************************\n");
				
				copied_size +=	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
								" Failed App Details - \n");

				for (idx = 0; idx < count; idx++)
				{
					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,"App_Name :- %s \n ",
							appInfo[idx]->editorialData.names[0].name);
					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size," -Version :- %s \n ",
							appInfo[idx]->version);
					
					errCategory = translateErrorCodeToErrorCategory(appInfo[idx]->errorcode);

					copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size," -Failure Reason :- 0x%ld (%s)\n ",
							errCategory.errorCategoryCode, errCategory.errorCategoryString);
				}					
			}

	}
	else
	{
		EPGE_DBG((" CreatePaitXMLbuffer_V2:  Application Info:- Not Available"));
		copied_size +=  snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
				" Application Info:- Not Available \n");
		
		/* Add the Seperator character, to indicate End of the diagnostics info*/
		copied_size +=	snprintf((char *)(diaginfo_buffer + strlen((char *)diaginfo_buffer)), buffer_size-copied_size,
							"****************************************************\n");		
		status = OK;
	}

//	EPGE_DBG((" CreatePaitXMLbuffer_V2:  Given str size:%u copied size:%u, rem size: %ld", strlen((char *)diaginfo_buffer), copied_size, (buffer_size-copied_size)));

	/*This condition is added to give a beep to caller for shortage of buffer size*/
	if(copied_size >= buffer_size)
	{
		EPGE_DBG((" CreatePaitXMLbuffer_V2: Caller buffer size is less. Given size:%u string size:%u", buffer_size, copied_size));
	}
	
	return status;
}

STATUS AppCatalog_GetDiagnosticsInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)
{
	ApplicationInfo**	list = NULL;
	ULONG			napps =  0;
	USHORT			idx = 0;
	UBYTE 			paitVersion = 0;
	STATUS 			status = ERROR;
	
	if ((NULL != diaginfo_buffer) && (buffer_size > 0))
	{
		status = GetStoredPAITVersion(&paitVersion);
		EPGE_DBG(("AppCatalog_GetPaitDiagnosticsInfo: GetStoredRawPAITVersion: paitVersion[%d]\n",paitVersion));
		if (OK == status)
		{
			status = LocalDatasource_GetAppInfos(&list, &napps);
			EPGE_DBG(("AppCatalog_GetPaitDiagnosticsInfo: LocalDatasource_GetAppInfos: napps[%d] \n",napps));
		}

		if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
		{
			status  = CreatePaitXMLbuffer_V2(list, paitVersion, diaginfo_buffer, buffer_size, napps);
		}
		else
		{
			status  = CreatePaitXMLbuffer(list, paitVersion, diaginfo_buffer, buffer_size, napps);			
		}

		for(idx = 0; idx < napps; idx++)
		{
			AppInfo_Destroy(list[idx]);
		}
		if (NULL != list)
		{
			APPCATALOG_FREE(list);
		}		
	}
	else
	{
		EPGE_DBG(("AppCatalog_GetDiagnosticsInfo: Invalid data given size:%u buffer:0x%x", buffer_size, diaginfo_buffer));
	}
	return status;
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
				setLocalCatalogEventHandler(NULL);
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

static void catalogCacheUpdateHandler(ULONG event, CatalogPageData* pageData)
{
	AppCatalog* catalog = NULL;
	ApplicationInfo **appInfoArr = NULL;
	USHORT i = 0U, number_of_apps = 0U;
	DSMCCDataSource* dsmccDatasource = NULL;
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
	HTTPDataSource* httpDatasource = NULL;
#endif

	AppInfoList* app_info_list = NULL;
	CatalogPageData cPageData;
	DataSourceType dsType = DATASOURCE_DSMCC;

	EPGE_ENTRY_DBG(("catalogCacheUpdateHandler"));

	catalog = pageData->catalog;
	dsType = catalog->sources[catalog->index.sourceIndex]->type;

	if(dsType == DATASOURCE_DSMCC)
	{
		EPGE_DBG(("DATASOURCE_DSMCC"));
		dsmccDatasource = (DSMCCDataSource*)catalog->sources[catalog->index.sourceIndex];
		number_of_apps = dsmccDatasource->numRecords;
		app_info_list = dsmccDatasource->cache;
		appInfoArr = APIMalloc(number_of_apps * sizeof(ApplicationInfo *));
	}
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD 
	else if(dsType == DATASOURCE_HTTP)
	{
		EPGE_DBG(("DATASOURCE_HTTP"));
		httpDatasource = (HTTPDataSource*)catalog->sources[catalog->index.sourceIndex];
		number_of_apps = httpDatasource->numRecords;
		app_info_list = httpDatasource->cache;
		appInfoArr = APIMalloc(number_of_apps * sizeof(ApplicationInfo *));
	}
#endif
	else
	{
		EPGE_DBG(("unknown data source [%d]",dsType));
		appInfoArr = NULL;
	}
	EPGE_DBG(("number_of_apps [%d], app_info_list [%p]",number_of_apps,app_info_list));
	
	if(appInfoArr != NULL)
	{
		for(i = 0; i< number_of_apps; i++)
		{
			appInfoArr[i] = NULL;
			AppInfoList_GetElementAtIndex(app_info_list, i+1, &appInfoArr[i]);
		}
		memset(&cPageData,0,sizeof(CatalogPageData));
		cPageData.appInfo = appInfoArr;
		cPageData.length = number_of_apps;
		f_catalogeventhandler_cache_function(event, (void *)&cPageData);
		catalog->cacheUpdated = TRUE;		
		APPCATALOG_FREE(appInfoArr);
	}

	EPGE_EXIT_DBG(("catalogCacheUpdateHandler"));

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

static STATUS GetPAITVersionInLinkageDesc(UBYTE *version)
{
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
		EPGE_DBG(("GetPAITVersionInLinkageDesc: .APPMGRInvokeOperation: status[%d] version[%u]", status, linkageDescData->version));
		*version = linkageDescData->version;
		APPCATALOG_FREE(linkageDescData);
	}

	return status;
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

/*******************************************************************************
 *
 *  Function Name : LoadPaitAppNode
 *  Description   : Shared helper for the PAIT query functions.
 *                  Reads and parses the stored PAIT.xml, then locates the
 *                  <application> node identified by CLIENT_GetTPListAppInfo().
 *
 *                  On success the caller receives both the parsed document
 *                  (which it must release with iengine_ixmlDocument_free) and
 *                  the matching application node.
 *                  On failure the document is freed internally and *doc_out is
 *                  set to NULL.
 *
 *  Parameters    : doc_out      [out] - Receives the parsed IXML_Document on
 *                                      success; set to NULL on failure.
 *                  app_node_out [out] - Receives the matching <application>
 *                                      node on success; set to NULL on failure.
 *
 *  Returns       : OK    - document parsed and application node found.
 *                  ERROR - any step failed (XML read, parse, or node lookup).
 *
 ******************************************************************************/
static STATUS LoadPaitAppNode(
    IXML_Document **doc_out,
    IXML_Node     **app_node_out)
{
    UBYTE              *xml_data          = NULL;
    ULONG               xml_length        = 0;
    IXML_Document      *doc               = NULL;
    IXML_Node          *app_node          = NULL;
    IXML_Node          *applications_node = NULL;
    TPLIST_PAIT_APP_INFO app_info;
    STATUS              status            = ERROR;

    *doc_out      = NULL;
    *app_node_out = NULL;

    do
    {
        memset(&app_info, 0, sizeof(app_info));
        if (CLIENT_GetTPListAppInfo(&app_info) != OK)
        {
            EPGE_DBG(("LoadPaitAppNode: CLIENT_GetTPListAppInfo failed."));
            break;
        }

        if (ReadStoredPaitXmlData(&xml_data, &xml_length) != OK)
        {
            EPGE_DBG(("LoadPaitAppNode: ReadStoredPaitXmlData failed."));
            break;
        }

        if ((xml_data == NULL) || (xml_length == 0))
        {
            EPGE_DBG(("LoadPaitAppNode: xml_data or xml_length invalid."));
            APPCATALOG_FREE(xml_data);
            break;
        }

        iengine_ixmlRelaxParser(XMLPARSER_RELAX_LEVEL);
        if (iengine_ixmlParseBufferEx((const char *)xml_data, &doc) != 0)
        {
            EPGE_DBG(("LoadPaitAppNode: XML parse failed."));
            APPCATALOG_FREE(xml_data);
            break;
        }
        APPCATALOG_FREE(xml_data);

		/*First child node is PAIT node and second child node is applications node*/
        applications_node =
            iengine_ixmlNode_getFirstChild(
                iengine_ixmlNode_getFirstChild((IXML_Node *)doc));

        app_node = FindApplicationNode(applications_node,
                                       app_info.app_type,
                                       app_info.app_id);
        if (app_node == NULL)
        {
            EPGE_DBG(("LoadPaitAppNode: application"
                " type=%u app_id=%u not found.",
                app_info.app_type, app_info.app_id));
            iengine_ixmlDocument_free(doc);
            break;
        }

        *doc_out      = doc;
        *app_node_out = app_node;
        status = OK;
    } while (FALSE);

	EPGE_DBG(("LoadPaitAppNode status = %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : AppCatalog_GetPaitTransponderNames
 *  Description   : Reads the stored pait.xml, locates the correct
 *                  <application> node (matched by type and app_id from
 *                  CLIENT_GetTPListAppInfo()), then within that application
 *                  finds the <transponders> element whose type attribute
 *                  matches the requested LNB type ("superlnb" when
 *                  is_super_lnb_active is TRUE, "universal" otherwise), and
 *                  extracts the transpondername from each
 *                  <GP NM="transponder"> child.
 *
 *                  In the PAIT XML the transponder name is carried as a child
 *                  <property> element of each <GP NM="transponder"> with
 *                  attributes NM="transpondername" and VL="<name>".
 *
 *                  Typical XML path:
 *                    PAIT → applications → application[@type,@app_id] →
 *                    signaling → private_data → transponders[@type] →
 *                    GP[@NM="transponder"] →
 *                    property[@NM="transpondername"]@VL
 *
 *  Parameters    : is_super_lnb_active [in]     - TRUE  selects "superlnb" block;
 *                                               FALSE selects "universal" block.
 *                  entry_points      [out]    - caller-allocated array of
 *                                               PAIT_ENTRY_POINT structs.
 *                  entrypoint_count  [in/out] - In:  capacity of entry_points;
 *                                               Out: number of entries filled.
 *
 *  Returns       : OK    - at least one name was extracted successfully.
 *                  ERROR - pait.xml unavailable, parse failure, TP-list
 *                          application not found, matching <transponders>
 *                          element not found, or no transponder children
 *                          present.
 *
 ******************************************************************************/
STATUS AppCatalog_GetPaitTransponderNames(
    BOOLEAN is_super_lnb_active,
    UBYTE   *entry_point_names,
    USHORT   entry_point_size,
    USHORT  *entrypoint_count)
{
    IXML_Document      *doc               = NULL;
    IXML_Node          *app_node          = NULL;
    IXML_Node          *transponders_node = NULL;
    const char         *target_type       = NULL;
    USHORT              capacity          = 0;
    USHORT              count             = 0;
    STATUS              status            = ERROR;

    EPGE_ENTRY_DBG(("AppCatalog_GetPaitTransponderNames"));

    do
    {
        if ((entry_point_names == NULL) || (entry_point_size == 0) ||
            (entrypoint_count == NULL) || (*entrypoint_count == 0))
        {
            EPGE_ERROR_DBG(("AppCatalog_GetPaitTransponderNames: invalid parameters."));
            break;
        }

        status = LoadPaitAppNode(&doc, &app_node);
        if (status != OK)
        {
            EPGE_ERROR_DBG(("AppCatalog_GetPaitTransponderNames: LoadPaitAppNode failed."));
            break;
        }

        target_type = is_super_lnb_active ?
            PAIT_LNB_TYPE_SUPERLNB : PAIT_LNB_TYPE_UNIVERSAL;

        /* Search for <transponders type="..."> within the matched application */
        transponders_node = FindTranspondersNode(app_node, target_type);
        if (transponders_node == NULL)
        {
            EPGE_ERROR_DBG(("AppCatalog_GetPaitTransponderNames: no <transponders"
                " type=\"%s\"> found.", target_type));
            break;
        }

        capacity = *entrypoint_count;
        status = ExtractTransponderNames(
            transponders_node, entry_point_names, entry_point_size, capacity, &count);

        if (status == OK)
        {
            *entrypoint_count = count;
            EPGE_DBG(("AppCatalog_GetPaitTransponderNames: extracted [%u] names"
                " for type [%s].", count, target_type));
        }
        else
        {
            EPGE_ERROR_DBG(("AppCatalog_GetPaitTransponderNames: ExtractTransponderNames"
                " failed for type [%s].", target_type));
        }
    } while (FALSE);

    if (doc != NULL)
    {
        iengine_ixmlDocument_free(doc);
        doc = NULL;
    }

    EPGE_EXIT_DBG(("AppCatalog_GetPaitTransponderNames: status [%d].", status));
    return status;
}

/*****************************************************************************
*
* Function Name :AppCatalog_GetPaitDefaultTuningData
* Description   :   Parses the stored PAIT.xml, locates the <application>
*                       element identified by CLIENT_GetTPListAppInfo() (matched
*                       by type and app_id attributes), then within that
*                       application finds the <transponders> element whose type
*                       attribute matches the requested LNB type ("superlnb" or
*                       "universal").  The tuning parameters (frequency,
*                       symbolrate, modulation, fecinner, orbitalposition,
*                       westeastflag, polarisation) are extracted from each
*                       <GP NM="transponder"> child via
*                       <property NM="<field>" VL="<value>"/> elements and
*                       populated into the default_entry_point array.
*
*                       XML path:
*                         PAIT → applications → application[@type,@app_id] →
*                         signaling → private_data → transponders[@type] →
*                         GP[@NM="transponder"] →
*                         property[@NM="<field>"]@VL
*
* Parameters    :  is_super_lnb_active - TRUE to select the superlnb transponders
*                                        block; FALSE to select universal.
*                  default_entry_point - caller-allocated array of SATELLITE_DELIVERY
*                                        structs.  Must have capacity for at least
*                                        entrypoint_count entries.
*                  entrypoint_count    - [in] capacity of default_entry_point array.
*
* Returns       :   PAIT_TRNSPONDER_PARSE_STATUS - SUCCESS if all transponders
*                       were extracted with all mandatory fields and count equals
*                       capacity, EP_COUNT_MISMATCH if count does not match,
*                       MISSING_EP_DATA or ERROR_OTHER otherwise.
*
*****************************************************************************/
PAIT_TRNSPONDER_PARSE_STATUS AppCatalog_GetPaitDefaultTuningData(
   BOOLEAN             is_super_lnb_active,
   SATELLITE_DELIVERY *default_entry_point,
   USHORT              entrypoint_count)
{
   IXML_Document          *doc               = NULL;
   IXML_Node              *app_node          = NULL;
   IXML_Node              *transponders_node = NULL;
   const char             *target_type       = NULL;
   PAIT_TRNSPONDER_PARSE_STATUS parse_status =
       PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;

   EPGE_ENTRY_DBG(("AppCatalog_GetPaitDefaultTuningData"));

   do
   {
       if ((default_entry_point == NULL) || (entrypoint_count == 0))
       {
           EPGE_DBG(("AppCatalog_GetPaitDefaultTuningData: invalid parameters."));
           break;
       }

       if (LoadPaitAppNode(&doc, &app_node) != OK)
       {
           break;
       }

       target_type = is_super_lnb_active ?
           PAIT_LNB_TYPE_SUPERLNB : PAIT_LNB_TYPE_UNIVERSAL;

       /* Search for <transponders type="..."> within the matched application */
       transponders_node = FindTranspondersNode(app_node, target_type);
       if (transponders_node == NULL)
       {
           EPGE_DBG(("AppCatalog_GetPaitDefaultTuningData: no <transponders"
               " type=\"%s\"> found.", target_type));
           break;
       }

       parse_status = ExtractTransponderTuningData(
           transponders_node, default_entry_point, entrypoint_count);

       EPGE_DBG(("AppCatalog_GetPaitDefaultTuningData: parse_status [%d]"
           " for type [%s].", parse_status, target_type));
   } while (FALSE);

   if (doc != NULL)
   {
       iengine_ixmlDocument_free(doc);
       doc = NULL;
   }

   EPGE_EXIT_DBG(("AppCatalog_GetPaitDefaultTuningData: parse_status [%d].",
       parse_status));
   return parse_status;
}

/*****************************************************************************
*
* Function Name : AppCatalog_GetPaitDefaultEntryPointIndex
* Description   : Parses the stored PAIT.xml, locates the <application>
*                 element identified by CLIENT_GetTPListAppInfo(), navigates
*                 to the first <transponders> child of that application's
*                 <private_data> element, and reads its default_index
*                 attribute.
*
*                 XML path:
*                   PAIT → applications → application[@type,@app_id] →
*                   signaling → private_data → transponders[@default_index]
*
* Parameters    : startup_entry_point_index [out] - Receives the default_index
*                                                   attribute value.
*
* Returns       : OK    - index read successfully.
*                 ERROR - pait.xml unavailable, parse failure, application
*                         not found, no <transponders> node, or
*                         default_index attribute absent.
*
*****************************************************************************/
STATUS AppCatalog_GetPaitDefaultEntryPointIndex(USHORT *startup_entry_point_index)
{
    IXML_Document      *doc               = NULL;
    IXML_Node          *app_node          = NULL;
    IXML_Node          *transponders_node = NULL;
    STATUS              status            = ERROR;

    EPGE_ENTRY_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex"));

    do
    {
        if (startup_entry_point_index == NULL)
        {
            EPGE_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:"
                " invalid parameters."));
            break;
        }

        *startup_entry_point_index = 0;

        if (LoadPaitAppNode(&doc, &app_node) != OK)
        {
			EPGE_ERROR_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:LoadPaitAppNode Failed."));
            break;
        }

        transponders_node = FindFirstTranspondersNode(app_node);
        if (transponders_node == NULL)
        {
            EPGE_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:"
                " no <transponders> node found."));
            break;
        }

        status = ExtractTransponderDefaultIndex(
            transponders_node, startup_entry_point_index);

        if (status == OK)
        {
            EPGE_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:"
                " default_index=[%u].", *startup_entry_point_index));
        }
        else
        {
            EPGE_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:"
                " default_index attribute not found."));
        }
    } while (FALSE);

    if (doc != NULL)
    {
        iengine_ixmlDocument_free(doc);
        doc = NULL;
    }

    EPGE_EXIT_DBG(("AppCatalog_GetPaitDefaultEntryPointIndex:"
        " status [%d].", status));
    return status;
}

#endif /*FEATURE_APPSTORE*/
