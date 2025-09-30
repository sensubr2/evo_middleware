#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_test_v2.h"
#include "test_cmdc_v2.h"
#include "cmdc_api_pb.h"

static void test_cmdc_v2_request_configuration_CreateRequestHandleBeforeCmdcInit(void);
static void test_cmdc_v2_request_configuration_CreateRequestHandleNullParams(void);
static void test_cmdc_v2_request_configuration_CreateRequestWithValidParams(void);

static void test_cmdc_v2_request_configuration_ConfigureRequestBeforeCmdcInit(void);
static void test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams(void);
static void test_cmdc_v2_request_configuration_ConfigureRequestWithValidParams(void);

static void test_cmdc_v2_request_configuration_RetrieveConfigParamsBeforeCmdcInit(void);
static void test_cmdc_v2_request_configuration_RetrieveConfigParamsWithNullParams(void);
static void test_cmdc_v2_request_configuration_RetrieveConfigParamsWithValidHandle(void);

static void test_cmdc_v2_request_configuration_CancelRequestBeforeCmdcInit(void);
static void test_cmdc_v2_request_configuration_CancelRequestWithNullParams(void);
static void test_cmdc_v2_request_configuration_CancelRequestWithValidHandle(void);

static void test_cmdc_v2_request_configuration_DestroyRequestBeforeCmdcInit(void);
static void test_cmdc_v2_request_configuration_DestroyRequestWithNullParams(void);
static void test_cmdc_v2_request_configuration_DestroyRequestWithValidHandle(void);
static void test_cmdc_v2_request_configuration_DestroyRequestWithInvalidHandle(void);

static void test_cmdc_v2_request_GenerateRequestURL_WithInvalidHandle(void);

static void test_cmdc_v2_request_perform_WithInvalidHandle(void);
static void test_cmdc_v2_request_confg_retreiveRandonConfig(void);


static void cmdcTestResponseListenerCb(CMDC_API_Notify_Response_t *response);

extern void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                           char *stbIdStr, char *householdIdStr);

extern void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);

extern SYSTEM_STATUS CMDC_URLG_GenerateRequestURL_test(CMDC_API_Request_Handle request_handle,
                                                       uint8_t **pRequestURL);


