
#include "CUnit.h"
#include "Automated.h"

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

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
#include "datasource.h"
#include "appcatalog.h"

#include "applifecycle_rpc_client.h"
#include "appmgr_client_internal.h"
#include "appmgr_stubs.h"
#include "generic_stubs.h"

static void test_APPMGR_Internal_AppInstall(void);
static void test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler(void);
static void test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler(void);
static void test_APPMGR_Internal_AppUninstall(void);
static void test_APPMGR_Internal_AppGetRuntimeInfo(void);
static void test_AppMgr_Internal_App_Server_catalogCacheEventHandler(void);
static void test_APPMGR_Internal_GetAppStackDepth(void);
static void test_AppMgr_Internal_GetSystemInputResolution(void);
static void test_AppMgr_Internal_SetSystemInputResolution(void);
static void test_APPMGR_RegisterConfigureKeysListener(void);
static void test_APPMGR_UnRegisterConfigureKeysListener(void);
static void test_APPMGR_HandleConfigureKeysRequest(void);


static void Cunit_applifecycle_storage_test_suite_ParamValidate(void);

int Cunit_applifecycle_storage_init_suite(void);
int Cunit_applifecycle_storage_clean_suite(void);
static void callback_test_function(APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *reply_data);

static STATUS APPMGR_ConfigureKeysRequestListenerCallback(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys);

void CUNIT_Test_AppLifeCycle()
{
	CU_initialize_registry();
	Cunit_applifecycle_storage_test_suite_ParamValidate();
	CU_set_output_filename("appmgr");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}

static void Cunit_applifecycle_storage_test_suite_ParamValidate()
{
	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_applifecycle_storage_init_suite, Cunit_applifecycle_storage_clean_suite);

	/*test_APPMGR_Internal_AppInstall*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_AppInstall", test_APPMGR_Internal_AppInstall);

	/*test_APPMGR_Internal_AppUninstall*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_AppUninstall", test_APPMGR_Internal_AppUninstall);

	/*test_APPMGR_Internal_AppGetRuntimeInfo*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_AppGetRuntimeInfo", test_APPMGR_Internal_AppGetRuntimeInfo);

	/*test_AppMgr_Internal_App_Server_catalogCacheEventHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppMgr_Internal_App_Server_catalogCacheEventHandler", test_AppMgr_Internal_App_Server_catalogCacheEventHandler);

	/*test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler", test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler);

	/*test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_AppInstall_DownloadManagerEventHandler", test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler);

	/*test_APPMGR_Internal_GetAppStackDepth*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_GetAppStackDepth", test_APPMGR_Internal_GetAppStackDepth);

	/*test_AppMgr_Internal_GetSystemInputResolution*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppMgr_Internal_GetSystemInputResolution", test_AppMgr_Internal_GetSystemInputResolution);

	/*test_AppMgr_Internal_SetSystemInputResolution*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppMgr_Internal_SetSystemInputResolution", test_AppMgr_Internal_SetSystemInputResolution);

	/*test_APPMGR_RegisterConfigureKeysListener*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_RegisterConfigureKeysListener", test_APPMGR_RegisterConfigureKeysListener);

	/*test_APPMGR_UnRegisterConfigureKeysListener*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_UnRegisterConfigureKeysListener", test_APPMGR_UnRegisterConfigureKeysListener);

	/*test_APPMGR_HandleConfigureKeysRequest*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_HandleConfigureKeysRequest", test_APPMGR_HandleConfigureKeysRequest);

}



static void test_APPMGR_Internal_AppInstall()
{
	uint8_t* url = "http://address/filename.crx";
	APPMGR_STUBFLAGS stubFlags;
	STATUS status;
	memset(&stubFlags,0,sizeof(APPMGR_STUBFLAGS));

	stubFlags.AppCatalog_AddSource_status = ERROR;
	stubFlags.AppCatalog_Create_status = ERROR;
	stubFlags.AppCatalog_Open_api_status = ERROR;
	stubFlags.DownloadManager_Download_api_status = ERROR;
	stubFlags.APPMGR_Internal_notifyClient_status = ERROR;
	stubFlags.APPMGR_Internal_notifyClient_reqid = 0;
	updateAppmgrStubFlags(stubFlags);

	printf("test_APPMGR_Internal_AppInstall 1\n");
	/*url not specified.*/
	status = APPMGR_Internal_AppInstall(NULL,0);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppInstall 2\n");
	/*AppCatalog_Create not OK*/
	stubFlags.APPMGR_Internal_notifyClient_reqid = 1;
	updateAppmgrStubFlags(stubFlags);
	status = APPMGR_Internal_AppInstall(url,1);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppInstall 3\n");
	/*AppCatalog_AddSource not OK*/
	stubFlags.AppCatalog_Create_status = OK;
	updateAppmgrStubFlags(stubFlags);
	status = APPMGR_Internal_AppInstall(url,1);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppInstall 4\n");
	/*AppCatalog_Open not OK*/
	stubFlags.AppCatalog_AddSource_status = OK;
	updateAppmgrStubFlags(stubFlags);
	status = APPMGR_Internal_AppInstall(url,1);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppInstall 5\n");
	/*AppCatalog_Open OK*/
	stubFlags.AppCatalog_Open_api_status = OK;
	updateAppmgrStubFlags(stubFlags);
	status = APPMGR_Internal_AppInstall(url,1);
	CU_ASSERT_EQUAL(status, OK);

}

