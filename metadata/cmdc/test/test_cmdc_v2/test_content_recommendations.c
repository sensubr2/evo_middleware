#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

#include "cmdc_encode_property.h"
#include "cmdc_encoder_api.h"

extern CMDC_API_Object_Handle         g_response_handle;

extern SYSTEM_STATUS test_cmdc_cfg_GetNumChildObjects(SYSTEMCONFIG_HANDLE   cfg_handle,
                                                      uint32_t              parent_obj_type,
                                                      uint32_t              obj_type,
                                                      uint32_t 			   obj_index,
                                                      uint32_t             *num_child);

static void test_content_preference_based_recommendation_request_channel(void);
static void test_content_preference_based_kv_recommendation_request_classificationId(void);
static void test_content_preference_based_recommendation_request_panel(void);

static void test_content_context_recommendation_request_genre(void);
static void test_content_context_kv_recommendation_request_channel_and_content(void);
static void test_content_context_kv_recommendation_request_source_and_content(void);
static void test_content_context_kv_recommendation_request_classificationId(void);

static void test_related_content_kv_recommendation_request_channel_and_content(void);
static void test_related_content_kv_recommendation_request_source_and_content(void);

static void test_content_rating_request_setRating(void);
static void test_content_rating_request_setLikeness(void);


static SYSTEM_STATUS verify_content_preference_based_kv_recommendation_response(uint32_t numpropIDs,
                                                                                uint32_t * propIDList);

static SYSTEM_STATUS verify_print_sysloc_keys_pref(SYSTEMLOCATOR_Handle *keyLocHdls,
                                            uint32_t num_key);

static SYSTEM_STATUS verify_content_properties(CMDC_API_Object_Handle * valHdls,
                                               uint32_t num_key,
                                               TEST_CMDC_RESULT_HANDLE result_handle,
                                               uint32_t num_prop_ids,
                                               uint32_t * prop_ids);

static SYSTEM_STATUS verify_content_preference_based_std_recommendation_response(uint32_t num_prop_ids,
                                                                                 uint32_t *prop_ids);


static SYSTEM_STATUS verify_content_context_based_kv_channel_response(uint32_t numpropIDs, uint32_t * propIDList);

static SYSTEM_STATUS verify_print_sysloc_keys_channel(SYSTEMLOCATOR_Handle *keyLocHdls,
                                                      uint32_t num_key);
static SYSTEM_STATUS verify_related_content_kv_contentId_response(uint32_t numpropIDs, uint32_t * propIDList);

static SYSTEM_STATUS verify_print_sysloc_keys_contentId(SYSTEMLOCATOR_Handle *keyLocHdls,
                                                        uint32_t num_key);

static void test_content_preference_based_recommendation_request_channel(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/channel/dvb%3A%21%212F%21%212F000a.0014.001e,dvb%3A%21%212F%21%212F0001.0002.0003/window/60000000~700000000/content/preference/recommend?lang=eng&filter=adult~false&count=20&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;


    CMDC_TEST_DECLARE_FUNC(("test_content_preference_based_recommendation_request_channel"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(7 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLOC_CHANNEL;
    filterInfo[1].num_of_values    = 2U;
    filterInfo[1].value.sysloc_handle = malloc(2 * sizeof(SYSTEMLOCATOR_Handle));

    Get_systemLocator_Channels(&(filterInfo[1].value.sysloc_handle[0]), 10, 20, 30);
    Get_systemLocator_Channels(&(filterInfo[1].value.sysloc_handle[1]), 1, 2, 3);


    filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[2].value.time_value) = 60000U;

        filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 700000U;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[4].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 7, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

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
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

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
        status = verify_content_preference_based_std_recommendation_response(num_prop_ids,
                                                                             prop_ids);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }

    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[1]);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.time_value);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.syslang_handle);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}

static void test_content_preference_based_kv_recommendation_request_classificationId(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/classification/eventis.nl%25classifid/window/60000000~700000000/content/preference/recommend?lang=eng&filter=adult~false&count=20&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_preference_based_kv_recommendation_request_classificationId"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(7 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%classifid") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.time_value = malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[2].value.time_value) = 60000U;

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 700000U;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[4].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 7, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_API_Perform_Request(request_handle);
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
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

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
        status = verify_content_preference_based_kv_recommendation_response(num_prop_ids,
                                                                            prop_ids);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }


    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.time_value);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.syslang_handle);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(status);
}


