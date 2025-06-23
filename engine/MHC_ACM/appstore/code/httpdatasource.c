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

#include "apitype.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "unzip.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json_int.h"
#include "systemutil_json.h"
#include "apiofs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "applog.h"
#include "manifest.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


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
	ULONG requestID;
	struct _dataSourceNode* next;
}DataSourceNode;

typedef DataSourceNode HttpDataSourceList;

#define MAX_JSON_FILENAME_SIZE 128U
#ifdef TRUE_NORTH_MANIFEST_VERSION
static const char* jsonFileExtention = ".json";
#endif /* TRUE_NORTH_MANIFEST_VERSION */

extern BOOLEAN PAIT_checkVersion(UBYTE* paitData);
extern void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength);
extern STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);
BOOLEAN createDirecoryRecursively(UBYTE *fullpath);

static HttpDataSourceList* HttpDataSourceOpenQueue = NULL;  /* Should be protected by a mutex if accessed from multiple contexts */

static HTTPDataSource* f_openDataSource = NULL;

#if 0  /* moved to parsepait.c */
static void storePAITXml(UBYTE* httpFileData, ULONG fileLength);
#endif

static STATUS RequestHttpFile(UBYTE* httpURL);
static UBYTE OpenNextDSFromQueue(void);
static void SendCatalogEvent(HTTPDataSource* ds, ApplicationInfo** appInfos, ULONG elements);
static void handleXMLFile(SalFileAcquireReplyData* httpRespData);

/* These functions are based on TRUE_NORTH_MANIFEST_VERSION which uses a CRX
   file, which contains the manifest.json and an icon file to represent an
   Application. By using a CRX url an application can be installed.

   Functions under TRUE_NORTH_MANIFEST_VERSION needs to be modified to align
   with latest CMAF Manifest version 2.0 to support CRX based application
   management.
 */

