#include "test_cmdc_v2.h"
#include "cmdc_test.h"
#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

static void filter_listener_Cb(CMDC_API_Notify_Response_t    *response);
static void test_set_filter_param(void);
static void test_set_filter_param_1(void);
static void Test_deliverytype_filter_param(void);
static void Test_deliverytype_filter_param_multiple_value(void);
static void test_content_list_direction_filter_forward(void);
static void test_content_list_direction_filter_backward(void);
static void test_service_list_direction_filter_backward(void);
static void test_set_filter_param_in_diff_order(void);
static void test_sort_title_sort_param(void);
static void test_productionyear_filter_sort(void);
static void test_yearofrelease_filter_sort(void);
static void test_source_filter_multiple_values(void);
static void test_source_filter_multiple_values_1(void);
static void test_service_list_filter(void);
static void test_audio_or_subtitle_lang_facet_filter(void);
static void test_skip_index_filter_negetive_value_groupOrder_sort(void);
static void test_content_id_filter_dvb_protocol_programme_type(void);
static void test_classification_id_filter_uri_protocol_dateTimeSort(void);
static void test_content_list_Max_CntIds_istIds_filter(void);
static void test_max_string_length_for_filter(void);
static void test_service_list_filter_xsi_protocol(void);
static void test_set_filter_big_number_offer_id(void);

static void filter_listener_Cb(CMDC_API_Notify_Response_t    *response)
{
    return;
}

