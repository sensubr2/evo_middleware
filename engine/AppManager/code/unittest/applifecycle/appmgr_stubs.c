
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include "CUnit.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrintent.h"
#include "appmgrevent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"
#include "systemstring.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"

#include "api_ieng.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "downloadmanager.h"
#include "applist.h"
#include "applifecycle_rpc_client.h"
#include "appmgr_client_internal.h"
#include "appmgr_stubs.h"

static CATALOGEVENTHANDLER internalCatalogHandle;
static DOWLOADEVENTHANDLER internalDownloadHandle;

static APPMGR_STUBFLAGS internalStubFlags;

BOOLEAN gLaunchingIAppFromWithinIApp;

void updateAppmgrStubFlags(APPMGR_STUBFLAGS flags)
{
	internalStubFlags = flags;
}

STATUS AppCatalog_SetEventHandler(CATALOGEVENTHANDLER eventhandler)
{
	internalCatalogHandle = eventhandler;
	return OK;
}

STATUS DownloadManager_SetEventHandler(DOWLOADEVENTHANDLER eventhandler)
{
	internalDownloadHandle = eventhandler;
	return OK;
}

STATUS testAppCatalogCallbackListener(ULONG event, void* payload)
{
	return internalCatalogHandle(event,payload);
/*	CatalogPageData pd;
	ApplicationInfo *appInfoArr[1], appInfo;
	AppCatalog catalog;
	HTTPDataSource httpDS;
	HTTPDataSource *httpDSArr[1];

	printf("enter : testAppCatalogCallbackListener()\n");
	memset(&pd,0,sizeof(CatalogPageData));
	memset(&catalog,0,sizeof(AppCatalog));
	memset(&httpDS,0,sizeof(HTTPDataSource));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	
	pd.catalog = &catalog;
	pd.reqHandle = 1;
	pd.length = 1;
	pd.appInfo = appInfoArr;

	httpDSArr[0] = &httpDS;
	appInfoArr[0] = &appInfo;
	catalog.numSources = 1;
	catalog.sources = httpDSArr;
	httpDS.type = DATASOURCE_HTTP;
	strcpy(httpDS.httpURL,"http://ipaddr/andsomepath/app.crx");

	if(internalStubFlags.AppCatalog_Open_status)
	{
		printf("page acquired notification.\n");
		internalCatalogHandle(EV_APPCATALOG_PAGE_START,&pd);
		internalCatalogHandle(EV_APPCATALOG_PAGE_ACQUIRED,&pd);
		internalCatalogHandle(EV_APPCATALOG_PAGE_END,&pd);
	}
	else
	{
		printf("page not acquired notification.\n");
		internalCatalogHandle(EV_APPCATALOG_PAGE_START,&pd);
		internalCatalogHandle(EV_APPCATALOG_PAGE_NOT_ACQUIRED,&pd);
		internalCatalogHandle(EV_APPCATALOG_PAGE_END,&pd);
	}
	printf("exit : testAppCatalogCallbackListener()\n");*/
}

STATUS testAppDownloadCallbackListener(ULONG event, void* payload)
{
	return internalDownloadHandle(event,payload);
	/*AppDownloadList adl1;
	AppDownloadList *adl2 = &adl1;
	ApplicationInfo* appInfoArr[1];

	AppDownloadList** appDownloadInfo = &adl2;

	printf("enter : testAppDownloadCallbackListener()\n");
	memset(&adl1,0,sizeof(AppDownloadList));

	adl1.requestID = 1;
	adl1.numApps = 1;
	appInfoArr[0] = internalStubFlags.DownloadManager_Download_appInfo;
	adl1.appInfos = appInfoArr;
	if(internalStubFlags.DownloadManager_Download_status)
	{
		printf("download success.\n");
		internalDownloadHandle(EV_APPDOWNLOAD_SUCCESS,appDownloadInfo);
	}
	else if(internalStubFlags.DownloadManager_Download_nullPayload)
	{
		printf("download failed, null payload.\n");
		internalDownloadHandle(EV_APPDOWNLOAD_FAILED,NULL);
	}
	else if(internalStubFlags.DownloadManager_Download_nullApplist)
	{
		printf("download failed, null appdownloadinfo\n");
		*appDownloadInfo = NULL;
		internalDownloadHandle(EV_APPDOWNLOAD_FAILED,appDownloadInfo);
	}
	else if(internalStubFlags.DownloadManager_Download_nullAppInfoArr)
	{
		printf("download failed, null appinfo array\n");
		adl1.appInfos = NULL;
		internalDownloadHandle(EV_APPDOWNLOAD_FAILED,appDownloadInfo);
	}
	else
	{
		printf("download failed.\n");
		internalDownloadHandle(EV_APPDOWNLOAD_FAILED,appDownloadInfo);
	}
	printf("exit : testAppDownloadCallbackListener()\n");*/
}