#ifdef TRUE_NORTH_MANIFEST_VERSION
static void handleArchiveFile(SalFileAcquireReplyData* httpRespData);
static STATUS findJsonFile(unzFile bundleFile, int *fileSize, char *fileName, uLong fileNameSize);
static STATUS storeFileInTempLocation(SalFileAcquireReplyData* httpRespData,char* fullFileName);
static STATUS computeStringHash(const uint8_t * data, uint32_t data_len, ULONG * hash);
static STATUS createWebAppFromJson(char *crxFileName, const char *json, ApplicationInfo ** pApplication);
static STATUS readIntents(const SYSTEMUTIL_JSON_Item rootJsonItem,  ApplicationInfo* currentAppInfo);
static const char * application_GetAppIconUrl(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppURL(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppName(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppVersion(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppBaseURL(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppLaunchURL(const SYSTEMUTIL_JSON_Item rootJsonItem);
static const char * application_GetAppDescription(const SYSTEMUTIL_JSON_Item rootJsonItem);
static MimeType** readSubItemMimeArray(const SYSTEMUTIL_JSON_Item item, const char* fieldName, ULONG *numIntentTypes);
static const char * readSubItemString(const SYSTEMUTIL_JSON_Item item, const char* fieldName);
static STATUS readBundleFileToBuffer(char* zipFileName, char** bundleBuffer);
#endif /* TRUE_NORTH_MANIFEST_VERSION */

#ifdef FEATURE_CMAF
static void * systemutil_mem_alloc_api (uint32_t size);
static SYSTEM_STATUS systemutil_mem_free_api (void *ptr);
#endif /* FEATURE_CMAF */

#ifdef TRUE_NORTH_MANIFEST_VERSION
MimeType* createMimeType(const char* textMime);
#endif /* TRUE_NORTH_MANIFEST_VERSION */

BOOLEAN DownloadManager_isCRXArchive(UBYTE* fileName);

#define JSON_NAME_NAME "name"
#define JSON_VERSION_NAME "version"
#define JSON_ICON_NAME "icons"
#define JSON_ICON_SIZE_NAME "128"
#define JSON_ICON_SIZE_NAME_V2 "icon_url"
#define JSON_APP_NAME "app"
#define JSON_LAUNCH_NAME "launch"
#define JSON_WEBURL_NAME "web_url"
#define JSON_INTENTS_NAME "intents"
#define JSON_INTENT_TYPE_NAME "type"
#define JSON_INTENT_DISPOSITION_NAME "disposition"
#define JSON_INTENT_HREF_NAME "href"
#define JSON_INTENT_TITLE_NAME "title"
#define JSON_APP_BASEURL 		"baseurl"
#define JSON_APP_LAUNCH_URL		"launchurl"
#define JSON_APP_DESCRIPTION	"description"

/* handles the response from service access layer for service requests made wrt PAIT acquisition */
STATUS HTTPDataSource_HandleSALReply(SalReplyData* respData)
{
	SalFileAcquireReplyData* httpRespData = NULL;
	HTTPDataSource* source = NULL;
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
							EPGE_DBG(("HTTPDataSource_HandleSALReply -HTTP_DS_STATE_ACQUIRING_FILE: status = %d, filename = %s", httpRespData->status,httpRespData->fileName));
							if(httpRespData->status == FALSE)
							{
								source->state = HTTP_DS_STATE_IDLE;
								SendCatalogEvent(source,NULL,0);
								OpenNextDSFromQueue();
							}
							else
							{
								/*check file extention, '.crx' || '.xml' are valid extentions. '.crx' is the TN application archive
								 * from which appinfo can be detremined. '.xml' is the pait/xait file for evolution/china projects.*/
								if(DownloadManager_isCRXArchive(httpRespData->fileName))
								{
								/* CRX based app installation needs to be aligned
								   with CMAF Manifest version 2
								 */
#ifdef TRUE_NORTH_MANIFEST_VERSION
									handleArchiveFile(httpRespData);
#else
									source->state = HTTP_DS_STATE_IDLE;
									SendCatalogEvent(source,NULL,0);
#endif /* TRUE_NORTH_MANIFEST_VERSION */
								}
								else
								{
									handleXMLFile(httpRespData);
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
STATUS HTTPDataSource_Open(HTTPDataSource* ds, ULONG numRecordsToReturn, ULONG requestID)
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
		node->requestID = requestID;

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

	if(ds->catalog->appCatalogFilterParam.filterSet)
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



/* make a request ton the sal for the http files for a specific application*/
static STATUS RequestHttpFile(UBYTE* httpURL)
{
	SalFileAcquireRequestData data = {0};
	STATUS ret_status = ERROR;

	EPGE_ENTRY_DBG(("RequestHttpFile"));
	data.type = REQUEST_ACQUIRE_HTTP_FILE;
	data.client = CLIENT_HTTP_DATASOURCE;
	data.fileName= APIMalloc(strlen((const char *)httpURL)+1);/*This will be freed in serviceaccesslayer.c : SAL_ServiceRequestHandler*/
	if(data.fileName != NULL)
	{
		strcpy((char *)data.fileName,(const char *)httpURL);
		SAL_RequestService((SalRequestData*)&data);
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

static void SendCatalogEvent(HTTPDataSource* ds, ApplicationInfo** appInfos, ULONG elements)
{
	CatalogPageData pageData = {0};
	EPGE_ENTRY_DBG(("SendCatalogEvent"));

	pageData.catalog = ds->catalog;
	pageData.appInfo = appInfos;
	pageData.length = elements;
#ifdef FEATURE_NGBH_SUPPORT
	pageData.reqHandle = pageData.catalog->client_handle;
#else
	pageData.reqHandle = HttpDataSourceOpenQueue->requestID;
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

static void handleXMLFile(SalFileAcquireReplyData* httpRespData)
{
	AppInfoList* list = NULL;
	HTTPDataSource* source = NULL;
	ULONG length = 0;
	source = HttpDataSourceOpenQueue->source;
	if(PAIT_checkVersion(httpRespData->fileData))
	{
		EPGE_DBG(("Not saving carouseled pait, version same as stored pait version."));
	}
	else
	{
#ifdef FEATURE_NGBH_SUPPORT
		XAIT_storeXAITXml(httpRespData->fileData,httpRespData->fileLength);
#else
		PAIT_storePAITXml(httpRespData->fileData,httpRespData->fileLength);
#endif
	}
	ProcessXMLData(&list, httpRespData->fileData);
#ifndef FEATURE_NGBH_SUPPORT
	{
		/*Post START_CATALOG notification now*/
		CatalogPageData pageData;
		pageData.catalog = source->catalog;
		pageData.appInfo = NULL;
		pageData.length = 0;
		AppCatalog_SendEvent(EV_APPCATALOG_PAGE_START,pageData);
	}
#endif
	source->cache = list;
	AppInfoList_GetNumElements(list,&length);
	source->numRecords = length;
	source->state = HTTP_DS_STATE_IDLE;
#ifndef FEATURE_NGBH_SUPPORT

	if(HttpDataSourceOpenQueue->numRecordsToReturn != 0)
	{
		/* Read will send events to catalog */
		HTTPDataSource_Read(source,0,HttpDataSourceOpenQueue->numRecordsToReturn);
	}
#else
	HTTPDataSource_Read(source,0,length);
#endif
}

#ifdef FEATURE_CMAF

STATUS HTTPDataSource_handleManifestFile(UBYTE *fileData, ApplicationInfo* appInfo)
{
	STATUS status = ERROR;
	SYSTEMUTIL_CTX_Context ctx;
	SYSTEMUTIL_JSON_Item  rootJsonItem;

	do
	{
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&ctx,systemutil_mem_alloc_api,systemutil_mem_free_api,NULL,NULL)))
		{
			EPGE_ERROR_DBG(("failed to create the context."));
			 break;
		}
		if(!(rootJsonItem = SYSTEMUTIL_JSON_Parse((char *)fileData, ctx)))
		{
			EPGE_ERROR_DBG(("Parsing error from JSON"));
			break;
		}
#if 0
		if (SYSTEMUTIL_JSON_Item_GetType(rootJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
		{
			EPGE_ERROR_DBG(("Failed to parse file"));
			break;
		}
		if(!(launch_url = (char *)application_GetAppURL(rootJsonItem)))
		{
			EPGE_ERROR_DBG(("Couldnt find launchURL in manifest"));
			break;
		}
		APPHTTPDATASRC_FREE(appInfo->signallingData.transportData.URI);
		EPGE_DBG(("HTTPDataSource_handleManifestFile: Previous URI = %s \n", appInfo->signallingData.transportData.URI));
		CloneString((char **)&(appInfo->signallingData.transportData.URI),launch_url);
		EPGE_DBG(("HTTPDataSource_handleManifestFile: Changing URL to %s \n", appInfo->signallingData.transportData.URI));
		CloneString((char **)&(appInfo->signallingData.transportData.manifest_launchURL),launch_url);
		status = readIntents(rootJsonItem,appInfo);
#else
		if ((status = Manifest_2_0_Parse(rootJsonItem, &(appInfo->manifest))) != OK)
		{
			EPGE_ERROR_DBG(("Manifest parsing failed"));
			break;
		}
#endif
		if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Item_Delete(rootJsonItem)))
		{
			EPGE_ERROR_DBG(("Failed to free JSON object"));
			status = ERROR;
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextDestroy(ctx)))
		{
			EPGE_ERROR_DBG(("failed to destroy the context."));
			status = ERROR;
		}
	}while(0);
	return status;
}

#endif /* FEATURE_CMAF */
#ifdef TRUE_NORTH_MANIFEST_VERSION
static void handleArchiveFile(SalFileAcquireReplyData* httpRespData)
{
	AppInfoList* list = NULL;
	HTTPDataSource* source = NULL;
	ULONG length = 0U;
	char fullFileName[MAX_FILENAME] = {0};
	char zipFileName[MAX_FILENAME] = {'/','m','n','t','/','f','l','a','s','h','/','\0',};
	char* bundle = NULL;
	ApplicationInfo* newApplication = NULL;
	CatalogPageData pageData;

	EPGE_DBG(("handleArchiveFile"));
	source = HttpDataSourceOpenQueue->source;
	source->cache = NULL;
	source->state = HTTP_DS_STATE_IDLE;
	source->numRecords = 0;

	memset(&pageData,0,sizeof(CatalogPageData));
	pageData.catalog = source->catalog;
	/*Posting START_CATALOG notification*/
	AppCatalog_SendEvent(EV_APPCATALOG_PAGE_START,pageData);

	if(OK != storeFileInTempLocation(httpRespData,fullFileName))
	{
		EPGE_ERROR_DBG(("handleArchiveFile unable to save archive file '%s'",fullFileName));
		/*send page not acquired notification here.*/
		HTTPDataSource_Read(source,0,0);
	}
	else
	{
		/*assuming 'fullFileName' to be less than array length.*/
		strcat(zipFileName,fullFileName);
		EPGE_DBG(("actual file name [%s], attempting to read from [%s]",fullFileName,zipFileName));
		if(OK != readBundleFileToBuffer(zipFileName,&bundle))
		{
			EPGE_ERROR_DBG(("unable to read archive file [%s]",zipFileName));
			/*send page not acquired notification here.*/
			HTTPDataSource_Read(source,0,0);
		}
		else
		{
			if(OK != createWebAppFromJson(fullFileName,bundle, &newApplication))
			{
				EPGE_ERROR_DBG(("Failed to create application"));
				/*send page not acquired notification here.*/
				HTTPDataSource_Read(source,0,0);
			}
			else if(OK != AppInfoList_Create(&list))
			{
				EPGE_ERROR_DBG(("Failed to create application list."));
				AppInfo_Destroy(newApplication);
				/*send page not acquired notification here.*/
				HTTPDataSource_Read(source,0,0);
			}
			else if(OK != AppInfoList_AddElement(list,newApplication))
			{
				EPGE_ERROR_DBG(("Failed to add application info to list."));
				AppInfo_Destroy(newApplication);
				/*send page not acquired notification here.*/
				HTTPDataSource_Read(source,0,0);
			}
			else
			{
				/*send page acquired notification.*/
				EPGE_DBG(("newApplication id %d",newApplication->appID));

				source->cache = list;
				AppInfoList_GetNumElements(list,&length);
				source->numRecords = length;
				/* Read will send events to catalog */
				HTTPDataSource_Read(source,0,HttpDataSourceOpenQueue->numRecordsToReturn);
			}
			APIFree(bundle);
		}
	}
}

static STATUS readBundleFileToBuffer(char* zipFileName, char** bundleBuffer)
{
  	unzFile bundleFile = NULL;
	char jsonFileName[MAX_JSON_FILENAME_SIZE];
	ULONG jsonFileNameSize = MAX_JSON_FILENAME_SIZE;
	ULONG fileSize = 0U;
	char* bundle = NULL;
	int nbReadBytes = 0;
	STATUS status = ERROR;

	memset(jsonFileName,0,MAX_JSON_FILENAME_SIZE);

	if (NULL == (bundleFile = unzOpen((const char*)zipFileName)))
	{
		EPGE_ERROR_DBG(("failed to open file %s", zipFileName));
	}
	else if (OK != findJsonFile(bundleFile, (int*)&fileSize, jsonFileName, jsonFileNameSize))
	{
		EPGE_ERROR_DBG(("Failed to Find Json file (%s)", zipFileName));
	}
	else
	{
		EPGE_DBG(("File Size = %d", fileSize));
		bundle = (char*)APIMalloc(fileSize+1U);
		EPGE_DBG(("manifestBuffer = %p", bundle));
		if (bundle == NULL)
		{
			EPGE_ERROR_DBG(("Failed to allocate memory for manifest"));
		}
		else
		{
			(void)memset(bundle, 0, (size_t)(fileSize+1U));
			if (unzOpenCurrentFile(bundleFile) != UNZ_OK)
			{
				EPGE_ERROR_DBG(("Failed to open file json in zip file"));
			}
			else
			{
				nbReadBytes = unzReadCurrentFile (bundleFile, bundle, (unsigned)(fileSize + 1U));
				(void)unzCloseCurrentFile(bundleFile);

				if (nbReadBytes < 0)
				{
					EPGE_ERROR_DBG(("Failed to read file (%d)", nbReadBytes));
				}
				else if (nbReadBytes != (int)fileSize)
				{
					EPGE_ERROR_DBG(("Failed to read file completely (%d)", nbReadBytes));
				}
				else
				{
					EPGE_DBG(("file completely read"));
					bundle[fileSize]='\0';
					EPGE_DBG(("nbReadBytes = %d, fileSize = %d",nbReadBytes,fileSize));
					*bundleBuffer = bundle;
					status = OK;
				}
				unzClose(bundleFile);
			}

			if(status != OK)
			{
				APIFree(bundle);
				*bundleBuffer = NULL;
			}
		}
	}
	return status;
}

static STATUS findJsonFile(unzFile bundleFile, int *fileSize, char *fileName, uLong fileNameSize)
{
	/*valid parameters are passed, hence 'bundleFile', 'fileSize', 'fileName' and 'fileNameSize' need not be re-validated.*/
	int maxIterations = 5000;/*To avoid running into an endless loop!*/
	STATUS status = ERROR;
	unz_file_info fileInfo;
	int unz_status = UNZ_ERRNO;
	char* extention;
	bool jsonFound = false;

	EPGE_DBG(("findJsonFile"));

	*fileSize = 0;
	if (unzGoToFirstFile(bundleFile) != UNZ_OK)
	{
		EPGE_ERROR_DBG(("Failed to go to first file"));
	}
	else
	{
		memset(&fileInfo,0,sizeof(unz_file_info));
		do
		{
			if (unzGetCurrentFileInfo(bundleFile, &fileInfo, fileName, fileNameSize, NULL, 0U, NULL, 0U) != UNZ_OK)
			{
				EPGE_ERROR_DBG(("Failed to get info of current file."));
			}
			else
			{
				extention = strrchr(fileName, '.');
				if (extention == NULL)
				{
					EPGE_DBG(("No extension for file %s", fileName));
				}
				else if (strncasecmp(extention, jsonFileExtention, 5U) == 0)
				{
					*fileSize = (int)fileInfo.uncompressed_size;
					jsonFound = true;
					unz_status = UNZ_OK;
					status = OK;
					EPGE_DBG(("JSON File %s size is %d", fileName, fileInfo.uncompressed_size));
				}
				else
				{
					/* Go to next file */
					EPGE_DBG(("File %s is not json", fileName));
				}
			}

			if (!jsonFound)
			{
				unz_status = unzGoToNextFile(bundleFile);

				if (unz_status == UNZ_END_OF_LIST_OF_FILE)
				{
					EPGE_ERROR_DBG(("End of zip file"));
				}
			}
		}
		while ((unz_status == UNZ_OK) && (!jsonFound) && (maxIterations-- > 1));
	}

	if (jsonFound)
	{
		EPGE_DBG(("File found is %s", fileName));
	}

	return status;
}

static STATUS createWebAppFromJson(char *crxFileName, const char *json, ApplicationInfo ** pApplication)
{
	/*valid parameters are passed, hence 'crxFileName', 'json', 'pApplication' need not be re-validated.*/
	STATUS status = ERROR;
	SYSTEMUTIL_JSON_Item  rootJsonItem;
	ApplicationInfo * newApplication = NULL;
	ULONG hashValue = 0U;
	char* appName    = NULL;
	char* appWebUrl  = NULL;
	char* appIconUrl = NULL;
	char* appVersion = NULL;
	SYSTEMUTIL_CTX_Context ctx;

	char *description = NULL;
	char *baseurl = NULL;
	char *launchurl = NULL;
	EPGE_DBG(("createWebAppFromJson: Starting parsing with JSON"));

	if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&ctx,systemutil_mem_alloc_api,systemutil_mem_free_api,NULL,NULL)))
	{
		EPGE_ERROR_DBG(("failed to create the context."));
	}
	else
	{
		rootJsonItem = SYSTEMUTIL_JSON_Parse(json, ctx);
		if (rootJsonItem == NULL)
		{
			EPGE_ERROR_DBG(("Parsing error from JSON"));
		}
		else
		{
			if (SYSTEMUTIL_JSON_Item_GetType(rootJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
			{
				EPGE_ERROR_DBG(("Failed to parse file"));
			}
			else
			{
				appName = (char*)application_GetAppName(rootJsonItem);
				appWebUrl = (char*)application_GetAppURL(rootJsonItem);
				appIconUrl = (char*)application_GetAppIconUrl(rootJsonItem);
				appVersion = (char*)application_GetAppVersion(rootJsonItem);

				EPGE_DBG(("appName[%s], appWebUrl[%s], appIconUrl[%s], appVersion[%s]",appName,appWebUrl,appIconUrl,appVersion));

				if (appName == NULL)
				{
					EPGE_ERROR_DBG(("Application name cannot be found. Application cannot be installed"));
				}
				else if (appVersion == NULL)
				{
					EPGE_ERROR_DBG(("Application version cannot be found. Application cannot be installed"));
				}
				else if (appWebUrl == NULL)
				{
					EPGE_ERROR_DBG(("Application URL cannot be found. Application cannot be installed"));
				}
				else if (appIconUrl == NULL)
				{
					EPGE_ERROR_DBG(("Application icon URL be found. Application cannot be installed"));
				}
				else if (OK != computeStringHash((const uint8_t*) appWebUrl,(uint32_t)strlen(appWebUrl),&hashValue))
				{
					EPGE_ERROR_DBG(("failed to compute hash of URL %s", appWebUrl));
				}
				else if (hashValue == 0U)
				{
					EPGE_ERROR_DBG(("hash value null, creation fails"));
				}
				else if(NULL == (newApplication = (ApplicationInfo *)APIMalloc(sizeof(ApplicationInfo))))
				{
					EPGE_ERROR_DBG(("Failed to allocate memory to new application info."));
				}
				else
				{
					memset(newApplication,0,sizeof(ApplicationInfo));
					if(NULL == (newApplication->signallingData.transportData.appFileList.fileUrl = APIMalloc(sizeof(UBYTE*))))
					{
						EPGE_ERROR_DBG(("Failed to allocate memory to fileUrl ptr."));
					}
					else if(OK != readIntents(rootJsonItem, newApplication))
					{
						EPGE_ERROR_DBG(("Failed to read intents."));
					}
					else
					{
						EPGE_DBG(("setting values to ApplicationInfo."));
						newApplication->type = APPTYPE_HTML;
						newApplication->signallingData.transportData.protocol =  PROTOCOL_HTTP;
						newApplication->appID = hashValue;
						newApplication->providerID = (ULONG)0xFFFF;
						EPGE_DBG(("appVersion[%s]",appVersion));

						CloneString((char **)&newApplication->version,appVersion);
						EPGE_DBG(("cloned appVersion [%s]",newApplication->version));

						EPGE_DBG(("appName[%s]",appName));
						CloneString((char **)&newApplication->editorialData.names[0].name,appName);
						EPGE_DBG(("cloned appName [%s]",newApplication->editorialData.names[0].name));

						EPGE_DBG(("langCode[%s]","eng"));
						CloneString((char **)&newApplication->editorialData.names[0].langCode,"eng");
						EPGE_DBG(("cloned langCode [%s]",newApplication->editorialData.names[0].langCode));
						newApplication->editorialData.numNameInfos = 1;

						EPGE_DBG(("appIconUrl[%s]",appIconUrl));
						CloneString((char **)&newApplication->editorialData.IconInfos[0].location,appIconUrl);
						EPGE_DBG(("cloned appIconUrl [%s]",newApplication->editorialData.IconInfos[0].location));

						newApplication->editorialData.numIconInfos = 1;

						EPGE_DBG(("appWebUrl[%s]",appWebUrl));
						CloneString((char **)&newApplication->signallingData.transportData.startObject,appWebUrl);
						EPGE_DBG(("cloned appweburl [%s]",newApplication->signallingData.transportData.startObject));

						CloneString((char **)&newApplication->signallingData.transportData.appFileList.fileUrl[0],crxFileName);
						newApplication->signallingData.transportData.appFileList.numFiles = 1;
						newApplication->storageData.isRequired = 1;
						/*appmgr default runtime values for this application.*/
						newApplication->appState = ApplicationStateStopped;
						newApplication->visibility = ApplicationVisibilityHidden;
						newApplication->focus = FALSE;

						description = (char *)application_GetAppDescription(rootJsonItem);
						baseurl= (char *)application_GetAppBaseURL(rootJsonItem);
						launchurl= (char *)application_GetAppLaunchURL(rootJsonItem);
						CloneString((char **)&newApplication->signallingData.transportData.manifest_baseURL, baseurl);
						CloneString((char **)&newApplication->signallingData.transportData.manifest_launchURL, launchurl);
						if(description)
						{	newApplication->editorialData.numDescInfos = 1;
							CloneString((char **)&newApplication->editorialData.descriptions[0].langCode, "eng");
							CloneString((char **)&newApplication->editorialData.descriptions[0].desc, description);
						}
						if(newApplication->editorialData.names[0].name != NULL
							&& newApplication->editorialData.IconInfos[0].location != NULL
							&& newApplication->signallingData.transportData.startObject != NULL
							&& newApplication->signallingData.transportData.appFileList.fileUrl[0] != NULL
							&& newApplication->version != NULL
						)
						{
							*pApplication = newApplication;
							status = OK;
						}
					}
				}
			}

			if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Item_Delete(rootJsonItem)))
			{
				EPGE_ERROR_DBG(("Failed to free JSON object"));
				status = ERROR;
			}
		}
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextDestroy(ctx)))
		{
			EPGE_ERROR_DBG(("failed to destroy the context."));
			status = ERROR;
		}

		if(status != OK)
		{
			EPGE_ERROR_DBG(("Error in preparing ApplicationInfo."));
			AppInfo_Destroy(newApplication);/*NULL is a valid parameter.*/
			*pApplication = NULL;
		}
	}
	return status;
}
#endif /* TRUE_NORTH_MANIFEST_VERSION */
#ifdef FEATURE_CMAF
static void * systemutil_mem_alloc_api (uint32_t size)
{
	return APIMalloc(size);
}
static SYSTEM_STATUS systemutil_mem_free_api (void *ptr)
{
	if(ptr)
	{
		APIFree(ptr);
	}
	return SYSTEM_STATUS_OK;
}
#endif /* FEATURE_CMAF */
#ifdef TRUE_NORTH_MANIFEST_VERSION
static STATUS storeFileInTempLocation(SalFileAcquireReplyData* httpRespData,char* fullFileName)
{
	/*valid parameters are passed, hence 'httpRespData' and 'fullFileName' need not be re-validated.*/
	ULONG fileHandle = 0;
	FFS_ERROR IOerror = FFS_ERR_OK;
	STATUS status = ERROR;
	char *fileName = NULL;

	fileName = strrchr((char*)httpRespData->fileName,'/');
	if(NULL == fileName)
	{
		EPGE_ERROR_DBG(("storeFileInTempLocation: fileName not found in '%s'",httpRespData->fileName));
	}
	else
	{
		fileName = fileName + 1U;
		strncpy((char *)fullFileName, APPSTORE_TEMP_FLASH_DIRECTORY, MAX_FILENAME-strlen((const char *)fullFileName));
		strncat((char *)fullFileName,(const char *)fileName,MAX_FILENAME-strlen((const char *)fullFileName));
		if(TRUE == createDirecoryRecursively((UBYTE*)fullFileName))
		{
			IOerror = APIFFS_Delete((const UBYTE*)fullFileName);
			if((IOerror == FFS_ERR_OK) || (IOerror == FFS_ERR_FILE_NOT_FOUND))
			{
				EPGE_DBG(("Trying to save archive at location - %s",fullFileName));
				if(FFS_ERR_OK !=
				(IOerror = APIFFS_Open((const UBYTE *)fullFileName,O_WRONLY,httpRespData->fileLength,TRUE,&fileHandle,0)))
				{
					EPGE_DBG(("Failed to create archive!!!! error code[%d]",IOerror));
				}
				else if(FFS_ERR_OK !=
				(IOerror = APIFFS_Write(fileHandle,0,httpRespData->fileData,httpRespData->fileLength,0)))
				{
					EPGE_DBG(("Failed to write achive file data!!! error code[%d]", IOerror));
					APIFFS_Close(fileHandle);
				}
				else if(FFS_ERR_OK != (IOerror = APIFFS_Close(fileHandle)))
				{
					EPGE_DBG(("Failed to closing archive file!!! error code[%d]", IOerror));
				}
				else
				{
					status = OK;
				}
			}
			else
			{
			    EPGE_DBG(("Unable to delete existing archive file, %s",fullFileName));
			}
		}
		else
		{
		    EPGE_DBG(("createDirecoryRecursively failed !!! returned status [%d] for fullFileName [%s]", IOerror,fullFileName));
		}
	}

	return status;
}

static STATUS computeStringHash(const uint8_t * data, uint32_t data_len, ULONG * hash)
{
	/*'data', 'data_len' & 'hash' are validated before passing to this function, hence no need for re-validation.*/
	register ULONG hash_value = 0;
	uint32_t i = 0;

	EPGE_DBG(("computeStringHash, computing hash value for string [%s]",data));

	for(i = 0; i < data_len; i++)
	{
		hash_value = hash_value * 31 + data[i];
	}

	*hash = hash_value;
	EPGE_DBG(("computeStringHash, hash value [0x%x]",hash_value));
	return OK;
}

static STATUS readIntents(const SYSTEMUTIL_JSON_Item rootJsonItem,  ApplicationInfo* currentAppInfo)
{
	/*'rootJsonItem' & 'currentAppInfo' are validated before passing to this function, hence no need for re-validation.*/
	STATUS status = OK;
	SYSTEMUTIL_JSON_Item intentArrayJsonItem = NULL;
	SYSTEMUTIL_JSON_Item intentVerbItem = NULL;
	SYSTEMUTIL_JSON_Item intentJsonItem = NULL;
	char* currentVerb = NULL;
	uint32_t itemIndex = 0U;
	uint32_t subItemIndex = 0U;
	uint32_t nbVerbs = 0U;
	uint32_t nbIntents = 0U;
	WebIntents *curwebintents = NULL, *tempCurwebintents = NULL;
	WebIntentInfo *curwebintentinfo = NULL, *tempCurwebinentinfo = NULL;

	intentArrayJsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_INTENTS_NAME);

	if(intentArrayJsonItem == NULL)
	{
		EPGE_DBG(("No intent for this application."));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(intentArrayJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
	{
		EPGE_ERROR_DBG(("Wrong type of intent field (%d)", SYSTEMUTIL_JSON_Item_GetType(intentArrayJsonItem)));
	}
	else
	{
		nbVerbs = SYSTEMUTIL_JSON_Array_GetSize(intentArrayJsonItem);

		if(nbVerbs > 0U)
		{
			for (itemIndex = 0U; status == OK && itemIndex < nbVerbs ; itemIndex++)
			{
        			intentVerbItem = SYSTEMUTIL_JSON_Array_GetItem(intentArrayJsonItem, itemIndex);
				if(SYSTEMUTIL_JSON_Item_GetType(intentVerbItem) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
				{
					EPGE_ERROR_DBG(("Wrong type of item in intent"));
					status = ERROR;
				}
				/*currentVerb = (char*)SYSTEMUTIL_JSON_Object_GetName(intentVerbItem); API not available*/
				else if(NULL == (currentVerb = intentVerbItem->string))
				{
					EPGE_ERROR_DBG(("intent action is NULL."));
					status = ERROR;
				}
				else if((nbIntents = SYSTEMUTIL_JSON_Array_GetSize(intentVerbItem)) <= 0)
				{
					EPGE_ERROR_DBG(("No intent info in Intent. [%d]",nbIntents));
					status = ERROR;
				}
				else if(NULL == (tempCurwebintents = (WebIntents*)APIMalloc(sizeof(WebIntents))))
				{
					EPGE_ERROR_DBG(("memory allocation failed for WebIntents."));
					status = ERROR;
				}
				else
				{
					memset(tempCurwebintents, 0 , sizeof(WebIntents));
					if(curwebintents == NULL)
					{
						curwebintents = tempCurwebintents;
						EPGE_DBG(("Allocating WebIntents head node [%p]",curwebintents));
						currentAppInfo->webintents = curwebintents;
						currentAppInfo->numIntents = nbVerbs;
					}
					else
					{
						curwebintents->next = tempCurwebintents;
						EPGE_DBG(("Allocating WebIntents next nodes [%p]",curwebintents->next));
						curwebintents       = curwebintents->next;
					}
					CloneString((char **)&curwebintents->intentAction, currentVerb);
					curwebintentinfo = NULL;

					for (subItemIndex = 0; status == OK && subItemIndex < nbIntents; subItemIndex++)
					{
						if(NULL == (tempCurwebinentinfo = (WebIntentInfo*)APIMalloc(sizeof(WebIntentInfo))))
						{
							EPGE_ERROR_DBG(("memory allocation failed for WebIntentInfo."));
							status = ERROR;
						}
						else
						{
							memset(tempCurwebinentinfo,0 ,sizeof(WebIntentInfo));
							if(curwebintentinfo == NULL)
							{
								curwebintentinfo = tempCurwebinentinfo;
								EPGE_DBG(("Allocating WebIntentInfo head node [%p]",curwebintentinfo));
								curwebintents->intentInfo = curwebintentinfo;
								curwebintents->numIntentInfo = nbIntents;
							}
							else
							{
								curwebintentinfo->next = tempCurwebinentinfo;
								EPGE_DBG(("Allocating WebIntentInfo next node [%p]",curwebintentinfo->next));
								curwebintentinfo = curwebintentinfo->next;
							}
							intentJsonItem = SYSTEMUTIL_JSON_Array_GetItem(intentVerbItem, subItemIndex);
							/*intent->title*/
							CloneString((char **)&curwebintentinfo->intentTitle,
							(char *)readSubItemString(intentJsonItem, JSON_INTENT_TITLE_NAME));
							/*intent->href*/
							CloneString((char **)&curwebintentinfo->intentHref,
							(char *)readSubItemString(intentJsonItem, JSON_INTENT_HREF_NAME));
							/*intent->disposition*/
							CloneString((char **)&curwebintentinfo->intentDisposition,
							(char *)readSubItemString(intentJsonItem, JSON_INTENT_DISPOSITION_NAME));
							/*readSubItemMimeArray(intentJsonItem, JSON_INTENT_TYPE_NAME)*/
 							curwebintentinfo->intentType = readSubItemMimeArray(intentJsonItem, JSON_INTENT_TYPE_NAME,&curwebintentinfo->numIntentTypes);
							if(curwebintentinfo->intentTitle != NULL
								&& curwebintentinfo->intentHref != NULL
								&& curwebintentinfo->numIntentTypes > 0
								&& curwebintents->intentAction != NULL
								&& curwebintentinfo->intentDisposition != NULL)
							{
								EPGE_DBG(("Found intent info. intentAction = [%s], href = [%s], title = [%s], disposition = [%s], num of intents = [%d]",
								curwebintents->intentAction,
								curwebintentinfo->intentHref,
								curwebintentinfo->intentTitle,
								curwebintentinfo->intentDisposition,
								curwebintentinfo->numIntentTypes));
							}
							else
							{
								status = ERROR;
							}

						}
					}
				}
			}
		}
		else
		{
			EPGE_DBG(("Intent count is not valid, No intent for this application."));
		}
	}
	return status;
}

static MimeType** readSubItemMimeArray(const SYSTEMUTIL_JSON_Item item, const char* fieldName, ULONG *numIntentTypes)
{
	SYSTEMUTIL_JSON_Item  arrayJsonItem;
	SYSTEMUTIL_JSON_Item  fieldJsonItem;
	MimeType** itemArr = NULL;
	uint32_t nbItems = 0;
	uint32_t itemIndex = 0;

	arrayJsonItem = SYSTEMUTIL_JSON_Object_GetItem(item, fieldName);
	*numIntentTypes = 0;

	if (arrayJsonItem == NULL)
	{
		EPGE_ERROR_DBG(("no field %s found", fieldName));
	}
	else if (SYSTEMUTIL_JSON_Item_GetType(arrayJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
	{
		EPGE_ERROR_DBG(("Wrong type for field %s", fieldName));
	}
	else if((nbItems = SYSTEMUTIL_JSON_Array_GetSize(arrayJsonItem)) == 0)
	{
		EPGE_ERROR_DBG(("zero number of types."));
	}
	else if(NULL == (itemArr = (MimeType **)APIMalloc(nbItems * sizeof(MimeType*))))
	{
		EPGE_ERROR_DBG(("memory allocation failed for MimeType array."));
	}
	else
	{
		memset(itemArr,0,nbItems*sizeof(MimeType*));

		for (itemIndex = 0; itemIndex < nbItems; itemIndex++)
		{
			fieldJsonItem = SYSTEMUTIL_JSON_Array_GetItem(arrayJsonItem, itemIndex);

			if (SYSTEMUTIL_JSON_Item_GetType(fieldJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
			{
				EPGE_ERROR_DBG( ("Wrong type of element in array (%d)", itemIndex));
			}
			else if((itemArr[itemIndex] = createMimeType(SYSTEMUTIL_JSON_Item_GetString(fieldJsonItem))) != NULL)
			{
				*numIntentTypes = itemIndex+1;
			}
		}
	}

	return itemArr;
}

MimeType* createMimeType(const char* textMime)
{
	MimeType * result = NULL;
	char * scoot= NULL;
	uint32_t subtypeLength = 0;
	uint32_t typeLength = 0;


	result = APIMalloc(sizeof(MimeType));

	if (result == NULL)
	{
		EPGE_ERROR_DBG(("Failed to allocate Mime type!"));
	}
	else
	{
		scoot = strchr (textMime, '/');

		if (scoot == NULL)
		{
			typeLength = strlen(textMime);
			if(NULL == (result->type = APIMalloc(typeLength)))
			{
				EPGE_ERROR_DBG(("Failed to allocate type string."));
				APPHTTPDATASRC_FREE(result);
			}
			else
			{
				strncpy(result->type, textMime, typeLength);
				result->subtype = NULL;
			}
		}
		else
		{
			typeLength = scoot-textMime+1;
			scoot++;
			subtypeLength = strlen(scoot);
			if(NULL == (result->type = APIMalloc(typeLength)))
			{
				EPGE_ERROR_DBG(("Failed to allocate type string."));
				APPHTTPDATASRC_FREE(result);
			}
			else if(NULL == (result->subtype = APIMalloc(subtypeLength + 1)))
			{
				EPGE_ERROR_DBG(("Failed to allocate sub-type string."));
				APPHTTPDATASRC_FREE(result->type);
				APPHTTPDATASRC_FREE(result);
			}
			else
			{
				memcpy (result->type, textMime, typeLength);
				result->type[typeLength-1]='\0';
				memcpy (result->subtype, scoot, subtypeLength);
				result->subtype[subtypeLength] = '\0';
			}
		}
	}

return result;
}

static const char * application_GetAppIconUrl(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem, tmpItem;
	char* appIconUrl = NULL;

	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_ICON_NAME);

	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
	{
		EPGE_ERROR_DBG(("Failed to find icon field"));
	}
	else
	{
		tmpItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_ICON_SIZE_NAME); /* use tmpItem to avoid erasing jsonItem reference*/

		if(tmpItem == NULL)
		{
			jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_ICON_SIZE_NAME_V2); /* search "icon_url" key*/
		}
		else
		{
			jsonItem = tmpItem; /* we found "128"*/
		}

		if(jsonItem == NULL)
		{
			EPGE_ERROR_DBG(("GetItem from JSON failed"));
		}
		else if (SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
		{
			EPGE_ERROR_DBG(("Failed to read icon URL"));
		}
		else
		{
			appIconUrl = (char*)SYSTEMUTIL_JSON_Item_GetString(jsonItem);
			if(appIconUrl == NULL)
			{
				EPGE_ERROR_DBG(("Failed to read icon URL path"));
			}
		}
	}

	return appIconUrl;
}


static const char * application_GetAppURL(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	char* appWebUrl = NULL;

	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_APP_NAME);

	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
	{
		EPGE_ERROR_DBG(("Failed to find app object"));
	}
	else
	{
		jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_LAUNCH_NAME);

		if(jsonItem==NULL)
		{
			EPGE_ERROR_DBG(("GetItem from JSON failed"));
		}
		else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
		{
			EPGE_ERROR_DBG(("Failed to find launch object"));
		}
		else
		{
			jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_WEBURL_NAME);

			if(jsonItem == NULL)
			{
				EPGE_ERROR_DBG(("GetItem from JSON failed"));
			}
			else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
			{
				EPGE_ERROR_DBG(("Failed to find web_url"));
			}
			else
			{
				appWebUrl = (char*)SYSTEMUTIL_JSON_Item_GetString(jsonItem);
				if(appWebUrl == NULL)
				{
					EPGE_ERROR_DBG(("Failed to read URL path"));
				}
			}
		}
	}

	return appWebUrl;
}


static const char * application_GetAppName(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	const char* appName    = NULL;

	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_NAME_NAME);

	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
	{
		EPGE_ERROR_DBG(("Failed to read application name"));
	}
	else
	{
		appName = SYSTEMUTIL_JSON_Item_GetString(jsonItem);
	}

	if(appName == NULL)
	{
		EPGE_ERROR_DBG( ("Failed to read app name"));
	}

	return appName;
}

static const char * application_GetAppBaseURL(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	char* baseurl = NULL;
	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_APP_NAME);
	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
	{
		EPGE_ERROR_DBG(("Failed to find app object"));
	}
	else
	{
		jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_LAUNCH_NAME);
		if(jsonItem==NULL)
		{
			EPGE_ERROR_DBG(("GetItem from JSON failed"));
		}
		else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
		{
			EPGE_ERROR_DBG(("Failed to find launch object"));
		}
		else
		{
			jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_APP_BASEURL);
			if(jsonItem == NULL)
			{
				EPGE_ERROR_DBG(("GetItem from JSON failed"));
			}
			else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
			{
				EPGE_ERROR_DBG(("Failed to find web_url"));
			}
			else
			{
				baseurl = (char*)SYSTEMUTIL_JSON_Item_GetString(jsonItem);
				if(baseurl == NULL)
				{
					EPGE_ERROR_DBG(("Failed to read URL path"));
				}
			}
		}
	}
	return baseurl;
}
static const char * application_GetAppLaunchURL(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	char* launchurl = NULL;
	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_APP_NAME);
	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
	{
		EPGE_ERROR_DBG(("Failed to find app object"));
	}
	else
	{
		jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_LAUNCH_NAME);
		if(jsonItem==NULL)
		{
			EPGE_ERROR_DBG(("GetItem from JSON failed"));
		}
		else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
		{
			EPGE_ERROR_DBG(("Failed to find launch object"));
		}
		else
		{
			jsonItem = SYSTEMUTIL_JSON_Object_GetItem(jsonItem, JSON_APP_LAUNCH_URL);
			if(jsonItem == NULL)
			{
				EPGE_ERROR_DBG(("GetItem from JSON failed"));
			}
			else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
			{
				EPGE_ERROR_DBG(("Failed to find web_url"));
			}
			else
			{
				launchurl = (char*)SYSTEMUTIL_JSON_Item_GetString(jsonItem);
				if(launchurl == NULL)
				{
					EPGE_ERROR_DBG(("Failed to read URL path"));
				}
			}
		}
	}
	return launchurl;
}
static const char * application_GetAppDescription(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	const char* desc    = NULL;
	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_APP_DESCRIPTION);
	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
	{
		EPGE_ERROR_DBG(("Failed to read application name"));
	}
	else
	{
		desc = SYSTEMUTIL_JSON_Item_GetString(jsonItem);
	}
	if(desc == NULL)
	{
		EPGE_ERROR_DBG( ("Failed to read app name"));
	}
	return desc;
}
static const char * application_GetAppVersion(const SYSTEMUTIL_JSON_Item rootJsonItem)
{
	SYSTEMUTIL_JSON_Item jsonItem;
	const char* appVersion = NULL;

	jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_VERSION_NAME);

	if(jsonItem == NULL)
	{
		EPGE_ERROR_DBG(("GetItem from JSON failed"));
	}
	else if (SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
	{
		EPGE_ERROR_DBG(("Failed to read application version"));
	}
	else
	{
		appVersion = SYSTEMUTIL_JSON_Item_GetString(jsonItem);
	}
	if(appVersion == NULL)
	{
		EPGE_ERROR_DBG( ("Failed to read version"));
	}

	return appVersion;
}