static void test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler(void)
{
	APPMGR_STUBFLAGS appmgrStubFlags;

	CatalogPageData pd;
	ApplicationInfo *appInfoArr[1], appInfo;
	AppCatalog catalog;
	HTTPDataSource httpDS;
	HTTPDataSource *httpDSArr[1];

	memset(&pd,0,sizeof(CatalogPageData));
	memset(&catalog,0,sizeof(AppCatalog));
	memset(&httpDS,0,sizeof(HTTPDataSource));
	memset(&appInfo,0,sizeof(ApplicationInfo));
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


	appmgrStubFlags.APPMGR_Internal_notifyClient_status = APPMGR_CLIENT_STATUS_LIST_ACQUIRE_METADATA_ERROR;
	appmgrStubFlags.APPMGR_Internal_notifyClient_reqid = 1;
	updateAppmgrStubFlags(appmgrStubFlags);
	//test_setCatalogAndDownloadHandlers();

	printf("test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler 1\n");
	/*null payload.*/

	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_NOT_ACQUIRED, NULL);

	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_START,&pd);
	printf("test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler 2\n");
	/*page not acquired.*/
	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_NOT_ACQUIRED,&pd);

	printf("test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler 3\n");
	/*page acquired*/
	appmgrStubFlags.DownloadManager_Download_api_status = ERROR;
	appmgrStubFlags.APPMGR_Internal_notifyClient_status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	updateAppmgrStubFlags(appmgrStubFlags);
	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_ACQUIRED,&pd);

	appmgrStubFlags.DownloadManager_Download_api_status = OK;
	appmgrStubFlags.APPMGR_Internal_notifyClient_status = OK;
	updateAppmgrStubFlags(appmgrStubFlags);
	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_ACQUIRED,&pd);

	printf("test_APPMGR_Internal_AppInstall_AppCatalogPageEventHandler 4\n");
	/*page end notification.*/
	testAppCatalogCallbackListener(EV_APPCATALOG_PAGE_END,&pd);

}

