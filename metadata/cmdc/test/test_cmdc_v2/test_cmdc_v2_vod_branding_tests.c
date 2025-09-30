#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Client_Handle         f_client_handle;
extern CMDC_API_Object_Handle         g_response_handle;

static void test_request_with_selecting_criteria_media_resolution(void);
static void test_request_with_selecting_criteria_invalid_parameters(void);
static void test_request_with_selecting_criteria_various_scenarios(void);
static void test_request_with_selecting_criteria_with_default_resolution(void);
static void test_request_with_selecting_criteria_null_parameters(void);
static void test_request_with_property_operator_specific_data(void);
static void test_classification_request_with_selecting_criteria_media_resolution(void);
static void test_request_with_selecting_criteria_with_zero_resolution_in_config(void);
static void test_request_with_selecting_criteria_media_resolution_with_zero_numObjects(void);
static void test_request_with_selecting_criteria_media_first_of_requested_type(void);
static void test_request_with_selecting_criteria_with_cloned_classification_object(void);
static void test_request_with_resolution_but_response_objects_without_resolution(void);

static void test_request_with_selecting_criteria_media_resolution(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_media_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        0U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_media_resolution_with_zero_numObjects(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_media_resolution_with_zero_numObjects"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[4U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_invalid_parameters(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_invalid_parameters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81;

                /*Preferred media type is invalid*/
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_UNDEF;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

                /*numOfMatchingObjects is 0*/
                numOfMatchingObjects = 0U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

                /*content handle is 0*/
                numOfMatchingObjects = 2U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(0U, &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

                /*criteria_type is not proper 0*/
                criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_LAST;
                numOfMatchingObjects = 2U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_various_scenarios(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[11U] = {0U};
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_various_scenarios"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 10;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 20;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_UNDEF;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                /*There are total 6 contents*/
                CU_ASSERT_EQUAL(6U, content_count);

                /*This Content contains 5 medias with 2 exact resolution match with preferred type LOGO*/
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 10;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 20;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[1U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(2U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        1U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[1U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        3U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }

                /*This Content contains 5 medias with 2 exact resolution match with preferred type logo 2(LOGO HIGHLIGHTED)*/
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 10;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 20;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[1U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(2U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        2U);

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[1U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        5U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
                /*This Content contains 5 medias with NO media of preferred Type*/
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 10;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 20;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[1U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
                CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

                /*This Content contains 5 medias with NO exact match, but nearest resolution is
                    above the preferred Resolution*/

                numOfMatchingObjects = 2U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 100;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 200;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[2U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        7U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
                /*This Content contains 5 medias with NO exact match & No resolution is above preferred,
                    All preferred type's medias have resolution below the preferred Resolution*/
                numOfMatchingObjects = 2U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 125;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 200;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[2U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        6U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
                /*This Content contains 5 medias with 2 exact resolution match with preferred type LOGO,
                But client have requested only for 1 media*/
                numOfMatchingObjects = 1U;
                criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 10;
                criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 20;
                criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[1U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_with_default_resolution(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_with_default_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));
            if(status != TEST_CMDC_STATUS_OK)
            {
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        0U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_with_zero_resolution_in_config(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_with_zero_resolution_in_config"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[3U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_OK)
                {
                    CMDC_TEST_ERROR(("CMDC_API_Util_SelectObjectsByCriteria : Failed"));
                }
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    CU_ASSERT_EQUAL(1U, numOfMatchingObjects);
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        11U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_null_parameters(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U] = {0U};
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[3] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_null_parameters"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            /*criteriaInfo is NULL*/
            status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], NULL, &numOfMatchingObjects, matchingObjectArr);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
            CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

            /*numOfMatchingObjects is NULL*/
            status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, NULL, matchingObjectArr);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);

            /*matchingObjectArr output buffer is NULL*/
            numOfMatchingObjects = 2U;
            status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, NULL);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);
            CU_ASSERT_EQUAL(0U, numOfMatchingObjects);

            /*numOfMatchingObjects and criteriaInfo both are NULL*/
            status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], NULL, NULL, matchingObjectArr);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_FAILED, status);

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_property_operator_specific_data(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 5U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0U;
    CMDC_API_Object_Handle                content_handles[10U];
    uint32_t                              operator_specific_count = 0U;
    CMDC_API_Object_Handle                operator_specific_handles[10U];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[5U] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_media_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;
    prop_ids[3] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE;
    prop_ids[4] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_FAILED)
        {
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                0,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                    content_handles[0U],
                                    CMDC_API_PROPERTY_CONTENT_OBJECT,
                                    num_prop_ids,
                                    prop_ids,
                                    0U);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    content_handles[0U],
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                    CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
                                                    0U,
                                                    &operator_specific_count,
                                                    &operator_specific_handles[0U]);

                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                    operator_specific_handles[0U],
                                    CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
                                    num_prop_ids,
                                    prop_ids,
                                    0U);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_classification_request_with_selecting_criteria_media_resolution(void)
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
    uint32_t                              classification_count = 0;
    CMDC_API_Object_Handle                classification_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_classification_request_with_selecting_criteria_media_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);
    (void)CMDC_Update_SystemLocator(2);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    /*Create request handle*/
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
    num_prop_ids = 23;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES;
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
    prop_ids[16] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;




    prop_ids[17] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[18] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[19] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[20] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;

    prop_ids[21] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[22] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

/*classification -> sort is not retrieved properly, disabling now till actual schema is known*/
#if 0
    prop_ids[23] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
#endif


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

    filterInfo = malloc(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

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

    sortInfo = malloc(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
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
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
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

    /*Open test result file and obtain handle*/
    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_classification_1.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                0,
                                                &classification_count,
                                                &classification_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
            if(status != TEST_CMDC_STATUS_FAILED)
            {
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = CMDC_API_Util_SelectObjectsByCriteria(classification_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        0U);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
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
    }

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_media_first_of_requested_type(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 3U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[4] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_selecting_criteria_media_first_of_requested_type"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_THUMBNAIL;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[2] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;
    prop_ids[3] = CMDC_API_PROPERTY_MEDIA_S_URI;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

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
                /*Total 3 medias are there but one is of required type and that is also having zero resolution */
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[4U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_OK)
                {
                    CMDC_TEST_ERROR(("CMDC_API_Util_SelectObjectsByCriteria : Failed"));
                }
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    CU_ASSERT_EQUAL(1U, numOfMatchingObjects);
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        12U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_selecting_criteria_with_cloned_classification_object(void)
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
    uint32_t                              classification_count = 0;
    CMDC_API_Object_Handle                classification_handles[10];
    CMDC_API_Object_Handle                classification_clone_handle = 0U;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_classification_request_with_selecting_criteria_media_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);
    (void)CMDC_Update_SystemLocator(2);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 28U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 81U;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_LOGO;

    /*Create request handle*/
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
    num_prop_ids = 23;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES;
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
    prop_ids[16] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;




    prop_ids[17] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[18] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[19] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[20] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;

    prop_ids[21] = CMDC_API_PROPERTY_MEDIA_I_HEIGHT;
    prop_ids[22] = CMDC_API_PROPERTY_MEDIA_I_WIDTH;

/*classification -> sort is not retrieved properly, disabling now till actual schema is known*/
#if 0
    prop_ids[23] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
#endif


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

    filterInfo = malloc(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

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

    sortInfo = malloc(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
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
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));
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

    /*Open test result file and obtain handle*/
    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_classification_1.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                0,
                                                &classification_count,
                                                &classification_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
            }
            if(status != TEST_CMDC_STATUS_FAILED)
            {
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                                    status = CMDC_API_Clone_Object(classification_handles[0U],
                                                   &classification_clone_handle);
                    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


                    status = CMDC_API_Util_SelectObjectsByCriteria(classification_clone_handle, &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        0U);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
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
    }

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    status = CMDC_API_Destroy_Object(client_handle,classification_clone_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_request_with_resolution_but_response_objects_without_resolution(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids = 2U;
    CMDC_API_Client_Handle                client_handle;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?count=1";
    uint32_t                              dif;
    CMDC_API_Object_Handle                matchingObjectArr[2U];
    CMDC_API_Util_Criteria_Info_t         criteriaInfo;
    uint32_t                              numOfMatchingObjects = 2U;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t url_str[300]="";
    uint32_t prop_ids[2] = {0U};

    CMDC_TEST_DECLARE_FUNC(("test_request_with_resolution_but_response_objects_without_resolution"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;
    criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0;
    criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0;
    criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = CMDC_API_PB_MEDIA_TYPE_POSTER;

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    prop_ids[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_MEDIA_S_URI;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    filterInfo = CMDC_MALLOC(sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[0].num_of_values = 1;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = 1U;

    status = CMDC_API_Set_FilterParams(request_handle, 1, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    CMDC_TEST_ERROR(("NIKHIL cmdc_url is %s, url_str is %s\n", (char *)cmdc_url, (char*)url_str));

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_vod_branding.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status == TEST_CMDC_STATUS_OK)
        {
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_LIST,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                1,
                                                &content_count,
                                                &content_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            CU_ASSERT_EQUAL(1U, content_count);
            CMDC_TEST_ERROR(("CONTENT_COUNT    %d \n",content_count));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = CMDC_API_Util_SelectObjectsByCriteria(content_handles[0U], &criteriaInfo, &numOfMatchingObjects, matchingObjectArr);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                CU_ASSERT_EQUAL(1U, numOfMatchingObjects);

                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                        matchingObjectArr[0U],
                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                        num_prop_ids,
                                        prop_ids,
                                        15U);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    free(filterInfo[0].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static const char *gTestCaseNames[] =
{
    "CONTENT LIST REQUEST WITH SELECTING CRITERIA MEDIA RESOLUTION",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION INVALID PARAMETERS",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION VARIOUS SCENARIOS",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION WITH DEFAULT PREFERRED RESOLUTION",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION NULL PARAMETERS",
    "CONTENT WITH OPERATOR SPECIFIC DATA",
    "CLASSIFICATION REQUEST WITH SELECTING CRITERIA MEDIA RESOLUTION",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION WITH ZERO RESOLUTION IN CONFIG FILE",
    "CONTENT SELECTING CRITERIA MEDIA RESOLUTION WITH ZERO MEDIA OBJECTS IN RESPONSE",
    "MEDIA WITH ONLY ONE MEDIA OF PREFERRED TYPE THAT TOO WITH ZERO RESOLUTION",
    "SELECTING CLASSIFICATION MEDIA WITH CLONED OBJECT",
    "CONTENT SELECTING CRITERIA RESPONSE MEDIA OBJECTS WITHOUT RESOLUTION"
};

static const CU_TestFunc gContentListTestsArr[] =
{
    test_request_with_selecting_criteria_media_resolution,
    test_request_with_selecting_criteria_invalid_parameters,
    test_request_with_selecting_criteria_various_scenarios,
    test_request_with_selecting_criteria_with_default_resolution,
    test_request_with_selecting_criteria_null_parameters,
    test_request_with_property_operator_specific_data,
    test_classification_request_with_selecting_criteria_media_resolution,
    test_request_with_selecting_criteria_with_zero_resolution_in_config,
    test_request_with_selecting_criteria_media_resolution_with_zero_numObjects,
    test_request_with_selecting_criteria_media_first_of_requested_type,
    test_request_with_selecting_criteria_with_cloned_classification_object,
    test_request_with_resolution_but_response_objects_without_resolution
};

CU_ErrorCode test_v2_cmdc_add_test_suite_Util_SelectObjectsByCriteria_api(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_Util_SelectObjectsByCriteria_api"));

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

