#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void Cmdc_Test_Provider_Group_Request_1(void);

static void Cmdc_Test_Provider_Group_Request_1(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              provider_group_count = 0U;
    CMDC_API_Object_Handle                provider_group_handles[10];
    uint32_t                              provider_group_index, i, j;

    uint32_t                              media_count = 0U;
    CMDC_API_Object_Handle                media_handles[10];
    uint32_t                              parental_rating_count = 0U;
    CMDC_API_Object_Handle                parental_rating_handles[10];
    uint32_t                              media_index;
    uint32_t                              parental_rating_index;
    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/providerGroup?lang=eng&locator=SampleLocator&skipIndex=0&count=2&direction=forward";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";


    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Provider_Group_Request_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle Success"));

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_PROVIDER_GROUP_S_ID;
    prop_ids[1] = CMDC_API_PROPERTY_PROVIDER_GROUP_S_PARENT_PROVIDER_GROUP_ID;
    prop_ids[2] = CMDC_API_PROPERTY_PROVIDER_GROUP_S_NAME;
    prop_ids[3] = CMDC_API_PROPERTY_PROVIDER_GROUP_S_DESCRIPTION;
    prop_ids[4] = CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR;

    prop_ids[5] = CMDC_API_PROPERTY_MEDIA_S_URI;
    prop_ids[6] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[7] = CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE;
    prop_ids[8] = CMDC_API_PROPERTY_MEDIA_B_ADULT;

    prop_ids[9] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME;
    prop_ids[10] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING;
    prop_ids[11] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection Success"));

    filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    *(filterInfo[0].value.syslang_handle) = default_lang;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"SampleLocator", strlen("SampleLocator"), SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                         true, &(filterInfo[1].value.str_handle[0]));

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 0U;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 2U;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = CMDC_API_PB_DIRECTION_FORWARD;

/*    filterInfo[5].filter_param_id = CMDC_API_FILTER_S_PROVIDER_GROUP_ID;
    filterInfo[5].num_of_values = 2;
    filterInfo[5].value.str_handle = CMDC_MALLOC(2 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"groupid1", strlen("groupid1"), SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                         true, &(filterInfo[5].value.str_handle[0]));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"groupid2", strlen("groupid2"), SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                         true, &(filterInfo[5].value.str_handle[1]));
*/
    status = CMDC_API_Set_FilterParams(request_handle, 5, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST;

    /*Configure request*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure Success"));

    /*Perform request*/

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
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

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    /*Open test result file and obtain handle*/
    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_provider_group.cfg", &result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {
            /*Obtain content handle and count*/
            CMDC_TEST_ERROR(("before TEST_CMDC_VerifyNumObjects"));
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_PROVIDER_GROUP_LIST,
                                                CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,
                                                0,
                                                &provider_group_count,
                                                &provider_group_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(provider_group_index = 0; provider_group_index < provider_group_count; provider_group_index++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            provider_group_handles[provider_group_index],
                                                            CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,
                                                            5,
                                                            prop_ids,
                                                            provider_group_index);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    /*Obtain media and count*/
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            provider_group_handles[provider_group_index],
                                                            CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT,
                                                            CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                            provider_group_index,
                                                            &media_count,
                                                            &media_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects Failed"));
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < media_count; i++)
                            {
                                media_index = (provider_group_index * TEST_MAX_NUM_MEDIA_OBJECTS_PER_PROVIDER_GROUP) + i;
                                /*Verify response of media object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        media_handles[i],
                                                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                                        4,
                                                                        &prop_ids[5],
                                                                        media_index);
                                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                                if(status != TEST_CMDC_STATUS_FAILED)
                                {
                                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            media_handles[i],
                                                            CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                            CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                            i,
                                                            &parental_rating_count,
                                                            &parental_rating_handles[0]);

                                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                                    if(status != TEST_CMDC_STATUS_OK)
                                        CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects Failed"));
                                    if(status != TEST_CMDC_STATUS_FAILED)
                                    {
                                        for(j = 0; j < parental_rating_count; j++)
                                        {
                                             parental_rating_index = (media_index * TEST_MAX_NUM_PARENTAL_RATING_OBJECTS_PER_MEDIA) + j;
                                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                                     parental_rating_handles[j],
                                                                                     CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                                                     3,
                                                                                     &prop_ids[9],
                                                                                     parental_rating_index);
                                            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            /*Close test results*/

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            if(TEST_CMDC_STATUS_OK != status)
                CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults Failed"));
            else
                CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults Success"));
        }
    }

    free(prop_ids);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 5U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

    return;

}
static const char *gTestCaseNames[] =
{
    "PRVIDER GROUP LIST REQUEST"
};

static const CU_TestFunc gTestsArr[] =
{
    Cmdc_Test_Provider_Group_Request_1
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ProviderGroup(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ProviderGroup"));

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