static void test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler(void)
{
	ApplicationInfo appInfo;
	StubFlags stubFlags;
	APPMGR_STUBFLAGS appmgrStubFlags;
	AppDownloadList adl1;
	AppDownloadList *adl2 = NULL;
	ApplicationInfo* appInfoArr[1];
	AppDownloadList** appDownloadInfo = &adl2;


	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&adl1,0,sizeof(AppDownloadList));

	updateAppmgrStubFlags(appmgrStubFlags);
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler 1\n");
	/*invalid params.*/
	testAppDownloadCallbackListener(EV_APPDOWNLOAD_FAILED,NULL);

	testAppDownloadCallbackListener(EV_APPDOWNLOAD_FAILED, (void*)appDownloadInfo);

	adl2 = &adl1;
	adl1.appInfos = NULL;
	testAppDownloadCallbackListener(EV_APPDOWNLOAD_FAILED, (void*)appDownloadInfo);

	printf("test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler 2\n");
	/*app installation fails, async installation failure.*/
	adl1.requestID = 1;
	adl1.numApps = 1;
	appInfoArr[0] = &appInfo;
	adl1.appInfos = appInfoArr;

	appmgrStubFlags.APPMGR_Internal_notifyClient_status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	appmgrStubFlags.APPMGR_Internal_notifyClient_reqid = 1;
	updateAppmgrStubFlags(appmgrStubFlags);
	testAppDownloadCallbackListener(EV_APPDOWNLOAD_FAILED, (void*)appDownloadInfo);

	printf("test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler 3\n");
	/*app installation success, adding to list fails.*/
	stubFlags.APPMGR_ListFindApplication_status = ERROR;
	stubFlags.APPMGR_ListAddApplication = false;
	appmgrStubFlags.APPMGR_Internal_notifyClient_status = APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR;
	updateAppmgrStubFlags(appmgrStubFlags);
	updateSubFlags(stubFlags);
	testAppDownloadCallbackListener(EV_APPDOWNLOAD_SUCCESS, (void*)appDownloadInfo);

	printf("test_APPMGR_Internal_AppInstall_DownloadManagerEventHandler 4\n");
	/*app installation success, adding to list ok.*/
	stubFlags.APPMGR_ListFindApplication_status = ERROR;
	stubFlags.APPMGR_ListAddApplication = true;
	stubFlags.APPMGR_ListAddApplication_handle = 49U;
	stubFlags.AppInfo_Clone = true;
	appmgrStubFlags.APPMGR_Internal_notifyClient_status = OK;
	updateAppmgrStubFlags(appmgrStubFlags);
	updateSubFlags(stubFlags);
	testAppDownloadCallbackListener(EV_APPDOWNLOAD_SUCCESS, (void*)appDownloadInfo);

}

static void test_APPMGR_Internal_AppUninstall()
{
	ApplicationInfo appInfo;
	StubFlags stubFlags;
	APPMGR_STUBFLAGS appmgrStubs;
	ULONG requestId = 4000, appHandle = 0;
	STATUS status;
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appmgrStubs,0,sizeof(APPMGR_STUBFLAGS));

	updateSubFlags(stubFlags);
	updateAppmgrStubFlags(appmgrStubs);

	printf("test_APPMGR_Internal_AppUninstall 1\n");
	/*invalid handle 0*/
	status = APPMGR_Internal_AppUninstall(appHandle, requestId);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppUninstall 2\n");
	/*downloadmanager delete fails*/
	stubFlags.APPMGR_ListGetApplication= true;
	appInfo.providerID = 0xFFFF;
	appInfo.appID = 145;
	stubFlags.APPMGR_ListGetApplication_appinfo = 	&appInfo;
	updateSubFlags(stubFlags);
	appmgrStubs.DownloadManager_Delete_status = ERROR;
	updateAppmgrStubFlags(appmgrStubs);
	appHandle = 1234;
	status = APPMGR_Internal_AppUninstall(appHandle, requestId);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppUninstall 3\n");
	/*list remove fails*/
	appmgrStubs.DownloadManager_Delete_status = OK;
	updateAppmgrStubFlags(appmgrStubs);
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_AppUninstall(appHandle, requestId);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppUninstall 4\n");
	/*success*/
	stubFlags.APPMGR_ListRemoveApplication = true;
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_AppUninstall(appHandle, requestId);
	CU_ASSERT_EQUAL(status, OK);

}

