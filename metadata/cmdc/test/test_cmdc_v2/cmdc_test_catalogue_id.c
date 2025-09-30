#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;
extern void CMDC_Set_CatalogueIdFormat(uint32_t catalogueIdApiformat);

static SYSTEMLANG_ISO639       f_default_lang;
static CMDC_API_Client_Handle  f_client_handle;
static CMDC_API_Request_Handle f_request_handle;

void Test_Set_RegionId(void);


void Test_Set_RegionId(void)
{
    SYSTEM_STATUS status;
    CMDC_API_PB_Localization_Info_t  localization_info;

    CMDC_TEST_DECLARE_FUNC(("Test_Set_RegionId"));

    localization_info.regionID = malloc(strlen("6453~32"));
    strcpy((char *)localization_info.regionID, "6453~32");

    status = CMDC_API_PB_SetLocalizationInformation(&localization_info);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_PB_SetLocalizationInformation Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_PB_SetLocalizationInformation Success"));

    free(localization_info.regionID);

    /*Updating memory as region id is set*/
    cmdc_updateFreeMemory();
}

static void Test_Verify_CatalogueId_Response(uint8_t *lExpectedStr)
{
    SYSTEM_STATUS       status;
    SYSTEMSTRING_Handle property_value;
    uint32_t            property_count1, property_count2;
    uint8_t             *lTempStr;
    uint32_t            strCmpRes;
    CMDC_API_Object_Handle         catalogueIDObject;

    CMDC_TEST_DECLARE_FUNC(("Test_Verify_CatalogueId_Response"));

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        property_count1 = 1U;
        status = CMDC_API_Get_PropertyObject(g_response_handle, CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT, 0U, &property_count1, &catalogueIDObject);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_Get_PropertyObject success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject failed : Error Code = %x", status));
        }

        status = CMDC_API_Get_PropertyCount(catalogueIDObject, CMDC_API_PROPERTY_CATALOGUE_S_ID, &property_count1);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("PropertyCount for Catalogue id property = %d", property_count1));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_GetPropertyCount for failed : Error Code = %x", status));
        }

        property_count2 = property_count1;
        status = CMDC_API_Create_PropertyString(catalogueIDObject,
                                                CMDC_API_PROPERTY_CATALOGUE_S_ID, 0U, &property_count2, &property_value);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        status = test_cmdc_GetStringFromHandle(property_value, &lTempStr);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(status != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("test_cmdc_GetStringFromHandle failed"));
        }

        CU_ASSERT_EQUAL(property_count1, property_count2);

        strCmpRes = strcmp((char *)lExpectedStr, (char *)lTempStr);
        CU_ASSERT_EQUAL(strCmpRes, 0);

        SYSTEMSTRING_Destroy(property_value);
    }
    CMDC_TEST_FUNC_EXIT(0);
}


static SYSTEM_STATUS Test_CatalogueId_Test_Init(char *testName)
{
    SYSTEM_STATUS                    status;
    CMDC_API_Request_Config_Params_t config_params;

    CMDC_TEST_DECLARE_FUNC(testName);

    cmdc_pb_test_init_all(&f_client_handle, &f_default_lang, "1234", "101");
    g_response_handle = CMDC_API_INVALID_HANDLE;

    Test_Set_RegionId();

    status = CMDC_API_Create_RequestHandle(f_client_handle, &f_request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CATALOGUE;

    status = CMDC_API_Configure_Request(f_request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request Success"));

    CMDC_TEST_FUNC_EXIT(status);
    return status;
}

static void Test_CatalogueId_Test_URL(char *testName, uint8_t *test_url)
{
    SYSTEM_STATUS status;
    uint8_t       *cmdc_url;
    uint8_t       expected_url[512] = {0};
    uint32_t      dif;

    CMDC_TEST_DECLARE_FUNC(testName);

    urlgenerate(expected_url, test_url);

    status = CMDC_URLG_GenerateRequestURL_test(f_request_handle, &cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)expected_url);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation Failed"));
        CMDC_TEST_ERROR(("cmdc_url -> %s \n expected_url -> %s ", cmdc_url, expected_url));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

}

static void Test_CatalogueId_Test_PerformAndTestURL(char *testName, uint8_t *test_url)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(testName);

    status = CMDC_API_Perform_Request(f_request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request Success"));

    Test_CatalogueId_Test_URL(testName, test_url);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CatalogueId_Test_TestResponse(uint8_t *catalogueId)
{
    SYSTEM_STATUS status;

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    Test_Verify_CatalogueId_Response(catalogueId);

    cmdc_pb_destroy_request_response(f_client_handle, f_request_handle);
}


static void Test_CatalogueId_Test_SetStringFilter(char *testName, CMDC_API_Filter_Params_t filter_param_id, uint8_t *value)
{
    SYSTEM_STATUS          status;
    CMDC_API_Filter_Info_t filterInfo[1];
    SYSTEMSTRING_Handle    systemStringHandle;

    CMDC_TEST_DECLARE_FUNC(testName);

    filterInfo[0].filter_param_id = filter_param_id;
    filterInfo[0].num_of_values = 1;
    status = SYSTEMSTRING_CreateLong(value, strlen((char *)value), SYSTEMSTRING_ENCODING_UTF8, f_default_lang,
                                     true, &systemStringHandle);

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        filterInfo[0].value.str_handle = &systemStringHandle;

        status = CMDC_API_Set_FilterParams(f_request_handle, 1, filterInfo);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

        if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams Success"));

        SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    }
}

static void Test_CatalogueId_Request_With_No_Params(void)
{
    uint8_t test_url[] = "/cmdc/region/6453~32/catalogueId";
    char    funcName[] = "Test_CatalogueId_Request_With_No_Params";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        Test_CatalogueId_Test_PerformAndTestURL(funcName, test_url);
        Test_CatalogueId_Test_TestResponse((uint8_t *)"123456");
    }

    cmdc_pb_test_destroy_all(f_client_handle);
}

