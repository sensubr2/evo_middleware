#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Client_Handle         f_client_handle;
extern CMDC_API_Object_Handle         g_response_handle;

#define CMDC_TEST_MAX_FACET_OBJECTS 11

extern SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE hdl, uint8_t **string);
extern sem_t sync_semaphore;
/*HELPER FUNCTION*/
static void verify_content_response(uint8_t *prop_ids, uint32_t numpropIds);
static void PrintOfferCookie(char* buff,uint32_t cookie_len);
static void Test_content_list_requestwithCookieHeader(CMDC_API_Client_Handle client_handle);
static void Test_Content_List_request_1(void);
static void Test_Content_List_request_2(void);
static void Test_Content_List_request_3(void);
static void Test_Content_List_request_4(void);
static void Test_Content_List_request_6(void);
static void Test_Content_List_request_7(void);
static void Test_Content_List_request_8(void);
static void Test_Content_List_request_9(void);
static void Test_Content_List_request_10(void);
static void Test_Content_clone_destroy_object(void);
static void Test_Content_List_request_facet(void);
static void Test_Content_NdsDrm_Price_content_dateTimeAdded(void);
static void Test_Content_delivery_type_property(void);
static void Test_Media_Classification_Type(void);
static void Test_Content_List_carousel_filter_and_parental_rating_scheme(void);
static void test_content_list_api_search_filter_sortString(void);
static void test_case_insensitive_string_compare(void);
static void test_extended_description(void);
static void test_entiltled_content_list_api(void);
static void Test_Content_List_request_With_New_Property(void);
static void Test_Content_List_request_with_dvb_quadreplet(void);
static void Test_Content_List_request_with_dvb_quadreplet_invalid_response(void);
static void Test_Content_List_request_with_tva_protocol(void);
static void Test_Content_List_request_FacetBroadcastDate24Values(void);
static void Test_Array_Index_Bounds_Retrieval_APIs(void);
static void CMDC_TestArrayOfInteger(CMDC_API_Object_Handle object_handle);
static void CMDC_TestDifferentDataType(CMDC_API_Object_Handle object_handle);
static void CMDC_TestArrayOfInt64(CMDC_API_Object_Handle object_handle);
static void CMDC_TestArrayOfSysTime(CMDC_API_Object_Handle object_handle);
static void CMDC_TestUndefinedEnumValue(CMDC_API_Object_Handle object_handle);
static void Test_Content_List_request_with_parent_group_id(void);
static void Test_Content_List_request_ForEntitledOfferIds(void);
static void Test_Content_List_request_ForGroupLocator(void);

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

static void PrintOfferCookie(char* buff,uint32_t cookie_len)
{
    int status;
    CMDC_TEST_DECLARE_FUNC(("PrintOfferCookie"));
    CMDC_TEST_DEBUG(("Buffer Updated : %s having size %d", buff, cookie_len));
    status = sem_post(&sync_semaphore);
    CU_ASSERT_EQUAL(status, 0);
    if(0 == status)
    {
        CMDC_TEST_DEBUG(("sem_post success"));
    }
    else
    {
        CMDC_TEST_ERROR(("sem_post failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);

}
static void Test_content_list_requestwithCookieHeader(CMDC_API_Client_Handle client_handle)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&isEntitled&product=all&sort=%2balpha&pset=Group1";
    uint32_t                              dif;
    int i=0;

    uint8_t url_str[300]="";
    CMDC_TEST_DECLARE_FUNC(("Test_content_list_requestwithCookieHeader"));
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
    num_prop_ids = 1;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;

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


    filterInfo[2].filter_param_id = CMDC_API_FILTER_B_IS_ENTITLED;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[2].value.bool_value) = CMDC_API_BOOLEAN_TRUE;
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
        CMDC_TEST_DEBUG(("URL validation : Success | cmdc_url[%s][%d]", cmdc_url, strlen((char *)cmdc_url)));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed | cmdc_url[%s] |\n| url_str[%s]",cmdc_url,url_str));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*
    status =  CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Destroy_Request Success"));
    }
*/
    free(prop_ids);

    for(; i < 2U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo[2].value.bool_value);
    free(filterInfo);
    free(sortInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    CMDC_TEST_FUNC_EXIT("Test_content_list_requestwithCookieHeader : Exit");
}
static void Test_Content_List_request_1(void)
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
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~vod&isEntitled&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    const uint8_t                         *offerCookie = (uint8_t *)"MyCookieName=MyCokieNumber; path=/; expires=Wednesday, 08-Jan-2013 13:00:00 GMT; secure";
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);
/*Testing offer cookie with the request, SPM will set CMDC_API_SetOfferCookieListener to CMDC,
  for entitlement request, cmdc-c will accept offer cookie from the CMDC-S, and will notify SPM
  with the cookie.*/
    status = CMDC_API_SetOfferCookieListener((CMDC_API_OfferCookieListener)PrintOfferCookie);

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

    num_prop_ids = 56;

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


    prop_ids[55] = CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID;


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

    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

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

    filterInfo[3].filter_param_id = CMDC_API_FILTER_B_IS_ENTITLED;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[3].value.bool_value) = CMDC_API_BOOLEAN_TRUE;
    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 4,filterInfo);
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
        CMDC_TEST_DEBUG(("URL validation : Success | cmdc_url[%s][%d]", cmdc_url, strlen((char *)cmdc_url)));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed | cmdc_url[%s] |\n| url_str[%s]",cmdc_url,url_str));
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
    free(filterInfo[3].value.bool_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    Test_content_list_requestwithCookieHeader(client_handle);

    /*Setting Offer Cookie with NULL parameters*/
    status = CMDC_API_SetOfferCookie(NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    status = CMDC_API_SetOfferCookie(offerCookie);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    /*1)This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes
    2) CMDC_RAM is containg the cookie header value, which will be removed only
    on termination of CMDC-C by calling CMDC_FreeCmdcCookieList(). And also, at
    case CMDC_API_ClearOfferCookie() is called to removed cookie stored for
    offer. Problem with test/scinario is checking the dynamically allocated memory
    to global variable g_cookie[] is still not removed 124 bytes are allocated
    for the gloabal variable g_cookie will be freed at time of termination.
    For clearing of the CMDC RAM stored offer cookie header.*/
    status = CMDC_API_ClearOfferCookie();
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    cmdc_SetExpectedMemLeakSize(40U);//+124U);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_1 : Exit");

}

static void Test_Content_List_request_2(void)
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

    uint8_t                               test_url[] = "/cmdc/content?facet=channel&filter=videoFormat~sd&sort=-broadcastDateTime&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_2"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 22;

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
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER;
    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
    filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_CHANNEL;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;


    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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
        {
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));
        }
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
    for(i = 0U; i < 2U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_2 : Exit");

}

static void Test_Content_List_request_3(void)
{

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
    uint32_t                              drm_indx = 0;
    uint32_t                              content_indx, i;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&filter=audioType~stereo&filter=aspectRatio~4%3A3&filter=videoFormat~sd&sort=%2balpha&pset=Group3";
    uint32_t                              dif;

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

   CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_3"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 28;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_BROADCASTER;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;

    prop_ids[21] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION;

    prop_ids[23] = CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY;

    prop_ids[24] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[25] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_I_PUSH_ID;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_AUDIO_TYPE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_AUDIO_TYPE_STEREO;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_I_ASPECT_RATIO;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_ASPECT_RATIO_16_9;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 4,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_BACKWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_4.cfg",&result_handle);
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
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
                }
            }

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
    for(i = 0U; i < 4U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_3 : Exit");

}