static void test_content_preference_based_recommendation_request_panel(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/window/60000000~700000000/content/preference/recommend?lang=eng&count=20&filter=adult~false";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_preference_based_recommendation_request_panel"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    filterInfo = CMDC_MALLOC(6 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[1].value.time_value) = 60000U;

        filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[2].value.time_value) = 700000U;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[3].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[4].num_of_values = 1U;
    filterInfo[4].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[4].value.int_value) = 20U;

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 6, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.time_value);
    free(filterInfo[2].value.time_value);
    free(filterInfo[3].value.syslang_handle);
    free(filterInfo[4].value.int_value);
    free(filterInfo[5].value.bool_value);
    free(filterInfo);

    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(status);
}


static void test_content_context_recommendation_request_genre(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/genre/A~2/window/10000000~200000000/content/context/recommend?lang=eng&filter=adult~false&count=20";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_context_recommendation_request_genre"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    filterInfo = CMDC_MALLOC(7 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_GENRE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle = malloc(1 * sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"A~2", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[2].value.time_value) = 10000U;

        filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 200000U;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[4].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 7, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.str_handle);
    free(filterInfo[2].value.time_value);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.syslang_handle);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);

    free(filterInfo);

    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}

static void test_content_context_kv_recommendation_request_channel_and_content(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/channelAndContent/dvb%3A%21%212F%21%212F000a.0014.001e~3222/window/10000000~200000000/content/context/recommend?filter=adult~false&count=20&lang=eng&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;

    CMDC_TEST_DECLARE_FUNC(("test_content_context_kv_recommendation_request_channel_and_content"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLOC_CHANNEL;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    Get_systemLocator_Channels(&(filterInfo[1].value.sysloc_handle[0]), 10, 20, 30);

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 10000U;

    filterInfo[4].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[4].value.time_value) = 200000U;


    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[7].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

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
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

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
        status = verify_content_context_based_kv_channel_response(num_prop_ids,
                                                                  prop_ids);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }


    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.time_value);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo[7].value.syslang_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}


static void test_content_context_kv_recommendation_request_source_and_content(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/sourceAndContent/ltv~3222,pdl~1111/window/10000000~200000000/content/context/recommend?filter=adult~false&count=20&lang=eng&region=6453~321&catalogueId=12&pset=Group1";
    uint32_t                              *prop_ids;
    uint32_t                              dif;
    uint32_t                              num_prop_ids;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    CMDC_API_PB_Localization_Info_t localizationInfo = {0};
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;

    CMDC_TEST_DECLARE_FUNC(("test_content_context_kv_recommendation_request_source_and_content"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;
    localizationInfo.catalogue_id = (uint32_t)12;
    localizationInfo.regionID = malloc(strlen("6453~321"));
    strcpy((char *)localizationInfo.regionID, "6453~321");
    status = CMDC_API_PB_SetLocalizationInformation((CMDC_API_PB_Localization_Info_t *)&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetLocalizationInformation success"));

    /*calling as CMDC_API_PB_SetLocalizationInformation is called after init*/
    cmdc_updateFreeMemory();

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values    = 2U;
    filterInfo[1].value.int_value = malloc(2 * sizeof(uint32_t));
    filterInfo[1].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_LTV;
    filterInfo[1].value.int_value[1] = CMDC_API_PB_CONTENT_SOURCE_PDL;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values    = 2U;
    filterInfo[2].value.sysloc_handle = malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"1111") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 10000U;

    filterInfo[4].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[4].value.time_value) = 200000U;


    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[7].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*perform request*/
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
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
       CMDC_TEST_ERROR(("URL Validation : Success "));
    else
       CMDC_TEST_ERROR(("URL Validation : Failed "));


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
        status = verify_related_content_kv_contentId_response(num_prop_ids,
                                                              prop_ids);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }

    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[1]);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.time_value);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo[7].value.syslang_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(status);

}