static void test_set_filter_param(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t  *filterInfo = NULL;

    CMDC_API_Request_Config_Params_t      config_params;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?expanded=20&filter=catchUp~true&currency=5&filter=description~Movie&caSystemId=1&filter=keyword~do&filter=duration~600&filter=seasonNumber~6&filter=episodeNumber~1&clientType=1&filter=broadcaster~UPC&serviceType=group&filter=groupType~2&offerId=1&eventCount=10&contentSize=detailed&filter=name~Terminator&carousel=false&filter=subtitleLanguage~eng&genre=F~2&price=505&clientId=1234~abcd~101&qs=title,cast,synopsis,keyword,sortTitle~a";
    uint32_t                              dif, uiIndex;
    uint8_t url_str[1000]="";
    SYSTEMLANG_ISO639 default_lang;
    uint8_t       lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };

    CMDC_TEST_DECLARE_FUNC(("test_set_filter_param"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    filterInfo = malloc(25 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_EXPANDED;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[0].value.int_value) = 20U;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
    filterInfo[1].num_of_values = 1U;
    filterInfo[1].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[1].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[2].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"5", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[3].filter_param_id     = CMDC_API_FILTER_S_DESCRIPTION;
    filterInfo[3].num_of_values       = 1U;
    filterInfo[3].value.str_handle    = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"Movie", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[3].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[4].filter_param_id   = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.int_value  = malloc(sizeof(uint32_t));

    *(filterInfo[4].value.int_value)  = 1;

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_KEYWORD;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"do", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[5].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }


    filterInfo[6].filter_param_id  = CMDC_API_FILTER_I_DURATION;
    filterInfo[6].num_of_values    = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[6].value.int_value) = 600;


    filterInfo[7].filter_param_id  = CMDC_API_FILTER_I_SEASON_NUMBER;
    filterInfo[7].num_of_values    = 1U;
    filterInfo[7].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[7].value.int_value) = 6;

    filterInfo[8].filter_param_id  = CMDC_API_FILTER_I_EPISODE_NUMBER;
    filterInfo[8].num_of_values    = 1U;
    filterInfo[8].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[8].value.int_value) = 1;


    filterInfo[9].filter_param_id  = CMDC_API_FILTER_I_CLIENT_TYPE;
    filterInfo[9].num_of_values    = 1U;
    filterInfo[9].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[9].value.int_value) = 1;

    filterInfo[10].filter_param_id  = CMDC_API_FILTER_S_BROADCASTER;
    filterInfo[10].num_of_values    = 1U;
    filterInfo[10].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[10].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }


    filterInfo[11].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[11].num_of_values    = 1U;
    filterInfo[11].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"group", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[11].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[12].filter_param_id     = CMDC_API_FILTER_I_GROUP_TYPE;
    filterInfo[12].num_of_values       = 1U;
    filterInfo[12].value.int_value     = malloc(sizeof(uint32_t));

    *(filterInfo[12].value.int_value)  = 2U;

    filterInfo[13].filter_param_id     = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[13].num_of_values       = 1U;
    filterInfo[13].value.int_value  = malloc(sizeof(uint32_t));

   *(filterInfo[13].value.int_value)  = 1;


    filterInfo[14].filter_param_id     = CMDC_API_FILTER_I_EVENT_COUNT;
    filterInfo[14].num_of_values       = 1U;
    filterInfo[14].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[14].value.int_value)  = 10;

    filterInfo[15].filter_param_id  = CMDC_API_FILTER_I_CONTENT_SIZE;
    filterInfo[15].num_of_values    = 1U;
    filterInfo[15].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[15].value.int_value) = CMDC_API_PB_CONTENT_SIZE_DETAILED;

    filterInfo[16].filter_param_id     = CMDC_API_FILTER_S_NAME;
    filterInfo[16].num_of_values       = 1U;
    filterInfo[16].value.str_handle    = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Terminator", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[16].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[17].filter_param_id     = CMDC_API_FILTER_B_CAROUSEL;
    filterInfo[17].num_of_values       = 1U;
    filterInfo[17].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[17].value.bool_value)  = CMDC_API_BOOLEAN_FALSE;

    filterInfo[18].filter_param_id     = CMDC_API_FILTER_SYSLNG_SUBTITLE_LANGUAGE;
    filterInfo[18].num_of_values       = 1U;
    filterInfo[18].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if(SYSTEMLANG_MapIso639(lang_buf, &(filterInfo[18].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[19].filter_param_id  = CMDC_API_FILTER_S_GENRE;
    filterInfo[19].num_of_values    = 1U;
    filterInfo[19].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"F~2", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[19].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[20].filter_param_id    = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[20].num_of_values      = 1U;
    filterInfo[20].value.int_value    = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[20].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_ALL;

    filterInfo[21].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[21].num_of_values = 1;
    filterInfo[21].value.int_value = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"a", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[21].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[22].filter_param_id  = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
    filterInfo[22].num_of_values    = 1U;
    filterInfo[22].value.int_value  = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[22].value.int_value) = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING;

    filterInfo[23].filter_param_id  = CMDC_API_FILTER_I64_PRODUCT_PRICE;
    filterInfo[23].num_of_values    = 1U;
    filterInfo[23].value.int64_value  = CMDC_MALLOC(sizeof(xint64_t));
    *(filterInfo[23].value.int64_value) = 505;

    filterInfo[24].filter_param_id  = CMDC_API_FILTER_S_PROFILE_ID;
    filterInfo[24].num_of_values    = 1U;
    filterInfo[24].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[24].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 25, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = filter_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
/*
    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Perform_Request : Failed"));
        else
            CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Perform_Request : Success\n"));
*/
    urlgenerate(url_str, test_url);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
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

    status = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Destroy_Request : Success"));

    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[3].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[10].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[11].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[16].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[19].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[21].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[24].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 25U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_set_filter_param : Exit");
}

static void test_set_filter_big_number_offer_id(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?offerId=2415919103&filter=videoFormat~sd";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_set_filter_big_number_offer_id"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 2415919103U;/*0x8fffffff*/

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;


    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url, (char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    CMDC_TEST_ERROR(("cmdc_url is %s, url_str is %s", cmdc_url, url_str));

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
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_deliverytype_filter_param");

}
static void test_set_filter_param_1(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t  *filterInfo = NULL;

    CMDC_API_Request_Config_Params_t      config_params;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/eventis.nl%25/content?filter=source~vod&filter=adult~true&parentalRating=15&facet=source,channel,broadcaster,genre,tariff,videoFormat,audioLanguage,providerGroup,serviceId,broadcastDateTime~1296104700000~1296111900000&lang=eng&classificationId=eventis.nl%25classifid&filter=channel~dvb%3A%21%212F%21%212F000a.0014.001e&filter=broadcaster~UPC&version=2.5&starRating=23&filter=videoFormat~hd&tariff=free&contentSize=detailed&collapse=true&filter=audioLanguage~eng&excludeGroups=false&skipIndex=3&count=35&locator=locator&broadcastDateTime=1296104700000~1296111900000&broadcastDateTime=1296104900000~1296112100000&searchCriterion=title~a";
    uint32_t                              dif, uiIndex;
    uint8_t url_str[1000]="";
    SYSTEMLANG_ISO639 default_lang;
    uint8_t       lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };

    CMDC_TEST_DECLARE_FUNC(("test_set_filter_param"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Create_Request_Handle : Success"));

    filterInfo = malloc(27 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[0].value.int_value) = 1U;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[1].num_of_values = 1U;
    filterInfo[1].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[1].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_PARENTAL_RATING;
    filterInfo[2].num_of_values = 1U;
    filterInfo[2].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[2].value.int_value) = 15;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[3].num_of_values = 2U;
    filterInfo[3].value.time_value = malloc(2 * sizeof(SYSTEMTIME_TIMEDATE));

    filterInfo[3].value.time_value[0] = 1296104700;
    filterInfo[3].value.time_value[1] = 1296104900;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[4].num_of_values = 2U;
    filterInfo[4].value.time_value = malloc(2 * sizeof(SYSTEMTIME_TIMEDATE));

    filterInfo[4].value.time_value[0] = (1296104700 + 7200);
    filterInfo[4].value.time_value[1] = (1296104900 + 7200);

    filterInfo[5].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[5].num_of_values = 1U;
    filterInfo[5].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &(filterInfo[5].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[5].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[6].value.int_value) = CMDC_API_PB_CONTENT_FACET_ALL;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
    filterInfo[7].num_of_values = 1U;
    filterInfo[7].value.time_value = malloc(sizeof(SYSTEMTIME_TIMEDATE));

    *(filterInfo[7].value.time_value) = 1296104700;

    filterInfo[8].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
    filterInfo[8].num_of_values = 1U;
    filterInfo[8].value.time_value = malloc(sizeof(SYSTEMTIME_TIMEDATE));

    *(filterInfo[8].value.time_value) = (1296104700 + 7200);

    filterInfo[9].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[9].num_of_values     = 1U;
    filterInfo[9].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639(lang_buf, &(filterInfo[9].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[10].filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filterInfo[10].num_of_values    = 1U;
    filterInfo[10].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[10].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[10].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%classifid") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[11].filter_param_id  = CMDC_API_FILTER_SYSLOC_CHANNEL;
    filterInfo[11].num_of_values    = 1U;
    filterInfo[11].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    Get_systemLocator_Channels(&(filterInfo[11].value.sysloc_handle[0]), 10, 20, 30);

    filterInfo[12].filter_param_id  = CMDC_API_FILTER_S_BROADCASTER;
    filterInfo[12].num_of_values    = 1U;
    filterInfo[12].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[12].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[13].filter_param_id  = CMDC_API_FILTER_S_VERSION;
    filterInfo[13].num_of_values    = 1U;
    filterInfo[13].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"2.5", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[13].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[14].filter_param_id  = CMDC_API_FILTER_I_STAR_RATING;
    filterInfo[14].num_of_values    = 1U;
    filterInfo[14].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[14].value.int_value) = 23;


    filterInfo[15].filter_param_id  = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[15].num_of_values    = 1U;
    filterInfo[15].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[15].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;

    filterInfo[16].filter_param_id  = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
    filterInfo[16].num_of_values    = 1U;
    filterInfo[16].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[16].value.int_value) = CMDC_API_PB_PRICE_FILTER_FREE;


    filterInfo[17].filter_param_id  = CMDC_API_FILTER_I_CONTENT_SIZE;
    filterInfo[17].num_of_values    = 1U;
    filterInfo[17].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[17].value.int_value) = CMDC_API_PB_CONTENT_SIZE_DETAILED;

    filterInfo[18].filter_param_id   = CMDC_API_FILTER_B_COLLAPSE;
    filterInfo[18].num_of_values     = 1U;
    filterInfo[18].value.bool_value  = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[18].value.bool_value)  = CMDC_API_BOOLEAN_TRUE;

    filterInfo[19].filter_param_id     = CMDC_API_FILTER_SYSLNG_AUDIO_LANGUAGE;
    filterInfo[19].num_of_values       = 1U;
    filterInfo[19].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if(SYSTEMLANG_MapIso639(lang_buf, &(filterInfo[19].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[20].filter_param_id     = CMDC_API_FILTER_B_EXCLUDE_GROUP;
    filterInfo[20].num_of_values       = 1U;
    filterInfo[20].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[20].value.bool_value)  = CMDC_API_BOOLEAN_FALSE;

    filterInfo[21].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[21].num_of_values       = 1U;
    filterInfo[21].value.int_value     = malloc(sizeof(uint32_t));

    *(filterInfo[21].value.int_value)  = 3;

    filterInfo[22].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[22].num_of_values       = 1U;
    filterInfo[22].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[22].value.int_value)  = 35;

    filterInfo[23].filter_param_id  = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[23].num_of_values    = 1U;
    filterInfo[23].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"locator", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[23].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[24].filter_param_id    = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[24].num_of_values      = 1U;
    filterInfo[24].value.int_value    = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[24].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_TITLE;

    filterInfo[25].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[25].num_of_values = 1;
    filterInfo[25].value.int_value = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"a", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[25].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[26].filter_param_id  = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
    filterInfo[26].num_of_values    = 1U;
    filterInfo[26].value.int_value  = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[26].value.int_value) = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING;

    status = CMDC_API_Set_FilterParams(request_handle, 27, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = filter_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Configure_Request : Success"));

    urlgenerate(url_str, test_url);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("test_set_filter_param : URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("test_set_filter_param : URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


    SYSTEMLOCATOR_Delete(filterInfo[5].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[10].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[11].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[12].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[13].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[23].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[25].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 27U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_set_filter_param : Exit");

}

static void Test_deliverytype_filter_param(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?deliveryType=pdl&filter=videoFormat~sd";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_deliverytype_filter_param"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_DELIVERY_TYPE;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;


    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_deliverytype_filter_param");

}

static void Test_deliverytype_filter_param_multiple_value(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=videoFormat~sd&deliveryType=dvb&deliveryType=mpegdashabr";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_deliverytype_filter_param_multiple_value"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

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
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_deliverytype_filter_param_multiple_value");

}


static void test_content_list_direction_filter_backward(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?lang=eng&direction=backward&filter=videoFormat~sd";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_list_direction_filter_backward"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_list_direction_filter_backward");

}

static void test_content_list_direction_filter_forward(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?lang=eng&direction=forward&filter=videoFormat~sd";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_list_direction_filter_forward"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;


    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_list_direction_filter_forward");

}



static void test_service_list_direction_filter_backward(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/services?lang=eng&direction=backward&serviceDeliveryType=multicast&catchupAvailable=false";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_service_list_direction_filter_backward"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

    filterInfo[2].filter_param_id     = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[2].num_of_values       = 1U;
    filterInfo[2].value.bool_value  = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[2].value.bool_value)  = CMDC_API_BOOLEAN_FALSE;

    filterInfo[3].filter_param_id     = CMDC_API_FILTER_I_SERVICE_DELIVERY_TYPE;
    filterInfo[3].num_of_values       = 1U;
    filterInfo[3].value.int_value  = malloc(sizeof(uint32_t));

    *(filterInfo[3].value.int_value)  = CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST;

    filterInfo[4].filter_param_id     = CMDC_API_FILTER_B_CATCHUP_AVAILABALE;
    filterInfo[4].num_of_values       = 1U;
    filterInfo[4].value.bool_value  = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[4].value.bool_value)  = CMDC_API_BOOLEAN_FALSE;

    status = CMDC_API_Set_FilterParams(request_handle, 5, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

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

    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.bool_value);
    free(filterInfo[3].value.int_value);
    free(filterInfo[4].value.bool_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_service_list_direction_filter_backward");

}


static void test_set_filter_param_in_diff_order(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t  *filterInfo = NULL;


    CMDC_API_Request_Config_Params_t      config_params;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/3323~35,3222~56?clientId=clientId1&region=2&catalogueId=catalogId1&isPlayable&locale=locfiltval&filter=contributorId~contId&caParameter=capaName";
    uint32_t                              dif, uiIndex;
    uint8_t url_str[1000]="";

    SYSTEMLANG_ISO639 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_set_filter_param"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Create_Request_Handle : Success"));

    filterInfo = malloc(10 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"clientId1", 9U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[0].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    (filterInfo[1].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
    filterInfo[1].num_of_values = 2U;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"35") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"56") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.syslang_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"2", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[2].value.syslang_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    (filterInfo[3].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[3].num_of_values = 2U;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[3].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[3].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3323") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[3].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[3].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[4].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"catalogId1", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[4].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[5].filter_param_id     = CMDC_API_FILTER_B_IS_PLAYABLE;
    filterInfo[5].num_of_values       = 1U;
    filterInfo[5].value.bool_value  = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[5].value.bool_value)  = CMDC_API_BOOLEAN_TRUE;

    filterInfo[6].filter_param_id     = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[6].num_of_values       = 1U;
    filterInfo[6].value.bool_value  = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[6].value.bool_value)  = CMDC_API_BOOLEAN_FALSE;

    filterInfo[7].filter_param_id  = CMDC_API_FILTER_S_LOCALE;
    filterInfo[7].num_of_values    = 1U;
    filterInfo[7].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"locfiltval", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[7].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[8].filter_param_id  = CMDC_API_FILTER_S_CONTRIBUTOR_ID;
    filterInfo[8].num_of_values    = 1U;
    filterInfo[8].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"contId", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[8].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[9].filter_param_id  = CMDC_API_FILTER_S_CA_PARAMETER_NAME;
    filterInfo[9].num_of_values    = 1U;
    filterInfo[9].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"capaName", 8U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[9].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 10, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = filter_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Configure_Request : Failed"));
        else
            CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Configure_Request : Success"));