static void Test_Content_List_request_4(void)
{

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
    uint32_t                              drm_indx = 0;
    uint32_t                              content_indx, i,k;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handles[10];

    uint32_t                              credit_indx = 0;
    uint32_t                              credit_count = 0;
    CMDC_API_Object_Handle                credit_handles[10];

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint32_t                              material_indx = 0;
    uint32_t                              material_count = 0;
    CMDC_API_Object_Handle                material_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~widget&filter=audioType~surround&filter=aspectRatio~16%3A9&filter=videoFormat~hd&genre=e~2&sort=%2bbroadcastDateTime&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_4"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
            CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }

    num_prop_ids = 35;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION;
    prop_ids[1] = CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE;
    prop_ids[2] = CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME;
    prop_ids[3] = CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME;
    prop_ids[4] = CMDC_API_PROPERTY_CREDIT_S_ORGANISATION;

    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_BROADCASTER;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;
    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;

    prop_ids[23] = CMDC_API_PROPERTY_CONTENT_S_GENRE;
    prop_ids[24] = CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE;
    prop_ids[25] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_S_BROADCAST_LOGO_URL;

    prop_ids[28] = CMDC_API_PROPERTY_MEDIA_S_URI;
    prop_ids[29] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[30] = CMDC_API_PROPERTY_CREDIT_S_CONTRIBUTOR_ID;

    prop_ids[31] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[32] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[33] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[34] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_WIDGET;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_AUDIO_TYPE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_AUDIO_TYPE_SURROUND;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_I_ASPECT_RATIO;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_ASPECT_RATIO_16_9;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_S_GENRE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"e~2", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[4].value.str_handle[0]));

    status = CMDC_API_Set_FilterParams(request_handle, 5, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_BACKWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_5.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }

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

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_indx],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_CREDIT_OBJECT,
                                                            content_indx,
                                                            &credit_count,
                                                            &credit_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < credit_count; i++)
                            {
                                 credit_indx = (content_indx * TEST_MAX_NUM_CREDIT_OBJECTS_PER_CONTENT) + i;

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         credit_handles[i],
                                                                         CMDC_API_PROPERTY_CREDIT_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         credit_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                                /*Verify credit media object*/

                                 status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                                     credit_handles[i],
                                                                     CMDC_API_PROPERTY_CREDIT_OBJECT,
                                                                     CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                                     credit_indx,
                                                                     &media_count,
                                                                     &media_handles[0]);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                                 if(status != TEST_CMDC_STATUS_FAILED)
                                 {
                                     for(k = 0; k < media_count; k++)
                                     {
                                          media_indx = (content_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CONTENT) + k;

                                          /*verify media properties*/

                                          status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                                  media_handles[k],
                                                                                  CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                                                  num_prop_ids,
                                                                                  prop_ids,
                                                                                  media_indx);
                                          CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                                     }
                                 }

                                /*Verify credit relatedMaterial object*/

                                 status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                                     credit_handles[i],
                                                                     CMDC_API_PROPERTY_CREDIT_OBJECT,
                                                                     CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                     credit_indx,
                                                                     &material_count,
                                                                     &material_handles[0]);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                                 if(status != TEST_CMDC_STATUS_FAILED)
                                 {
                                     for(k = 0; k < material_count; k++)
                                     {
                                          material_indx = k;

                                          /*verify media properties*/

                                          status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                                  material_handles[k],
                                                                                  CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                                  num_prop_ids,
                                                                                  prop_ids,
                                                                                  material_indx);
                                          CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                                     }
                                 }


                            }
                        }
                    }
                }
            }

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
    for(i = 0U; i < 4U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Content_List_request_6(void)
{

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
    uint32_t                              drm_indx = 0;
    uint32_t                              content_indx, i;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~widget&filter=aspectRatio~4%3A3&filter=videoFormat~sd&sort=alpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_6"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 22;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_STAR_RATING;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
    filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_WIDGET;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_I_ASPECT_RATIO;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_ASPECT_RATIO_4_3;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetSortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("\nCMDC_API_Perform_Request : Success\n"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_7.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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

    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_6 : Exit");
}

static void Test_Content_List_request_7(void)
{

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
    uint32_t                              content_indx;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&filter=videoFormat~hd&sort=starRating&pset=Group3";
    uint32_t                              dif,i;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_7"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 16;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_STAR_RATING;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
    filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;

    status = CMDC_API_Set_FilterParams(request_handle, 2,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_8.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
                }
            }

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
    for(i = 0U; i < 2U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_7 : Exit");

}

static void Test_Content_List_request_8(void)
{
    /*Test request*/
    SYSTEM_STATUS                         status;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&filter=aspectRatio~4%3A3&filter=videoFormat~sd&sort=%2balpha&pset=Group3";
    uint8_t                               url_str[300]="";
    uint32_t                              dif, i;
    SYSTEMLANG_ISO639                     default_lang;
    const uint32_t                        numpropIDs = 6;

    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;


    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Client_Handle                client_handle;


    uint32_t prop_ids[6] = {
                                        CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING,
                                        CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE               ,
                                        CMDC_API_PROPERTY_CONTENT_S_PROVIDER                 ,
                                        CMDC_API_PROPERTY_CONTENT_S_PROVIDER_GROUP_ID        ,
                                        CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
                                        CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING
                            };

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_8"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    /*Generation of testURL*/
    urlgenerate(url_str,test_url);

    /*creating the request handle*/
    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    status = CMDC_API_Create_PropertyCollection(client_handle, numpropIDs, prop_ids, &prop_coll_handle);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    /*
     *Creating Collection of filter for the Offer List
     *Initialize filter parameters
     */
    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    /*As per the previeous test case_3*/
    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_I_ASPECT_RATIO;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_ASPECT_RATIO_16_9;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle,3,filterInfo);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    /*Intialize Sort Information*/
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;
    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }
    /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    /*should be changed to cmdc_response_listener_Cb*/
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    /*Perform request*/
    status = CMDC_API_Perform_Request(request_handle);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    /*Genterate RequestURL for testing purpose*/
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    }
    dif = strcmp((char*)cmdc_url,(char*)url_str);

    CU_ASSERT_EQUAL(0, dif);
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("url match: Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("url match : Failed"));
    }
    /*Free Request Url*/
    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Wait for response*/
    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("TEST_WaitForResponse : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("TEST_WaitForResponse : Failed"));
    }
    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        verify_content_response((uint8_t *)prop_ids,numpropIDs);
    }

    /*free() memory taken for filter and sort parameters*/
    for(i = 0U; i < 3U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_Content_List_request_9(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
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
    uint32_t                              content_index, i;

    uint32_t                              content_material_count = 0;
    CMDC_API_Object_Handle                content_material_handles[10];
    uint32_t                              content_material_index;

    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_9"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(2);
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

    num_prop_ids = 6;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[3] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL;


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

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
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

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_10.cfg", &result_handle);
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
                for(content_index = 0; content_index < content_count; content_index++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_index],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_index);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    /*Obtain material and count*/
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_index],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            content_index,
                                                            &content_material_count,
                                                            &content_material_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                        {
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                        }
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < content_material_count; i++)
                            {
                                content_material_index = (content_index * TEST_MAX_NUM_MATERIAL_OBJECTS_PER_CONTENT) + i;
                                /*Verify response of material object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        content_material_handles[i],
                                                                        CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                        num_prop_ids,
                                                                        prop_ids,
                                                                        content_material_index);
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
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}


static void Test_Content_List_request_with_tva_protocol(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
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
    uint32_t                              content_index, i;

    uint32_t                              content_material_count = 0;
    CMDC_API_Object_Handle                content_material_handles[10];
    uint32_t                              content_material_index;

    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?&sort=alpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_tva_protocol"));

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

    num_prop_ids = 6;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[3] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL;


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


    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetSortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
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

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_tva.cfg", &result_handle);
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
                for(content_index = 0; content_index < content_count; content_index++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_index],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_index);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    /*Obtain material and count*/
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_index],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            content_index,
                                                            &content_material_count,
                                                            &content_material_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                        {
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                        }
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < content_material_count; i++)
                            {
                                content_material_index = (content_index * TEST_MAX_NUM_MATERIAL_OBJECTS_PER_CONTENT) + i;
                                /*Verify response of material object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        content_material_handles[i],
                                                                        CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                        num_prop_ids,
                                                                        prop_ids,
                                                                        content_material_index);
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
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Content_List_request_with_cmdc_protocol(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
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
    uint32_t                              content_index, i;

    uint32_t                              content_material_count = 0;
    CMDC_API_Object_Handle                content_material_handles[10];
    uint32_t                              content_material_index;

    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?&sort=alpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_cmdc_protocol"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(5);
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

    num_prop_ids = 6;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[3] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL;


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


    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetSortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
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

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_tva.cfg", &result_handle);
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
                for(content_index = 0; content_index < content_count; content_index++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_index],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_index);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    /*Obtain material and count*/
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_index],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            content_index,
                                                            &content_material_count,
                                                            &content_material_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                        {
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                        }
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < content_material_count; i++)
                            {
                                content_material_index = (content_index * TEST_MAX_NUM_MATERIAL_OBJECTS_PER_CONTENT) + i;
                                /*Verify response of material object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        content_material_handles[i],
                                                                        CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                        num_prop_ids,
                                                                        prop_ids,
                                                                        content_material_index);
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
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}



static void Test_Content_List_request_10(void)
{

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
    uint32_t                              content_indx;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&filter=videoFormat~sd&filter=productionLocation~India&tariff=pay&sort=productionLocation&pset=Group3";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_10"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 11;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_CONTENT_SOURCE_WIDGET;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_CONTENT_VIDEO_FORMAT_HD;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_COUNTRY;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"India", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_PRICE_FILTER_PAY;

    status = CMDC_API_Set_FilterParams(request_handle, 4,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_COUNTRY_OF_ORIGIN;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success\n"));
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

    status = TEST_WaitForResponse(150);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_11.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
                }
            }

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
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 4U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

   CMDC_TEST_FUNC_EXIT("Exit");
}

static void Test_Content_clone_destroy_object(void)
{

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
    uint32_t                              content_indx;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facet=channel&filter=videoFormat~sd&sort=-broadcastDateTime&pset=Group3";
    uint32_t                              dif, i;

    uint8_t url_str[300]="";

    SYSTEMLANG_ISO639   default_lang;

    CMDC_API_Object_Handle                content_clone_handles[10];

    CMDC_TEST_DECLARE_FUNC(("Test_Content_clone_destroy_object"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

     urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 22;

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
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL;
    prop_ids[14] = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    prop_ids[15] = CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER;
    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    prop_ids[17] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[18] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
      filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));


     filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
     filterInfo[0].num_of_values = 1;
     filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
     *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_CHANNEL;

     filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
     filterInfo[1].num_of_values = 1;
     filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
     *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

     status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
     CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

     if(status != CMDC_API_STATUS_OK)
    {
         CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
     else
    {
         CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }

     sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

     sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
     sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
     sortInfo[0].num_of_values = 0U;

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

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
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
        {
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));
        }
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_indx = 0; content_indx < content_count; content_indx++)
                {

                    status = CMDC_API_Clone_Object(content_handles[content_indx],
                                                   &content_clone_handles[content_indx]);

                    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_clone_handles[content_indx],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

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
    for(i = 0; i < 2; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);
    for(content_indx = 0; content_indx < content_count; content_indx++)
    {
        status = CMDC_API_Destroy_Object(client_handle,content_clone_handles[content_indx]);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Content_List_request_facet(void)
{
    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              facet_value_obj_count = 0;
    CMDC_API_Object_Handle                facet_value_handles[10];
    uint32_t                              facet_index, uiIndex, prop_index;
    uint32_t                              numFacets;
    CMDC_API_Object_Handle                facetObject;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facet=source,channel,broadcaster,genre,tariff,videoFormat,audioLanguage,providerGroup,serviceId,broadcastDateTime~102345623000~102345629000,102345653000~102345659000&count=0";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[300]="";
    uint32_t                              facetPropertyIds[CMDC_TEST_MAX_FACET_OBJECTS];

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_facet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 22;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE;
    prop_ids[1] = CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[2] = CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL;
    prop_ids[3] = CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[4] = CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER;
    prop_ids[5] = CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[6] = CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE;
    prop_ids[7] = CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[8] = CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE;
    prop_ids[9] = CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[10] = CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT;
    prop_ids[11] = CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[12] = CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME;
    prop_ids[13] = CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[14] = CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE;
    prop_ids[15] = CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[16] = CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP;
    prop_ids[17] = CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_I_NUM_OF_CONTENTS;
    prop_ids[18] = CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT;
    prop_ids[19] = CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT;
    prop_ids[20] = CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID;
    prop_ids[21] = CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_I_NUM_OF_CONTENTS;


    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_ALL;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 0U;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values = 2;
    filterInfo[2].value.time_value = CMDC_MALLOC(2 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[2].value.time_value[0] = 102345623;
    filterInfo[2].value.time_value[1] = 102345653;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values = 2;
    filterInfo[3].value.time_value = CMDC_MALLOC(2 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[3].value.time_value[0] = 102345629;
    filterInfo[3].value.time_value[1] = 102345659;

    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_facet.cfg", &result_handle);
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
            numFacets = 1U;
            facetPropertyIds[0] = CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT;
            facetPropertyIds[1] = CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_OBJECT;
            facetPropertyIds[2] = CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_OBJECT;
            facetPropertyIds[3] = CMDC_API_PROPERTY_GENRE_FACET_VALUE_OBJECT;
            facetPropertyIds[4] = CMDC_API_PROPERTY_PRICE_FACET_VALUE_OBJECT;
            facetPropertyIds[5] = CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_OBJECT;
            facetPropertyIds[6] = CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_OBJECT;
            facetPropertyIds[7] = CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_OBJECT;
            facetPropertyIds[8] = CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_OBJECT;
            facetPropertyIds[9] = CMDC_API_PROPERTY_TEXT_FACET_VALUE_OBJECT;
            facetPropertyIds[10] = CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_OBJECT;

            status = CMDC_API_Get_PropertyObject(g_response_handle, CMDC_API_PROPERTY_FACET_OBJECT, 0U, &numFacets, &facetObject);
            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

            if(status == CMDC_API_STATUS_OK)
            {
                for(uiIndex = 0U; uiIndex < CMDC_TEST_MAX_FACET_OBJECTS; uiIndex++)
                {
                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        facetObject,
                                                        CMDC_API_PROPERTY_FACET_OBJECT,
                                                        facetPropertyIds[uiIndex],
                                                        0,
                                                        &facet_value_obj_count,
                                                        &facet_value_handles[0]);

                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    CMDC_TEST_ERROR(("facet_value_obj_count = %d", facet_value_obj_count));
                    if(status != TEST_CMDC_STATUS_OK)
                    {
                        CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                    }
                    prop_index = uiIndex * 2;
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(facet_index = 0; facet_index < facet_value_obj_count; facet_index++)
                        {
                            CMDC_TEST_ERROR(("facet_index : %d", facet_index));
                            status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                    facet_value_handles[facet_index],
                                                                    facetPropertyIds[uiIndex],
                                                                    2,
                                                                    &prop_ids[prop_index],
                                                                    facet_index);
                            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }
                }
            }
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

    for(uiIndex = 0U; uiIndex < 4U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }

    free(prop_ids);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Content_NdsDrm_Price_content_dateTimeAdded(void)
{
    /*Test request*/

    SYSTEM_STATUS                         status;
    SYSTEM_STATUS                         intStatus;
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

    uint8_t                               test_url[] = "/cmdc/content?facet=channel&sort=-broadcastDateTime&pset=Group0";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";
    uint32_t                               numElmts = 1U;
    SYSTEMTIME_TIMEDATE                    timeValue = 0U;


    CMDC_TEST_DECLARE_FUNC(("Test_Content_NdsDrm_Price_content_dateTimeAdded"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 7;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;

    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
    filterInfo = CMDC_MALLOC(1* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_CHANNEL;

    status = CMDC_API_Set_FilterParams(request_handle, 1, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_12.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }

            intStatus = CMDC_API_Create_PropertyTime(content_handles[0],
                                                     CMDC_API_PROPERTY_CONTENT_SYSTIME_DATE_TIME_ADDED,
                                                     0U,
                                                     &numElmts,
                                                     &timeValue);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(245789124, timeValue);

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
    for(i = 0U; i < 1U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_NdsDrm_Price_content_dateTimeAdded : Exit");

}

static void Test_Content_delivery_type_property(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint32_t                              *prop_ids;
    uint32_t                              num_prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=videoFormat~sd&deliveryType=dvb&deliveryType=mpegdashabr&pset=Group3";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_delivery_type_property"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_URI;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_DELIVERY_TYPE;
    filterInfo[1].num_of_values = 2;
    filterInfo[1].value.int_value = CMDC_MALLOC(2 * sizeof(uint32_t));
    filterInfo[1].value.int_value[0] = CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB;
    filterInfo[1].value.int_value[1] = CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_13.cfg",&result_handle);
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
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                0,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            CMDC_TEST_ERROR(("CONTENT_COUNT %d \n",content_count));
            if(status != TEST_CMDC_STATUS_OK)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
                }
            }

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
    for(i = 0U; i < 1U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_delivery_type_property : Exit");

}

static void Test_Media_Classification_Type(void)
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

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=videoFormat~3d&sort=%2balpha&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Media_Classification_Type"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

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
    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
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

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_media_type.cfg",&result_handle);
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
    free(filterInfo[0].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Media_Classification_Type : Exit");

}

static void Test_Content_List_carousel_filter_and_parental_rating_scheme(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;

    uint32_t                              *prop_ids;
    uint32_t                              num_prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              parental_count = 0;
    CMDC_API_Object_Handle                parental_handles[10];
    uint32_t                              parental_indx;

    uint32_t                              starRatings_count = 0;
    CMDC_API_Object_Handle                starRatings_handles[10];
    uint32_t                              starRatings_indx;

    uint32_t                              caParameter_count = 0;
    CMDC_API_Object_Handle                caParameter_handles[10];
    uint32_t                              caParameter_indx;

    uint32_t                              groupReference_count = 0;
    CMDC_API_Object_Handle                groupReference_handles[10];
    uint32_t                              groupReference_indx;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?carousel=false&jump=abc&sort=%2balpha&sort=%2bpopularity&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_carousel_filter_and_parental_rating_scheme"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 20;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_SHOW_DISPLAY_STRING;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_B_LIVE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[3] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME;
    prop_ids[4] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_B_FIRST_RUN;
    prop_ids[6] = CMDC_API_PROPERTY_STAR_RATINGS_S_KEY;
    prop_ids[7] = CMDC_API_PROPERTY_STAR_RATINGS_I_VALUE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_B_CDVR_AVAILABLE;
    prop_ids[11] = CMDC_API_PROPERTY_CONTENT_I_EMI;
    prop_ids[12] = CMDC_API_PROPERTY_CONTENT_B_ICT;
    prop_ids[13] = CMDC_API_PROPERTY_CONTENT_S_SERVICE_ID;
    prop_ids[14] = CMDC_API_PROPERTY_CA_PARAMETER_S_KEY;
    prop_ids[15] = CMDC_API_PROPERTY_CA_PARAMETER_S_VALUE;
    prop_ids[16] = CMDC_API_PROPERTY_CONTENT_B_HAS_CHAPTERS;
    prop_ids[17] = CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE;
    prop_ids[18] = CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID;
    prop_ids[19] = CMDC_API_PROPERTY_CONTENT_S_STREAMING_POLICY;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_B_CAROUSEL;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[1].filter_param_id   = CMDC_API_FILTER_S_JUMP;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"abc", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    sortInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_POPULARITY;
    sortInfo[1].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[1].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 2, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
    }
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    urlgenerate(url_str, test_url);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_parental_rating_scheme.cfg",&result_handle);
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
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_indx],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        content_handles[content_indx],
                                                        TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                        CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                        content_indx,
                                                        &parental_count,
                                                        &parental_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < parental_count; i++)
                        {
                             parental_indx = i;

                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     parental_handles[i],
                                                                     CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     parental_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        content_handles[content_indx],
                                                        TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                        CMDC_API_PROPERTY_STAR_RATINGS_OBJECT,
                                                        content_indx,
                                                        &starRatings_count,
                                                        &starRatings_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < starRatings_count; i++)
                        {
                             starRatings_indx = i;

                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     starRatings_handles[i],
                                                                     CMDC_API_PROPERTY_STAR_RATINGS_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     starRatings_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        content_handles[content_indx],
                                                        TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                        CMDC_API_PROPERTY_CA_PARAMETER_OBJECT,
                                                        content_indx,
                                                        &caParameter_count,
                                                        &caParameter_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < caParameter_count; i++)
                        {
                             caParameter_indx = i;

                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     caParameter_handles[i],
                                                                     CMDC_API_PROPERTY_CA_PARAMETER_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     caParameter_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        content_handles[content_indx],
                                                        TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                        CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT,
                                                        content_indx,
                                                        &groupReference_count,
                                                        &groupReference_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < groupReference_count; i++)
                        {
                             groupReference_indx = i;

                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     groupReference_handles[i],
                                                                     CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     groupReference_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }

                }
            }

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

    free(filterInfo[0].value.bool_value);
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy((filterInfo[1].value.str_handle[0])))
        CMDC_TEST_ERROR(("SYSTEMSTRING_Destroy : Failed"));
    free(filterInfo[1].value.str_handle);
    free(filterInfo);

    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_List_carousel_filter_and_parental_rating_scheme : Exit");

}

