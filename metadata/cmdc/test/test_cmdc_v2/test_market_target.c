#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void test_market_target_using_filter(void);

static void test_market_target_using_filter(void)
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
    uint32_t                                 market_count = 0;
    CMDC_API_Object_Handle                   market_handles[10];
    uint32_t                                 market_indx;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/location/1234/marketingTarget";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_market_target_using_filter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_MARKETING_TARGET_S_ID;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));


    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_LOCATION_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"1234", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = CMDC_API_Set_FilterParams(request_handle, 1, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_market_target.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_MARKET_TARGET_LIST,
                                                CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,
                                                0,
                                                &market_count,
                                                &market_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(market_indx = 0; market_indx < market_count; market_indx++)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            market_handles[market_indx],
                                                            CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            market_indx);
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
    free(filterInfo[0].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_market_target_using_set_device_info(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 market_count = 0;
    CMDC_API_Object_Handle                   market_handles[10];
    uint32_t                                 market_indx;

    SYSTEMSTRING_Handle                      location_id;
    char                                     locationStr[] = "1234";
    SYSTEMLANG_ISO639                        default_lang = SYSTEMLANG_NONE;
    CMDC_API_DeviceInfo_t                    *device_info = NULL;
    uint32_t                                 num_dev_prop;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/location/1234/marketingTarget";
    uint32_t                                 dif;
    uint8_t                                  url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_market_target_using_set_device_info"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    if (SYSTEMSTRING_CreateLong((const uint8_t *)locationStr, (uint16_t)strlen((char *)locationStr), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &location_id) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        num_dev_prop = 1;

        device_info = malloc(num_dev_prop * sizeof(CMDC_API_DeviceInfo_t));

        device_info[0].cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_LOCATION_ID;
        device_info[0].num_of_device_property_values = 1;
        device_info[0].cmdc_device_property_value.str_handles = &location_id;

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
        SYSTEMSTRING_Destroy(location_id);
        free(device_info);
    }

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_MARKETING_TARGET_S_ID;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));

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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_market_target.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_MARKET_TARGET_LIST,
                                                CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,
                                                0,
                                                &market_count,
                                                &market_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(market_indx = 0; market_indx < market_count; market_indx++)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            market_handles[market_indx],
                                                            CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            market_indx);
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

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_SetExpectedMemLeakSize(29);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

CU_ErrorCode test_v2_cmdc_add_test_suite_market_api(CU_pSuite pSuite)
{
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_market_api"));

    if (NULL == CU_add_test(pSuite, "MARKET TARGET TEST USING FILTER", test_market_target_using_filter))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "MARKET TARGET TEST USING SET DEVICE INFO", test_market_target_using_set_device_info))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