/*
    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
            CMDC_TEST_ERROR(("test_set_filter_param : CMDC_API_Perform_Request : Failed"));
        else
            CMDC_TEST_DEBUG(("test_set_filter_param : CMDC_API_Perform_Request : Success\n"));
*/
    urlgenerate(url_str, test_url);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("test_set_filter_param : URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("test_set_filter_param : URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[1]);
    SYSTEMLOCATOR_Delete(filterInfo[3].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[3].value.sysloc_handle[1]);
    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[7].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[8].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[9].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 10U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_set_filter_param : Exit");

}

static void test_sort_title_sort_param(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?lang=eng&direction=forward&filter=videoFormat~sd&sort=%2bsortTitle";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_list_direction_filter_forward"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_SORT_TITLE;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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

    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_list_direction_filter_forward");

}


static void test_productionyear_filter_sort(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?direction=forward&productionYear=1997~2008&sort=%2bproductionYear";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_productionyear_filter_sort"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_START;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 1997;


    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_END;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 2008;

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_productionyear_filter_sort : Exit");

}


static void test_yearofrelease_filter_sort(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?direction=forward&filter=yearOfRelease~1997~2008&sort=%2byearOfRelease";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_yearofrelease_filter_sort"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_YEAR_OF_RELEASE_START;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 1997;


    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_YEAR_OF_RELEASE_END;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 2008;

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_YEAR_OF_RELEASE;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_yearofrelease_filter_sort : Exit");

}

