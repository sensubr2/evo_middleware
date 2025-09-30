#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void test_time_offset(void);

static void test_time_offset(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE                  result_handle;

    uint32_t                                 time_offset_count = 0;
    CMDC_API_Object_Handle                   time_offset_handles[10];
    uint32_t                                 time_offset_indx;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/utility/timeOffset/GBR/20?clientId=id1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_time_offset"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY;
    prop_ids[1] = CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION;
    prop_ids[2] = CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET;
    prop_ids[3] = CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));


    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_COUNTRY;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"GBR", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_TIME_REGION;
    filterInfo[1].num_of_values = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value) = 20U;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[2].num_of_values = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"id1", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_test_time_offset.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {

            /*Obtain content handle and count*/

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_TIME_DETAIL_RESPONSE,
                                                CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,
                                                0,
                                                &time_offset_count,
                                                &time_offset_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(time_offset_indx = 0; time_offset_indx < time_offset_count; time_offset_indx++)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            time_offset_handles[time_offset_indx],
                                                            CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            time_offset_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }
            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            if(TEST_CMDC_STATUS_OK != status)
                    CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
            else
                    CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
        }
    }


    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

CU_ErrorCode test_v2_cmdc_add_test_suite_time_offset(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_time_offset"));

    if (NULL == CU_add_test(pSuite, "TEST TIME OFFSET", test_time_offset))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