static void test_content_context_kv_recommendation_request_classificationId(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/classification/eventis.nl%25classifid/window/10000000~200000000/content/context/recommend?filter=adult~false&count=20&lang=eng&filter=source~ltv";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_content_context_kv_recommendation_request_classificationId"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

   /*setting source as filter parameter not as URI parameter*/
    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));;
    *(filterInfo[1].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[2].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[2].value.time_value) = 10000U;

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 200000U;


    filterInfo[4].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[4].value.bool_value) = CMDC_API_BOOLEAN_FALSE;


    filterInfo[5].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[5].num_of_values = 1U;
    filterInfo[5].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[5].value.int_value) = 20U;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[6].num_of_values = 1;
    filterInfo[6].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[6].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
    filterInfo[7].num_of_values    = 1U;
    filterInfo[7].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[7].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[7].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%classifid") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    SYSTEMLOCATOR_Delete(filterInfo[7].value.sysloc_handle[0]);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.time_value);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.bool_value);
    free(filterInfo[5].value.int_value);
    free(filterInfo[6].value.syslang_handle);
    free(filterInfo);

    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}



static void test_related_content_kv_recommendation_request_channel_and_content(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/channelAndContent/dvb%3A%21%212F%21%212F000a.0014.001e~3222,dvb%3A%21%212F%21%212F0001.0002.0003~1111/window/10000000~200000000/content/related/recommend?filter=adult~false&count=20&lang=eng";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_related_content_kv_recommendation_request_channel_and_content"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;


    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLOC_CHANNEL;
    filterInfo[1].num_of_values    = 2U;
    filterInfo[1].value.sysloc_handle = malloc(2 * sizeof(SYSTEMLOCATOR_Handle));

    Get_systemLocator_Channels(&(filterInfo[1].value.sysloc_handle[0]), 10, 20, 30);
    Get_systemLocator_Channels(&(filterInfo[1].value.sysloc_handle[1]), 1, 2, 3);

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values    = 2U;
    filterInfo[2].value.sysloc_handle = malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"1111") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 10000U;

    filterInfo[4].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[4].value.time_value) = 200000U;


    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[7].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[1]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[1]);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.sysloc_handle);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.time_value);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo[7].value.syslang_handle);
    free(filterInfo);

    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}


static void test_related_content_kv_recommendation_request_source_and_content(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/recommend/100/sourceAndContent/ltv~3222,pdl~1111/window/10000000~200000000/content/related/recommend?filter=adult~false&count=20&lang=eng&pset=Group1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";

    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;

    CMDC_TEST_DECLARE_FUNC(("test_related_content_kv_recommendation_request_source_and_content"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    CMDC_Update_SystemLocator(1);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Init failed"));
    }

    num_prop_ids = 12;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[7] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[8] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
    prop_ids[9] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
    prop_ids[10] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 100U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[1].num_of_values    = 2U;
    filterInfo[1].value.int_value = malloc(2 * sizeof(uint32_t));
    filterInfo[1].value.int_value[0] = CMDC_API_PB_CONTENT_SOURCE_LTV;
    filterInfo[1].value.int_value[1] = CMDC_API_PB_CONTENT_SOURCE_PDL;

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values    = 2U;
    filterInfo[2].value.sysloc_handle = malloc(2 * sizeof(SYSTEMLOCATOR_Handle));
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[1])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[1], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"1111") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[3].value.time_value) = 10000U;

    filterInfo[4].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[4].value.time_value) = 200000U;


    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_ADULT;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[6].num_of_values = 1U;
    filterInfo[6].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[6].value.int_value) = 20U;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if(SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[7].value.syslang_handle)) != SYSTEMLANG_STATUS_OK)
    CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 Failed"));

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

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
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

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
        status = verify_related_content_kv_contentId_response(num_prop_ids,
                                                              prop_ids);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    }

    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[1]);

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.sysloc_handle);
    free(filterInfo[3].value.time_value);
    free(filterInfo[4].value.time_value);
    free(filterInfo[5].value.bool_value);
    free(filterInfo[6].value.int_value);
    free(filterInfo[7].value.syslang_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(status);
}

