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
#include "appinfo.h"
#include "datasource.h"

#include "applifecycle_rpc_client.h"
#include "appmgr_client_internal.h"
#include "generic_stubs.h"
#include "applifecycle_storage_stubs.h"

static void Cunit_applifecycle_storage_test_suite_ParamValidate(void);

static void test_APPMGR_Server_AppInstall(void);

static void test_APPMGR_Server_AppUninstall(void);

static void test_APPMGR_Server_AppGetRuntimeInfo(void);

static void test_APPMGR_Internal_notifyClient(void);

int Cunit_applifecycle_storage_init_suite(void);
int Cunit_applifecycle_storage_clean_suite(void);

STATUS f_APPMGR_Internal_AppInstall_status = ERROR;
STATUS f_APPMGR_Internal_AppUninstall_status = ERROR;
APPMGR_ApplicationRuntimeInfo f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo;
STATUS f_APPMGR_Internal_AppGetRuntimeInfo_status = ERROR;

void CUNIT_Test_AppLifeCycle()
{
	CU_initialize_registry();
	Cunit_applifecycle_storage_test_suite_ParamValidate();
	CU_set_output_filename("applifecycle_storage_server");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static void Cunit_applifecycle_storage_test_suite_ParamValidate()
{
	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_applifecycle_storage_init_suite, Cunit_applifecycle_storage_clean_suite);

	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Server_AppInstall", test_APPMGR_Server_AppInstall);

	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Server_AppUninstall", test_APPMGR_Server_AppUninstall);

	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Server_AppGetRuntimeInfo", test_APPMGR_Server_AppGetRuntimeInfo);

	test_handle = CU_add_test(suite_handle,"ParamValid_APPMGR_Internal_notifyClient",test_APPMGR_Internal_notifyClient);

}

/*handle_APPMGR_RPC_MSG_ID_APPLICATION_CREATE unit test*/
static void test_APPMGR_Server_AppInstall()
{
	uint8_t pl;
	StubFlags stubFlags;
	memset(&stubFlags,0,sizeof(StubFlags));

	stubFlags.IPCUtil_DeserializeUint32[0] = 1000;
	stubFlags.IPCUtil_DeserializeUint32[1] = 0;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Server_AppInstall 1\n");
	/*string length not specified*/
	APPMGR_Server_AppInstall(&pl);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 1000);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 0);

	/*malloc fails*/
	stubFlags.IPCUtil_DeserializeUint32[1] = 100;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppInstall 2\n");
	APPMGR_Server_AppInstall(&pl);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 1000);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 0);
	
	/*internal install*/
	stubFlags.APIMalloc = true;
	stubFlags.IPCUtil_DeSerializeString = "http://ipaddr/somepath/app.crx";
	stubFlags.IPCUtil_DeserializeUint32[1] = strlen(stubFlags.IPCUtil_DeSerializeString)+1;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppInstall 3\n");
	APPMGR_Server_AppInstall(&pl);
//	CU_ASSERT_EQUAL(getU32SearializedValue(0), 1000);
//	CU_ASSERT_EQUAL(getU32SearializedValue(1), 31);

}

static void test_APPMGR_Server_AppUninstall()
{
	uint8_t pl;
	StubFlags stubFlags;
	ULONG requestId = 4000;
	memset(&stubFlags,0,sizeof(StubFlags));
	f_APPMGR_Internal_AppUninstall_status = ERROR;


	/*invalid handle 0*/
	stubFlags.IPCUtil_DeserializeUint32[0] = requestId;
	stubFlags.IPCUtil_DeserializeUint32[1] = 0;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppUninstall 1\n");
	APPMGR_Server_AppUninstall(&pl);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), requestId);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 0);
	CU_ASSERT_EQUAL(getU32SearializedValue(2), ERROR);

	/*invalid handle APPMGR_OBJECT_ILLEGAL_HANDLE*/
	stubFlags.IPCUtil_DeserializeUint32[0] = requestId;
	stubFlags.IPCUtil_DeserializeUint32[1] = APPMGR_OBJECT_ILLEGAL_HANDLE;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppUninstall 2\n");
	APPMGR_Server_AppUninstall(&pl);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), requestId);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), APPMGR_OBJECT_ILLEGAL_HANDLE);
	CU_ASSERT_EQUAL(getU32SearializedValue(2), ERROR);

	/*success*/
	stubFlags.IPCUtil_DeserializeUint32[0] = requestId;
	stubFlags.IPCUtil_DeserializeUint32[1] = 145;
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	f_APPMGR_Internal_AppUninstall_status = OK;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppUninstall 3\n");
	APPMGR_Server_AppUninstall(&pl);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), requestId);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 145);
	CU_ASSERT_EQUAL(getU32SearializedValue(2), OK);

}