static void Test_CatalogueId_Request_With_Device_Type(void)
{
    uint8_t test_url[] = "/cmdc/region/6453~32/device/STB/catalogueId";
    char    funcName[] = "Test_CatalogueId_Request_With_Device_Type";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_DEVICE_TYPE, (uint8_t*)"STB");

        Test_CatalogueId_Test_PerformAndTestURL(funcName, test_url);
        Test_CatalogueId_Test_TestResponse((uint8_t *)"myCatalogue");
    }

    cmdc_pb_test_destroy_all(f_client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CatalogueId_Request_With_Version(void)
{
    uint8_t test_url[] = "/cmdc/region/6453~32/device/STB/catalogueId?version=2.4";
    char    funcName[] = "Test_CatalogueId_Request_With_Version";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_DEVICE_TYPE, (uint8_t*)"STB");

        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_VERSION, (uint8_t*)"2.4");

        Test_CatalogueId_Test_PerformAndTestURL(funcName, test_url);

        Test_CatalogueId_Test_TestResponse((uint8_t *)"myCatalogue123");
    }

    cmdc_pb_test_destroy_all(f_client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CatalogueId_Request_With_Region_Id_Filter_Param(void)
{
    uint8_t test_url[] = "/cmdc/region/123~456/device/STB/catalogueId";
    char    funcName[] = "Test_CatalogueId_Request_With_Region_Id_Filter_Param";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_DEVICE_TYPE, (uint8_t*)"STB");

        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_REGION_ID, (uint8_t*)"123~456");

        Test_CatalogueId_Test_PerformAndTestURL(funcName, test_url);

        Test_CatalogueId_Test_TestResponse((uint8_t *)"123456");
    }

    cmdc_pb_test_destroy_all(f_client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static void Test_CatalogueId_Request_With_Location_Id_Filter_Param(void)
{
    uint8_t test_url[] = "/cmdc/location/987/device/STB/catalogueId?version=2.4";
    char    funcName[] = "Test_CatalogueId_Request_With_Location_Id_Filter_Param";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_DEVICE_TYPE, (uint8_t*)"STB");

        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_VERSION, (uint8_t*)"2.4");

        Test_CatalogueId_Test_SetStringFilter(funcName, CMDC_API_FILTER_S_LOCATION_ID, (uint8_t*)"987");

        Test_CatalogueId_Test_PerformAndTestURL(funcName, test_url);

        Test_CatalogueId_Test_TestResponse((uint8_t *)"AllCatalogueId");
    }

    cmdc_pb_test_destroy_all(f_client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_Set_DeviceInfo(char *funName, CMDC_API_DeviceProperty_t cmdc_device_property_id, char *value)
{
    SYSTEM_STATUS         status;
    CMDC_API_DeviceInfo_t device_info[1];
    uint32_t              num_dev_prop;
    SYSTEMSTRING_Handle   strHandle;

    CMDC_TEST_DECLARE_FUNC(funName);

    num_dev_prop = 1;

    device_info[0].cmdc_device_property_id = cmdc_device_property_id;
    device_info[0].num_of_device_property_values = 1;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)value, (uint16_t)strlen((char *)value), SYSTEMSTRING_ENCODING_UTF8, f_default_lang, true, &strHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }

    device_info[0].cmdc_device_property_value.str_handles = &strHandle;

    status = CMDC_API_PB_SetDeviceInfo(num_dev_prop, device_info);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(CMDC_API_STATUS_OK == status)
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_PB_SetDeviceInfo failed"));
    }

    SYSTEMSTRING_Destroy(strHandle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void Test_CatalogueId_Request_With_Region_Id_Device_Type(void)
{
    uint8_t test_url[] = "/cmdc/region/6453~32/device/STB/catalogueId";
    char    funcName[] = "Test_CatalogueId_Request_With_Region_Id_Device_Type";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        CMDC_Set_CatalogueIdFormat(3);/*CMDC_CATALOGUEID_API_URL_FORMAT_REGION_ID_AND_DEVICE_TYPE*/
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE, "STB");

        Test_CatalogueId_Test_URL(funcName, test_url);
    }

    CMDC_API_Destroy_Request(f_request_handle);
    cmdc_SetExpectedMemLeakSize(28);
    cmdc_pb_test_destroy_all(f_client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CatalogueId_Request_With_Location_Id_Device_Type(void)
{
    uint8_t test_url[] = "/cmdc/location/987/device/STB/catalogueId";
    char    funcName[] = "Test_CatalogueId_Request_With_Location_Id_Filter_Param";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        CMDC_Set_CatalogueIdFormat(2);/*CMDC_CATALOGUEID_API_URL_FORMAT_LOCATION_ID*/
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE, "STB");
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID, "987");

        Test_CatalogueId_Test_URL(funcName, test_url);
    }

    CMDC_API_Destroy_Request(f_request_handle);
    cmdc_SetExpectedMemLeakSize(56);
    cmdc_pb_test_destroy_all(f_client_handle);
    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CatalogueId_Request_With_Device_version(void)
{
    uint8_t test_url[] = "/cmdc/location/987/device/STB/catalogueId?version=1.0";
    char    funcName[] = "Test_CatalogueId_Request_With_Device_version";

    CMDC_TEST_DECLARE_FUNC(funcName);

    if(Test_CatalogueId_Test_Init(funcName) == CMDC_API_STATUS_OK)
    {
        CMDC_Set_CatalogueIdFormat(2);/*CMDC_CATALOGUEID_API_URL_FORMAT_LOCATION_ID*/
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_DEVICE_TYPE, "STB");
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID, "987");
        Test_Set_DeviceInfo(funcName, CMDC_API_DEVICE_PROPERTY_S_VERSION_CODE, "1.0");

        Test_CatalogueId_Test_URL(funcName, test_url);
    }

    CMDC_API_Destroy_Request(f_request_handle);
    cmdc_SetExpectedMemLeakSize(84);
    cmdc_pb_test_destroy_all(f_client_handle);
    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "CATALOGUE ID REQUEST WITH REGION ID(SET THROUGH API)",
    "CATALOGUE ID REQUEST WITH DEVICE TYPE FILTER",
    "CATALOGUE ID REQUEST WITH VERSION",
    "CATALOGUE ID REQUEST WITH REGION ID FILTER PARAM",
    "CATALOGUE ID REQUEST WITH LOCATION ID FILTER PARAM",
    "CATALOGUE ID REQUEST WITH REGION ID, DEVICE TYPE(SET THROUGH API)",
    "CATALOGUE ID REQUEST WITH LOCATION ID, DEVICE TYPE(SET THROUGH API)",
    "CATALOGUE ID REQUEST WITH DEVICE VERSION(SET THROUGH API)"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_CatalogueId_Request_With_No_Params,
    Test_CatalogueId_Request_With_Device_Type,
    Test_CatalogueId_Request_With_Version,
    Test_CatalogueId_Request_With_Region_Id_Filter_Param,
    Test_CatalogueId_Request_With_Location_Id_Filter_Param,
    Test_CatalogueId_Request_With_Region_Id_Device_Type,
    Test_CatalogueId_Request_With_Location_Id_Device_Type,
    Test_CatalogueId_Request_With_Device_version
};

CU_ErrorCode test_v2_cmdc_add_test_suite_CatalogueId(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_CatalogueId"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