static void test_content_rating_request(CMDC_API_Request_Handle *lRequestHandle, CMDC_API_Client_Handle *lClienthandle)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/3323~35/client/1234~id1~5678/rate?panel=1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               url_str[300] = "";

    CMDC_TEST_DECLARE_FUNC(("test_content_rating_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "5678");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));


    (filterInfo[0].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;

    if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if(SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3323") != SYSTEMLOCATOR_STATUS_OK)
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
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"35") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_PROFILE_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"id1", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[3].filter_param_id   = CMDC_API_FILTER_I_PANEL;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.int_value= malloc(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 1;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

     urlgenerate(url_str, test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    CMDC_TEST_ERROR(("request_handle = %p", request_handle));

    *lRequestHandle = request_handle;
    *lClienthandle = client_handle;

    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);

    status = SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo[3].value.sysloc_handle);
    free(filterInfo);


}


static void test_content_rating_request_setRating(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Encode_Object_Handle         lContentRatingObjHandle;
    CMDC_API_Encode_Object_Handle         lStarRatingObjHandle;
    uint32_t                              rating = 3;
    CMDC_API_Client_Handle                client_handle;

    CMDC_TEST_DECLARE_FUNC(("test_content_rating_request_setRating"));


    test_content_rating_request(&request_handle, &client_handle);

    CMDC_TEST_ERROR(("request_handle = %p", request_handle));

    /*Encode Object and Properties for the request*/
    status = CMDC_API_Create_Object(request_handle,
                                    (CMDC_API_Encode_Object_Handle)CMDC_API_ROOT_OBJECT_HANDLE,
                                    CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT,
                                    1,
                                    &lContentRatingObjHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Create_Object(request_handle,
                                    lContentRatingObjHandle,
                                    CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_STAR_RATING,
                                    1,
                                    &lStarRatingObjHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Set_Integer(lStarRatingObjHandle,
                                  CMDC_API_ENCODE_PROPERTY_STAR_RATING_I_VALUE,
                                  1,
                                  &rating);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }


    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}

static void test_content_rating_request_setLikeness(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Encode_Object_Handle         lContentRatingObjHandle;
    CMDC_API_Encode_Object_Handle         lLikeObjHandle;
    CMDC_API_Boolean_Type_t               like = false;
    CMDC_API_Client_Handle                client_handle;

    CMDC_TEST_DECLARE_FUNC(("test_content_rating_request_setLikeness"));


    test_content_rating_request(&request_handle, &client_handle);

    /*Encode Object and Properties for the request*/
    status = CMDC_API_Create_Object(request_handle,
                                    (CMDC_API_Encode_Object_Handle)CMDC_API_ROOT_OBJECT_HANDLE,
                                    CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT,
                                    1,
                                    &lContentRatingObjHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Create_Object(request_handle,
                                    lContentRatingObjHandle,
                                    CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_LIKE,
                                    1,
                                    &lLikeObjHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Set_Boolean(lLikeObjHandle,
                                  CMDC_API_ENCODE_PROPERTY_LIKE_B_VALUE,
                                  1,
                                  &like);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request : Success"));
    }


    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT(status);

}



SYSTEM_STATUS verify_content_preference_based_kv_recommendation_response(uint32_t numpropIDs,
                                                                         uint32_t * propIDList)
{
    SYSTEM_STATUS           status;
    TEST_CMDC_RESULT_HANDLE result_handle;
    uint32_t                num_objs = 0U, num_key = 0U, num_exp_objs = 0U;
    CMDC_API_Object_Handle  key_val_obj_hdl = 0U;
    SYSTEMLOCATOR_Handle    keyLocHdls[10] = {0};
    CMDC_API_Object_Handle  valHdls[10] = {0};
    uint32_t                count = 0U;

    CMDC_TEST_DECLARE_FUNC(("verify_content_preference_based_kv_recommendation_response"));

    /*Open test result config file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_cnt_pref.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {

        status = CMDC_API_Get_PropertyCount(g_response_handle, CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL, &num_objs);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the handle for top level object which contains key value pairs*/
        status = CMDC_API_Get_PropertyObject(g_response_handle,CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,0,&num_objs,&key_val_obj_hdl);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the count of num of key value pairs*/
        status = CMDC_API_Get_PropertyCount(key_val_obj_hdl,
                                            CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                            &num_key);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);

        /*Verify The num of key value pairs*/
        status = test_cmdc_cfg_GetNumChildObjects(result_handle,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                 0U,
                                                 &num_exp_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Get the top level handles of key value pairs and keys */
        status = CMDC_API_Get_DynamicSyslocKvPairs(key_val_obj_hdl,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                   &num_key,
                                                   0,
                                                   keyLocHdls,
                                                   valHdls);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Verify and print keys */
        status = verify_print_sysloc_keys_pref(keyLocHdls, num_key);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);

        /*Verify Contents*/
        status = verify_content_properties(valHdls, num_key, result_handle, numpropIDs, propIDList);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);

        for(count = 0U; count < num_key; count++)
        {
            SYSTEMLOCATOR_Delete(keyLocHdls[count]);
        }
    }

    /*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(status);

    return status;



}


SYSTEM_STATUS verify_content_properties(CMDC_API_Object_Handle * valHdls,
                                        uint32_t num_key,
                                        TEST_CMDC_RESULT_HANDLE result_handle,
                                        uint32_t num_prop_ids,
                                        uint32_t * prop_ids)
{

    SYSTEM_STATUS                         status = TEST_CMDC_STATUS_OK;
    uint32_t                              i = 0U, numContentObjs = 0U, num_exp_objs = 0U;
    CMDC_API_Object_Handle                *tmpContObjArrHdl = NULL;
    uint32_t                              j,content_indx, k;
    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    CMDC_TEST_DECLARE_FUNC(("verify_content_properties"));

    for(i = 0U;i < num_key; i++)
    {
        numContentObjs = 0U;
        /*Get the content count for each key*/
        status = CMDC_API_Get_PropertyCount(valHdls[i],
                                            CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                            &numContentObjs);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);

        /*Verify the count*/
        status = test_cmdc_cfg_GetNumChildObjects(result_handle,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                 CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                 i,
                                                 &num_exp_objs);
       CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
       CU_ASSERT_EQUAL(numContentObjs,num_exp_objs);

       /*Get content handles of each key*/
       tmpContObjArrHdl = NULL;
       tmpContObjArrHdl = CMDC_MALLOC(sizeof(CMDC_API_Object_Handle *) * numContentObjs);

       if(NULL == tmpContObjArrHdl )
       {
            break;
       }

       status = CMDC_API_Get_PropertyObject(valHdls[i],
                                            CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                            0,
                                            &numContentObjs,
                                            tmpContObjArrHdl);
       CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
       CU_ASSERT_EQUAL(numContentObjs,num_exp_objs);

        for(j = 0; j < numContentObjs; j++)
        {
            content_indx = i*10 + j;
            /*Verify response*/
            status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                    tmpContObjArrHdl[j],
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                    num_prop_ids,
                                                    prop_ids,
                                                    content_indx);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_FAILED)
            {

                /*Verify media object*/

                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    tmpContObjArrHdl[j],
                                                    TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                    CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                    content_indx,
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
            }
        }
        free(tmpContObjArrHdl);
    }

    CMDC_TEST_FUNC_EXIT(status);

    return status;

}

