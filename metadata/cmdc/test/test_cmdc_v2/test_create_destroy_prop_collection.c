#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void Test_Create_Destroy_Prop_collection(void);
static void Test_Create_Prop_collection_and_check_IsPropertyMarked(void);
static void Test_Destroy_Prop_collection_With_Invalid_handle(void);

extern SYSTEM_STATUS CMDC_PCM_IsPropertyMarked(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                                    uint32_t uiPropId,
                                                    CMDC_API_Boolean_Type_t *pMarked);

extern SYSTEM_STATUS CMDC_PCM_NumOfPropertiesMarked(CMDC_API_PropertyCollection_Handle tPropCollectionHandle,
                                                            uint32_t uiObjId,
                                                            uint32_t *uiNumProps);

static void Test_Create_Destroy_Prop_collection(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              drm_indx = 0;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facet=channel&filter=videoFormat~sd&sort=-broadcastDateTime&pset=Group2";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Create_Destroy_Prop_collection"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    num_prop_ids = 13;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_LOCATOR;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_I_SERIES_ID;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;

    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_I_DURATION;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));

    status = CMDC_API_Destroy_PropertyCollection(client_handle, prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Destroy_PropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Destroy_PropertyCollection : Success"));

    num_prop_ids = 9;

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_CHANNEL;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 2,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
        else
            CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));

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

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_3.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                0,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            CMDC_TEST_ERROR(("CONTENT_COUINT    %d \n",content_count));
            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_indx = 0; content_indx < content_count; content_indx++)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_indx],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_indx],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT,
                                                            content_indx,
                                                            &drm_count,
                                                            &drm_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < drm_count; i++)
                            {
                                 drm_indx = (content_indx * TEST_MAX_NUM_DRM_OBJECTS_PER_CONTENT) + i;

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         drm_handles[i],
                                                                         CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         drm_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }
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

    free(prop_ids);
    for(i = 0U; i < 2U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_Create_Destroy_Prop_collection : Exit");

}

static void Test_Create_Prop_collection_and_check_IsPropertyMarked(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               test_url[] = "/cmdc/content?facet=channel&filter=videoFormat~sd&sort=-broadcastDateTime&pset=Group2";
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";
    CMDC_API_Boolean_Type_t               ismarked = CMDC_API_BOOLEAN_UNDEF;
    uint32_t                              numPropsMarked = 0U;

    CMDC_TEST_DECLARE_FUNC(("Test_Create_Prop_collection_and_check_IsPropertyMarked"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    num_prop_ids = 13;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_LOCATOR;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_I_SERIES_ID;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;

    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_I_DURATION;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));

    status = CMDC_PCM_IsPropertyMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME, &ismarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, ismarked);

    ismarked = CMDC_API_BOOLEAN_UNDEF;

    status = CMDC_PCM_IsPropertyMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_I_SOURCE, (CMDC_API_Boolean_Type_t *)&ismarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, ismarked);

    ismarked = CMDC_API_BOOLEAN_UNDEF;

    status = CMDC_PCM_IsPropertyMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS, (CMDC_API_Boolean_Type_t *)&ismarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, ismarked);

    ismarked = CMDC_API_BOOLEAN_UNDEF;

    status = CMDC_PCM_IsPropertyMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_S_URI, (CMDC_API_Boolean_Type_t *)&ismarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, ismarked);

    ismarked = CMDC_API_BOOLEAN_UNDEF;

    /*This property is not marked*/
    status = CMDC_PCM_IsPropertyMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER, (CMDC_API_Boolean_Type_t *)&ismarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_FALSE, ismarked);

    ismarked = CMDC_API_BOOLEAN_UNDEF;

    status = CMDC_PCM_NumOfPropertiesMarked(prop_coll_handle, CMDC_API_PROPERTY_CONTENT_OBJECT, &numPropsMarked);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(num_prop_ids, numPropsMarked);

    status = CMDC_API_Destroy_PropertyCollection(client_handle, prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    free(prop_ids);

    status = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Destroy_Prop_collection_With_Invalid_handle(void)
{
    SYSTEM_STATUS             status;
    CMDC_API_Client_Handle    client_handle;
    SYSTEMLANG_ISO639         default_lang;
    CMDC_API_PropertyCollection_Handle invalPropCollectionHandle = 65;

    CMDC_TEST_DECLARE_FUNC(("Test_Destroy_Prop_collection_With_Invalid_handle"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Destroy_PropertyCollection(client_handle, invalPropCollectionHandle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_Destroy_Prop_collection_With_Invalid_handle : Exit");

}

static const char *gTestCaseNames[] =
{
    "CREATE, DESTROY PROPERTY COLLECTION",
    "CREATE PROPERTY COLLECTION WITH IS PROPERTY MARKED CHECK",
    "DESTROY PROPERTY COLLECTION WITH INVALID PROPERTY COLLECTION HANDLE"
};

static const CU_TestFunc gContentListTestsArr[] =
{
    Test_Create_Destroy_Prop_collection,
    Test_Create_Prop_collection_and_check_IsPropertyMarked,
    Test_Destroy_Prop_collection_With_Invalid_handle
};

CU_ErrorCode test_v2_cmdc_add_test_suite_prop_collection(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_prop_collection"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gContentListTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


