
#include "string.h"
#include "stdlib.h"
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
#include "type.h"
#include "apitype.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "applog.h"
#include "apitype.h"
#include "api_cmm.h"
#include "appstoreclient.h"

#define APPSTORE_DBG(params) 
#define EPGE_DBG(params) 		APPSTORE_DBG(params)
#define EPGE_ENTRY_DBG(params) 	APPSTORE_DBG(params)
#define EPGE_EXIT_DBG(params)	APPSTORE_DBG(params)

#define LOCAL_PAIT_NAME "PAIT/pait.xml"
static CatalogueEventHandler f_CatalogueEventHandler = NULL;
static DownloadEventHandler f_DownloadEventHandler = NULL;

extern STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);

static BOOLEAN APPSTORE_CLIENT_AppCatalog_checkPAITVersion(void);
static STATUS APPSTORE_CLIENT_AppCatalog_CreateFromSource(CatalogPageData* pl);


STATUS APPMGR_CLIENT_Catalogue_setEventHandler(CatalogueEventHandler fn)
{
	f_CatalogueEventHandler = fn;
	return OK;

}


STATUS APPMGR_CLIENT_DownloadManager_setEventHandler (DownloadEventHandler fn)
{

	f_DownloadEventHandler = fn;
	return OK;
}


STATUS APPSTORE_CLIENT_HandleCatalogueEvent(ULONG event_id, void *payload)
{
	switch(event_id)
	{
		case EV_APPCATALOG_PAGE_ACQUIRED:
			/*AIT Xml has been downloaded and written into the flash. Now parse the stored XML from the flash and create the catlogue.*/
			APPSTORE_DBG(("APPSTORE_CLIENT_HandleCatalogueEvent-->EV_APPCATALOG_PAGE_ACQUIRED"));
			APPSTORE_CLIENT_AppCatalog_CreateFromSource(payload);
			break;
			
		case EV_APPCATALOG_PAGE_NOT_ACQUIRED:
			APPSTORE_DBG(("APPSTORE_CLIENT_HandleCatalogueEvent-->EV_APPCATALOG_PAGE_NOT_ACQUIRED\n"));
			if(f_CatalogueEventHandler != NULL)
			{
				f_CatalogueEventHandler(EV_APPCATALOG_PAGE_NOT_ACQUIRED, NULL);
			}
			break;
		default:
			break;
	}
	return OK;
}



STATUS APPSTORE_CLIENT_HandleDownloadEvent(ULONG event_id, void *payload)
{

	switch(event_id)
	{
		case EV_APPDOWNLOAD_FAILED:
			APPSTORE_DBG(("APPSTORE_CLIENT_HandleDownloadEvent-->EV_APPDOWNLOAD_FAILED"));
			
		case EV_APPDOWNLOAD_SUCCESS:
			APPSTORE_DBG(("APPSTORE_CLIENT_HandleDownloadEvent-->EV_APPDOWNLOAD_SUCCESS"));
			if(f_DownloadEventHandler)
			{
				f_DownloadEventHandler(event_id, NULL);
			}
			break;
		default:
			break;
	}
	return OK;
}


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

	if(f_CatalogueEventHandler != NULL)
	{
		f_CatalogueEventHandler(event, payload);
	}

	EPGE_EXIT_DBG(("AppCatalog_PageEventHandler"));

	return OK;
}

static BOOLEAN APPSTORE_CLIENT_AppCatalog_checkPAITVersion(void)
{
	return FALSE;
}

static AppCatalog* getCatlogueFromHandle(ULONG handle)
{
	return (AppCatalog *) handle;
}


static STATUS APPSTORE_CLIENT_AppCatalog_CreateFromSource(CatalogPageData* pl)
{
	ULONG fileLength;
	UBYTE *paitData = NULL;
	AppInfoList* list;
	DataSource* source = NULL;
	ULONG length;
	AppCatalog *catalog = NULL;
	int fileID = 0;
	ULONG numInvalidApps = 0;
	STATUS status = ERROR;
	
	catalog = getCatlogueFromHandle(pl->reqHandle);
	source = catalog->sources[catalog->index.sourceIndex];
	if(source->type != DATASOURCE_LOCAL)
	{
		if(APIFFS_Open((UBYTE *)LOCAL_PAIT_NAME, O_RDONLY, 0, FALSE, &fileID, 0) == FFS_ERR_OK)
		{
			if(APIFFS_GetFileSize(fileID, &fileLength) == FFS_ERR_OK);
			{
				paitData = malloc(fileLength + 1);
				if(paitData)
				{
					if(APIFFS_Read(fileID, 0, paitData,  &fileLength) == FFS_ERR_OK)
					{
					   	paitData[fileLength] = '\0';
						ProcessXMLData(&list, paitData);
						AppInfoList_GetNumElements(list,&length);
						status = OK;
					}
					free(paitData);
				}
			}
		}
	}
	else 
	{
		status  = OK;
	}

	if(status == OK)
	{
		if(source->type == DATASOURCE_DSMCC)
		{
			DSMCCDataSource *src = (DSMCCDataSource *) source;
			src->cache = list;
			src->state = DSMCC_DS_STATE_IDLE;
			src->numRecords = length;
			EPGE_DBG(("APPSTORE_CLIENT_AppCatalog_CreateFromSource: Reading DSMCC data\n"));
			DSMCCDataSource_Read(src,0,src->numRecords);
		}
		else if(source->type == DATASOURCE_HTTP)
		{
			HTTPDataSource *src = (HTTPDataSource *) source;
			src->cache = list;
			src->state = HTTP_DS_STATE_IDLE;
			src->numRecords = length;
			EPGE_DBG(("APPSTORE_CLIENT_AppCatalog_CreateFromSource: Reading %d records from HTTP source \n", src->numRecords));
			HTTPDataSource_Read(src,0,src->numRecords);
		}
		else if(source->type == DATASOURCE_LOCAL)
		{
			status = LocalDataSource_Open();
			if(status == LOCAL_DATASOURCE_OK)
			{

	    		LocalDataSource_Read(catalog,catalog->index.offset,catalog->pageSize, &numInvalidApps);
	    		EPGE_DBG(("number of Invalid Apps [%d]", numInvalidApps));
	    		catalog->index.offset += numInvalidApps;
	    		catalog->state = CATALOG_STATE_WORKING;
	    		LocalDataSource_Close();
	    	}
		}
	}
	return status;
}



STATUS APPMGR_CLIENT_AppDB_InstalledApplications(AppInfoList  **list)
{
	STATUS status = ERROR;
	status = LocalDataSource_Open();
	if(status == LOCAL_DATASOURCE_OK)
	{
		status = LocalDataSource_GetDownloadedApplications(list);
		LocalDataSource_Close();
	}
	return status;
}



STATUS APPMGR_CLIENT_AppDB_GetFilteredList(NGBApplicationFilter *filter, AppInfoList  **list)
{
	STATUS status = ERROR;
	status = LocalDataSource_Open();
	if(status == LOCAL_DATASOURCE_OK)
	{
		status = LocalDataSource_getFilteredApps(filter, list);
		LocalDataSource_Close();
	}
	return status;
}
#endif
#endif