static void test_source_filter_multiple_values(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/group/88934/content?lang=eng&filter=source~vod&filter=source~pdl&filter=source~pvr";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_source_filter_multiple_values"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    filterInfo[1].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_VOD | CMDC_API_PB_CONTENT_SOURCE_PDL | CMDC_API_PB_CONTENT_SOURCE_PVR;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.sysloc_handle = CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, filterInfo[2].value.sysloc_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if ((status = SYSTEMLOCATOR_SetStringProperty(*filterInfo[2].value.sysloc_handle, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"88934")) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed status = %d", status));
    }
    else
    {
        /*MISRA*/
    }

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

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

    SYSTEMLOCATOR_Delete(*filterInfo[2].value.sysloc_handle);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_source_filter_multiple_values");

}

static void test_source_filter_multiple_values_1(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/group/88934/content?lang=eng&filter=source~ltv&filter=source~pdl";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_source_filter_multiple_values_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[0].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    filterInfo[1].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_LTV | CMDC_API_PB_CONTENT_SOURCE_PDL;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.sysloc_handle = CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, filterInfo[2].value.sysloc_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if ((status = SYSTEMLOCATOR_SetStringProperty(*filterInfo[2].value.sysloc_handle, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"88934")) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed status = %d", status));
    }
    else
    {
        /*MISRA*/
    }

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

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

    SYSTEMLOCATOR_Delete(*filterInfo[2].value.sysloc_handle);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_source_filter_multiple_values_1");

}

