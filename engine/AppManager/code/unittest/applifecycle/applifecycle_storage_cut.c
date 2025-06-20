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
#include "appinfo.h"

#include "applifecycle_rpc_client.h"
#include "appmgr_client_internal.h"
#include "generic_stubs.h"
#include "applifecycle_storage_stubs.h"

static void Cunit_applifecycle_storage_test_suite_ParamValidate(void);

static void test_APPMGR_Client_AppInstall(void);
static void test_APPMGR_Client_AppList(void);
static void test_APPMGR_Client_AppUninstall (void);
static void test_APPMGR_Client_AppGetRuntimeInfo(void);
static void test_APPMGR_Internal_Client_AppInstallResponse(void);
static void test_APPMGR_Internal_Client_AppUninstallResponse(void);
static void test_APPMGR_Internal_getCachedAppInfo(void);

int Cunit_applifecycle_storage_init_suite(void);
int Cunit_applifecycle_storage_clean_suite(void);

void CUNIT_Test_AppLifeCycle()
{
	CU_initialize_registry();
	Cunit_applifecycle_storage_test_suite_ParamValidate();
	CU_set_output_filename("applifecycle_storage_client");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static void Cunit_applifecycle_storage_test_suite_ParamValidate()
{
	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_applifecycle_storage_init_suite, Cunit_applifecycle_storage_clean_suite);

	/*test_APPMGR_Client_AppInstall*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppInstall", test_APPMGR_Client_AppInstall);

	/*test_APPMGR_Internal_Client_AppInstallResponse*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_Client_AppInstallResponse", test_APPMGR_Internal_Client_AppInstallResponse);	

	/*test_APPMGR_Client_AppList*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppList", test_APPMGR_Client_AppList);

	/*test_APPMGR_Client_AppUninstall */
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppUninstall ", test_APPMGR_Client_AppUninstall );

	/*test_APPMGR_Client_AppGetRuntimeInfo*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetRuntimeInfo", test_APPMGR_Client_AppGetRuntimeInfo);

	/*test_APPMGR_Internal_getCachedAppInfo*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Internal_getCachedAppInfo", test_APPMGR_Internal_getCachedAppInfo);
}

/*APPMGR_Client_AppInstall unit test*/
static void test_APPMGR_Client_AppInstall()
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params = 0U;
	APPMGR_Param_Bag paramBag = {APPTYPE_UNKNOWN,0U};
	const ULONG requestID = 1000;
	
	StubFlags stubFlags;
	STORAGE_STUB_FLAGS storageStubFlags;
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&storageStubFlags,0,sizeof(STORAGE_STUB_FLAGS));

	stubFlags.SYSTEMUTIL_HDL_UnlockHandle = true;
	updateSubFlags(stubFlags);
	updateStorageStubFlags(storageStubFlags);

	/*invalid param_handle*/
	stubFlags.SYSTEMUTIL_HDL_IsValidHandle = false;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 1\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*unable to get parameter object from handle*/
	stubFlags.SYSTEMUTIL_HDL_IsValidHandle = true;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_status= false;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 2\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*parameter bag is NULL*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_status = true;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = NULL;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 3\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*Invalid application type*/
	paramBag.applicationType = APPTYPE_UNKNOWN;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = &paramBag;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 4\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*Invalid bundle URL*/
	paramBag.applicationType = APPTYPE_HTML;
	paramBag.BundleURL = SYSTEMSTRING_NULL_HANDLE;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 5\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	
	/* APPMGR_Application_Create_Internal variations.*/

	/*failed to get url length*/
	paramBag.BundleURL = "http://10.100.2.1/myapp.crx";
	updateSubFlags(stubFlags);
	storageStubFlags.SYSTEMSTRING_GetByteLength= 0;
	updateStorageStubFlags(storageStubFlags);

	printf("test_APPMGR_Application_Create 6\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*malloc fails*/
	storageStubFlags.SYSTEMSTRING_GetByteLength= 28;
	updateStorageStubFlags(storageStubFlags);
	stubFlags.APIMalloc = false;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 7\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*failed to get bundle url*/
	stubFlags.APIMalloc = true;
	storageStubFlags.SYSTEMSTRING_GetBytes = NULL;
	updateStorageStubFlags(storageStubFlags);
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 8\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*server status error*/
	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp.crx";
	updateStorageStubFlags(storageStubFlags);
	stubFlags.IPCClient_SendMsg_status = SYSTEM_STATUS_NOT_OK;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 9\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_IPC_ERROR);

	/*invalid url*/
	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp.zip";
	updateStorageStubFlags(storageStubFlags);
	printf("test_APPMGR_Application_Create 10\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp";
	updateStorageStubFlags(storageStubFlags);
	printf("test_APPMGR_Application_Create 11\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/.zip";
	updateStorageStubFlags(storageStubFlags);
	printf("test_APPMGR_Application_Create 12\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	storageStubFlags.SYSTEMSTRING_GetBytes = "junk\\myapp";
	updateStorageStubFlags(storageStubFlags);
	printf("test_APPMGR_Application_Create 13\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*systemutil hdl unlock fails.*/
	stubFlags.IPCClient_SendMsg_status = OK;
	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp.crx";
	updateStorageStubFlags(storageStubFlags);
	stubFlags.SYSTEMUTIL_HDL_UnlockHandle = false;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 14\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*application create successful.*/
	stubFlags.IPCClient_SendMsg_status = OK;
	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp.crx";
	updateStorageStubFlags(storageStubFlags);
	stubFlags.SYSTEMUTIL_HDL_UnlockHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Application_Create 15\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, OK);

	storageStubFlags.SYSTEMSTRING_GetBytes = "http://10.100.2.1/myapp.CRX";
	updateStorageStubFlags(storageStubFlags);
	printf("test_APPMGR_Application_Create 16\n");
	status = APPMGR_Client_AppInstall(requestID, params);
	CU_ASSERT_EQUAL(status, OK);
}

static void test_APPMGR_Internal_Client_AppInstallResponse(void)
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params = 0U;
	APPMGR_ApplicationHandle application_handle = 0U;
	APPMGR_Param_Bag paramBag = {APPTYPE_UNKNOWN,0U};
	APPMGR_Client_ApplicationInfo *clientInfo;
	APPMGR_Request_Reply_Data replyData;
	uint8_t pl;
	ApplicationInfo appInfo;
	
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	clientInfo = malloc(sizeof(APPMGR_Client_ApplicationInfo));
	memset(clientInfo,0,sizeof(APPMGR_Client_ApplicationInfo));
	memset(&appInfo,0,sizeof(ApplicationInfo));

	/*app id 0*/
	stubFlags.IPCUtil_DeserializeUint32[0] = 1000;
	stubFlags.IPCUtil_DeserializeUint32[1] = 0;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_DeserializeUint16[0] = ERROR;
	
	updateSubFlags(stubFlags);
	test_set_f_clientInfo_list_initialized(FALSE);
	printf("APPLICATION_CREATE_RESPONSE unit test 1\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, ERROR);
	CU_ASSERT_EQUAL(ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);


	/*priv_readAppInfo: 0 length*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_DeserializeUint32[1] = 125;
	stubFlags.IPCUtil_DeserializeUint16[0] = ERROR;

	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 2\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*priv_readAppInfo: malloc fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_DeserializeUint16[0] = OK;
	stubFlags.IPCUtil_DeserializeUint16[1] = sizeof(ApplicationInfo);

	stubFlags.APIMalloc = false;
	stubFlags.APIMalloc_failCount = 0;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 3\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*priv_readAppInfo: IPC deserialize data fails*/
	/*priv_readAppInfo: appinfo deserialize fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.AppInfo_DeSerialize_status = ERROR;
	stubFlags.AppInfo_DeSerialize_appinfo = NULL;
	stubFlags.APIMalloc = true;

	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 4\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*priv_readAppInfo: malloc 2 fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_DeserializeUint16[0] = OK;
	stubFlags.IPCUtil_DeserializeUint16[1] = sizeof(ApplicationInfo);
	stubFlags.AppInfo_DeSerialize_status = OK;
	appInfo.appID = 1;
	appInfo.providerID = 0;
	stubFlags.AppInfo_DeSerialize_appinfo = &appInfo;
	stubFlags.APIMalloc = false;
	stubFlags.APIMalloc_failCount = 1;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 5\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*addAppClientInfoToList:initClientInfoList: context create fails*/
	stubFlags.APIMalloc = true;
	stubFlags.IPCUtil_DeserializeUint32[1] = 49U;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_CTX_ContextCreate_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 6\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*addAppClientInfoToList:initClientInfoList: dlist create fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_CTX_ContextCreate_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_Create_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 7\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*addAppClientInfoToList:removeCachedAppClientInfo: remove from list fails*/
	stubFlags.SYSTEMUTIL_DLIST_Create_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = clientInfo;
	clientInfo->application_handle = 49U;
	stubFlags.SYSTEMUTIL_DLIST_Remove_status = SYSTEMUTIL_STATUS_FAILED;
	stubFlags.IPCUtil_DeserializeUint32[1] = 49U;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 8\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	
	/*addAppClientInfoToList:removeCachedAppClientInfo: destroy node fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = clientInfo;
	stubFlags.SYSTEMUTIL_DLIST_Remove_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_NodeDestroy_status = SYSTEMUTIL_STATUS_FAILED;
	stubFlags.SYSTEMUTIL_DLIST_Append_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 9\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = clientInfo;
	stubFlags.SYSTEMUTIL_DLIST_Remove_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_NodeDestroy_status = SYSTEMUTIL_STATUS_FAILED;
	stubFlags.SYSTEMUTIL_DLIST_Append_status = SYSTEMUTIL_STATUS_OK;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 9.1\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	
	/*addAppClientInfoToList:removeCachedAppClientInfo: not in list, but api malloc fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeDestroy_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_Append_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = NULL;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
	stubFlags.APIMalloc = false;
	stubFlags.APIMalloc_failCount = 0;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 10\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	
	/*addAppClientInfoToList:removeCachedAppClientInfo: node removed, but dlist node create failse.*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = clientInfo;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = clientInfo;
	stubFlags.APIMalloc = true;
	stubFlags.APIMalloc_failCount = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeCreate_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 11\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	
	/*addAppClientInfoToList:append fails*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_NodeCreate_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_Append_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 12\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, replyData.status);
	CU_ASSERT_EQUAL(0, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);

	/*succcess.*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_Append_status = SYSTEMUTIL_STATUS_OK;
	updateSubFlags(stubFlags);
	printf("APPLICATION_CREATE_RESPONSE unit test 13\n");
	status = APPMGR_Internal_Client_AppInstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(OK, replyData.status);
	CU_ASSERT_EQUAL(49U, replyData.appHandle);
	CU_ASSERT_EQUAL(1000, replyData.requestId);
	printf("APPLICATION_CREATE_RESPONSE unit test 13, %d,%u,%u \n",replyData.status,replyData.appHandle,replyData.requestId);
	
}

static void test_APPMGR_Client_AppList()
{
	STATUS status = OK;
	APPMGR_ApplicationHandle application_array[50] = {0};
	ULONG nb_applications = 0, loopCounter = 0;
	uint32_t dlistNode;
	APPMGR_Client_ApplicationInfo clientInfo;
	ApplicationInfo appInfo;
	
	StubFlags stubFlags;
	
	memset(&stubFlags,0,sizeof(StubFlags));
	updateSubFlags(stubFlags);
	test_set_f_clientInfo_list_initialized(FALSE);
	memset(&clientInfo,0,sizeof(APPMGR_Client_ApplicationInfo));
	memset(&appInfo,0,sizeof(ApplicationInfo));

	/*app array null*/
	printf("test_APPMGR_GetApplications 1\n");
	status = APPMGR_Client_AppList(NULL, &nb_applications);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*apps count ptr null*/
	printf("test_APPMGR_GetApplications 2\n");
	status = APPMGR_Client_AppList(application_array, NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*app array and app count null*/
	printf("test_APPMGR_GetApplications 3\n");
	status = APPMGR_Client_AppList(NULL, NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*req for 0 handles.*/
	nb_applications = 0;
	printf("test_APPMGR_GetApplications 4\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*length 0: list not initialized*/
	test_set_f_clientInfo_list_initialized(FALSE);
	nb_applications = 2;
	printf("test_APPMGR_GetApplications 5\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, ERROR);
	CU_ASSERT_EQUAL(nb_applications, 0);

	/*length 0: dlist count status error*/
	nb_applications = 2;
	test_set_f_clientInfo_list_initialized(TRUE);
	stubFlags.SYSTEMUTIL_DLIST_Count_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_GetApplications 6\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(nb_applications, 0);

	/*length 0: actual count 0*/
	nb_applications = 2;
	stubFlags.SYSTEMUTIL_DLIST_Count_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 0;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_GetApplications 7\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(nb_applications, 0);

	/*dlist first fails*/
	nb_applications = 2;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 1;
	stubFlags.SYSTEMUTIL_DLIST_First_node = NULL;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_GetApplications 8\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(nb_applications, 0);

	/*dlist get node and get next fails*/
	nb_applications = 2;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 2;
	stubFlags.SYSTEMUTIL_DLIST_First_node = &dlistNode;
	stubFlags.SYSTEMUTIL_DLIST_Next_node = NULL;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = NULL;
	updateSubFlags(stubFlags);
	application_array[0] = 100;//some junk value.
	printf("test_APPMGR_GetApplications 9\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
	CU_ASSERT_EQUAL(nb_applications, 2);
	CU_ASSERT_EQUAL(application_array[0], 0);
	CU_ASSERT_EQUAL(application_array[1], 0);

	/*dlist get node fails*/
/*	stubFlags.SYSTEMUTIL_DLIST_Next_node = &dlistNode;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = NULL;
	updateSubFlags(stubFlags);
	application_array[0] = 100;//some junk value.
	printf("test_APPMGR_GetApplications 10\n");
	status = APPMGR_GetApplications(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, ERROR);
	CU_ASSERT_EQUAL(nb_applications, 2);
	CU_ASSERT_EQUAL(application_array[0], 0);
*/
	/*length > nb_applications, length > actualCount*/
	clientInfo.application_handle = 1234;
	appInfo.editorialData.numIconInfos = 1;
	appInfo.editorialData.IconInfos[0].location = "appstore/1.3/icon_url";
	appInfo.editorialData.numNameInfos = 1;
	appInfo.editorialData.names[0].name = "app name";
	appInfo.version= "3";
	clientInfo.appInfo = &appInfo;
	stubFlags.SYSTEMUTIL_DLIST_Next_node = &dlistNode;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = &clientInfo;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 18;
	updateSubFlags(stubFlags);
	nb_applications = 15;
	printf("test_APPMGR_GetApplications 11\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(nb_applications, 15);
	for(loopCounter=0;loopCounter<15;loopCounter++)
	{
		CU_ASSERT_EQUAL(application_array[loopCounter], clientInfo.application_handle);
	}
	
	/*length < nb_applications*/
	clientInfo.application_handle = 3333;
	nb_applications = 25;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 10;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_GetApplications 12\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(nb_applications, 10);
	for(loopCounter=0;loopCounter<10;loopCounter++)
	{
		CU_ASSERT_EQUAL(application_array[loopCounter], clientInfo.application_handle);		
	}

	/*nb_applications > max allowd number*/
	clientInfo.application_handle = 3245;
	nb_applications = 52;
	stubFlags.SYSTEMUTIL_DLIST_Count_result = 50;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_GetApplications 13\n");
	status = APPMGR_Client_AppList(application_array, &nb_applications);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(nb_applications, 50);
	for(loopCounter=0;loopCounter<50;loopCounter++)
	{
		CU_ASSERT_EQUAL(application_array[loopCounter], clientInfo.application_handle);
	}
}

static void test_APPMGR_Client_AppUninstall ()
{
	STATUS status = OK;
	APPMGR_ApplicationHandle application_handle = 0U;
	ULONG requestId = 2000;
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	updateSubFlags(stubFlags);
	
	/*invalid app handle, 0*/
	status = APPMGR_Client_AppUninstall (requestId, application_handle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*invalid app handle, APPMGR_OBJECT_ILLEGAL_HANDLE*/
	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppUninstall (requestId, application_handle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*server returns error, may be an invalid app handle or an ipc error.*/
	stubFlags.IPCClient_SendMsg_status = SYSTEM_STATUS_NOT_OK;	
	updateSubFlags(stubFlags);
	application_handle = 35;
	status = APPMGR_Client_AppUninstall (requestId, application_handle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_IPC_ERROR);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 2000);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 35);
	

	/*success- remove in progress.*/
	stubFlags.IPCClient_SendMsg_status = OK;	
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppUninstall (requestId, application_handle);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 2000);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 35);

	test_APPMGR_Internal_Client_AppUninstallResponse();
}

static void test_APPMGR_Internal_Client_AppUninstallResponse()
{
	STATUS status = OK;
	APPMGR_ApplicationHandle application_handle = 0;
	APPMGR_Client_ApplicationInfo *clientInfo;
	ULONG requestId = 2000;
	StubFlags stubFlags;
	uint8_t pl;
	APPMGR_Request_Reply_Data replyData;

	memset(&stubFlags,0,sizeof(StubFlags));
	updateSubFlags(stubFlags);
	clientInfo = malloc(sizeof(APPMGR_Client_ApplicationInfo)); 
	memset(clientInfo,0,sizeof(APPMGR_Client_ApplicationInfo));
	
	test_set_f_clientInfo_list_initialized(TRUE);

	/*server returns error status*/
	application_handle = 35;
	stubFlags.IPCUtil_DeserializeUint32[0] = requestId;//reqid
	stubFlags.IPCUtil_DeserializeUint32[1] = application_handle;//handle
	stubFlags.IPCUtil_DeserializeUint32[2] = ERROR;//status
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	updateSubFlags(stubFlags);
	
	status = APPMGR_Internal_Client_AppUninstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, ERROR);
	CU_ASSERT_EQUAL(ERROR, replyData.status);
	CU_ASSERT_EQUAL(application_handle, replyData.appHandle);
	CU_ASSERT_EQUAL(requestId, replyData.requestId);

	/*remove from dlist fails.*/
	application_handle = 10023;
	stubFlags.IPCUtil_DeserializeUint32[1] = application_handle;
	stubFlags.IPCUtil_DeserializeUint32[2] = OK;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = clientInfo;
	clientInfo->application_handle = application_handle;
	stubFlags.SYSTEMUTIL_DLIST_Remove_status = SYSTEMUTIL_STATUS_FAILED;
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_Client_AppUninstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, ERROR);
	CU_ASSERT_EQUAL(ERROR, replyData.status);
	CU_ASSERT_EQUAL(application_handle, replyData.appHandle);
	CU_ASSERT_EQUAL(requestId, replyData.requestId);
	
	/*success*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	clientInfo->application_handle = 10024;
	stubFlags.SYSTEMUTIL_DLIST_Remove_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.SYSTEMUTIL_DLIST_NodeDestroy_status = SYSTEMUTIL_STATUS_OK;
	stubFlags.IPCUtil_DeserializeUint32[1] = application_handle;
	stubFlags.IPCUtil_DeserializeUint32[2] = OK;
	
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_Client_AppUninstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(OK, replyData.status);
	CU_ASSERT_EQUAL(application_handle, replyData.appHandle);
	CU_ASSERT_EQUAL(requestId, replyData.requestId);

	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
	
	updateSubFlags(stubFlags);
	status = APPMGR_Internal_Client_AppUninstallResponse(&pl,&replyData);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(OK, replyData.status);
	CU_ASSERT_EQUAL(application_handle, replyData.appHandle);
	CU_ASSERT_EQUAL(requestId, replyData.requestId);

}

static void test_APPMGR_Client_AppGetRuntimeInfo()
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	APPMGR_ApplicationRuntimeInfo clientInfo;
	
	StubFlags stubFlags;
	memset(&stubFlags,0,sizeof(StubFlags));
	
	updateSubFlags(stubFlags);
	test_set_f_clientInfo_list_initialized(FALSE);

	/*application_info == NULL*/
	status = APPMGR_Client_AppGetRuntimeInfo(application_handle, NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	
	/*application_handle == 0U*/
	status = APPMGR_Client_AppGetRuntimeInfo(application_handle, &clientInfo);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	
	/*application_handle == APPMGR_OBJECT_ILLEGAL_HANDLE*/
	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetRuntimeInfo(application_handle, &clientInfo);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	
	/*ipcStatus != OK*/
	application_handle = 2431;
	status = APPMGR_Client_AppGetRuntimeInfo(application_handle, &clientInfo);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_IPC_ERROR);
	
	/*success*/
	application_handle = 2431;
	stubFlags.IPCClient_SendSyncMsg = true;
	stubFlags.IPCUtil_DeserializeUint32[0] = ApplicationStateStopped;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetRuntimeInfo(application_handle, &clientInfo);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(clientInfo.state, ApplicationStateStopped);
}

static void test_APPMGR_Internal_getCachedAppInfo()
{
	APPMGR_ApplicationHandle handle = 0U;
	StubFlags stubFlags;
	ApplicationInfo *appInfo, listAppInfo;
	APPMGR_Client_ApplicationInfo clientInfo;
	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&clientInfo,0,sizeof(APPMGR_Client_ApplicationInfo));
	memset(&listAppInfo,0,sizeof(ApplicationInfo));
	
	updateSubFlags(stubFlags);
	test_set_f_clientInfo_list_initialized(FALSE);
	
	/*list not yet initialized.*/
	appInfo = APPMGR_Internal_getCachedAppInfo(49U);
	CU_ASSERT_PTR_NULL(appInfo);

	/*invalid app handle.*/
	test_set_f_clientInfo_list_initialized(TRUE);
	appInfo = APPMGR_Internal_getCachedAppInfo(0);
	CU_ASSERT_PTR_NULL(appInfo);
	appInfo = APPMGR_Internal_getCachedAppInfo(APPMGR_OBJECT_ILLEGAL_HANDLE);
	CU_ASSERT_PTR_NULL(appInfo);
	
	/*not found in list.*/
	appInfo = APPMGR_Internal_getCachedAppInfo(49U);
	CU_ASSERT_PTR_NULL(appInfo);

	/*success.*/
	clientInfo.application_handle = 49U;
	clientInfo.appInfo = &listAppInfo;
	listAppInfo.appID = 1;
	stubFlags.SYSTEMUTIL_DLIST_Find_info = &clientInfo;
	stubFlags.SYSTEMUTIL_DLIST_NodeGet_info = &clientInfo;
	updateSubFlags(stubFlags);
	
	appInfo = APPMGR_Internal_getCachedAppInfo(49U);
	CU_ASSERT_PTR_NOT_NULL(appInfo);
	if(appInfo != NULL){
		CU_ASSERT_EQUAL(appInfo->appID, 1);
	}
	
}

