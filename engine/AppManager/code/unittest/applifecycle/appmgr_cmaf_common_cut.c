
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
#include "appmgr_cmaf_common_stubs.h"
#include "generic_stubs.h"

static void test_APPMGR_Client_AppSetIntegerProperty(void);
static void test_APPMGR_Client_AppSetStringProperty(void);
static void test_APPMGR_Client_AppParamCreate(void);
static void test_APPMGR_Client_AppParamDelete(void);
static void test_APPMGR_Client_AppGetStringProperty(void);
static void test_APPMGR_Client_AppGetIntProperty(void);
static void test_APPMGR_Client_AppGetPrivateData(void);
static void test_CMAFRequestHandler_functionality(void);
static void test_APPMGR_Client_AppGetPrimaryKeyCount(void);
static void test_APPMGR_Client_AppGetAllPrimaryKeys(void);
static void test_APPMGR_Client_AppGetSecondaryKeyCount(void);
static void test_APPMGR_Client_AppGetAllSecondaryKeys(void);

static void Cunit_applifecycle_storage_test_suite_ParamValidate(void);

int Cunit_applifecycle_storage_init_suite(void);
int Cunit_applifecycle_storage_clean_suite(void);
static void callback_test_function(APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *reply_data);

void CUNIT_Test_AppLifeCycle()
{
	CU_initialize_registry();
	Cunit_applifecycle_storage_test_suite_ParamValidate();
	CU_set_output_filename("appmgr_cmaf_common");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static void Cunit_applifecycle_storage_test_suite_ParamValidate()
{
	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_applifecycle_storage_init_suite, Cunit_applifecycle_storage_clean_suite);

	/*test_APPMGR_Client_AppSetIntegerProperty*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppSetIntegerProperty", test_APPMGR_Client_AppSetIntegerProperty);
	
	/*test_APPMGR_Client_AppSetStringProperty*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppSetStringProperty", test_APPMGR_Client_AppSetStringProperty);
	
	/*test_APPMGR_Client_AppParamCreate*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppParamCreate", test_APPMGR_Client_AppParamCreate);
	
	/*test_APPMGR_Client_AppParamDelete*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppParamDelete", test_APPMGR_Client_AppParamDelete);

	/*test_APPMGR_Client_AppGetStringProperty*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetStringProperty", test_APPMGR_Client_AppGetStringProperty);
	
	/*test_APPMGR_Client_AppGetIntProperty*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetIntProperty", test_APPMGR_Client_AppGetIntProperty);
	
	/*test_APPMGR_Client_AppGetPrivateData*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetPrivateData", test_APPMGR_Client_AppGetPrivateData);
	
	/*test_CMAFRequestHandler_functionality*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_CMAFRequestHandler_functionality", test_CMAFRequestHandler_functionality);

	/*test_APPMGR_Client_AppGetPrimaryKeyCount*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetPrimaryKeyCount", test_APPMGR_Client_AppGetPrimaryKeyCount);
	
	/*test_APPMGR_Client_AppGetAllPrimaryKeys*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetAllPrimaryKeys", test_APPMGR_Client_AppGetAllPrimaryKeys);

	/*test_APPMGR_Client_AppGetSecondaryKeyCount*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetSecondaryKeyCount", test_APPMGR_Client_AppGetSecondaryKeyCount);

	/*test_APPMGR_Client_AppGetAllSecondaryKeys*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_APPMGR_Client_AppGetAllSecondaryKeys", test_APPMGR_Client_AppGetAllSecondaryKeys);
	
}


static void test_APPMGR_Client_AppSetIntegerProperty()
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params;
       APPMGR_Application_DataPropId propId;
       LONG property;
	APPMGR_Param_Bag paramBag = {APPTYPE_UNKNOWN,0U};
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Client_AppSetIntegerProperty 1\n");

	/*invalid param handle*/
	status = APPMGR_Client_AppSetIntegerProperty(0, 0, 0);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*not able to get object from param*/
	params = 5;
	stubFlags.SYSTEMUTIL_HDL_IsValidHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetIntegerProperty 2\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*param bag is null*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_status = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetIntegerProperty 3\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*property id invalid*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param= &paramBag;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetIntegerProperty 4\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*property value invalid*/
	propId = APPMGR_Application_DataPropId_Int_ApplicationType;
	property = APPTYPE_UNKNOWN;
	printf("test_APPMGR_Client_AppSetIntegerProperty 5\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*unlock handle fails*/
	property = APPTYPE_HTML;
	printf("test_APPMGR_Client_AppSetIntegerProperty 6\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	stubFlags.SYSTEMUTIL_HDL_UnlockHandle= true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetIntegerProperty 7\n");
	status = APPMGR_Client_AppSetIntegerProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(paramBag.applicationType, APPTYPE_HTML);
}

static void test_APPMGR_Client_AppSetStringProperty()
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params;
       APPMGR_Application_DataPropId propId;
       SYSTEMSTRING_Handle property;
	SYSTEMSTRING_Handle propertyValue;
	APPMGR_Param_Bag paramBag = {APPTYPE_UNKNOWN,0U};
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Client_AppSetStringProperty 1\n");
	/*invalid string property handle*/
	status = APPMGR_Client_AppSetStringProperty(params, propId, SYSTEMSTRING_NULL_HANDLE);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*invalid param handle*/
	params = 0;
	propId = 0;
	property = &propertyValue;
	printf("test_APPMGR_Client_AppSetStringProperty 2\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*string not clonable*/
	stubFlags.SYSTEMUTIL_HDL_IsValidHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 3\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	stubFlags.SYSTEMSTRING_IsClonable_status = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 4\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*not able to get param bag*/
	stubFlags.SYSTEMSTRING_IsClonable_value = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 5\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*param bag is null*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_status= true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 6\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*invalid property id*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param= &paramBag;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 7\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*param bag value already set.*/
	propId = APPMGR_Application_DataPropId_SystemString_ApplicationBundleUrl;
	paramBag.BundleURL = property;
	printf("test_APPMGR_Client_AppSetStringProperty 8\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*error in cloning*/
	paramBag.BundleURL = SYSTEMSTRING_NULL_HANDLE;
	printf("test_APPMGR_Client_AppSetStringProperty 9\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*not able to unlock handle*/
	stubFlags.SYSTEMSTRING_Clone = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 10\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	paramBag.BundleURL = SYSTEMSTRING_NULL_HANDLE;
	stubFlags.SYSTEMUTIL_HDL_UnlockHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppSetStringProperty 11\n");
	status = APPMGR_Client_AppSetStringProperty(params, propId, property);
	CU_ASSERT_EQUAL(status, OK);
}

static void test_APPMGR_Client_AppParamCreate()
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params;
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Client_AppParamCreate 1\n");
	/*NULL handle*/
	status = APPMGR_Client_AppParamCreate(NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppParamCreate 2\n");
	/*malloc fails*/
	status = APPMGR_Client_AppParamCreate(&params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*system util create handle fails*/
	stubFlags.APIMalloc= true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamCreate 3\n");
	status = APPMGR_Client_AppParamCreate(&params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	stubFlags.SYSTEMUTIL_HDL_Create = 15;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamCreate 4\n");
	status = APPMGR_Client_AppParamCreate(&params);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(params, stubFlags.SYSTEMUTIL_HDL_Create);
	
}

static void test_APPMGR_Client_AppParamDelete()
{
	STATUS status = OK;
	APPMGR_ApplicationParametersHandle params;
	APPMGR_Param_Bag *paramBag = NULL;
	int junkValue;
	StubFlags stubFlags;	
	memset(&stubFlags,0,sizeof(StubFlags));
	
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Client_AppParamDelete 1\n");
	/*invalid handle*/
	status = APPMGR_Client_AppParamDelete(NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*cannot get object from handle*/
	stubFlags.SYSTEMUTIL_HDL_IsValidHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 2\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*param bag is empty*/
	stubFlags.SYSTEMUTIL_HDL_LockHandle_status = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 3\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

/*must keep re-allocating paramBag as it gets freed up!*/

	/*param bundle url is not set*/
	paramBag = malloc(sizeof(APPMGR_Param_Bag));
	paramBag->BundleURL = SYSTEMSTRING_NULL_HANDLE;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = paramBag;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 4\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*system string destroy fails*/
	paramBag = malloc(sizeof(APPMGR_Param_Bag));
	paramBag->BundleURL = &junkValue;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = paramBag;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 5\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*handle unlock fails*/
	paramBag = malloc(sizeof(APPMGR_Param_Bag));
	paramBag->BundleURL = &junkValue;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = paramBag;
	stubFlags.SYSTEMSTRING_Destroy = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 6\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*handle destroy fails*/
	paramBag = malloc(sizeof(APPMGR_Param_Bag));
	paramBag->BundleURL = &junkValue;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = paramBag;
	stubFlags.SYSTEMUTIL_HDL_UnlockHandle = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 7\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	paramBag = malloc(sizeof(APPMGR_Param_Bag));
	paramBag->BundleURL = &junkValue;
	stubFlags.SYSTEMUTIL_HDL_LockHandle_param = paramBag;
	stubFlags.SYSTEMUTIL_HDL_Destroy = true;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppParamDelete 8\n");
	status = APPMGR_Client_AppParamDelete(params);
	CU_ASSERT_EQUAL(status, OK);

}

static void test_APPMGR_Client_AppGetStringProperty(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	APPMGR_Application_DataPropId propId = 0U;
	SYSTEMSTRING_Handle stringHandle;
	ApplicationInfo appInfo;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	
	StubFlags stubFlags;
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	
	updateCmafCommonStubFlags(cmafCmnStbs);
	updateSubFlags(stubFlags);

	printf("test_APPMGR_Client_AppGetStringProperty 1\n");
	/*invalid string handle*/
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetStringProperty 2\n");
	/*invalid application_handle 0*/
	application_handle = 0U;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetStringProperty 3\n");
	/*invalid application_handle APPMGR_OBJECT_ILLEGAL_HANDLE*/
	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetStringProperty 4\n");
	/*getCachedAppClientInfo: NULL*/
	application_handle = 12543;
	propId = APPMGR_Application_DataPropId_SystemString_Icon_Path;	
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetStringProperty 5\n");
	/*invalid propId*/
	propId = APPMGR_Application_DataPropId_UNDEF;
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetStringProperty 6\n");
	/*invalid APPMGR_Application_DataPropId_SystemString_Icon_Path, string is null*/
	appInfo.editorialData.numIconInfos = 0;
	appInfo.editorialData.IconInfos[0].location = NULL;
	propId = APPMGR_Application_DataPropId_SystemString_Icon_Path;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetStringProperty 7\n");
	/*invalid APPMGR_Application_DataPropId_SystemString_ApplicationVersion, SYSTEMSTRING_Create fails*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.editorialData.numNameInfos = 1;
	appInfo.editorialData.names[0].name = "name";
	propId = APPMGR_Application_DataPropId_SystemString_ApplicationName;
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_FAILED;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetStringProperty 8\n");
	/*APPMGR_Application_DataPropId_SystemString_ApplicationVersion success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.version = "1";
	propId = APPMGR_Application_DataPropId_SystemString_ApplicationVersion;
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_APPMGR_Client_AppGetStringProperty 9\n");
	/*APPMGR_Application_DataPropId_SystemString_Icon_Path success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.editorialData.numIconInfos = 1;
	appInfo.editorialData.IconInfos[0].location = "location";
	propId = APPMGR_Application_DataPropId_SystemString_Icon_Path;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_APPMGR_Client_AppGetStringProperty 10\n");
	/*APPMGR_Application_DataPropId_SystemString_RootPath success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.signallingData.transportData.rootDir = "root path";
	propId = APPMGR_Application_DataPropId_SystemString_RootPath;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_APPMGR_Client_AppGetStringProperty 11\n");
	/*APPMGR_Application_DataPropId_SystemString_StartObject success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.signallingData.transportData.startObject = "start obj";
	propId = APPMGR_Application_DataPropId_SystemString_StartObject;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_APPMGR_Client_AppGetStringProperty 12\n");
	/*APPMGR_Application_DataPropId_SystemString_BaseURI success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.signallingData.transportData.URI= "uri";
	propId = APPMGR_Application_DataPropId_SystemString_BaseURI;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	printf("test_APPMGR_Client_AppGetStringProperty 13\n");
	/*APPMGR_Application_DataPropId_SystemString_AppDescription success*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.editorialData.numDescInfos = 1;
	appInfo.editorialData.descriptions[0].desc = "app description....";
	propId = APPMGR_Application_DataPropId_SystemString_AppDescription;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);

	appInfo.editorialData.numDescInfos = 0;
	appInfo.editorialData.descriptions[0].desc = NULL;
	propId = APPMGR_Application_DataPropId_SystemString_AppDescription;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetStringProperty 14\n");
	/*invalid id*/
	propId = APPMGR_Application_DataPropId_Int_AppID;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*name not available.*/
	memset(&appInfo,0,sizeof(ApplicationInfo));
	propId = APPMGR_Application_DataPropId_SystemString_ApplicationName;
	status = APPMGR_Client_AppGetStringProperty(application_handle,propId,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

}

static void test_APPMGR_Client_AppGetIntProperty(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	APPMGR_Application_DataPropId propId = 0U;
	ApplicationInfo appInfo;
	uint32_t value = 0U;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	
	updateCmafCommonStubFlags(cmafCmnStbs);
	
	printf("test_APPMGR_Client_AppGetIntProperty 1\n");
	/*invalid string handle*/
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetIntProperty 2\n");
	/*invalid application_handle 0*/
	application_handle = 0U;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetIntProperty 3\n");
	/*invalid application_handle APPMGR_OBJECT_ILLEGAL_HANDLE*/
	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetIntProperty 4\n");
	/*getCachedAppClientInfo: NULL*/
	application_handle = 12543;
	propId = APPMGR_Application_DataPropId_Int_AppID;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetIntProperty 5\n");
	/*APPMGR_Application_DataPropId_Int_AppID*/
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	updateCmafCommonStubFlags(cmafCmnStbs);
	appInfo.appID = 1U;
	propId = APPMGR_Application_DataPropId_Int_AppID;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(value, 1U);

	printf("test_APPMGR_Client_AppGetIntProperty 6\n");
	/*APPMGR_Application_DataPropId_Int_ProviderID*/
	appInfo.providerID = 11U;
	propId = APPMGR_Application_DataPropId_Int_ProviderID;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(value, 11U);

	printf("test_APPMGR_Client_AppGetIntProperty 7\n");
	/*APPMGR_Application_DataPropId_Int_DownloadState*/
	appInfo.downLoadState = DOWNLOAD_FINISHED;
	propId = APPMGR_Application_DataPropId_Int_DownloadState;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(value, DOWNLOAD_FINISHED);

	printf("test_APPMGR_Client_AppGetIntProperty 8\n");
	/*APPMGR_Application_DataPropId_Int_ApplicationType*/
	appInfo.type = APPTYPE_UNKNOWN;
	propId = APPMGR_Application_DataPropId_Int_ApplicationType;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(value, APPTYPE_UNKNOWN);

	printf("test_APPMGR_Client_AppGetIntProperty 9\n");
	/*APPMGR_Application_DataPropId_SystemString_ApplicationName*/
	propId = APPMGR_Application_DataPropId_SystemString_ApplicationName;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetIntProperty 10\n");
	/*APPMGR_Application_DataPropId_Int_DownloadState*/
	appInfo.signallingData.transportData.protocol = PROTOCOL_HTTP;
	propId = APPMGR_Application_DataPropId_Int_TransportProtocol;
	status = APPMGR_Client_AppGetIntProperty(application_handle,propId,&value);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(value, PROTOCOL_HTTP);

}

static void test_APPMGR_Client_AppGetPrivateData(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	SYSTEMSTRING_Handle stringHandle, pKey, sKey;
	ApplicationInfo appInfo;
	ULONG assumedValidPKHandle = 0U, assumedValidSKHandle = 1U;
	
	StubFlags stubFlags;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	AppPrivateDataDesc pDataDesc;
	UBYTE *namesArr[2], *valuesArr[2];
	UBYTE *pkName = "pkey1", *skName = "skey1";
	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	memset(&pDataDesc,0,sizeof(AppPrivateDataDesc));
	
	updateSubFlags(stubFlags);
	updateCmafCommonStubFlags(cmafCmnStbs);

	printf("test_APPMGR_Client_AppGetPrivateData 1\n");
	/*invalid string handle*/
	pKey = SYSTEMSTRING_NULL_HANDLE;
	sKey = SYSTEMSTRING_NULL_HANDLE;
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	pKey = (SYSTEMSTRING_Handle)&assumedValidPKHandle;
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetPrivateData 2\n");
	/*invalid application_handle 0*/
	application_handle = 0U;
	sKey = (SYSTEMSTRING_Handle)&assumedValidSKHandle;
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetPrivateData 3\n");
	/*invalid application_handle APPMGR_OBJECT_ILLEGAL_HANDLE*/
	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*get cached appinfo error*/
	printf("test_APPMGR_Client_AppGetPrivateData 4\n");
	application_handle = 49U;
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*no private data*/
	printf("test_APPMGR_Client_AppGetPrivateData 5\n");
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	/*primary key read*/
	/*SYSTEMSTRING_GetByteLength error*/
	printf("test_APPMGR_Client_AppGetPrivateData 6\n");
	appInfo.signallingData.numPrivateData = 1;
	appInfo.signallingData.privateData = &pDataDesc;
	pDataDesc.PrimaryKey = "pKey";
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[assumedValidPKHandle] = 0U;
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[assumedValidPKHandle] = SYSTEMSTRING_STATUS_FAILED;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	
	/*SYSTEMSTRING_GetByteLength 0 length*/
	printf("test_APPMGR_Client_AppGetPrivateData 7\n");
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[assumedValidPKHandle] = SYSTEMSTRING_STATUS_OK;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*malloc*/
	printf("test_APPMGR_Client_AppGetPrivateData 8\n");
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[assumedValidPKHandle] = strlen(pkName);
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*SYSTEMSTRING_GetBytes error*/
	printf("test_APPMGR_Client_AppGetPrivateData 9\n");
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[assumedValidPKHandle] = SYSTEMSTRING_STATUS_FAILED;
	cmafCmnStbs.SYSTEMSTRING_GetBytes[assumedValidPKHandle] = NULL;
	updateCmafCommonStubFlags(cmafCmnStbs);
	stubFlags.APIMalloc = TRUE;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*0 bytes read*/
	printf("test_APPMGR_Client_AppGetPrivateData 10\n");
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[assumedValidPKHandle] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes[assumedValidPKHandle] = pkName;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[assumedValidPKHandle] = 0U;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	/*success*/
	printf("test_APPMGR_Client_AppGetPrivateData 11\n");
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[assumedValidPKHandle] = strlen(pkName);
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*secondary key read*/
	printf("test_APPMGR_Client_AppGetPrivateData 12\n");
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[assumedValidSKHandle] = 0U;
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[assumedValidSKHandle] = SYSTEMSTRING_STATUS_FAILED;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	/*requested primary key not available*/
	printf("test_APPMGR_Client_AppGetPrivateData 13\n");
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[assumedValidSKHandle] = strlen(skName);
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[assumedValidSKHandle] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[assumedValidSKHandle] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes[assumedValidSKHandle] = skName;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[assumedValidSKHandle] = strlen(skName);
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	/*requested secondary key not available*/
	printf("test_APPMGR_Client_AppGetPrivateData 14\n");
	pDataDesc.PrimaryKey = pkName;
	pDataDesc.numAttributes = 2;
	pDataDesc.name = namesArr;
	pDataDesc.value = valuesArr;

	namesArr[0] = "skey";
	namesArr[1] = "skey2";
	valuesArr[0] = "val1";
	valuesArr[1] = "val2";
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	/*SYSTEMSTRING_Create error*/
	namesArr[0] = skName;
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_FAILED;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppGetPrivateData 15\n");
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, ERROR);

	/*success*/
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	updateSubFlags(stubFlags);
	printf("test_APPMGR_Client_AppGetPrivateData 16\n");
	status = APPMGR_Client_AppGetPrivateData(application_handle,pKey,sKey,&stringHandle);
	CU_ASSERT_EQUAL(status, OK);
	
}

void test_CMAFRequestHandler_functionality(void)
{
	APPMGR_Request_Reply_Data rrData;

	memset(&rrData,0,sizeof(APPMGR_Request_Reply_Data));
	printf("test_CMAFRequestHandler_functionality 1\n");
	APPMGR_Client_RegisterCMAFRequestHandler(0U, (APPMGR_CMAF_REQUEST_HANDLER)callback_test_function);

	rrData.requestId = 1;
	rrData.appHandle = 50;
	rrData.status = OK;

	/*APPMGR_Internal_SendCMAFRequestStatus: invalid*/
	printf("test_CMAFRequestHandler_functionality 2\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Invalid_Request, &rrData);
	printf("test_CMAFRequestHandler_functionality 3\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, 200, &rrData);

	/*APPMGR_Internal_SendCMAFRequestStatus: APPMGR_CMAF_Launch_Request*/
	rrData.requestId = 2;
	rrData.appHandle = 51;
	rrData.status = OK;
	
	printf("test_CMAFRequestHandler_functionality 4\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Launch_Request, &rrData);
	printf("test_CMAFRequestHandler_functionality 5\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Launch_Request, NULL);
	
	/*APPMGR_Internal_SendCMAFRequestStatus: APPMGR_CMAF_Destroy_Request*/
	rrData.requestId = 3;
	rrData.appHandle = 52;
	rrData.status = ERROR;
	printf("test_CMAFRequestHandler_functionality 6\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Destroy_Request, &rrData);
	/*APPMGR_Internal_SendCMAFRequestStatus: APPMGR_CMAF_Install_Request*/
	rrData.requestId = 4;
	rrData.appHandle = 53;
	rrData.status = OK;
	printf("test_CMAFRequestHandler_functionality 7\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Install_Request, &rrData);
	/*APPMGR_Internal_SendCMAFRequestStatus: APPMGR_CMAF_Uninstall_Request*/
	rrData.requestId = 5;
	rrData.appHandle = 54;
	rrData.status = ERROR;
	printf("test_CMAFRequestHandler_functionality 8\n");
	APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Uninstall_Request, &rrData);
}

static void callback_test_function(APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *reply_data)
{
	printf("callback_test_function type [%u], data ptr[0x%x]\n",cmaf_req_type,reply_data);
	switch(cmaf_req_type)
	{
		case APPMGR_CMAF_Launch_Request:
			if(reply_data)
			{
				CU_ASSERT_EQUAL(reply_data->requestId, 2)
				CU_ASSERT_EQUAL(reply_data->appHandle, 51)
				CU_ASSERT_EQUAL(reply_data->status, OK)
			}
			else
			{
				CU_ASSERT_PTR_NOT_NULL(reply_data);/*NULL data is not expected.*/
			}
			break;
		case APPMGR_CMAF_Destroy_Request:
			if(reply_data)
			{
				CU_ASSERT_EQUAL(reply_data->requestId, 3)
				CU_ASSERT_EQUAL(reply_data->appHandle, 52)
				CU_ASSERT_EQUAL(reply_data->status, ERROR)
			}
			else
			{
				CU_ASSERT_PTR_NOT_NULL(reply_data);
			}
			break;
		case APPMGR_CMAF_Install_Request:
			if(reply_data)
			{
				CU_ASSERT_EQUAL(reply_data->requestId, 4)
				CU_ASSERT_EQUAL(reply_data->appHandle, 53)
				CU_ASSERT_EQUAL(reply_data->status, OK)
			}
			else
			{
				CU_ASSERT_PTR_NOT_NULL(reply_data);
			}
			break;
		case APPMGR_CMAF_Uninstall_Request:
			if(reply_data)
			{
				CU_ASSERT_EQUAL(reply_data->requestId, 5)
				CU_ASSERT_EQUAL(reply_data->appHandle, 54)
				CU_ASSERT_EQUAL(reply_data->status, ERROR)
			}
			else
			{
				CU_ASSERT_PTR_NOT_NULL(reply_data);
			}
			break;
		default:
				CU_ASSERT_EQUAL(0, 1); /*this is intentional, if a new request/response is added the testcase should be updated.*/
	}
}

static void test_APPMGR_Client_AppGetPrimaryKeyCount(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	ApplicationInfo appInfo;
	ULONG count = 120;
	
	StubFlags stubFlags;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	AppPrivateDataDesc pDataDesc[1];

	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	
	updateSubFlags(stubFlags);
	updateCmafCommonStubFlags(cmafCmnStbs);

	printf("test_APPMGR_Client_AppGetPrimaryKeyCount 1\n");
	/*invalid app handle*/
	status = APPMGR_Client_AppGetPrimaryKeyCount(0,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetPrimaryKeyCount(application_handle,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetPrimaryKeyCount 2\n");
	/*invalid count*/
	application_handle = 14532;
	status = APPMGR_Client_AppGetPrimaryKeyCount(application_handle,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetPrimaryKeyCount 3\n");
	/*null appinfo*/
	status = APPMGR_Client_AppGetPrimaryKeyCount(application_handle,&count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetPrimaryKeyCount 4\n");
	/*no private data*/
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	appInfo.signallingData.numPrivateData = 0;
	appInfo.signallingData.privateData = NULL;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetPrimaryKeyCount(application_handle,&count);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(count, 0);

	printf("test_APPMGR_Client_AppGetPrimaryKeyCount 5\n");
	/*success*/
	appInfo.signallingData.numPrivateData = 1;
	appInfo.signallingData.privateData = pDataDesc;
	status = APPMGR_Client_AppGetPrimaryKeyCount(application_handle,&count);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(count, 1);

}

static void test_APPMGR_Client_AppGetAllPrimaryKeys(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	SYSTEMSTRING_Handle stringHandles[10];
	ApplicationInfo appInfo;
	ULONG assumedValidPKHandle = 0U, assumedValidSKHandle = 1U;
	
	StubFlags stubFlags;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	AppPrivateDataDesc pDataDesc[10];
	UBYTE namesArr[10];
	ULONG count = 0;
	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	memset(pDataDesc,0,sizeof(AppPrivateDataDesc)*10);
	memset(stringHandles,0,sizeof(SYSTEMSTRING_Handle)*10);
	
	updateSubFlags(stubFlags);
	updateCmafCommonStubFlags(cmafCmnStbs);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 1\n");
	/*invalid handles*/
	application_handle = 0;
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 2\n");
	/*invalid input*/
	application_handle = 1234;
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 3\n");
	/*null appinfo*/
	count = 10;
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 4\n");
	/*no private data*/
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	appInfo.signallingData.numPrivateData = 0;
	appInfo.signallingData.privateData = NULL;
	updateCmafCommonStubFlags(cmafCmnStbs);
	
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 5\n");
	/*system string create fails*/
	appInfo.signallingData.numPrivateData = 10;
	appInfo.signallingData.privateData = pDataDesc;
	pDataDesc[0].PrimaryKey = "pk1";
	pDataDesc[1].PrimaryKey = "pk2";
	pDataDesc[2].PrimaryKey = "pk3";
	pDataDesc[3].PrimaryKey = "pk4";
	pDataDesc[4].PrimaryKey = "pk5";
	pDataDesc[5].PrimaryKey = "pk6";
	pDataDesc[6].PrimaryKey = "pk7";
	pDataDesc[7].PrimaryKey = "pk8";
	pDataDesc[8].PrimaryKey = "pk9";
	pDataDesc[9].PrimaryKey = "pk10";

	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_FAILED;
	stubFlags.SYSTEMSTRING_Create_fail_count = 0;
	updateSubFlags(stubFlags);
	
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	stubFlags.SYSTEMSTRING_Create_fail_count = 4;
	updateSubFlags(stubFlags);
	
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllPrimaryKeys 6\n");
	/*success*/
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	stubFlags.SYSTEMSTRING_Create_fail_count = 0;
	updateSubFlags(stubFlags);
	
	status = APPMGR_Client_AppGetAllPrimaryKeys(application_handle,stringHandles,count);
	CU_ASSERT_EQUAL(status, OK);

}

static void test_APPMGR_Client_AppGetSecondaryKeyCount(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	SYSTEMSTRING_Handle pKey;
	ApplicationInfo appInfo;
	ULONG assumedValidPKHandle = 0U, count = 20;
	
	StubFlags stubFlags;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	AppPrivateDataDesc pDataDesc[3];
	UBYTE *names[] = {"n1","n2","n3","n4"}, *values[] = {"v1","v2","v3","v4"};
	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	memset(pDataDesc,0,sizeof(AppPrivateDataDesc)*3);
	
	updateSubFlags(stubFlags);
	updateCmafCommonStubFlags(cmafCmnStbs);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 1\n");
	/*invalid string handle*/
	pKey = SYSTEMSTRING_NULL_HANDLE;
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 2\n");
	/*invalid app handle*/
	pKey = &assumedValidPKHandle;
	application_handle = 0;
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 3\n");
	/*invalid input*/
	application_handle = 1234;
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,NULL);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 4\n");
	/*null app info*/
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,&count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 5\n");
	/*no private data*/
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	appInfo.signallingData.numPrivateData = 0;
	appInfo.signallingData.privateData = NULL;
	updateCmafCommonStubFlags(cmafCmnStbs);
	
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,&count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 6\n");
	/*invalid primary key*/
	appInfo.signallingData.numPrivateData = 3;
	appInfo.signallingData.privateData = pDataDesc;
	pDataDesc[0].PrimaryKey = "pk1";
	pDataDesc[1].PrimaryKey = "pk2";
	pDataDesc[2].PrimaryKey = "pk3";
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[0] = 0;
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[0] = SYSTEMSTRING_STATUS_FAILED;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[0] = SYSTEMSTRING_STATUS_FAILED;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[0] = 0;
	cmafCmnStbs.SYSTEMSTRING_GetBytes[0] = NULL;
	updateCmafCommonStubFlags(cmafCmnStbs);
	
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,&count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 7\n");
	/*primary key not available*/
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[0] = strlen("pk4");
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[0] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[0] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[0] = strlen("pk4");
	cmafCmnStbs.SYSTEMSTRING_GetBytes[0] = "pk4";
	updateCmafCommonStubFlags(cmafCmnStbs);
	stubFlags.APIMalloc = true;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,&count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetSecondaryKeyCount 8\n");
	/*success*/
	cmafCmnStbs.SYSTEMSTRING_GetBytes[0] = "pk2";
	updateCmafCommonStubFlags(cmafCmnStbs);
	pDataDesc[1].numAttributes = 4;
	pDataDesc[1].name = names;
	pDataDesc[1].value = values;
	status = APPMGR_Client_AppGetSecondaryKeyCount(application_handle,pKey,&count);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(count, 4);
}

static void test_APPMGR_Client_AppGetAllSecondaryKeys(void)
{
	STATUS status = ERROR;
	APPMGR_ApplicationHandle application_handle = 0U;
	SYSTEMSTRING_Handle keyHandles[6], valueHandles[6], pKey;
	ApplicationInfo appInfo;
	ULONG assumedValidPKHandle = 0U;
	UBYTE *names[] = {"n1","n2","n3","n4","n5","n6"}, *values[] = {"v1","v2","v3","v4","v5","v6"};
	
	StubFlags stubFlags;
	CMAF_COMMON_STUB_FLAGS cmafCmnStbs;
	AppPrivateDataDesc pDataDesc[4];
	ULONG count = 0;
	
	memset(&stubFlags,0,sizeof(StubFlags));
	memset(&appInfo,0,sizeof(ApplicationInfo));
	memset(&cmafCmnStbs,0,sizeof(CMAF_COMMON_STUB_FLAGS));
	memset(pDataDesc,0,sizeof(AppPrivateDataDesc)*4);
	memset(keyHandles,0,sizeof(SYSTEMSTRING_Handle)*6);
	memset(valueHandles,0,sizeof(SYSTEMSTRING_Handle)*6);
	
	updateSubFlags(stubFlags);
	updateCmafCommonStubFlags(cmafCmnStbs);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 1\n");
	/*invalid string handle*/
	pKey = SYSTEMSTRING_NULL_HANDLE;
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 2\n");
	/*invalid app handle*/
	pKey = &assumedValidPKHandle;
	application_handle = 0;
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	application_handle = APPMGR_OBJECT_ILLEGAL_HANDLE;
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 3\n");
	/*invalid input*/
	application_handle = 1234;
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,NULL,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	count = 6;
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,NULL,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,NULL,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,NULL,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);
	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 4\n");

	/*null appinfo*/
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 5\n");
	/*no private data*/
	cmafCmnStbs.APPMGR_Internal_getCachedAppInfo_appInfo = &appInfo;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 6\n");
	/*system string read error*/
	appInfo.signallingData.numPrivateData = 4;
	appInfo.signallingData.privateData = pDataDesc;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[0] = SYSTEMSTRING_STATUS_FAILED;
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[0] = SYSTEMSTRING_STATUS_FAILED;
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, APPMGR_CLIENT_STATUS_INVALIDPARAMS);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 7\n");
	/*pk not found*/
	cmafCmnStbs.SYSTEMSTRING_GetBytes_status[0] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetBytes_length[0] = strlen("pk5");
	cmafCmnStbs.SYSTEMSTRING_GetBytes[0] = "pk5";
	cmafCmnStbs.SYSTEMSTRING_GetByteLength_status[0] = SYSTEMSTRING_STATUS_OK;
	cmafCmnStbs.SYSTEMSTRING_GetByteLength[0] = strlen("pk5");
	pDataDesc[0].PrimaryKey = "pk1";
	pDataDesc[1].PrimaryKey = "pk2";
	pDataDesc[2].PrimaryKey = "pk3";
	pDataDesc[3].PrimaryKey = "pk4";
	updateCmafCommonStubFlags(cmafCmnStbs);
	stubFlags.APIMalloc = true;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 8\n");
	/*no secondary keys*/
	cmafCmnStbs.SYSTEMSTRING_GetBytes[0] = "pk3";
	updateCmafCommonStubFlags(cmafCmnStbs);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 9\n");
	/*system string create error*/
	pDataDesc[2].numAttributes = 6;
	pDataDesc[2].name = names;
	pDataDesc[2].value = values;
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_FAILED;
	stubFlags.SYSTEMSTRING_Create_fail_count = 0;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	stubFlags.SYSTEMSTRING_Create_fail_count = 1;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	stubFlags.SYSTEMSTRING_Create_fail_count = 4;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, ERROR);

	printf("test_APPMGR_Client_AppGetAllSecondaryKeys 10\n");
	/*success*/
	stubFlags.SYSTEMSTRING_Create_status = SYSTEMSTRING_STATUS_OK;
	stubFlags.SYSTEMSTRING_Create_fail_count = 0;
	updateSubFlags(stubFlags);
	status = APPMGR_Client_AppGetAllSecondaryKeys(application_handle,pKey,keyHandles,valueHandles,count);
	CU_ASSERT_EQUAL(status, OK);

}