static void test_service_list_filter(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=videoFormat~sd&serviceList=id1,id2,id3,id4";
    uint32_t                              dif,i=0;


    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_service_list_filter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
    filterInfo[1].num_of_values = 4U;
    filterInfo[1].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)CMDC_MALLOC(4 * sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI, SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"id1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"id2") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("2. SYSTEMLOCATOR_SetStringProperty failed"));
    }
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[2])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[2], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"id3") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("3. SYSTEMLOCATOR_SetStringProperty failed"));
    }
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[3])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[3], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"id4") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("4. SYSTEMLOCATOR_SetStringProperty failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    i = 0;
    while(i < 4)
    {
        status = SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[i]);
        i++;
    }

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_service_list_filter");

}

static void test_audio_or_subtitle_lang_facet_filter(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?facetCount=35&filter=audioLanguage~hin,subtitleLanguage~hin&filter=audioLanguage~kan,subtitleLanguage~kan&facetSort=count&filter=classificationKeys~key1&facet=channel,text~title%21%217Ccast%21%217Ckeyword,broadcastDateTime~102345623000~102345629000,102345653000~102345659000";
    uint32_t                              dif, i;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[350]="";

    CMDC_TEST_DECLARE_FUNC(("test_audio_or_subtitle_lang_facet_filter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_FACET_COUNT;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 35;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE;
    filterInfo[1].num_of_values       = 2U;
    filterInfo[1].value.syslang_handle  = malloc(2 * sizeof(SYSTEMLANG_ISO639));

    status = SYSTEMLANG_MapIso639((uint8_t *)"hin", &(filterInfo[1].value.syslang_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMLANG_STATUS_OK, status);

    status = SYSTEMLANG_MapIso639((uint8_t *)"kan", &(filterInfo[1].value.syslang_handle[1]));
    CU_ASSERT_EQUAL(SYSTEMLANG_STATUS_OK, status);

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_FACET_SORT;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_FACET_SORT_TYPE_COUNT;

    filterInfo[3].filter_param_id  = CMDC_API_FILTER_S_CLASSIFICATION_KEY;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.str_handle = malloc(1 * sizeof(SYSTEMSTRING_Handle));

    status = SYSTEMSTRING_CreateLong((uint8_t *)"key1", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[3].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = CMDC_API_PB_CONTENT_FACET_TEXT | CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME | CMDC_API_PB_CONTENT_FACET_CHANNEL;

    filterInfo[5].filter_param_id = CMDC_API_FILTER_I_FACET_TEXT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    filterInfo[5].value.int_value[0] = CMDC_API_PB_FACET_TEXT_TYPE_ALL;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
    filterInfo[6].num_of_values = 2;
    filterInfo[6].value.time_value = CMDC_MALLOC(2 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[6].value.time_value[0] = 102345623;
    filterInfo[6].value.time_value[1] = 102345653;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
    filterInfo[7].num_of_values = 2;
    filterInfo[7].value.time_value = CMDC_MALLOC(2 * sizeof(SYSTEMTIME_TIMEDATE));
    filterInfo[7].value.time_value[0] = 102345629;
    filterInfo[7].value.time_value[1] = 102345659;


    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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


    status = SYSTEMSTRING_Destroy(filterInfo[3].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[3].value.str_handle);


    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.syslang_handle);
    free(filterInfo[2].value.int_value);

    for(i= 4; i <= 7; i++)
    {
        free(filterInfo[i].value.int_value);
    }

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_audio_or_subtitle_lang_facet_filter");

}

static void test_skip_index_filter_negetive_value_groupOrder_sort(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?skipIndex=-5&otherIdentifier=dvb~dvb%3A%21%212F%21%212F0880.000B.012C.052D&filter=seriesId~7&sort=%2bgroupOrder";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_skip_index_filter_negetive_value_groupOrder_sort"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = -5;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.str_handle = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));

    status = SYSTEMSTRING_Init();
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_CreateLong((uint8_t *)"dvb~dvb://0880.000B.012C.052D", 29U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_SERIES_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 7;

    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    /*Initialize sort parameters*/
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_GROUP_ORDER;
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

    config_params.prop_collection_handle = 0U;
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

    status = SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.str_handle);
    free(filterInfo[2].value.int_value);

    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_skip_index_filter_negetive_value");

}

static void test_content_id_filter_dvb_protocol_programme_type(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/dvb%3A%21%212F%21%212F10.20.30.40/content?";
    uint32_t                              dif;
    SYSTEMLOCATOR_Handle    locator_handle;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_id_filter_dvb_protocol_programme_type"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.sysloc_handle = CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                  SYSTEMLOCATOR_TYPE_PROGRAMME,
                                  &locator_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR (("SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB - SYSTEMLOCATOR_TYPE_SERVICE) FAILED"));
    }
    else
    {
        if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                             SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                             10) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR (("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                  20) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR (("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                  30) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(locator_handle,
                                                  SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                                  40) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
        }
        filterInfo[0].value.sysloc_handle = &locator_handle;
    }

    status = CMDC_API_Set_FilterParams(request_handle, 1, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    SYSTEMLOCATOR_Delete(*filterInfo[0].value.sysloc_handle);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_id_filter_dvb_protocol_programme_type");
}

static void test_classification_id_filter_uri_protocol_dateTimeSort(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?skipIndex=-5&classificationId=uri&sort=%2bdateTimeAdded";
    uint32_t                              dif;

    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_API_Sort_Info_t                  *sortInfo = NULL;

    CMDC_TEST_DECLARE_FUNC(("test_classification_id_filter_uri_protocol_dateTimeSort"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = -5;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_URI, (uint8_t *)"uri") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }
    else
    {
        /*MISRA*/
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED;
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

    config_params.prop_collection_handle = 0U;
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

    status = SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);

    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_classification_id_filter_uri_protocol_dateTimeSort");
}

static uint8_t test_url_content_list_Max_CntIds_istIds_filter[] = "/cmdc/content/programid%3A%21%212F%21%212F12340~programid%3A%21%212F%21%212F23456,programid%3A%21%212F%21%212F12341~programid%3A%21%212F%21%212F23457,programid%3A%21%212F%21%212F12342~programid%3A%21%212F%21%212F23458,programid%3A%21%212F%21%212F12343~programid%3A%21%212F%21%212F23459,programid%3A%21%212F%21%212F12344~programid%3A%21%212F%21%212F23460,programid%3A%21%212F%21%212F12345~programid%3A%21%212F%21%212F23461,programid%3A%21%212F%21%212F12346~programid%3A%21%212F%21%212F23462,programid%3A%21%212F%21%212F12347~programid%3A%21%212F%21%212F23463,programid%3A%21%212F%21%212F12348~programid%3A%21%212F%21%212F23464,programid%3A%21%212F%21%212F12349~programid%3A%21%212F%21%212F23465,programid%3A%21%212F%21%212F12350~programid%3A%21%212F%21%212F23466,programid%3A%21%212F%21%212F12351~programid%3A%21%212F%21%212F23467,programid%3A%21%212F%21%212F12352~programid%3A%21%212F%21%212F23468,programid%3A%21%212F%21%212F12353~programid%3A%21%212F%21%212F23469,programid%3A%21%212F%21%212F12354~programid%3A%21%212F%21%212F23470?lang=eng&direction=forward&count=30&clientId=1100000711&region=24802&currency=s&catalogueId=24802&filter=source~vod&filter=source~pdl&filter=source~pvr&sort=%2balpha&pset=Group1";
static uint8_t test_url_str_content_list_Max_CntIds_istIds_filter[2048] = "";

static void test_content_list_Max_CntIds_istIds_filter(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url = NULL;
    uint32_t                              dif, i, num_filter = 0U;
    SYSTEMLANG_ISO639                     default_lang;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    uint32_t                              num_ids = 15U;
    uint8_t                              * test_url = &test_url_content_list_Max_CntIds_istIds_filter[0];
    uint8_t                              * url_str = &test_url_str_content_list_Max_CntIds_istIds_filter[0];

    CMDC_TEST_DECLARE_FUNC(("test_content_list_Max_CntIds_istIds_filter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

    num_filter = 10U;

    filterInfo = CMDC_MALLOC(num_filter * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].num_of_values = num_ids;
    (filterInfo[0].value.sysloc_handle) = malloc(num_ids * sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;

    for(i = 0U; i < num_ids; i++)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[i])) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[0].value.sysloc_handle[i], SYSTEMLOCATOR_PROPID_I_CONTENT_ID, (i+12340)) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            /*MISRA*/
        }
    }

    filterInfo[1].num_of_values = num_ids;
    (filterInfo[1].value.sysloc_handle) = malloc(num_ids * sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;

    for(i = 0U; i < num_ids; i++)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[i])) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[i], SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, (i+23456)) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            /*MISRA*/
        }
    }

    filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[2].num_of_values     = 1U;
    filterInfo[2].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[2].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = 30;

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"1100000711", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[5].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[6].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[6].num_of_values    = 1U;
    filterInfo[6].value.syslang_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"24802", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[6].value.syslang_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[7].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[7].num_of_values    = 1U;
    filterInfo[7].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"sek", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[7].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[8].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[8].num_of_values    = 1U;
    filterInfo[8].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"24802", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[8].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[9].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[9].num_of_values = 1;
    filterInfo[9].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    filterInfo[9].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_VOD | CMDC_API_PB_CONTENT_SOURCE_PDL | CMDC_API_PB_CONTENT_SOURCE_PVR;

    status = CMDC_API_Set_FilterParams(request_handle, num_filter, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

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

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = (uint8_t *)"Group1";
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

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

    for(i = 0U; i < num_ids; i++)
    {
        status = SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[i]);
        CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);
        status = SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[i]);
        CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);
    }

    status = SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[6].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[7].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[8].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.syslang_handle);
    free(filterInfo[3].value.int_value);
    free(filterInfo[4].value.int_value);
    free(filterInfo[5].value.str_handle);
    free(filterInfo[6].value.syslang_handle);
    free(filterInfo[7].value.str_handle);
    free(filterInfo[8].value.str_handle);
    free(filterInfo[9].value.int_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_content_list_Max_CntIds_istIds_filter");

}