static void test_content_list_api_search_filter_sortString(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?searchCriterion=sortTitle~a";
    uint32_t                              dif;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_list_api_search_filter_sortString"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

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
    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id    = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[0].num_of_values      = 1U;
    filterInfo[0].value.int_value    = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_SORTTITLE;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"a", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }


    filterInfo[2].filter_param_id  = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.int_value  = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING;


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
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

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
    urlgenerate(url_str,test_url);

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

    free(filterInfo[0].value.int_value);
    free(filterInfo[2].value.int_value);

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy((filterInfo[1].value.str_handle[0])))
        CMDC_TEST_ERROR(("SYSTEMSTRING_Destroy Failed"));
    free(filterInfo[1].value.str_handle);

   free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_list_api_search_filter_sortString : Exit");

}

static void test_case_insensitive_string_compare(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Client_Handle                client_handle;
    uint32_t                              num_prop_ids;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;


    TEST_CMDC_RESULT_HANDLE               result_handle;

    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~xpush&filter=audioType~dolby%20digital&filter=videoFormat~sd&pset=Group1";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

   CMDC_TEST_DECLARE_FUNC(("test_case_insensitive_string_compare"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_XPUSH;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_AUDIO_TYPE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    urlgenerate(url_str,test_url);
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_strcasecmp.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
        }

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

    free(prop_ids);

    for(i = 0U;i < 3U;i++)
        free(filterInfo[i].value.int_value);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_case_insensitive_string_compare : Exit");
}

static void test_extended_description(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Client_Handle                client_handle;
    uint32_t                              num_prop_ids;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;


    TEST_CMDC_RESULT_HANDLE               result_handle;

    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              extended_desc_indx = 0;
    uint32_t                              extended_desc_count = 0;
    CMDC_API_Object_Handle                extended_desc_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~widget&filter=audioType~surround&filter=videoFormat~3d&pset=Group1";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

   CMDC_TEST_DECLARE_FUNC(("test_case_insensitive_string_compare"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }
    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY;
    prop_ids[2] = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));
    }
     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_WIDGET;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_AUDIO_TYPE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_AUDIO_TYPE_SURROUND;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;

    status = CMDC_API_Set_FilterParams(request_handle, 3,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }
    urlgenerate(url_str,test_url);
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_extended_description.cfg",&result_handle);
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
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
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
                        /*Verify extended description object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            content_handles[content_indx],
                                                            TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                            CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT,
                                                            content_indx,
                                                            &extended_desc_count,
                                                            &extended_desc_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < extended_desc_count; i++)
                            {
                                 extended_desc_indx = i;

                                 /*verify extended description properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         extended_desc_handles[i],
                                                                         CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         extended_desc_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }
                }
            }
        }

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

    free(prop_ids);

    for(i = 0U;i < 3U;i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_case_insensitive_string_compare : Exit");
}

static void test_entiltled_content_list_api(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    CMDC_API_Sort_Info_t                     *sortInfo = NULL;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/client/1234/content/entitled?lang=eng&ncid=ncidMask&sort=%2bpurchaseDateTime";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_entiltled_content_list_api"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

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

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"1234", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    status = SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[1].value.syslang_handle);
    CU_ASSERT_EQUAL(SYSTEMLANG_STATUS_OK, status);
    if(status != SYSTEMLANG_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_NCID_MASK;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"ncidMask", 8U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    }

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_PURCHASE_DATE_TIME;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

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
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_ENTITLED_CONTENT_LIST;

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
    urlgenerate(url_str,test_url);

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

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.syslang_handle);
    free(filterInfo[2].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_entiltled_content_list_api");

}

static void Test_Content_List_request_With_New_Property(void)
{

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
    uint32_t                              content_indx;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&filter=videoFormat~sd&filter=productionLocation~India&tariff=pay&sort=productionLocation&pset=Group3";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639   default_lang;


    SYSTEMSTRING_Handle                   *act_prop_value = NULL;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_With_New_Property"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    num_prop_ids = 11;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyCollection : Success"));

     filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_CONTENT_SOURCE_WIDGET;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_CONTENT_VIDEO_FORMAT_HD;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_COUNTRY;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"India", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_PRICE_FILTER_PAY;

    status = CMDC_API_Set_FilterParams(request_handle, 4,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_COUNTRY_OF_ORIGIN;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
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
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success\n"));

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

    status = TEST_WaitForResponse(150);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_11.cfg",&result_handle);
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

    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    free(act_prop_value);
    for(uiIndex = 0U; uiIndex < 4U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.int_value);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

   CMDC_TEST_FUNC_EXIT("Exit");
}

static void Test_Content_List_request_with_dvb_quadreplet(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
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
    uint32_t                              content_index;

    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?filter=source~ltv&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_dvb_quadreplet"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(3);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

     filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_CONTENT_SOURCE_WIDGET;

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    /*Perform request*/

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

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_14.cfg", &result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                0,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_index = 0; content_index < content_count; content_index++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_handles[content_index],
                                                            CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_index);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
    free(filterInfo[0].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_Content_List_request_with_dvb_quadreplet_invalid_response(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?&sort=%2balpha&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_dvb_quadreplet_invalid_response"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Perform request*/

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_14.cfg", &result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                0,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

/*
 *The following test case checks for all possible combination of uiIndex and NumOf elements that could be
 *passed to get_property_apis to check for array out of bound retreivals.
 */

/*
 * This test case also checks if error is returned in case of datatype mismatch between schema and response.
 */
static void Test_Array_Index_Bounds_Retrieval_APIs(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    uint32_t                              uiIndex = 0U;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10] = {0U};
    uint32_t                              i = 0U,j = 0U;

    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10] = {0U};

    uint32_t                              audio_count = 0;
    SYSTEMSTRING_Handle                   audio_handles[10] = {0U};

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?count=3&filter=source~vod";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[300]="";

    uint8_t                               audio_langs[5][4] = {
                                                                "eng",
                                                                "frn",
                                                                "hin",
                                                                "hew",
                                                                "kan"
                                                              };

    uint8_t                              *verifyAudioLang = NULL;


    CMDC_TEST_DECLARE_FUNC(("Test_Array_Index_Bounds_Retrieval_APIs"));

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

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_COUNT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 3;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_VOD;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 2,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    }

    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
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

        content_count = 1U;
        uiIndex = 4U;

        status = CMDC_API_Get_PropertyObject(g_response_handle,
                                             CMDC_API_PROPERTY_CONTENT_OBJECT,
                                             uiIndex,
                                             &content_count,
                                             content_handles);

        CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);
        CU_ASSERT_EQUAL(0U, content_count);

        content_count = 2U;
        uiIndex = 2U;

        status = CMDC_API_Get_PropertyObject(g_response_handle,
                                             CMDC_API_PROPERTY_CONTENT_OBJECT,
                                             uiIndex,
                                             &content_count,
                                             content_handles);

        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        CU_ASSERT_EQUAL(1U, content_count);

        content_count = 1U;
        uiIndex = 2U;

        status = CMDC_API_Get_PropertyObject(g_response_handle,
                                             CMDC_API_PROPERTY_CONTENT_OBJECT,
                                             uiIndex,
                                             &content_count,
                                             content_handles);

        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        CU_ASSERT_EQUAL(1U, content_count);

        content_count = 3U;
        uiIndex = 0U;

        status = CMDC_API_Get_PropertyObject(g_response_handle,
                                             CMDC_API_PROPERTY_CONTENT_OBJECT,
                                             uiIndex,
                                             &content_count,
                                             content_handles);

        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        CU_ASSERT_EQUAL(3U, content_count);

        if(content_count == 3U)
        {

            media_count = 2U;
            uiIndex = 0U;

            status = CMDC_API_Get_PropertyObject(content_handles[0],
                                                 CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                                 uiIndex,
                                                 &media_count,
                                                 media_handles);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(1U, media_count);


/*Check for all possible combination of uiIndex and audio_count that can be passed to CMDC_API_Create_PropertyString*/
            audio_count = 5;
            uiIndex = 0U;

            status = CMDC_API_Create_PropertyString(content_handles[0],
                                                    CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,
                                                    uiIndex,
                                                    &audio_count,
                                                    audio_handles);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(5U, audio_count);

            for(i = 0U;i < audio_count;i++)
            {
                status = test_cmdc_GetStringFromHandle(audio_handles[i],
                                                       (uint8_t **)&verifyAudioLang);
                dif = strcmp((char *)audio_langs[i],(char*)verifyAudioLang);
                CU_ASSERT_EQUAL(0, dif);
                SYSTEMSTRING_Destroy(audio_handles[i]);
                free(verifyAudioLang);
            }


            audio_count = 2;
            uiIndex = 2U;

            status = CMDC_API_Create_PropertyString(content_handles[0],
                                                    CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,
                                                    uiIndex,
                                                    &audio_count,
                                                    audio_handles);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(2U, audio_count);

            for(i = uiIndex, j = 0U;j < audio_count;i++, j++)
            {
                status = test_cmdc_GetStringFromHandle(audio_handles[j],
                                                       (uint8_t **)&verifyAudioLang);
                dif = strcmp((char *)audio_langs[i],(char*)verifyAudioLang);
                CU_ASSERT_EQUAL(0, dif);
                SYSTEMSTRING_Destroy(audio_handles[j]);
                free(verifyAudioLang);
            }

            audio_count = 10;
            uiIndex = 0U;

            status = CMDC_API_Create_PropertyString(content_handles[0],
                                                    CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,
                                                    uiIndex,
                                                    &audio_count,
                                                    audio_handles);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(5U, audio_count);

            for(i = uiIndex, j = 0U;j < audio_count;i++, j++)
            {
                status = test_cmdc_GetStringFromHandle(audio_handles[j],
                                                       (uint8_t **)&verifyAudioLang);
                dif = strcmp((char *)audio_langs[i],(char*)verifyAudioLang);
                CU_ASSERT_EQUAL(0, dif);
                SYSTEMSTRING_Destroy(audio_handles[j]);
                free(verifyAudioLang);
            }

            audio_count = 1;
            uiIndex = 6U;

            status = CMDC_API_Create_PropertyString(content_handles[0],
                                                    CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,
                                                    uiIndex,
                                                    &audio_count,
                                                    audio_handles);

            CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);
            CU_ASSERT_EQUAL(0U, audio_count);