SYSTEM_STATUS verify_print_sysloc_keys_pref(SYSTEMLOCATOR_Handle *keyLocHdls,
                                            uint32_t num_key)
{

    SYSTEM_STATUS           status = TEST_CMDC_STATUS_OK;
    uint8_t                 keys[3][60] = { "crid://eventis.nl/00000000-0000-1000-0004-00000014E331",
                                            "crid://eventis.nl/00000000-0000-1000-0004-00000014E332",
                                            "crid://eventis.nl/00000000-0000-1000-0004-00000014E333"
                                        };
    uint32_t                i = 0U, dif = 0U, j=0U;
    uint8_t                 prop_string[128] = {0};

    CMDC_TEST_DECLARE_FUNC(("verify_print_sysloc_keys_pref"));

    for(i = 0U; i < num_key; i++)
    {
        status = SYSTEMLOCATOR_GetStringProperty(keyLocHdls[i],
                                                 SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                 128,
                                                 prop_string);
        dif = strcmp((char *)keys[i], (char *)prop_string);
        CU_ASSERT_EQUAL(0, dif);
        if(0 != dif)
        {
            j = 1U;
        }
        CMDC_TEST_DEBUG(("sysloc key is : %s", prop_string));
    }



    if(j)
        status = TEST_CMDC_STATUS_FAILED;
    else
        status = TEST_CMDC_STATUS_OK;

    CMDC_TEST_FUNC_EXIT(status);

    return status;



}