static uint8_t test_url_max_string_length_for_filter[] = "/cmdc/content?locator=%7Bc1core%20res12%20vod%2005%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7Bprogramid%3A%21%212F%21%212F39030%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7BvodContent%21%212Cjava.lang.String%21%212CNORMAL%7D%5B%2B%5D%7B_title.eng%21%212CNORMAL%7D-%21%217C-%7BcontentId%21%212CNORMAL%7D-%21%217C-%7BaggregationType%21%212CNORMAL%7D%7Bc1core%20res12%20vod%2005%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7Bprogramid%3A%21%212F%21%212F39030%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7BvodContent%21%212Cjava.lang.String%21%212CNORMAL%7D%5B%2B%5D%7B_title.eng%21%212CNORMAL%7D-%21%217C-%7BcontentId%21%212CNORMAL%7D-%21%217C-%7BaggregationType%21%212CNORMAL%7D%7Bc1core%20res12%20vod%2005%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7Bprogramid%3A%21%212F%21%212F39030%21%212Cjava.lang.String%21%212CNORMAL%7D-%21%217C-%7BvodContent%21%212Cjava.lang.String%21%212CNORMAL%7D%5B%2B%5D%7B_title.eng%21%212CNORMAL%7D&filter=adult~true&lang=eng&direction=forward&count=30&clientId=1100000711&region=24802&currency=s&catalogueId=24802&filter=source~vod&filter=source~pdl&filter=source~pvr&sort=%2balpha&pset=Group1";
static uint8_t test_url_str_max_string_length_for_filter[2048] = "";