static void test_APPMGR_Server_AppGetRuntimeInfo()
{
	uint8_t pl;
	IPCUtil_Message msg;
	
	msg.msg_id = malloc(sizeof(uint32_t));
	*(msg.msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_RUNTIME_INFO;
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));

	updateSubFlags(stubFlags);
	f_APPMGR_Internal_AppGetRuntimeInfo_status = ERROR;
	memset(&f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo,0,sizeof(APPMGR_ApplicationRuntimeInfo));

	/*appmgr internal error.*/
	printf("test_APPMGR_Server_AppGetRuntimeInfo 1\n");
	APPMGR_Server_AppGetRuntimeInfo(&pl, &msg);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), ERROR);
	
	/*success*/
	stubFlags.IPCUtil_DeserializeUint32_index = 0;
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	f_APPMGR_Internal_AppGetRuntimeInfo_status = OK;
	f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.has_focus = FALSE;
	f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.state = ApplicationStateStopped;
	f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.visibility = ApplicationVisibilityHidden;

	updateSubFlags(stubFlags);
	printf("test_APPMGR_Server_AppGetRuntimeInfo 2\n");
	APPMGR_Server_AppGetRuntimeInfo(&pl, &msg);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), OK);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), ApplicationStateStopped);
	CU_ASSERT_EQUAL(getU32SearializedValue(2), ApplicationVisibilityHidden);
	CU_ASSERT_EQUAL(getU32SearializedValue(3), FALSE);

	free(msg.msg_id);
}

static void test_APPMGR_Internal_notifyClient()
{
	StubFlags stubFlags;	
	ApplicationInfo appInfo;

	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));

	updateSubFlags(stubFlags);

	printf("test_APPMGR_Internal_notifyClient 1\n");
	/*status ERROR*/
	APPMGR_Internal_notifyClient(ERROR,NULL,100U,1U);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 100U);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 0U);
	
	/*status OK, serialization error*/
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	stubFlags.AppInfo_Serialize_status = ERROR;
	appInfo.providerID = 1;
	appInfo.appID = 120;
	
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Internal_notifyClient 2\n");
	APPMGR_Internal_notifyClient(OK,&appInfo,100U,1U);
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 100U);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 0U);
	
	/*status OK, serialization OK*/
	stubFlags.IPCUtil_SerializeUint32_index = 0;
	stubFlags.AppInfo_Serialize_status = OK;
	stubFlags.AppInfo_Serialize_data = malloc(sizeof(ApplicationInfo));
	memset(stubFlags.AppInfo_Serialize_data,0,sizeof(ApplicationInfo));
	stubFlags.AppInfo_Serialize_length = sizeof(ApplicationInfo);
	stubFlags.IPCUtil_SerializeData_len = sizeof(ApplicationInfo);
	stubFlags.IPCUtil_SerializeData_value = stubFlags.AppInfo_Serialize_data;
	appInfo.providerID = 0;
	appInfo.appID = 1;
	
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Internal_notifyClient 3\n");
	APPMGR_Internal_notifyClient(OK,&appInfo,100U,1U);
	
	CU_ASSERT_EQUAL(getU32SearializedValue(0), 100U);
	CU_ASSERT_EQUAL(getU32SearializedValue(1), 1U);
}

/*stubs*/

STATUS APPMGR_Internal_AppInstall(uint8_t *url, ULONG requestId)
{
	return f_APPMGR_Internal_AppInstall_status;
}

STATUS APPMGR_Internal_AppUninstall(ULONG appHandle, ULONG requestId)
{
	return f_APPMGR_Internal_AppUninstall_status;
}

STATUS APPMGR_Internal_AppGetRuntimeInfo(ULONG appHandle, APPMGR_ApplicationRuntimeInfo* appRuntimeInfo)
{
	if(appRuntimeInfo != NULL)
	{
		appRuntimeInfo->has_focus = f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.has_focus;
		appRuntimeInfo->state = f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.state;
		appRuntimeInfo->visibility = f_APPMGR_Internal_AppGetRuntimeInfo_runtimeinfo.visibility;
	}
	
	return f_APPMGR_Internal_AppGetRuntimeInfo_status;
}


