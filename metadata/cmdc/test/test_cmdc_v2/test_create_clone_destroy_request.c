#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void test_cmdc_v2_create_clone_destroy_request(void);
static void test_cmdc_v2_create_clone_request_with_invalid_handle(void);

static void test_cmdc_v2_create_clone_destroy_request(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle, cloned_request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              classification_count = 0;
    CMDC_API_Object_Handle                classification_handles[10];
    uint32_t                              media_indx = 0;
    uint32_t                              classification_indx, i;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_create_clone_destroy_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    (void)CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create collection of property*/
    num_prop_ids = 16;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;
    prop_ids[10] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[12] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[13] = CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL;
    prop_ids[14] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID;
    prop_ids[15] = CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME;


/*classification -> sort is not retrieved properly, disabling now till actual schema is known*/
#if 0
    prop_ids[16] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
#endif

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    status=CMDC_API_Clone_Request(request_handle, &cloned_request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Clone_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Clone_Request : Success"));

    status=CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Destroy_Request : Success"));

    /*Perform request*/

    status=CMDC_API_Perform_Request(cloned_request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    status = CMDC_URLG_GenerateRequestURL_test(cloned_request_handle,&cmdc_url);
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

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
    /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_classification_1.cfg",&result_handle);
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
                                            TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                            0,
                                            &classification_count,
                                            &classification_handles[0]);

        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
            {

                /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        classification_handles[classification_indx],
                                                        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        classification_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                if(status != TEST_CMDC_STATUS_FAILED)
                {

                    /*Verify media object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        classification_handles[classification_indx],
                                                        CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                        classification_indx,
                                                        &media_count,
                                                        &media_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < media_count; i++)
                        {
                             media_indx = (classification_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CLASSIFICATION) + i;

                             /*verify media properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     media_handles[i],
                                                                     CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     media_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }
                }
            }
        }

        /*Close test results*/
            status = TEST_CMDC_CloseTestResults(result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
                CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
        else
                CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
        }
    }

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, cloned_request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_create_clone_destroy_request : Exit");
}

static void test_cmdc_v2_create_clone_request_with_invalid_handle(void)
{
    SYSTEM_STATUS   lStatus;
    CMDC_API_Client_Handle client_handle;
    CMDC_API_Request_Handle request_handle, cloned_request_handle;
    CMDC_API_Request_Handle invalid_request_handle = 10U;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_create_clone_destroy_request"));
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    lStatus = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    CMDC_TEST_DEBUG(("request_handle = %p", request_handle));

    lStatus = CMDC_API_Clone_Request(invalid_request_handle, &cloned_request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);

    lStatus = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}
static const char *gTestCaseNames[] =
{
    "CREATE CLONE DESTROY REQUEST WITH VALID REQUEST",
    "CREATE CLONE DESTROY REQUEST WITH INVALID REQUEST HANDLE"
};

static const CU_TestFunc gReqConfigTestsArr[] =
{
    test_cmdc_v2_create_clone_destroy_request,
    test_cmdc_v2_create_clone_request_with_invalid_handle
};

CU_ErrorCode test_v2_cmdc_add_test_suite_create_clone_destroy_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_create_clone_destroy_request"));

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