static SYSTEM_STATUS verify_content_preference_based_std_recommendation_response(uint32_t num_prop_ids,
                                                                                 uint32_t *prop_ids)
{

    SYSTEM_STATUS                         status;

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              num_objs = 0U, num_exp_objs = 0U;
    CMDC_API_Object_Handle                valHdls[10] = {0};
    uint32_t                              content_indx, k;

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    CMDC_TEST_DECLARE_FUNC(("verify_content_preference_based_std_recommendation_response"));

    /*Open test result config file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_cnt_pref_std.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {
        status = CMDC_API_Get_PropertyCount(g_response_handle, CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS, &num_objs);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);

        /*Verify The num of  contents */
        status = test_cmdc_cfg_GetNumChildObjects(result_handle,
                                                 CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT,
                                                 CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS,
                                                 0U,
                                                 &num_exp_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,num_exp_objs);

        status = CMDC_API_Get_PropertyObject(g_response_handle,CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS,0,&num_objs,valHdls);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,num_exp_objs);

         /*Verify Contents*/
        for(content_indx = 0; content_indx < num_objs; content_indx++)
        {
            /*Verify response*/
            status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                    valHdls[content_indx],
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                    num_prop_ids,
                                                    prop_ids,
                                                    content_indx);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_FAILED)
            {

                /*Verify media object*/

                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    valHdls[content_indx],
                                                    TEST_CMDC_OBJECT_TYPE_CONTENT,
                                                    CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                    content_indx,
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
            }
        }
    }

    /*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(status);

    return status;

}

static SYSTEM_STATUS verify_content_context_based_kv_channel_response(uint32_t numpropIDs, uint32_t * propIDList)
{
    SYSTEM_STATUS                         status;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              num_objs = 0U, num_key = 0U, num_exp_objs = 0U;
    CMDC_API_Object_Handle                key_val_obj_hdl = 0U;
    SYSTEMLOCATOR_Handle                  keyLocHdls[10] = {0};
    CMDC_API_Object_Handle                valHdls[10] = {0};

    CMDC_TEST_DECLARE_FUNC(("verify_content_context_based_kv_channel_response"));

    /*Open test result config file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_cnt_cxt_chnl.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {

        status = CMDC_API_Get_PropertyCount(g_response_handle, CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL, &num_objs);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the handle for top level object which contains key value pairs*/
        status = CMDC_API_Get_PropertyObject(g_response_handle,CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,0,&num_objs,&key_val_obj_hdl);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the count of num of key value pairs*/
        status = CMDC_API_Get_PropertyCount(key_val_obj_hdl,
                                            CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                            &num_key);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);

        /*Verify The num of key value pairs*/
        status = test_cmdc_cfg_GetNumChildObjects(result_handle,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                 0U,
                                                 &num_exp_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Get the top level handles of key value pairs and keys */
        status = CMDC_API_Get_DynamicSyslocKvPairs(key_val_obj_hdl,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                   &num_key,
                                                   0,
                                                   keyLocHdls,
                                                   valHdls);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Verify and print keys */
        status = verify_print_sysloc_keys_channel(keyLocHdls, num_key);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);

        SYSTEMLOCATOR_Delete(keyLocHdls[0]);

        /*Verify Contents*/
        status = verify_content_properties(valHdls, num_key, result_handle, numpropIDs, propIDList);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);

    }

    /*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(status);

    return status;

}

static SYSTEM_STATUS verify_print_sysloc_keys_channel(SYSTEMLOCATOR_Handle *keyLocHdls,
                                                      uint32_t num_key)
{

    SYSTEM_STATUS    lStatus = CMDC_API_STATUS_FAILED;
    uint32_t         lOnid = 0U, lTsid = 0U, lSvcid = 0U;

    CMDC_TEST_DECLARE_FUNC(("verify_print_sysloc_keys_channel"));

    if (SYSTEMLOCATOR_GetIntegerProperty(keyLocHdls[0],
                                         SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                         &lOnid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(keyLocHdls[0],
                                              SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                              &lTsid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR (("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(keyLocHdls[0],
                                              SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                              &lSvcid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
    }
    else
    {
        CU_ASSERT_EQUAL(lOnid,0xa);
        CU_ASSERT_EQUAL(lTsid,0x14);
        CU_ASSERT_EQUAL(lSvcid,0x1e);
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_TEST_FUNC_EXIT(lStatus);

    return lStatus;


}

static SYSTEM_STATUS verify_related_content_kv_contentId_response(uint32_t numpropIDs, uint32_t * propIDList)
{
    SYSTEM_STATUS                         status;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              num_objs = 0U, num_key = 0U, num_exp_objs = 0U;
    CMDC_API_Object_Handle                key_val_obj_hdl = 0U;
    SYSTEMLOCATOR_Handle                  keyLocHdls[10] = {0};
    CMDC_API_Object_Handle                valHdls[10] = {0};
    uint32_t count;

    CMDC_TEST_DECLARE_FUNC(("verify_related_content_kv_contentId_response"));

    /*Open test result config file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_rltd_cnt_id.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {

        status = CMDC_API_Get_PropertyCount(g_response_handle, CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL, &num_objs);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the handle for top level object which contains key value pairs*/
        status = CMDC_API_Get_PropertyObject(g_response_handle,CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,0,&num_objs,&key_val_obj_hdl);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_objs,1);

        /*Get the count of num of key value pairs*/
        status = CMDC_API_Get_PropertyCount(key_val_obj_hdl,
                                            CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                            &num_key);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);

        /*Verify The num of key value pairs*/
        status = test_cmdc_cfg_GetNumChildObjects(result_handle,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,
                                                 CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                 0U,
                                                 &num_exp_objs);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Get the top level handles of key value pairs and keys */
        status = CMDC_API_Get_DynamicSyslocKvPairs(key_val_obj_hdl,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                                   CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                                   &num_key,
                                                   0,
                                                   keyLocHdls,
                                                   valHdls);
        CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
        CU_ASSERT_EQUAL(num_key,num_exp_objs);

        /* Verify and print keys */
        status = verify_print_sysloc_keys_contentId(keyLocHdls, num_key);
        CU_ASSERT_EQUAL(status, TEST_CMDC_STATUS_OK);

        for(count = 0U; count < num_key; count++)
        {
            SYSTEMLOCATOR_Delete(keyLocHdls[count]);
        }
        /*Verify Contents*/
        status = verify_content_properties(valHdls, num_key, result_handle, numpropIDs, propIDList);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
    }

    /*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(status);

    return status;

}
static SYSTEM_STATUS verify_print_sysloc_keys_contentId(SYSTEMLOCATOR_Handle *keyLocHdls,
                                                        uint32_t num_key)
{

    SYSTEM_STATUS           status = TEST_CMDC_STATUS_OK;
    uint8_t                 keys[2][5] = { "1111",
                                           "3222",
                                         };
    uint32_t                i = 0U, dif = 0U, j=0U;
    uint8_t                 prop_string[128] = {0};

    CMDC_TEST_DECLARE_FUNC(("verify_print_sysloc_keys_contentId"));

    for(i = 0U; i < num_key; i++)
    {
        status = SYSTEMLOCATOR_GetStringProperty(keyLocHdls[i],
                                                 SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                 128,
                                                 prop_string);
        dif = strcmp((char *)keys[i], (char *)prop_string);
        CU_ASSERT_EQUAL(0, dif);
        if(0 != dif)
        {
            j = 1U;
        }
        CMDC_TEST_DEBUG(("sysloc key is : %s", prop_string));
    }

    if(j)
        status = TEST_CMDC_STATUS_FAILED;
    else
        status = TEST_CMDC_STATUS_OK;

    CMDC_TEST_FUNC_EXIT(status);

    return status;
}

static const char *gTestCaseNames[] =
{
    "PREFERENCE BASED RECOMMENDATION CHANNEL",
    "PREFERENCE BASED KV RECOMMENDATION CLASFICATION ID",
    "PREFERENCE BASED KV RECOMMENDATION PANEL",
    "CONTENT CONTEXT RECOMMENDATION GENRE",
    "CONTENT CONTEXT KV RECOMMENDATION CHANNEL AND CONTENT",
    "CONTENT CONTEXT KV RECOMMENDATION SOURCE AND CONTENT",
    "CONTENT CONTEXT KV RECOMMENDATION CLASSIFICATION ID",
    "RELATED CONTENT KV RECOMMENDATION CHANNEL AND CONTENT",
    "RELATED CONTENT KV RECOMMENDATION SOURCE AND CONTENT",
    "CONTENT RATING REQUEST - Star rating",
    "CONTENT RATING REQUEST - Likeness"
};

static const CU_TestFunc gTestsArr[] =
{
    test_content_preference_based_recommendation_request_channel,
    test_content_preference_based_kv_recommendation_request_classificationId,
    test_content_preference_based_recommendation_request_panel,
    test_content_context_recommendation_request_genre,
    test_content_context_kv_recommendation_request_channel_and_content,
    test_content_context_kv_recommendation_request_source_and_content,
    test_content_context_kv_recommendation_request_classificationId,
    test_related_content_kv_recommendation_request_channel_and_content,
    test_related_content_kv_recommendation_request_source_and_content,
    test_content_rating_request_setRating,
    test_content_rating_request_setLikeness
};

CU_ErrorCode test_v2_cmdc_add_test_suite_content_recommendations(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_content_recommendations"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0; lCount < lMax; lCount++)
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

