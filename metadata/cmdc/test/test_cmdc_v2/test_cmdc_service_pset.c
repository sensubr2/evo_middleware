#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

static void test_pset_service_group1_service_object(void);
static void test_pset_service_group1_service_object(void);
static void test_pset_service_group1_channel_media(void);
static void test_pset_service_channel_media_contents(void);
static void test_pset_content_list_channel_media_contents(void);
static void test_pset_service_list_channel_media_others(void);
static void test_pset_service_list_media_property(void);
static void test_pset_service_list_media_object(void);
static void test_pset_content_list_media_object(void);

static void test_pset_service_group1_service_object(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_group1_service_object"));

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

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_service_group1_service_object");

}

static void test_pset_service_group1_channel_media(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5&pset=ServiceGroup1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_group1_channel_media"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 2;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_service_group1_channel_media");

}

static void test_pset_service_channel_media_contents(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5&pset=ServiceGroup1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_channel_media_contents"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_S_TITLE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_service_channel_media_contents");

}

static void test_pset_content_list_channel_media_contents(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/content?skipIndex=3&count=5&pset=Group1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_content_list_channel_media_contents"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_S_TITLE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_content_list_channel_media_contents");

}

static void test_pset_service_list_channel_media_others(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_list_channel_media_others"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA;
    prop_ids[2] = CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED;
    prop_ids[3] = CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_service_list_channel_media_others");

}

static void test_pset_service_list_media_property(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5&pset=ServiceGroup1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_list_media_property"));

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

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("test_pset_service_list_media_property");

}

static void test_pset_service_list_media_object(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?skipIndex=3&count=5";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_service_list_media_object"));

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

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_pset_service_list_media_object");

}

static void test_pset_content_list_media_object(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/content?skipIndex=3&count=5&pset=Group0";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_pset_content_list_media_object"));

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

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id     = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[0].num_of_values       = 1U;
    filterInfo[0].value.int_value     = malloc(sizeof(uint32_t));
    *(filterInfo[0].value.int_value)  = 3;

    filterInfo[1].filter_param_id     = CMDC_API_FILTER_I_COUNT;
    filterInfo[1].num_of_values       = 1U;
    filterInfo[1].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[1].value.int_value)  = 5;

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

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
    free(prop_ids);
    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    /*This test destroys/cancels the request immediately after Perform
    sometimes userdata set for the HTTP session will not freed because of the
    thread synchroniztion problem, so setting expected memleak as 40 bytes*/
    cmdc_SetExpectedMemLeakSize(40U);

    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("test_pset_content_list_media_object");

}

static const char *gTestCaseNames[] =
{
    "test_pset_service_group1_service_object",
    "test_pset_service_group1_channel_media",
    "test_pset_service_channel_media_contents",
    "test_pset_content_list_channel_media_contents",
    "test_pset_service_list_channel_media_others",
    "test_pset_service_list_media_property",
    "test_pset_service_list_media_object",
    "test_pset_content_list_media_object"
};

static const CU_TestFunc gPsetTestsArr[] =
{
    test_pset_service_group1_service_object,
    test_pset_service_group1_channel_media,
    test_pset_service_channel_media_contents,
    test_pset_content_list_channel_media_contents,
    test_pset_service_list_channel_media_others,
    test_pset_service_list_media_property,
    test_pset_service_list_media_object,
    test_pset_content_list_media_object
};

CU_ErrorCode test_v2_cmdc_add_test_suite_pset(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_pset"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPsetTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

