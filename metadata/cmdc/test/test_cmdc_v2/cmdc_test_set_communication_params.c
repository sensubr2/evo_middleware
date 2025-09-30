#include "test_cmdc_v2.h"
#include "cmdc_test.h"

static void cmdc_test_set_communication_param_zero_num_options(void);
static void cmdc_test_set_communication_param_NULL_option(void);
static void cmdc_test_set_communication_param_without_cmdc_init(void);
static void cmdc_test_set_communication_param_invalid_request_handle(void);
static void cmdc_test_set_communication_param_invalid_communication_option(void);
static void cmdc_test_set_communication_param_success(void);

static void cmdc_test_set_communication_param_zero_num_options(void)
{

    CMDC_API_Request_Handle lRequestHandle = 0U;
    CMDC_API_Comm_Options_t lOption = {0};
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_zero_num_options"));

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 0U, &lOption);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, lStatus);

    CMDC_TEST_FUNC_EXIT(0);

}

static void cmdc_test_set_communication_param_NULL_option(void)
{

    CMDC_API_Request_Handle lRequestHandle = 0U;
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_NULL_option"));

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 1U, NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, lStatus);

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_set_communication_param_without_cmdc_init(void)
{

    CMDC_API_Request_Handle lRequestHandle = 0U;
    CMDC_API_Comm_Options_t lOption = {0};
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_without_cmdc_init"));

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 1U, &lOption);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);

    CMDC_TEST_FUNC_EXIT(0);

}

static void cmdc_test_set_communication_param_invalid_request_handle(void)
{

    CMDC_API_Request_Handle lRequestHandle = 0U;
    CMDC_API_Comm_Options_t lOption = {0};
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Client_Handle  client_handle = 0U;
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_invalid_request_handle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 1U, &lOption);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void cmdc_test_set_communication_param_invalid_communication_option(void)
{

    CMDC_API_Request_Handle lRequestHandle = 0U;
    CMDC_API_Comm_Options_t lOption = {0};
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Client_Handle  client_handle = 0U;
    SYSTEMLANG_ISO639       default_lang = SYSTEMLANG_NONE;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_invalid_communication_option"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &lRequestHandle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 1U, &lOption);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);

    lStatus =  CMDC_API_Destroy_Request(lRequestHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void cmdc_test_set_communication_param_success(void)
{

    CMDC_API_Request_Handle             lRequestHandle = 0U;
    CMDC_API_Comm_Options_t             lOption = {0};
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Client_Handle              client_handle = 0U;
    SYSTEMLANG_ISO639                   default_lang = SYSTEMLANG_NONE;
    CMDC_API_Comm_Option_value_t        lCommOption = {0U};
    CMDC_API_Filter_Info_t              *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t    config_params;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_set_communication_param_success"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &lRequestHandle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    lStatus = SYSTEMSTRING_CreateLong((const uint8_t *)"UHE_20", (uint16_t)strlen("UHE_20"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lCommOption.string_value));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, lStatus);

    lOption.option = CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER;
    lOption.num_values = 1;
    lOption.option_value = &lCommOption;

    lStatus = CMDC_API_Set_CommunicationParams(lRequestHandle, 1U, &lOption);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_CONTENT_SIZE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SIZE_DETAILED;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    lStatus = CMDC_API_Set_FilterParams(lRequestHandle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    lStatus = CMDC_API_Configure_Request(lRequestHandle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    lStatus = CMDC_API_Perform_Request(lRequestHandle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);

    sleep(1);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    SYSTEMSTRING_Destroy(lCommOption.string_value);

    lStatus =  CMDC_API_Destroy_Request(lRequestHandle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static const char *gTestCaseNames[] =
{

    "SET COMMUNICATION PARAM ZERO NUM OF OPTION",
    "SET_COMMUNICATION PARAM NULL OPTION",
    "SET COMMUNICATION PARAM WITHOUT INIT",
    "SET COMMUNICATION PARAM INVALID REQUEST HANDLE",
    "SET COMMUNICATION PARAM INVALID COMMUNICATION OPTION",
    "SET COMMUNICATION PARAM SUCCESS"

};

static const CU_TestFunc gSetCommunicatonParamsArr[] =
{

    cmdc_test_set_communication_param_zero_num_options,
    cmdc_test_set_communication_param_NULL_option,
    cmdc_test_set_communication_param_without_cmdc_init,
    cmdc_test_set_communication_param_invalid_request_handle,
    cmdc_test_set_communication_param_invalid_communication_option,
    cmdc_test_set_communication_param_success

};

CU_ErrorCode test_v2_cmdc_test_add_test_suite_set_communication_params(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_test_add_test_suite_set_communication_params"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gSetCommunicatonParamsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

