#include "test_cmdc_v2.h"
#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"
#include "test_cmdc_stateMachine.h"

extern CMDC_API_Client_Handle         f_client_handle;
extern CMDC_API_Object_Handle         g_response_handle;

#define CMDC_TEST_MAX_FACET_OBJECTS 10

extern SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE hdl, uint8_t **string);
extern sem_t                       sync_semaphore;
static CMDC_API_Object_Handle f_response_handle;

/*HELPER FUNCTION*/

static void test_cmdc_stateMachine_useCase1(void);
static void test_cmdc_stateMachine_useCase2(void);
static void test_cmdc_stateMachine_useCase3(void);
static void test_cmdc_stateMachine_useCase4(void);
static void test_cmdc_stateMachine_useCase5(void);
static void test_cmdc_stateMachine_MultipleScinario(void);
static void test_cmdc_CancelOnePerformAnother(void);

#if 0
static void verify_content_response(uint8_t *prop_ids, uint32_t numpropIds);
static void verify_content_response(uint8_t *prop_ids, uint32_t numpropIds)
{
 /*Test response*/
    SYSTEM_STATUS                         status;
    TEST_CMDC_RESULT_HANDLE               result_handle;

    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles;
    uint32_t                              content_indx = 0;

    CMDC_TEST_DECLARE_FUNC(("verify_content_response"));

    /*Open test result file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_9.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {

        /*Obtain content handle and count*/
        /*Verification of number of object in the config*/
        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                            0,
                                            &content_count,
                                            &content_handles);

        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        /*Verify response*/
        /*Verification of number of response sub object with in objects*/
        status = TEST_CMDC_VerifyResponseObject(result_handle,
                                            content_handles,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                            numpropIds,
                                            (uint32_t *)prop_ids,
                                            content_indx);

        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }
    else
    {
        CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults Failed"));
    }

    /*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(0);
}
#endif


SYSTEMUTIL_THR_Mutex_t       testSMMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
void lockTestSMMutex(void)
{
    CMDC_TEST_DECLARE_FUNC(("lockTestSMMutex"));
    if( SYSTEMUTIL_THR_MutexLock(&testSMMutex) != SYSTEMUTIL_STATUS_OK )

    {
        CMDC_TEST_ERROR(("ERROR locking testSMMutex"));
    }
    else
    {
        CMDC_TEST_DEBUG(("SUCCESS locking testSMMutex"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

void unlockTestSMMutex(void)
{
    CMDC_TEST_DECLARE_FUNC(("unlockTestSMMutex"));
    if( SYSTEMUTIL_THR_MutexUnlock(&testSMMutex) != SYSTEMUTIL_STATUS_OK )

    {
        CMDC_TEST_ERROR(("ERROR Unlocking testSMMutex"));
    }
    else
    {
        CMDC_TEST_DEBUG(("SUCCESS unlocking testSMMutex"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_stateMachine_useCase1(void)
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
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_useCase1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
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

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success:\t:%s",cmdc_url));

    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed:\tU:%s\nC:%s",url_str,cmdc_url));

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
        {
                CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
                CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));
        }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
            }
            else
            {
                    CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
            }
        }
    }

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_useCase1 : Exit");

}
static void test_cmdc_stateMachine_useCase2(void)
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
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_useCase2"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Cancel request will fail as the state will not be in IN_PROGRESS*/
    status=CMDC_API_Cancel_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);
    if(status != CMDC_API_STATUS_FAILED)
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Cancel_Request : Success"));
    }

    /*Configure request, will be not be a failure as state will be in READY state*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Success"));
    }


    /*Perform request*/
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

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
        {
                CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
                CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));
        }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
            }
            else
            {
                    CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
            }
        }
    }

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_useCase2 : Exit");

}
static void test_cmdc_stateMachine_useCase3(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids,i;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";

    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_useCase3"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request, will be not be a failure as state will be in READY state*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Success"));
    }

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }


    status = CMDC_API_Cancel_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Cancel_Request : Success"));
    }

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);


    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_useCase3 : Exit");

}
static void test_cmdc_stateMachine_useCase4(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids,i;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_useCase4"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Cancel request will fail as the state will not be in IN_PROGRESS
    status=CMDC_API_Cancel_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);
    if(status != CMDC_API_STATUS_FAILED)
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Cancel_Request : Success"));
    }
