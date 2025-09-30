#include "cmdc_test.h"
#include "test_cmdc_v2.h"
#include "test_cmdc_bb_common.h"

#define CMDC_V2_TEST_COMPONENT_NAME        "CMDC_V2_TestApp"

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void test_cmdc_v2_reg_nullClientHdl(void);
static void test_cmdc_v2_reg_before_init(void);
static void test_cmdc_v2_unreg_after_term(void);
static void test_cmdc_v2_unReg_noInit(void);
static void test_cmdc_v2_unreg_noreg(void);
static void test_cmdc_v2_reg_unreg(void);
static void test_cmdc_v2_reg_twice(void);
static void test_cmdc_v2_reg_unregTwice(void);
static void test_cmdc_v2_multiple_reg_unreg(void);
static void test_cmdc_v2_unreg_noreg_multi(void);
static void test_cmdc_v2_CMDC_init_and_term_multi(void);


static void test_cmdc_v2_reg_nullClientHdl(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_nullClientHdl"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("NULL client handle passed"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_reg_before_init(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_before_init"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_reg_unreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_reg_twice(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle1,clientHandle2;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_twice"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success 1st"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success 2nd"));

    CU_ASSERT_NOT_EQUAL(clientHandle1, clientHandle2);

    status = CMDC_API_UnRegister_Client(clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success 1st"));

    status = CMDC_API_UnRegister_Client(clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success 2nd"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_unReg_noInit(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 1;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unReg_noInit"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_unreg_noreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 10;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unreg_noreg"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Client not registered"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_unreg_after_term(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_reg_unregTwice(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unregTwice"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_multiple_reg_unreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_multiple_reg_unreg"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success 1st"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success 1st"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success2nd"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success2nd"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success3rd"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success3rd"));

    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success4th"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success4th"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

/************* MULTI CONTEXT *************/
static void test_cmdc_v2_unreg_noreg_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 10;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unreg_noreg_multi"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_UnRegister_Client(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_v2_CMDC_init_and_term_multi(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_v2_CMDC_init_and_term_multi"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Init success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

/*Calling terminate without destroy request or response*/

static void test_cmdc_terminateWithoutRequestOrResponseDestroy(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle1;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              i;
    CMDC_API_Client_Handle                client_handle;
    SYSTEMLANG_ISO639                    default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_terminateWithoutRequestOrResponseDestroy"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_CONTENT_SIZE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SIZE_DETAILED;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_PRODUCT_RETRIEVAL_TYPE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_ALL;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_WIDGET;

    /*Set filter parameters*/
    status = CMDC_API_Set_FilterParams(request_handle1, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    }

    /*Initialize sort parameters*/
    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle1, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));
    }

    /*Perform request*/

    status = CMDC_API_Perform_Request(request_handle1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

    /*Wait for response*/
    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    /*Cleaning up local allocation*/
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }

    free(filterInfo);

    cmdc_SetExpectedMemLeakSize(2592U);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


static const char *gTestCaseNames[] =
{
    "REGISTER WITH CMDC WITH NULL AS A CLIENT HANDLE",
    "REGISTER BEFORE CMDC INIT",
    "UNREGISTER AFTER CMDC TERMINATION",
    "UNREGISTER WITHOUT INITIALIZING CMDC",
    "UNREGISTER WITHOUT REGISTERING",
    "REGISTER AND UNREGISTER SUCCESS",
    "REGISTER TWICE",
    "REGISTER ONCE AND UNREGISTER TWICE",
    "MULIPLE REGISTER AND UNREGISTER",
    "UNREGISTER A NOT REGISTERED",
    "MULTIPLE INIT AND TERM CMDC",
    "TERMINATE WITHOUT REQUEST OR RESPONSE DESTROY"
};

static const CU_TestFunc gRegUnregTestsArr[] =
{
    test_cmdc_v2_reg_nullClientHdl,
    test_cmdc_v2_reg_before_init,
    test_cmdc_v2_unreg_after_term,
    test_cmdc_v2_unReg_noInit,
    test_cmdc_v2_unreg_noreg,
    test_cmdc_v2_reg_unreg,
    test_cmdc_v2_reg_twice,
    test_cmdc_v2_reg_unregTwice,
    test_cmdc_v2_multiple_reg_unreg,
    test_cmdc_v2_unreg_noreg_multi,
    test_cmdc_v2_CMDC_init_and_term_multi,
    test_cmdc_terminateWithoutRequestOrResponseDestroy
};

CU_ErrorCode test_v2_cmdc_add_test_suite_register_unregister(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_register_unregister"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gRegUnregTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}