/*Test if array of integers can be retrieved succesfully*/
            CMDC_TestArrayOfInteger(content_handles[0]);

/*
 * Checks if error is returned in case of datatype mismatch between schema and response.
 */
            CMDC_TestDifferentDataType(content_handles[0]);

/*Test if array of int64 can be retrieved succesfully*/
            CMDC_TestArrayOfInt64(content_handles[0]);

/*Test if array of sysTime can be retrieved successfully*/
            CMDC_TestArrayOfSysTime(content_handles[0]);

/*Test undefined enum value*/
            CMDC_TestUndefinedEnumValue(content_handles[0]);

        }

    }

    for(i = 0U; i < 2U; i++)
    {
        free(filterInfo[i].value.int_value);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Array_Index_Bounds_Retrieval_APIs : Exit");

}

/*Test if array of integers can be retrieved succesfully*/
static void CMDC_TestArrayOfInteger(CMDC_API_Object_Handle object_handle)
{

    uint32_t                              score_count = 0, uiIndex = 0U, i = 0U, j = 0U;
    uint32_t                              intValues[10];
    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_OK;
    uint32_t                              expIntValues[5] = {
                                                                (uint32_t)4294967295UL,
                                                                1,
                                                                32695,
                                                                5,
                                                                700
                                                            };

    score_count = 5;
    uiIndex = 0U;

    lStatus = CMDC_API_Get_PropertyInt(object_handle,
                                      CMDC_API_PROPERTY_CONTENT_I_SCORE,
                                      uiIndex,
                                      &score_count,
                                      intValues);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(5U, score_count);

    for(i = 0U;i < score_count;i++)
    {
        CU_ASSERT_EQUAL(expIntValues[i], intValues[i]);
    }

    score_count = 2;
    uiIndex = 2U;

    lStatus = CMDC_API_Get_PropertyInt(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_SCORE,
                                        uiIndex,
                                        &score_count,
                                        intValues);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(2U, score_count);

    for(i = uiIndex, j = 0U;i < score_count;i++, j++)
    {
        CU_ASSERT_EQUAL(expIntValues[i], intValues[j]);
    }

    score_count = 10;
    uiIndex = 0U;

    lStatus = CMDC_API_Get_PropertyInt(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_SCORE,
                                        uiIndex,
                                        &score_count,
                                        intValues);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(5U, score_count);

    for(i = uiIndex, j = 0U;i < score_count;i++, j++)
    {
        CU_ASSERT_EQUAL(expIntValues[i], intValues[j]);
    }

    score_count = 1;
    uiIndex = 6U;

    lStatus = CMDC_API_Get_PropertyInt(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_SCORE,
                                        uiIndex,
                                        &score_count,
                                        intValues);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, score_count);

}

