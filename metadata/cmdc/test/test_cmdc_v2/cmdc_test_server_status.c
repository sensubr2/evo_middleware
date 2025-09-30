#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

/*Declaration of functions*/
void Test_ServerStatus_Request(void);

void Test_ServerStatus_Request(void)
{
    SYSTEM_STATUS                    status;
    CMDC_API_Client_Handle           client_handle;
    CMDC_API_Request_Handle          request_handle;
    CMDC_API_Request_Config_Params_t config_params;
    uint8_t                          *cmdc_url;
    uint8_t                          test_url1[128];
    uint8_t                          test_url[] = "/cmdc/utility/status";
    uint32_t                         dif;

#if 0
    uint32_t                         property_value;
    uint32_t                         property_count1, property_count2;
#endif

    SYSTEMLANG_ISO639                default_lang;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 status_count = 0;
    CMDC_API_Object_Handle                   status_object_handles[10];
    uint32_t                                 status_indx;

    CMDC_TEST_DECLARE_FUNC(("Test_ServerStatus_Request"));

    g_response_handle = CMDC_API_INVALID_HANDLE;
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(test_url1, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle Success"));

   num_prop_ids = 2;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_STATUS_I_CMDC;
    prop_ids[1] = CMDC_API_PROPERTY_STATUS_I_TWC;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS;

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request Success"));

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)test_url1);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
    #if 0
        status = CMDC_API_Get_PropertyCount(g_response_handle, CMDC_API_PROPERTY_SERVER_I_STATE, &property_count1);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("PropertyCount for status property = %d", property_count1));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_GetPropertyCount for failed : Error Code = %x", status));
        }

        property_count2 = property_count1;
        status = CMDC_API_Get_PropertyInt(g_response_handle,
                                          CMDC_API_PROPERTY_SERVER_I_STATE,
                                          0, &property_count2, &property_value);

        CMDC_TEST_ERROR(("After CMDC_API_Get_PropertyInt"));
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        CU_ASSERT_EQUAL(property_count1, property_count2);
        CU_ASSERT_EQUAL(property_value, CMDC_API_PB_SERVER_STATUS_OFFLINE);
    #endif


        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_server_status.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_SERVER_STATUS,
                                            CMDC_API_PROPERTY_STATUS_OBJECT,
                                            0,
                                            &status_count,
                                            &status_object_handles[0]);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(status_indx = 0; status_indx < status_count; status_indx++)
            {
                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        status_object_handles[status_indx],
                                                        CMDC_API_PROPERTY_STATUS_OBJECT,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        status_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "SERVER STATUS REQUEST"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_ServerStatus_Request
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ServerStatus(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ServerStatus"));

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