void test_APPMGR_Internal_AppGetRuntimeInfo()
{
	ApplicationInfo appInfo;
	StubFlags stubFlags;
	ULONG requestId = 4000, appHandle = 0;
	STATUS status;
	APPMGR_ApplicationRuntimeInfo rInfo;

	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&rInfo,0,sizeof(APPMGR_ApplicationRuntimeInfo));

	updateSubFlags(stubFlags);

	printf("test_APPMGR_Internal_AppGetRuntimeInfo 1\n");
	/*invalid handle 0*/
	status = APPMGR_Internal_AppGetRuntimeInfo(appHandle, &rInfo);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppGetRuntimeInfo 2\n");
	/*null runtime info*/
	stubFlags.APPMGR_ListGetApplication= true;
	appInfo.providerID = 0xFFFF;
	appInfo.appID = 145;
	stubFlags.APPMGR_ListGetApplication_appinfo = 	&appInfo;
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_AppGetRuntimeInfo(appHandle, NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Internal_AppGetRuntimeInfo 3\n");
	/*success*/
	appInfo.appState = ApplicationStateStopped;
	appInfo.visibility = ApplicationVisibilityHidden;
	appInfo.focus = FALSE;
	status = APPMGR_Internal_AppGetRuntimeInfo(appHandle, &rInfo);
	CU_ASSERT_EQUAL(rInfo.has_focus, FALSE);
	CU_ASSERT_EQUAL(rInfo.state, ApplicationStateStopped);
	CU_ASSERT_EQUAL(rInfo.visibility, ApplicationVisibilityHidden);
	CU_ASSERT_EQUAL(status, OK);

}

void test_AppMgr_Internal_App_Server_catalogCacheEventHandler()
{
	ULONG event = EV_APPCATALOG_PAGE_ACQUIRED;
	CatalogPageData pData;
	ApplicationInfo appInfo, *appInfoArr[1], listAppInfo;
	StubFlags stubFlags;
	APPMGR_STUBFLAGS appmgrStubs;
	STATUS status;

	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&listAppInfo,0,sizeof(ApplicationInfo));
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appmgrStubs,0,sizeof(APPMGR_STUBFLAGS));
	memset(&pData,0,sizeof(CatalogPageData));
	appInfoArr[0] = NULL;
	updateAppmgrStubFlags(appmgrStubs);
	updateSubFlags(stubFlags);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 1\n");
	/*NULL payload*/
	status = test_catalogCache_listener(event, NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 3\n");
	/*app not in list, cloning fails*/
	pData.length = 1;
	appInfoArr[0] = &appInfo;
	pData.appInfo = appInfoArr;
	stubFlags.APPMGR_ListFindApplication_status = ERROR;
	stubFlags.APPMGR_ListFindApplication_handle = 0U;
	stubFlags.APPMGR_ListFindApplication_appInfo = NULL;
	stubFlags.AppInfo_Clone = false;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 4\n");
	/*app not in list, adding to list fails*/
	stubFlags.AppInfo_Clone = true;
	stubFlags.APPMGR_ListAddApplication = false;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, ERROR);

	stubFlags.APPMGR_ListAddApplication = true;
	stubFlags.APPMGR_ListAddApplication_handle = 49U;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 5\n");
	/*same app, same ver and downloaded*/
	stubFlags.APPMGR_ListFindApplication_status = OK;
	stubFlags.APPMGR_ListFindApplication_handle = 49U;
	stubFlags.APPMGR_ListFindApplication_appInfo = &listAppInfo;
	appInfo.appID = 1;
	listAppInfo.appID = 1;
	appInfo.providerID = 1;
	listAppInfo.providerID = 1;
	appInfo.version = "1.5";
	listAppInfo.version = "1.5";
	appInfo.downLoadState = DOWNLOAD_FINISHED;
	listAppInfo.downLoadState = DOWNLOAD_FINISHED;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 6\n");
	/*cloning falis*/
	listAppInfo.downLoadState = DOWNLOAD_STATUS_INVALID;
	stubFlags.AppInfo_Clone = false;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, ERROR);

	listAppInfo.version = "2";
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 7\n");
	/*list update fails*/
	stubFlags.APPMGR_ListUpdateApplication_status = ERROR;
	stubFlags.AppInfo_Clone = true;
	updateSubFlags(stubFlags);
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 9\n");
	/*uri needs updation*/
	listAppInfo.version = "1.5";
	stubFlags.APPMGR_ListUpdateApplication_status = OK;
	updateSubFlags(stubFlags);
	appInfo.downLoadState = DOWNLOAD_FINISHED;
	appInfo.signallingData.transportData.URI = malloc(sizeof(UBYTE*)*(1+strlen("appstore/1.1.1.5/rootdir/startobj")));
	memset(appInfo.signallingData.transportData.URI,0,1+strlen("appstore/1.1.1.5/rootdir/startobj"));
	strcpy(appInfo.signallingData.transportData.URI,"appstore/1.1.1.5/rootdir/startobj");
	listAppInfo.downLoadState = DOWNLOAD_STATUS_INVALID;
	listAppInfo.signallingData.transportData.URI = "dvb://a.b.c/";

	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_NSTRING_EQUAL(appInfo.signallingData.transportData.URI, "dvb://a.b.c/", 12);

	printf("test_AppMgr_Internal_App_Server_catalogCacheEventHandler 10\n");
	/*uri does not need updation.*/
	listAppInfo.version = "2";
	appInfo.downLoadState = DOWNLOAD_FINISHED;
	listAppInfo.downLoadState = DOWNLOAD_FINISHED;
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, OK);
	appInfo.downLoadState = DOWNLOAD_STATUS_INVALID;
	listAppInfo.downLoadState = DOWNLOAD_FINISHED;
	status = test_catalogCache_listener(event, (void*)&pData);
	CU_ASSERT_EQUAL(status, OK);
}

