#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

void Test_Content_Group_Member(void);

void Test_Content_Group_Member(void)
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

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint32_t                              drm_indx = 0;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/group/ContentGroupId1/content?clientId=12345&filter=source~ltv&isPlayable&isPurchasable&sort=%2balpha&pset=Group3";
    uint32_t                              dif,uiIndex;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 55;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_S_LOCATOR;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_I_SERIES_ID;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_DURATION;
    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER;
    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL;
    prop_ids[23] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;
    prop_ids[24] = CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR;
    prop_ids[25] = CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME;
    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    prop_ids[28] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[29] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[30] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[31] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[32] = CMDC_API_PROPERTY_CONTENT_I_STAR_RATING;
    prop_ids[33] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;
    prop_ids[34] = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    prop_ids[35] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;
    prop_ids[36] = CMDC_API_PROPERTY_CONTENT_S_BROADCASTER;
    prop_ids[37] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[38] = CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY;
    prop_ids[39] = CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION;
    prop_ids[40] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[41] = CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION;
    prop_ids[42] = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    prop_ids[43] = CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW;
    prop_ids[44] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;
    prop_ids[45] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[46] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[47] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;
    prop_ids[48] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME;



    prop_ids[49] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[50] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[51] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[52] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
    prop_ids[53] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[54] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"ContentGroupId1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"12345", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_B_IS_PLAYABLE;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[3].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[4].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 5,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_SetFilterParams : Success"));

    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_Set_SortParams : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_Request_Configure : Success"));

    /*Perform request*/

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : CMDC_API_Request_Perform : Success"));


    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {

        /*Open test result file and obtain handle*/

    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_2.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status != TEST_CMDC_STATUS_OK)
        CMDC_TEST_ERROR(("Test_Content_List_request_1 : TEST_CMDC_OpenTestResults : Failed"));
    else
        CMDC_TEST_DEBUG(("Test_Content_List_request_1 : TEST_CMDC_OpenTestResults : Success"));

    if(status == TEST_CMDC_STATUS_OK)
    {

        /*Obtain content handle and count*/

        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                            0,
                                            &content_count,
                                            &content_handles[0]);

        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("Test_Content_List_request_1 : TEST_CMDC_VerifyNumObjects : Failed"));

        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(content_indx = 0; content_indx < content_count; content_indx++)
            {

                /*Verify response*/

                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        content_handles[content_indx],
                                                        CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        content_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                if(status != TEST_CMDC_STATUS_FAILED)
                {

                    /*Verify nds drm attributes object*/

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

                    /*Verify media object*/

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        content_handles[content_indx],
                                                        TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                        content_indx,
                                                        &media_count,
                                                        &media_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < media_count; i++)
                        {
                             media_indx = (content_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CONTENT) + i;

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
            CMDC_TEST_ERROR(("Test_Content_List_request_1 : TEST_CMDC_CloseTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("Test_Content_List_request_1 : TEST_CMDC_CloseTestResults : Success"));
		}
    }
    free(prop_ids);
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 5U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);


    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_1 : Exit");

    return;

}

static const char *gTestCaseNames[] =
{
    "CONTENT GROUP MEMBER REQUEST"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_Content_Group_Member
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ContentGroupMember(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ContentGroupMember"));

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