static void test_max_string_length_for_filter(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    uint8_t                               *cmdc_url;
    uint32_t                              dif, num_filter = 0U;
    SYSTEMLANG_ISO639                     default_lang;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    uint8_t                               * test_url = &test_url_max_string_length_for_filter[0];
    uint8_t                               * url_str = &test_url_str_max_string_length_for_filter[0];
    uint8_t                               max_string[] = "{c1core res12 vod 05,java.lang.String,NORMAL}-|-{programid://39030,java.lang.String,NORMAL}-|-{vodContent,java.lang.String,NORMAL}[+]{_title.eng,NORMAL}-|-{contentId,NORMAL}-|-{aggregationType,NORMAL}{c1core res12 vod 05,java.lang.String,NORMAL}-|-{programid://39030,java.lang.String,NORMAL}-|-{vodContent,java.lang.String,NORMAL}[+]{_title.eng,NORMAL}-|-{contentId,NORMAL}-|-{aggregationType,NORMAL}{c1core res12 vod 05,java.lang.String,NORMAL}-|-{programid://39030,java.lang.String,NORMAL}-|-{vodContent,java.lang.String,NORMAL}[+]{_title.eng,NORMAL}";

    CMDC_TEST_DECLARE_FUNC(("test_max_string_length_for_filter"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));


    num_filter = 10U;

    filterInfo = CMDC_MALLOC(num_filter * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)max_string, strlen((char *)max_string), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[1].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[1].num_of_values = 1U;
    filterInfo[1].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[1].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[2].num_of_values     = 1U;
    filterInfo[2].value.syslang_handle  = malloc(sizeof(SYSTEMLANG_ISO639));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", &(filterInfo[2].value.syslang_handle[0])) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = 30;

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"1100000711", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[5].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[6].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[6].num_of_values    = 1U;
    filterInfo[6].value.syslang_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"24802", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[6].value.syslang_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[7].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[7].num_of_values    = 1U;
    filterInfo[7].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"sek", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[7].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[8].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[8].num_of_values    = 1U;
    filterInfo[8].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if (SYSTEMSTRING_CreateLong((uint8_t *)"24802", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[8].value.str_handle)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[9].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[9].num_of_values = 1;
    filterInfo[9].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    filterInfo[9].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_VOD | CMDC_API_PB_CONTENT_SOURCE_PDL | CMDC_API_PB_CONTENT_SOURCE_PVR;

    status = CMDC_API_Set_FilterParams(request_handle, num_filter, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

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

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = (uint8_t *)"Group1";
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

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

    status = SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[6].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[7].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[8].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.bool_value);
    free(filterInfo[2].value.syslang_handle);
    free(filterInfo[3].value.int_value);
    free(filterInfo[4].value.int_value);
    free(filterInfo[5].value.str_handle);
    free(filterInfo[6].value.syslang_handle);
    free(filterInfo[7].value.str_handle);
    free(filterInfo[8].value.str_handle);
    free(filterInfo[9].value.int_value);
    free(filterInfo);
    free(sortInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_max_string_length_for_filter");

}

static void test_service_list_filter_xsi_protocol(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=videoFormat~sd&serviceList=401,402,403,404";
    uint32_t                              dif,i=0;


    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_service_list_filter_xsi_protocol"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));

     filterInfo = CMDC_MALLOC(2* sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
    filterInfo[1].num_of_values = 4U;
    filterInfo[1].value.sysloc_handle = (SYSTEMLOCATOR_Handle *)CMDC_MALLOC(4 * sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 401) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 402) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[2])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[2], SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 403) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[1].value.sysloc_handle[3])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[3], SYSTEMLOCATOR_PROPID_I_SERVICE_KEY, 404) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));

    config_params.prop_collection_handle = 0U;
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

    i = 0;
    while(i < 4)
    {
        status = SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[i]);
        i++;
    }

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_service_list_filter_xsi_protocol");

}