static const char * readSubItemString(const SYSTEMUTIL_JSON_Item item, const char* fieldName)
{
  SYSTEMUTIL_JSON_Item  fieldJsonItem;

  fieldJsonItem = SYSTEMUTIL_JSON_Object_GetItem(item, fieldName);

  if (fieldJsonItem == NULL)
  {
    EPGE_ERROR_DBG( ("no field %s found", fieldName));
  }
  else if (SYSTEMUTIL_JSON_Item_GetType(fieldJsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
  {
    EPGE_ERROR_DBG( ("Wrong type for field %s", fieldName));
  }
  else
  {
    return SYSTEMUTIL_JSON_Item_GetString(fieldJsonItem);
  }

  return "";
}
#endif /* TRUE_NORTH_MANIFEST_VERSION */

#ifdef ACM_CUNIT_TESTING

void Test_updateHttpDataSourceOpenQueue(HTTPDataSource* httpDS, ULONG numRecToReturn)
{
	if(HttpDataSourceOpenQueue != NULL)
	{

		printf("Test_updateHttpDataSourceOpenQueue : DS queue ptr is not NULL, freeing it now.\n");
		free(HttpDataSourceOpenQueue);
		HttpDataSourceOpenQueue = NULL;
	}

	HttpDataSourceOpenQueue = malloc(sizeof(HttpDataSourceList));
	memset(HttpDataSourceOpenQueue,0,sizeof(HttpDataSourceList));
	printf("Test_updateHttpDataSourceOpenQueue : setting values, httpDS [%p], numRecToReturn [%d]\n",httpDS,numRecToReturn);
	HttpDataSourceOpenQueue->numRecordsToReturn = numRecToReturn;
	HttpDataSourceOpenQueue->source = httpDS;
}

#endif/*ACM_CUNIT_TESTING*/

#endif /*FEATURE_APPSTORE*/