void APPMGR_Internal_notifyClient(STATUS status, ApplicationInfo* installedApp, ULONG requestId, ULONG appHandle)
{
	printf("APPMGR_Internal_notifyClient actual status %d, comparing status %d\n",status,internalStubFlags.APPMGR_Internal_notifyClient_status);
	CU_ASSERT_EQUAL(status, internalStubFlags.APPMGR_Internal_notifyClient_status);
	CU_ASSERT_EQUAL(requestId, internalStubFlags.APPMGR_Internal_notifyClient_reqid);
	if(OK == status)
	{
		CU_ASSERT_PTR_NOT_NULL(installedApp);
		CU_ASSERT_NOT_EQUAL(appHandle,0U);
	}
	
}

STATUS DownloadManager_Delete(ApplicationInfo* appInfo)
{
	return internalStubFlags.DownloadManager_Delete_status;
}

STATUS AppCatalog_Open(AppCatalog * catalog, ULONG requestID)
{
	return internalStubFlags.AppCatalog_Open_api_status;
}

STATUS AppCatalog_AddSource(AppCatalog * catalog, UBYTE * URI)
{
	return internalStubFlags.AppCatalog_AddSource_status;
}

STATUS AppCatalog_Create(AppCatalog * * catalog, ULONG maxSources)
{
	return internalStubFlags.AppCatalog_Create_status;
}

STATUS DownloadManager_Download(ApplicationInfo * appInfo, ULONG requestID)
{
	return internalStubFlags.DownloadManager_Download_api_status;
}

STATUS AppCatalog_Destroy(AppCatalog* catalog)
{
	return OK;
}

/*required for compilation.*/

void CloneString(char** dst,char* src)
{
	if(!src)
	{
		*dst = NULL;
		return;
	}
	*dst = src;
}
STATUS APIDavinci_GetInputResolution(USHORT* resolution)
{
	if(resolution){
		*resolution = internalStubFlags.APIDavinci_GetInputResolution_res;
	}
	return internalStubFlags.APIDavinci_GetInputResolution_status;
}

STATUS APIDavinci_SetInputResolution(ULONG resolution)
{
	return OK;
}
STATUS APPMGRSetInteractiveRunningStatus(BOOLEAN running)
{
	return OK;
}
STATUS APPMGR_SetApplicationState( ULONG appHandle, ApplicationState state )
{
	return OK;
}
STATUS APPMGR_SetApplicationFocus( ULONG appHandle, BOOLEAN focus )
{
	return OK;
}
STATUS APPMGR_SetApplicationVisibility( ULONG appHandle, ApplicationVisibility visibility )
{
	return OK;
}

UBYTE *APPMGRStrDup (UBYTE *src)
{
	return NULL;
}

STATUS APPMGRDetermineContentType (_in_ UBYTE *url,_in_ UBYTE *data,_out_ APPMGR_CONTENT_TYPE *contentType)
{
	return OK;
}

STATUS APPMGRInvokeOperation(ULONG opId, void *data)
{
	return OK;
}
STATUS AppMgr_Microchai_Init(void)
{
	return OK;
}

STATUS AppMgr_Browser_Init(void)
{
	return OK;
}

void APIGetPlaneID(void* p1,void ** p2)
{
}

void APPMGR_Internal_SendCMAFRequestStatus(void *appTag, APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *replyData)
{
}

STATUS APPMGR_ListGetRequestId( ULONG *requestId)
{
	return OK;
}
STATUS APPMGRRevertToDefaultHourGlass(void)
{
	return OK;
}
void APPMGRSetUserMuteStatus(BOOLEAN mute_status)
{
}
void APPMGRClearInteractiveRunningStatus(void)
{
}

SYSTEM_STATUS SYSTEMSTRING_Init(void)
{
	return SYSTEMSTRING_STATUS_OK;
}

STATUS AppCatalog_SetEventCache(CATALOGEVENTHANDLER eventhandler)
{
	return OK;
}

STATUS APPMGRRegisterForEventNotify(ULONG event, APPMGR_EVENT_HANDLER event_handler)
{
	return OK;
}
STATUS APPDebugRegisterCompXDebug(const char* compName, UBYTE *compId)
{
	return OK;
}

STATUS APPMGRClearLastEPGServiceViewed (void)
{
	return OK;
}

char *AppManager_GetVersion(void)
 {
 	return "1";
}
STATUS APPMGR_InitAppList( void )
{
}

void APPMGR_ListSetLastErrorCode (STATUS status)
{
}

STATUS APPMGR_ListGetLastErrorCode()
{
	return OK;
}

STATUS APPMGR_ListFindApplicationGeneric( SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, ULONG *appHandle, ApplicationInfo **listAppInfo)
{
    return OK;
}

STATUS DownloadManager_ParseEPGManifest(ApplicationInfo* app_info)
{
    return OK;
}

STATUS APPMGR_RestoreAppList(void)
{
    return OK;
}
APPMGR_WI_STATUS APPMGRWebIntent_Init(void)
{
    return APPMGR_WI_STATUS_OK;
}

STATUS DownloadManager_SetComponetHandler(DOWLOADEVENTHANDLER eventhandler)
{
   return OK;
}