static const char *gTestCaseNames[] =
{
    "REQUEST WITH SOME RANDOM FILTER PARAMS",
    "REQUEST WITH DIFFERENT FILTER PARAMS",
    "CONTENT LIST REQUEST WITH DELIVERY FILTER PARAM",
    "DELIVERY FILTER PARAM MULTIPLE VALUES",
    "CONTENT LIST REQUEST WITH DIRECTION FILTER BACKWARD",
    "CONTENT LIST REQUEST WITH DIRECTION FILTER FORWARD",
    "SERVICE LIST REQUEST WITH DIRECTION FILTER BACKWARD",
    "REQUEST WITH FILTER PARAMS IN DIFF ORDER",
    "TEST SORT TITLE",
    "TEST PRODUCTION YEAR FILTER SORT",
    "YEAR OF RELEASE FILTER",
    "SOUCE FILTER MULTIPLE VALUE",
    "SOURCE FILTER MULTIPLE VALUES DIF VALUES",
    "TEST SERVICE LIST FILTER",
    "TEST AUDIO OR SUBTITLE LANGUAGE AND FACET FILTER",
    "TEST SKIP INDEX FILTER NEGETIVE VALUE GROUP ORDER SORT",
    "CONTENT ID FILTER DVB PROTOCOL - PROGRAMME TYPE",
    "CLASSIFICATION ID FILTER : URI PROTOCOL SORT DATETIME",
    "MAX NO OF CONTENT ID AND INST ID FILTER",
    "MAX STRING FOR FILTER",
    "SERVICE LIST FILTER XSI PROTOCOL",
    "Set filter big Number offer id"
};

static const CU_TestFunc gFilterParamsTestsArr[] =
{
    test_set_filter_param,
    test_set_filter_param_1,
    Test_deliverytype_filter_param,
    Test_deliverytype_filter_param_multiple_value,
    test_content_list_direction_filter_backward,
    test_content_list_direction_filter_forward,
    test_service_list_direction_filter_backward,
    test_set_filter_param_in_diff_order,
    test_sort_title_sort_param,
    test_productionyear_filter_sort,
    test_yearofrelease_filter_sort,
    test_source_filter_multiple_values,
    test_source_filter_multiple_values_1,
    test_service_list_filter,
    test_audio_or_subtitle_lang_facet_filter,
    test_skip_index_filter_negetive_value_groupOrder_sort,
    test_content_id_filter_dvb_protocol_programme_type,
    test_classification_id_filter_uri_protocol_dateTimeSort,
    test_content_list_Max_CntIds_istIds_filter,
    test_max_string_length_for_filter,
    test_service_list_filter_xsi_protocol,
    test_set_filter_big_number_offer_id
};

CU_ErrorCode test_v2_cmdc_add_test_suite_filter_params(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_filter_params"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gFilterParamsTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