/*
 * Checks if error is returned in case of datatype mismatch between schema and response.
 */
static void CMDC_TestDifferentDataType(CMDC_API_Object_Handle object_handle)
{

    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_OK;
    uint32_t                              Count = 0U;
    CMDC_API_Boolean_Type_t               boolValue = CMDC_API_BOOLEAN_FALSE;
    uint32_t                              intValue = 0U;
    SYSTEMTIME_TIMEDATE                   timeValue;
    SYSTEMSTRING_Handle                   strHandle;
    SYSTEMLOCATOR_Handle                  syslocHandle;

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyBool(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_ADULT,
                                        0U,
                                        &Count,
                                        &boolValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, boolValue);
    CU_ASSERT_EQUAL(1, Count);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyBool(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE,
                                        0U,
                                        &Count,
                                        &boolValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, boolValue);
    CU_ASSERT_EQUAL(1, Count);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyBool(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID,
                                        0U,
                                        &Count,
                                        &boolValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyBool(object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_HDCP,
                                        0U,
                                        &Count,
                                        &boolValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_TYPE,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1U, Count);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_SOURCE,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;

    lStatus = CMDC_API_Create_PropertyTime( object_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                            0U,
                                            &Count,
                                            &timeValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;

    lStatus = CMDC_API_Create_PropertyTime( object_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                            0U,
                                            &Count,
                                            &timeValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;
    lStatus = CMDC_API_Create_PropertyString( object_handle,
                                             CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                             0U,
                                             &Count,
                                             &strHandle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;
    lStatus = CMDC_API_Create_PropertyString( object_handle,
                                             CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
                                             0U,
                                             &Count,
                                             &strHandle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;
    lStatus = CMDC_API_Create_PropertyLocator(object_handle,
                                              CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                              0U,
                                              &Count,
                                              &syslocHandle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

    Count = 1U;
    lStatus = CMDC_API_Create_PropertyLocator(object_handle,
                                              CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                              0U,
                                              &Count,
                                              &syslocHandle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

}

/*Price is not expected as array here it is used  for testing purpose only*/
static void CMDC_TestArrayOfInt64(CMDC_API_Object_Handle object_handle)
{

    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_OK;
    uint32_t                              Count = 0U;
    CMDC_API_Object_Handle                drm_handles[10];
    xuint64_t                             int64Value[10];

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyObject(object_handle,
                                         CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES,
                                         0U,
                                         &Count,
                                         drm_handles);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1U, Count);

    Count = 3U;
    lStatus = CMDC_API_Get_PropertyInt64(drm_handles[0],
                                          CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE,
                                          0U,
                                          &Count,
                                          int64Value);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(3U, Count);
    CU_ASSERT_EQUAL(1844674407370955LLU, int64Value[0]);
    CU_ASSERT_EQUAL(554294967295LLU, int64Value[1]);
    CU_ASSERT_EQUAL(664294966666LLU, int64Value[2]);

}

static void CMDC_TestArrayOfSysTime(CMDC_API_Object_Handle object_handle)
{

    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_OK;
    uint32_t                              Count = 0U;
    SYSTEMTIME_TIMEDATE                   sysTimeValue[10];
    SYSTEMTIME_TIMEDATE                   verifysysTimeValue[3] = {
                                                                    1322031585,
                                                                    1321599020,
                                                                    1321599020
                                                                  };

    Count = 3U;
    lStatus = CMDC_API_Create_PropertyTime(object_handle,
                                          CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                          0U,
                                          &Count,
                                          sysTimeValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(3U, Count);

    CU_ASSERT_EQUAL(verifysysTimeValue[0], sysTimeValue[0]);
    CU_ASSERT_EQUAL(verifysysTimeValue[1], sysTimeValue[1]);
    CU_ASSERT_EQUAL(verifysysTimeValue[2], sysTimeValue[2]);

}

/*This test case is to test enum value with wrong string, the values given are never comes in response.This is done for test purpose only*/

static void CMDC_TestUndefinedEnumValue(CMDC_API_Object_Handle object_handle)
{

    uint32_t            Count = 0U, intValue = 1U;
    SYSTEM_STATUS       lStatus = CMDC_API_STATUS_OK;

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1U, Count);
    CU_ASSERT_EQUAL(CMDC_API_PB_UNDEFINED_VALUE, intValue);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1U, Count);
    CU_ASSERT_EQUAL(CMDC_API_PB_UNDEFINED_VALUE, intValue);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, lStatus);
    CU_ASSERT_EQUAL(1U, Count);
    CU_ASSERT_EQUAL(CMDC_API_PB_UNDEFINED_VALUE, intValue);

    Count = 1U;

    lStatus = CMDC_API_Get_PropertyInt( object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                                        0U,
                                        &Count,
                                        &intValue);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, lStatus);
    CU_ASSERT_EQUAL(0U, Count);

}
static void Test_Content_List_request_FacetBroadcastDate24Values(void)
{
    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facet=broadcastDateTime~102345623000~102345629000,102346623000~102346629000,102347623000~102347629000,102348623000~102348629000,102349623000~102349629000,102350623000~102350629000,102351623000~102351629000,102352623000~102352629000,102353623000~102353629000,102354623000~102354629000,102355623000~102355629000,102356623000~102356629000,102357623000~102357629000,102358623000~102358629000,102359623000~102359629000,102360623000~102360629000,102361623000~102361629000,102362623000~102362629000,102363623000~102363629000,102364623000~102364629000,102365623000~102365629000,102366623000~102366629000,102367623000~102367629000,102368623000~102368629000&count=5";
    uint32_t                              dif, i;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[2000]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_FacetBroadcastDate24Values"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }

    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 5U;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values = 24;
    filterInfo[2].value.time_value = CMDC_MALLOC(24 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[2].value.time_value[0] = 102345623;

    for(i = 1; i < 24; i++)
    {
        filterInfo[2].value.time_value[i] = (102345623 + (i * 1000));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values = 24;
    filterInfo[3].value.time_value = CMDC_MALLOC(24 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[3].value.time_value[0] = 102345629;

    for(i = 1; i < 24; i++)
    {
        filterInfo[3].value.time_value[i] = (102345629 + (i * 1000));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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

    for(i = 0U; i < 4U; i++)
    {
        free(filterInfo[i].value.str_handle);
    }

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_Content_List_request_with_parent_group_id(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?parentGroupId=GroupId1&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_parent_group_id"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(3);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"GroupId1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    /*Perform request*/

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

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    free(prop_ids);
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}


static void Test_Content_List_request_ForEntitledOfferIds(void)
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
    uint32_t                              content_indx = 0, i;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?contentSize=detailed&filter=source~pvr&isEntitled&product=all&sort=%2balpha&pset=Group3";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";
    CMDC_API_Boolean_Type_t entitlement_status = CMDC_API_BOOLEAN_FALSE;
    uint32_t client_offer_id_list[5];

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_ForEntitledOfferIds"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    /*Client sets a list of entitled offer ids in CMDC client*/
    client_offer_id_list[0] = 488U;
    client_offer_id_list[1] = 152U;
    client_offer_id_list[2] = 391U;
    client_offer_id_list[3] = 28U;
    client_offer_id_list[4] = 128U;

    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);
    /*Case : to retrieve offer cookie with the entitlement request.*/
    status = CMDC_API_SetOfferCookieListener((CMDC_API_OfferCookieListener)PrintOfferCookie);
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
    num_prop_ids = 1;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS;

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
    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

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
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_PVR;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_B_IS_ENTITLED;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[3].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/
    status = CMDC_API_Set_FilterParams(request_handle, 4,filterInfo);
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
        CMDC_TEST_DEBUG(("URL validation : Success | cmdc_url[%s]",cmdc_url));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed| cmdc_url[%s] |\n| url_str[%s]",cmdc_url,url_str));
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_content_offer_list.cfg",&result_handle);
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
                CMDC_TEST_DEBUG(("Content count is %d",content_count));

                /*Case 1 : When client(SPM) has not set a list and passes invalid paramters */

                status = CMDC_API_SetEntitledOfferIDList(0, NULL);
                CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

                if(content_indx != content_count)
                {
                    status = CMDC_API_Util_GetContentEntitlementStatus(content_handles[content_indx],
                                                                       &entitlement_status);

                    CU_ASSERT_EQUAL(CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET, status);
                    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_FALSE, entitlement_status);
                }

                status = CMDC_API_SetEntitledOfferIDList(5, client_offer_id_list);
                CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

                if(status != CMDC_API_STATUS_OK)
                {
                    CMDC_TEST_ERROR(("CMDC_TestSetEntitledOfferIdList : Failed"));
                }
                else
                {
                    CMDC_TEST_DEBUG(("CMDC_TestSetEntitledOfferIdList : Success"));
                }

                /*Case 2 : When one of the offer id in the CMDC list has a match in the list set by the client(SPM)*/
                status = CMDC_API_Util_GetContentEntitlementStatus(content_handles[content_indx],
                                                                   &entitlement_status);

                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, entitlement_status);

                content_indx++;

                /*Case 3 : When none of the offer id in the CMDC list has a match in the list set by the client(SPM)*/

                if(content_indx != content_count)
                {
                    status = CMDC_API_Util_GetContentEntitlementStatus(content_handles[content_indx],
                                                                       &entitlement_status);

                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_FALSE, entitlement_status);
                }

                content_indx++;


                /*Case 4 : When client(SPM) updates the list and one of the offer id in CMDC list has a match in list set by client*/

                client_offer_id_list[0] = 480U;
                client_offer_id_list[1] = 100U;
                client_offer_id_list[2] = 127U;

                status = CMDC_API_SetEntitledOfferIDList(3, client_offer_id_list);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                if(content_indx != content_count)
                {
                    status = CMDC_API_Util_GetContentEntitlementStatus(content_handles[content_indx],
                                                                       &entitlement_status);

                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, entitlement_status);
                }

                content_indx++;

                /*Case 5 : When CMDC content has no offer id present*/

                if(content_indx != content_count)
                {
                    status = CMDC_API_Util_GetContentEntitlementStatus(content_handles[content_indx],
                                                                       &entitlement_status);

                    CU_ASSERT_EQUAL(CMDC_API_UTIL_STATUS_CONTENT_OFFERS_NOT_PRESENT, status);
                    CU_ASSERT_EQUAL(CMDC_API_BOOLEAN_TRUE, entitlement_status);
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
    free(filterInfo[3].value.bool_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
/*CMDC_RAM is containg the cookie header value, which will be removed only
    on termination of CMDC-C by calling CMDC_FreeCmdcCookieList().
    Problem with test/scinario is checking the dynamically allocated memory
    to global variable g_cookie[] is still not removed 124 bytes are allocated
    for the gloabal variable g_cookie will be freed at time of termination.*/
    cmdc_SetExpectedMemLeakSize(124U);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_Content_List_request_ForEntitledOfferIds : Exit");

}

static void Test_Content_List_request_ForGroupLocator(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    CMDC_API_Object_Handle                content_handle = 0U;
    uint32_t                              num_elmts = 1U;
    SYSTEMLOCATOR_Handle                  act_prop_value;
    uint8_t                               *exp_prop_value = (uint8_t *)"content1";
    uint8_t act_prop_string[TEST_CMDC_MAX_SYSLOC_STRING_SIZE] = {0U};
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_ForGroupLocator"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(1);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_I_TYPE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    /*Perform request*/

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

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
        /*Get the object handle*/
        if((status = CMDC_API_Get_PropertyObject(g_response_handle,CMDC_API_PROPERTY_CONTENT_OBJECT
                                                 ,0,&num_elmts,&content_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));
        }
        else
        {
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            /*Retrieve actual value of Sysloc property from CMDC*/
            status = CMDC_API_Create_PropertyLocator(content_handle, CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER
                                                     ,0,&num_elmts,&act_prop_value);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            status = SYSTEMLOCATOR_GetStringProperty(act_prop_value,SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,TEST_CMDC_MAX_SYSLOC_STRING_SIZE,act_prop_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);

            if(SYSTEMLOCATOR_STATUS_OK == status)
            {
                CU_ASSERT_EQUAL(0,strcmp((char *)act_prop_string,(char *)exp_prop_value));
                CMDC_TEST_ERROR(("Expected String Value : %s\n",exp_prop_value));
                CMDC_TEST_ERROR(("Actual String Value : %s\n",act_prop_string));
            }

            SYSTEMLOCATOR_Delete(act_prop_value);
        }
    }
    free(prop_ids);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}
#if 0
static void Test_Content_List_request_FacetBroadcastDate24Values(void)
{
    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facet=broadcastDateTime~102345623000~102345629000,102346623000~102346629000,102347623000~102347629000,102348623000~102348629000,102349623000~102349629000,102350623000~102350629000,102351623000~102351629000,102352623000~102352629000,102353623000~102353629000,102354623000~102354629000,102355623000~102355629000,102356623000~102356629000,102357623000~102357629000,102358623000~102358629000,102359623000~102359629000,102360623000~102360629000,102361623000~102361629000,102362623000~102362629000,102363623000~102363629000,102364623000~102364629000,102365623000~102365629000,102366623000~102366629000,102367623000~102367629000,102368623000~102368629000&count=5";
    uint32_t                              dif, i;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[2000]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_FacetBroadcastDate24Values"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }

    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 5U;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values = 24;
    filterInfo[2].value.time_value = CMDC_MALLOC(24 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[2].value.time_value[0] = 102345623;

    for(i = 1; i < 24; i++)
    {
        filterInfo[2].value.time_value[i] = (102345623 + (i * 1000));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values = 24;
    filterInfo[3].value.time_value = CMDC_MALLOC(24 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[3].value.time_value[0] = 102345629;

    for(i = 1; i < 24; i++)
    {
        filterInfo[3].value.time_value[i] = (102345629 + (i * 1000));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }
    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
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

    for(i = 0U; i < 4U; i++)
    {
        free(filterInfo[i].value.str_handle);
    }

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_Content_List_request_with_parent_group_id(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url = NULL;
    uint8_t                               test_url[] = "/cmdc/content?parentGroupId=GroupId1&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_List_request_with_parent_group_id"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    CMDC_Update_SystemLocator(3);
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"GroupId1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    /*Perform request*/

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

    /*Wait for response*/

    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(CMDC_API_INVALID_HANDLE, g_response_handle);

    free(prop_ids);
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}
#endif
static const char *gTestCaseNames[] =
{
    "CONTENT LIST REQUEST 1",
    "CONTENT LIST REQUEST 2",
    "CONTENT LIST REQUEST 3",
    "CONTENT LIST REQUEST 4",
    "CONTENT LIST REQUEST 6",
    "CONTENT LIST REQUEST 7",
    "CONTENT LIST REQUEST 8",
    "CONTENT LIST REQUEST 9",
    "CONTENT LIST REQUEST 10",
    "CLONE,DESTROY CONTENT OBJECT",
    "CONTENT LIST REQUEST FACET",
    "CONTENT NDS DRM PRICE AND DATETIME ADDED",
    "CONTENT DELIVERY TYPE",
    "MEDIA CLASSIFICATION TYPE",
    "CONTENT LIST CAROUSEL FILTER and PARENTAL RATING SCHEME",
    "CONTENT LIST SORT STRING SEARCH FILTER",
    "CASE INSENSITIVE STRING COMPARE",
    "TEST EXTENDED DESCRIPTION",
    "ENTITLED CONTENT LIST API",
    "CONTENT LIST REQUEST WITH NEW PROPERTY",
    "CONTENT LIST REQUEST WITH DVB QUADRUPLET",
    "CONTENT LIST REQUEST WITH DVB QUADRUPLET WITH INVALID RESPONSE",
    "CONTENT LIST REQUEST WITH TVA PROTOCOL",
    "CONTENT LIST REQUEST WITH CMDC PROTOCOL",
    "RETREIVAL APIS ARRAY INDEX OUT OF BOUND",
    "BROADCASTDATETIME FACET WITH 24 VALUES",
    "CONTENT LIST REQUEST WITH PARENT GROUP ID",
    "CONTENT LIST REQUEST FOR ENTITLED OFFER IDS",
    "Test Content_List_request_ForGroupLocator"
};

static const CU_TestFunc gContentListTestsArr[] =
{
    Test_Content_List_request_1,
    Test_Content_List_request_2,
    Test_Content_List_request_3,
    Test_Content_List_request_4,
    Test_Content_List_request_6,
    Test_Content_List_request_7,
    Test_Content_List_request_8,
    Test_Content_List_request_9,
    Test_Content_List_request_10,
    Test_Content_clone_destroy_object,
    Test_Content_List_request_facet,
    Test_Content_NdsDrm_Price_content_dateTimeAdded,
    Test_Content_delivery_type_property,
    Test_Media_Classification_Type,
    Test_Content_List_carousel_filter_and_parental_rating_scheme,
    test_content_list_api_search_filter_sortString,
    test_case_insensitive_string_compare,
    test_extended_description,
    test_entiltled_content_list_api,
    Test_Content_List_request_With_New_Property,
    Test_Content_List_request_with_dvb_quadreplet,
    Test_Content_List_request_with_dvb_quadreplet_invalid_response,
    Test_Content_List_request_with_tva_protocol,
    Test_Content_List_request_with_cmdc_protocol,
    Test_Array_Index_Bounds_Retrieval_APIs,
    Test_Content_List_request_FacetBroadcastDate24Values,
    Test_Content_List_request_with_parent_group_id,
    Test_Content_List_request_ForEntitledOfferIds,
    Test_Content_List_request_ForGroupLocator

};

CU_ErrorCode test_v2_cmdc_add_test_suite_content_list_api(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_content_list_api"));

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