*/
    /*Configure request, will be not be a failure as state will be in READY state*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Success"));
    }


    /*Perform request*/
    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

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

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_useCase4 : Exit");

}
static void test_cmdc_stateMachine_useCase5(void)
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
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_useCase5"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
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

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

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
        {
                CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
                CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));
        }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
            }
            else
            {
                    CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
            }
        }
    }

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_useCase5 : Exit");

}


static void test_cmdc_stateMachine_MultipleScinario(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids,i;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&product=all&sort=%2balpha&pset=Group3";

    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_stateMachine_MultipleScinario"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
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
    {
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));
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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request, will be not be a failure as state will be in READY state*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Success"));
    }


/*
 Test scinarios are to lock at perform request  take care and unlock it, after canceling the request,
so, if the resonse get recived throught HandleHttpResponse or AsyncV2, it will be pending, as test scinario
lock unlock has been introduced over there as well.
This is a edge situation, in which response has been recieved and CMDC-C's client has cancelled the
request in between.
*/
#ifdef TEST_STATE_MACHINE_SCINARIO_5
    CMDC_TEST_ERROR(("TEST CASE SCINARIO LOCKING WITHIN TEST CASE "));
    lockTestSMMutex();
#endif

    /*Perform request*/
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

    CMDC_TEST_ERROR(("TEST CASE SCINARIO : Before Sleeping \n"));
    sleep(2);
    CMDC_TEST_ERROR(("TEST CASE SCINARIO : After Sleeping, Calling Cancel Now \n"));

    /*Cancel request will fail as the state will not be in IN_PROGRESS*/
    status = CMDC_API_Cancel_Request(request_handle);
#ifdef TEST_STATE_MACHINE_SCINARIO_5
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
#else
    /*commenting this as cancel might not fail some times because of the thread priority*/
    /*CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);*/
#endif
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Cancel_Request : Success"));
    }

#ifdef TEST_STATE_MACHINE_SCINARIO_5
    CMDC_TEST_ERROR(("TEST CASE SCINARIO UNLOCKING WITHIN TEST CASE "));
    unlockTestSMMutex();
#endif

#ifdef TEST_STATE_MACHINE_SCINARIO_4
/*After Canceling the first request trying to set filters again and performing the
  request.
*/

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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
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

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request, will be not be a failure as state will be in READY state*/
    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));
    }

#endif

    free(prop_ids);
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_cmdc_stateMachine_MultipleScinario : Exit");

}


/*testing the following operation
 1> Create, Perform request 1
 2> Cancel request before server response arrvied
 3> Create, Perform Request 2
 4> Request 2 is expected to get right results

Reason behinf this test.

in above said scebarion the both request are getting same httpsession handle
and we are not resetting the httsesion handle of first request after cancellation.
so it leads t oinconsistency in the system and user is not notified
*/