static void test_cmdc_v2_request_configuration_CreateRequestHandleBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle = 0U;
    CMDC_API_Request_Handle request_handle = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CreateRequestHandleBeforeCmdcInit"));

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_CreateRequestHandleNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CreateRequestHandleNullParams"));
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_v2_request_configuration_CreateRequestWithValidParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CreateRequestWithValidParams"));
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("request_handle = %p", request_handle));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_ConfigureRequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t configPropValue;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_ConfigureRequestBeforeCmdcInit"));

    lStatus = CMDC_API_Configure_Request(request_handle, configPropName, &configPropValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams"));
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Configure_Request(0U, configPropName, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_ConfigureRequestWithValidParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t requestConfigParams;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    requestConfigParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
    requestConfigParams.prop_collection_handle = 0U;
    requestConfigParams.prop_set_id = NULL;
    requestConfigParams.user_tag = 25;
    requestConfigParams.callback = NULL;

    lStatus = CMDC_API_Configure_Request(request_handle, configPropName, &requestConfigParams);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_RetrieveConfigParamsBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 0U;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t configPropValue;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_RetrieveConfigParamsBeforeCmdcInit"));

    lStatus = CMDC_API_Retrieve_Request_Params(request_handle, configPropName, &configPropValue);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_RetrieveConfigParamsWithNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_RetrieveConfigParamsWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Retrieve_Request_Params(0U, configPropName, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_RetrieveConfigParamsWithValidHandle(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t requestConfigParams;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    requestConfigParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
    requestConfigParams.prop_collection_handle = 0U;
    requestConfigParams.prop_set_id = NULL;
    requestConfigParams.user_tag = 25;
    requestConfigParams.callback = NULL;

    lStatus = CMDC_API_Configure_Request(request_handle, configPropName, &requestConfigParams);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Retrieve_Request_Params(request_handle, configPropName, &requestConfigParams);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_CancelRequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CancelRequestBeforeCmdcInit"));

    lStatus = CMDC_API_Cancel_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_CancelRequestWithNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CancelRequestWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Cancel_Request(0U);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static void cmdcTestResponseListenerCb(CMDC_API_Notify_Response_t *response)
{

}

static void test_cmdc_v2_request_configuration_CancelRequestWithValidHandle(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_API_Config_Parameter_Name_t configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t requestConfigParams;
    CMDC_API_Filter_Info_t filter_info;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_CancelRequestWithValidHandle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    requestConfigParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    requestConfigParams.prop_collection_handle = 0U;
    requestConfigParams.prop_set_id = (uint8_t *)malloc(sizeof((char *)"Group2"));
    strcpy((char *)requestConfigParams.prop_set_id,(char *)"Group2");
    requestConfigParams.user_tag = 25;
    requestConfigParams.callback = cmdcTestResponseListenerCb;

    lStatus = CMDC_API_Configure_Request(request_handle, configPropName, &requestConfigParams);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    filter_info.filter_param_id = CMDC_API_FILTER_I_STAR_RATING;
    filter_info.num_of_values = 1U;
    filter_info.value.int_value = (uint32_t *)malloc(1 * sizeof(uint32_t));

    *(filter_info.value.int_value) = 2U;

    lStatus = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_info);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Cancel_Request(request_handle);
/* To Do : Need to check the response call back status and then assert
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
*/

    free(requestConfigParams.prop_set_id);
    free(filter_info.value.int_value);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_DestroyRequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Request_Handle request_handle = 1U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_DestroyRequestBeforeCmdcInit"));

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_DestroyRequestWithNullParams(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_DestroyRequestWithNullParams"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Destroy_Request(0U);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_DestroyRequestWithValidHandle(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_DestroyRequestWithValidHandle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_configuration_DestroyRequestWithInvalidHandle(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle;
    CMDC_API_Request_Handle invalid_request_handle = 10U;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_configuration_DestroyRequestWithInvalidHandle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Destroy_Request(invalid_request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    /*Now destroying the valid handle*/
    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_request_GenerateRequestURL_WithInvalidHandle(void)
{
    SYSTEM_STATUS            lStatus;
    CMDC_API_Client_Handle   client_handle;
    CMDC_API_Request_Handle  request_handle;
    CMDC_API_Request_Handle  invalid_request_handle = 10U;
    SYSTEMLANG_ISO639        default_lang;
    uint8_t                  *cmdc_url;


    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_GenerateRequestURL_WithInvalidHandle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_URLG_GenerateRequestURL_test(invalid_request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_v2_request_perform_WithInvalidHandle(void)
{
    SYSTEM_STATUS            lStatus;
    CMDC_API_Request_Handle  invalid_request_handle = 10U;


    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_perform_WithInvalidHandle"));

    lStatus = CMDC_API_Perform_Request(invalid_request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_v2_request_confg_retreiveRandonConfig(void)
{
    SYSTEM_STATUS                                   lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Client_Handle                          client_handle = 0U;
    CMDC_API_Request_Handle                         request_handle = 0U;
    SYSTEMLANG_ISO639                               default_lang;
    CMDC_API_Config_Parameter_Name_t                configPropName = CMDC_API_REQUEST_RANDOMIZE_CONFIG_PARAMS;
    CMDC_API_Request_Config_Randomize_Params_t      requestConfigParams = {0U};
    CMDC_API_Request_Config_Randomize_Params_t      requestConfigParamsRetrieve = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_request_confg_retreiveRandonConfig"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    requestConfigParams.useRandom = false;
    requestConfigParams.randomValue = 5;

    lStatus = CMDC_API_Configure_Request(request_handle, configPropName, &requestConfigParams);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Retrieve_Request_Params(request_handle, configPropName, &requestConfigParamsRetrieve);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CU_ASSERT_EQUAL(requestConfigParams.useRandom, requestConfigParamsRetrieve.useRandom);
    CU_ASSERT_EQUAL(requestConfigParams.randomValue, requestConfigParamsRetrieve.randomValue);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static const char *gTestCaseNames[] =
{
    "CREATE REQUEST HANDLE BEFORE CMDC INIT",
    "CREATE REQUEST HANDLE WITH NULL PARAMS",
    "CREATE REQUEST HANDLE WITH VALID PARAMS",

    "CONFIGURE REQUEST BEFORE CMDC INIT",
    "CONFIGURE REQUEST WITH NULL PARAMS",
    "CONFIGURE REQUEST WITH VALID PARAMS",

    "RETRIEVE CONFIG PARAMS BEFORE CMDC INIT",
    "RETRIEVE CONFIG PARAMS WITH NULL PARAMS",
    "RETRIEVE CONFIG PARAMS WITH VALID PARAMS",

    "CANCEL REQUEST BEFORE CMDC INIT",
    "CANCEL REQUEST WITH NULL PARAMS",
    "CANCEL REQUEST WITH VALID PARAMS",

    "DESTROY REQUEST BEFORE CMDC INIT",
    "DESTROY REQUEST WITH NULL PARAMS",
    "DESTROY REQUEST WITH VALID PARAMS",
    "DESTROY_REQUEST_WITH_INVALID_PARAMS",

    "GENERATE_REQUEST_URL_WITH_INVALID_HANDLE",

    "PERFORM REQUEST WITH INVALID HANDLE",
    "RETRIEVE CONFIG RANDON REQUEST"
};

static const CU_TestFunc gReqConfigTestsArr[] =
{
    test_cmdc_v2_request_configuration_CreateRequestHandleBeforeCmdcInit,
    test_cmdc_v2_request_configuration_CreateRequestHandleNullParams,
    test_cmdc_v2_request_configuration_CreateRequestWithValidParams,

    test_cmdc_v2_request_configuration_ConfigureRequestBeforeCmdcInit,
    test_cmdc_v2_request_configuration_ConfigureRequestWithNullParams,
    test_cmdc_v2_request_configuration_ConfigureRequestWithValidParams,

    test_cmdc_v2_request_configuration_RetrieveConfigParamsBeforeCmdcInit,
    test_cmdc_v2_request_configuration_RetrieveConfigParamsWithNullParams,
    test_cmdc_v2_request_configuration_RetrieveConfigParamsWithValidHandle,

    test_cmdc_v2_request_configuration_CancelRequestBeforeCmdcInit,
    test_cmdc_v2_request_configuration_CancelRequestWithNullParams,
    test_cmdc_v2_request_configuration_CancelRequestWithValidHandle,

    test_cmdc_v2_request_configuration_DestroyRequestBeforeCmdcInit,
    test_cmdc_v2_request_configuration_DestroyRequestWithNullParams,
    test_cmdc_v2_request_configuration_DestroyRequestWithValidHandle,
    test_cmdc_v2_request_configuration_DestroyRequestWithInvalidHandle,

    test_cmdc_v2_request_GenerateRequestURL_WithInvalidHandle,

    test_cmdc_v2_request_perform_WithInvalidHandle,
    test_cmdc_v2_request_confg_retreiveRandonConfig

};

CU_ErrorCode test_v2_cmdc_add_test_suite_request_configuration(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_request_configuration"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gReqConfigTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