static void test_APPMGR_Internal_GetAppStackDepth(void)
{
	APPMGR_Internal_GetAppStackDepth();
}

static void test_AppMgr_Internal_GetSystemInputResolution(void)
{
	STATUS status;
	USHORT res=0;
	/*null param*/
	status = AppMgr_Internal_GetSystemInputResolution(NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	status = AppMgr_Internal_GetSystemInputResolution(&res);
	CU_ASSERT_EQUAL(status, OK);
}

static void test_AppMgr_Internal_SetSystemInputResolution(void)
{
	STATUS status;
	USHORT res=0;
	APPMGR_STUBFLAGS stubs;

	memset(&stubs,0,sizeof(APPMGR_STUBFLAGS));

	/*api davinchi status error*/
	stubs.APIDavinci_GetInputResolution_status = ERROR;
	updateAppmgrStubFlags(stubs);
	status = AppMgr_Internal_SetSystemInputResolution(res);
	CU_ASSERT_EQUAL(status, ERROR);

	/*same resolutions*/
	stubs.APIDavinci_GetInputResolution_status = OK;
	stubs.APIDavinci_GetInputResolution_res = 1024;
	updateAppmgrStubFlags(stubs);
	res = 1024;
	status = AppMgr_Internal_SetSystemInputResolution(res);
	CU_ASSERT_EQUAL(status, OK);

	/*set resolurtion*/
	res = 756;
	status = AppMgr_Internal_SetSystemInputResolution(res);
	CU_ASSERT_EQUAL(status, OK);
}

static STATUS APPMGR_ConfigureKeysRequestListenerCallback(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys)
{
    return OK;
}

static void test_APPMGR_RegisterConfigureKeysListener(void)
{
    STATUS status;
    status = APPMGR_RegisterConfigureKeysListener(&APPMGR_ConfigureKeysRequestListenerCallback);
    CU_ASSERT_EQUAL(status, OK);
}

static void test_APPMGR_UnRegisterConfigureKeysListener(void)
{
    STATUS status;
    status = APPMGR_UnRegisterConfigureKeysListener();
    CU_ASSERT_EQUAL(status, OK);
}
static void test_APPMGR_HandleConfigureKeysRequest(void)
{
    STATUS status;
    APPMGR_CONFIGURE_KEYS_PARAMS configure_keys;
    uint32_t keyslist[]={1,2,3,4};

    status = APPMGR_RegisterConfigureKeysListener(&APPMGR_ConfigureKeysRequestListenerCallback);
    CU_ASSERT_EQUAL(status, OK);

    configure_keys.keys_count = 4;
    configure_keys.package_id = "Packageid1";
    configure_keys.application_id = "applicationid1";
    configure_keys.keys_list = &keyslist;

    status = APPMGR_HandleConfigureKeysRequest(&configure_keys);
    CU_ASSERT_EQUAL(status, OK);

    status = APPMGR_UnRegisterConfigureKeysListener();
    CU_ASSERT_EQUAL(status, OK);

    status = APPMGR_HandleConfigureKeysRequest(&configure_keys);
    CU_ASSERT_EQUAL(status, ERROR);
}