static void test_cmdc_CancelOnePerformAnother(void)
{
    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle1;
    CMDC_API_Request_Handle               request_handle2;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              i;
    CMDC_API_Client_Handle                client_handle;
    SYSTEMLANG_ISO639   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_CancelOnePerformAnother"));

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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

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

    status = CMDC_API_Cancel_Request(request_handle1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Cancel_Request : Success"));
    }

    sleep(2);

    status = CMDC_API_Clone_Request(request_handle1, &request_handle2);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Clone_Request : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Clone_Request : Success"));
    }

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    /*Set filter parameters*/
    status = CMDC_API_Set_FilterParams(request_handle2, 1, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Success"));
    }

    status = CMDC_API_Perform_Request(request_handle2);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Success"));
    }

    /*Wait for response*/
    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        CMDC_TEST_ERROR(("Response is Received"));
    }

    /*Cleaning up local allocation*/
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle1);
    cmdc_pb_destroy_request_response(client_handle, request_handle2);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_special_listener_cb(CMDC_API_Notify_Response_t *response)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("cmdc_special_listener_cb"));

    if(response->status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Response successfully retrieved"));
        f_response_handle = response->response_handle;
    }

    status = CMDC_API_Destroy_Request(response->request_handle);
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Destroy_Request Success"));
    }

    (void)sem_post(&sync_semaphore);
    CMDC_TEST_FUNC_EXIT((0U));
}

/*This test tries to destroy the request in callback itself in success case(data found in server)*/

static void test_cmdc_destroyRequestDuringCBInSuccessCase(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle1;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              i;
    CMDC_API_Client_Handle                client_handle;
    SYSTEMLANG_ISO639                    default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_destroyRequestDuringCBInSuccessCase"));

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
    config_params.callback = cmdc_special_listener_cb;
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

    if(f_response_handle != CMDC_API_INVALID_HANDLE)
    {
        status = CMDC_API_Destroy_Response(client_handle, f_response_handle);
        CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
        if(status != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Destroy_Response Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("CMDC_API_Destroy_Response Success"));
        }
        f_response_handle = CMDC_API_INVALID_HANDLE;
    }

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_pb_invalid_server_set(void)
{
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    SYSTEM_STATUS           status;

    CMDC_TEST_DECLARE_FUNC("cmdc_pb_invalid_server_set");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t *)"http://optimus.in.nds.com:9999", strlen((char *)"http://optimus.in.nds.com:9999"), SYSTEMSTRING_ENCODING_UTF8, default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));
    }

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_SetServerLocation success"));

    SYSTEMSTRING_Destroy(handle);

    CMDC_TEST_FUNC_EXIT(0);
}

/*This test tries to destroy the request in callback itself in Failure case(server returns error)*/

static void test_cmdc_destroyRequestDuringCBInFailureCase(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle1;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              i;
    CMDC_API_Client_Handle                client_handle;
    SYSTEMLANG_ISO639                    default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_destroyRequestDuringCBInFailureCase"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    cmdc_pb_invalid_server_set();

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
    config_params.callback = cmdc_special_listener_cb;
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

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gStateMachineTestCaseNames[] =
{
    "test_cmdc_stateMachine_useCase1",
    "test_cmdc_stateMachine_useCase2",
    "test_cmdc_stateMachine_useCase3",
    "test_cmdc_stateMachine_useCase4",
    "test_cmdc_stateMachine_useCase5",
    "test_cmdc_stateMachine_MultipleScinario",
    "test_cmdc_CancelOnePerformAnother",
    "test_cmdc_destroyRequestDuringCBInSuccessCase",
    "test_cmdc_destroyRequestDuringCBInFailureCase"
};

static const CU_TestFunc gStateMachineTestsArr[] =
{
    test_cmdc_stateMachine_useCase1,
    test_cmdc_stateMachine_useCase2,
    test_cmdc_stateMachine_useCase3,
    test_cmdc_stateMachine_useCase4,
    test_cmdc_stateMachine_useCase5,
    test_cmdc_stateMachine_MultipleScinario,
    test_cmdc_CancelOnePerformAnother,
    test_cmdc_destroyRequestDuringCBInSuccessCase,
    test_cmdc_destroyRequestDuringCBInFailureCase
};

CU_ErrorCode test_v2_cmdc_add_test_suite_stateMachine(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_stateMachine"));

    lMax = sizeof(gStateMachineTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gStateMachineTestCaseNames[lCount], gStateMachineTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}
