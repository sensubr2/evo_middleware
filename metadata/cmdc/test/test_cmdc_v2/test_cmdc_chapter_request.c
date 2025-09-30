#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle g_response_handle;

static void test_chapter_request(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/content/3222~56/tracks/chapters?lang=eng";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    TEST_CMDC_RESULT_HANDLE                  result_handle;

    uint32_t                                 chapter_object_count = 0;
    CMDC_API_Object_Handle                   chapter_object_handles[10];
    uint32_t                                 chapter_object_indx;

    CMDC_TEST_DECLARE_FUNC(("test_chapter_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 2;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CHAPTER_S_LOCATION;
    prop_ids[1] = CMDC_API_PROPERTY_CHAPTER_S_HEADING;
 
    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(3* sizeof(CMDC_API_Filter_Info_t));

   (filterInfo[0].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    (filterInfo[1].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
    filterInfo[1].num_of_values = 1U;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"56") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[2].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_CHAPTERS;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);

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

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_chapter.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_CHAPTER,
                                            CMDC_API_PROPERTY_CHAPTER_OBJECT,
                                            0,
                                            &chapter_object_count,
                                            &chapter_object_handles[0]);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(chapter_object_indx = 0; chapter_object_indx < chapter_object_count; chapter_object_indx++)
            {
                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        chapter_object_handles[chapter_object_indx],
                                                        CMDC_API_PROPERTY_CHAPTER_OBJECT,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        chapter_object_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }
        }

        /*Close test results*/

        status = TEST_CMDC_CloseTestResults(result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }

    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);

    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.syslang_handle);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_chapter_request");

}

static const char *gTestCaseNames[] =
{
    "CHAPTER REQUEST TEST"
};

static const CU_TestFunc gTestsArr[] =
{
    test_chapter_request
};

CU_ErrorCode test_v2_cmdc_add_test_suite_chapter_api(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_chapter_api"));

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

