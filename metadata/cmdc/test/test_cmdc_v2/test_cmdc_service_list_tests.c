#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle g_response_handle;
static void test_cmdc_service_list_request(void);
static void test_cmdc_service_list_request_with_syslng_properties(void);

static SYSTEM_STATUS verify_service_content_response(uint32_t *prop_ids, uint32_t numpropIds, TEST_CMDC_RESULT_HANDLE test_result ,
                                    CMDC_API_Object_Handle  parent_obj_hdl);

static void test_cmdc_service_offer_list_request(void);

static void test_cmdc_region_information_request(void);

static SYSTEM_STATUS verify_service_content_response(uint32_t *prop_ids, uint32_t numpropIds, TEST_CMDC_RESULT_HANDLE test_result ,
                                    CMDC_API_Object_Handle  parent_obj_hdl)
{

    SYSTEM_STATUS                         status;
    uint32_t                              content_count = 0;
    CMDC_API_Object_Handle                content_handles[10];
    uint32_t                              content_indx, i;

    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    CMDC_TEST_DECLARE_FUNC(("verify_content_response"));

    status = TEST_CMDC_VerifyNumObjects(test_result,
                                        parent_obj_hdl,
                                        CMDC_API_PROPERTY_SERVICE_OBJECT,
                                        CMDC_API_PROPERTY_CONTENT_OBJECT,
                                        0,
                                        &content_count,
                                        &content_handles[0]);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status != TEST_CMDC_STATUS_OK)
        CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
    if(status != TEST_CMDC_STATUS_FAILED)
    {
        for(content_indx = 0; content_indx < content_count; content_indx++)
        {
            status = TEST_CMDC_VerifyResponseObject(test_result,
                                                    content_handles[content_indx],
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                    numpropIds,
                                                    prop_ids,
                                                    content_indx);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                status = TEST_CMDC_VerifyNumObjects(test_result,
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
                         media_indx = (content_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CONTENT) + i + 10;

                         status = TEST_CMDC_VerifyResponseObject(test_result,
                                                                 media_handles[i],
                                                                 CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                                 numpropIds,
                                                                 prop_ids,
                                                                 media_indx);
                         CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    }
                }
            }
        }
    }

    CMDC_TEST_FUNC_EXIT("Exit");

    return status;

}

static void test_cmdc_service_list_request(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Sort_Info_t                     *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 services_count = 0;
    CMDC_API_Object_Handle                   services_handles[10];
    uint32_t                                 service_indx, i;

    uint32_t                                 media_count = 0;
    CMDC_API_Object_Handle                   media_handles[10];
    uint32_t                                 media_indx;

    uint32_t                                 genre_count = 0;
    CMDC_API_Object_Handle                   genre_handles[10];
    uint32_t                                 genre_indx;

    uint32_t                                 service_delivery_count = 0;
    CMDC_API_Object_Handle                   service_delivery_handles[10];
    uint32_t                                 service_delivery_indx;

    uint32_t                                 operator_specific_count = 0;
    CMDC_API_Object_Handle                   operator_specific_handles[10];

    uint32_t                                 material_count = 0;
    CMDC_API_Object_Handle                   material_handles[10];

    uint32_t                                 drm_count = 0;
    CMDC_API_Object_Handle                   drm_handles[10];

    uint32_t                                 parental_rating_count = 0;
    CMDC_API_Object_Handle                   parental_rating_handles[10];

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?region=ind&filter=genre~F~2&sort=%2balpha&sort=%2bservice&sort=%2bname&sort=%2btype&sort=%2blogicalChannelNumber";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_service_list_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 68;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_S_ID;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_S_NAME;
    prop_ids[2] = CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION;
    prop_ids[3] = CMDC_API_PROPERTY_SERVICE_S_PROVIDER;
    prop_ids[4] = CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM;
    prop_ids[5] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[6] = CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS;
    prop_ids[7] = CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED;
    prop_ids[8] = CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE;
    prop_ids[9] = CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE;
    prop_ids[10] = CMDC_API_PROPERTY_SERVICE_B_HIDDEN;
    prop_ids[11] = CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL;
    prop_ids[12] = CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL;
    prop_ids[13] = CMDC_API_PROPERTY_SERVICE_S_TYPE;

    prop_ids[14] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[15] = CMDC_API_PROPERTY_SERVICE_GENRE_I_ID;
    prop_ids[16] = CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE;

    prop_ids[17] = CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI;
    prop_ids[18] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE;
    prop_ids[19] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW;

    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;

    prop_ids[23] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[24] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[25] = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[28] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[29] = CMDC_API_PROPERTY_CONTENT_S_GENRE;

    prop_ids[30] = CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN;

    prop_ids[31] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE;
    prop_ids[32] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA;


    prop_ids[33] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[34] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[35] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[36] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[37] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM;
    prop_ids[38] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE;
    prop_ids[39] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
    prop_ids[40] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU;
    prop_ids[41] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE;

    prop_ids[42] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE;
    prop_ids[43] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE;
    prop_ids[44] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE;
    prop_ids[45] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE;
    prop_ids[46] = CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR;
    prop_ids[47] = CMDC_API_PROPERTY_SERVICE_DELIVERY_S_SOURCE_ADDR;
    prop_ids[48] = CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT;

    prop_ids[49] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME;
    prop_ids[50] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING;
    prop_ids[51] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES;
    prop_ids[52] = CMDC_API_PROPERTY_SERVICE_I_OFFER_IDS;
    /*As per the WP2411 catch up reverse grid, three new Properties have been appended
     to service object.*/
    prop_ids[53] = CMDC_API_PROPERTY_SERVICE_B_CATCHUP_AVAILABLE;
    prop_ids[54] = CMDC_API_PROPERTY_SERVICE_B_VOD_STORE_AVAILABLE ;
    prop_ids[55] = CMDC_API_PROPERTY_SERVICE_B_RELATED_RECOMMENDATIONS_AVAILABLE ;

    /*spec migration 34.01*/
    prop_ids[56] = CMDC_API_PROPERTY_SERVICE_B_RESTART_AVAILABLE;
    prop_ids[57] = CMDC_API_PROPERTY_SERVICE_B_CDVR_AVAILABLE;
    prop_ids[58] = CMDC_API_PROPERTY_SERVICE_B_ADULT;
    prop_ids[59] = CMDC_API_PROPERTY_SERVICE_S_STREAMING_POLICY;
    prop_ids[60] = CMDC_API_PROPERTY_SERVICE_B_IS_PLAYABLE;
    prop_ids[61] = CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY;

    prop_ids[62] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[63] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[64] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
    prop_ids[65] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
    prop_ids[66] = CMDC_API_PROPERTY_SERVICE_DELIVERY_S_EXTERNAL_SERVICE_ID;
    prop_ids[67] = CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));


    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"ind", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_SERVICE_GENRE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"F~2", sizeof("F~2"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    sortInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_ORDER;
    sortInfo[1].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[1].num_of_values = 0U;

    sortInfo[2].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_NAME;
    sortInfo[2].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[2].num_of_values = 0U;

    sortInfo[3].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_TYPE;
    sortInfo[3].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[3].num_of_values = 0U;

    sortInfo[4].sort_criteria = CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER;
    sortInfo[4].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[4].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 5, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_service_list.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_SERVICE_LIST,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                0,
                                                &services_count,
                                                &services_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(service_indx = 0; service_indx < services_count; service_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            service_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                    status = verify_service_content_response(prop_ids, num_prop_ids, result_handle ,
                                    services_handles[service_indx]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        /*Verify media object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                            service_indx,
                                                            &media_count,
                                                            &media_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < media_count; i++)
                            {
                                 media_indx = (service_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_SERVICE) + i;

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
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify service genre object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT,
                                                            service_indx,
                                                            &genre_count,
                                                            &genre_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < genre_count; i++)
                            {
                                 genre_indx = (service_indx * TEST_MAX_NUM_SERVICE_GENRE_OBJECTS_PER_SERVICE) + i;

                                 /*verify service genre properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         genre_handles[i],
                                                                         CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         genre_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify abr nds delivery object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT,
                                                            service_indx,
                                                            &service_delivery_count,
                                                            &service_delivery_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < service_delivery_count; i++)
                            {
                                 service_delivery_indx = (service_indx * TEST_MAX_NUM_ABS_NDS_DELIVERY_OBJECTS_PER_SERVICE) + i;

                                 /*verify abr nds delivery properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         service_delivery_handles[i],
                                                                         CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         service_delivery_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify operator specific object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
                                                            service_indx,
                                                            &operator_specific_count,
                                                            &operator_specific_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < operator_specific_count; i++)
                            {

                                 /*verify operator specific properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         operator_specific_handles[i],
                                                                         CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         i);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }

                        /*Verify NDS DRM Object object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT,
                                                            service_indx,
                                                            &drm_count,
                                                            &drm_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < drm_count; i++)
                            {

                                 /*verify NDS DRM Object properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         drm_handles[i],
                                                                         CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         i);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }

                        /*Verify parental Rating object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                            service_indx,
                                                            &parental_rating_count,
                                                            &parental_rating_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < parental_rating_count; i++)
                            {

                                 /*verify parental rating properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         parental_rating_handles[i],
                                                                         CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         i);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }

                        /*Verify related material object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            services_handles[service_indx],
                                                            CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            service_indx,
                                                            &material_count,
                                                            &material_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < material_count; i++)
                            {

                                 /*verify parental rating properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         material_handles[i],
                                                                         CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         i);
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

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_cmdc_service_offer_list_request(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Sort_Info_t                     *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/service/serviceid1/offers?region=123&marketingTarget=mkttgt&sort=%2bprice&sort=-priority&sort=%2bexpiryDateTime";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_service_offer_list_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_OFFER_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.sysloc_handle    = (SYSTEMLOCATOR_Handle *)CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));
 if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI , SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"serviceid1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"123", sizeof("123"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_MARKETING_TARGET;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"mkttgt", sizeof("mkttgt"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));


    status = CMDC_API_Set_FilterParams(request_handle, 3, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    sortInfo = CMDC_MALLOC(3 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_PRICE;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_PRIORITY;
    sortInfo[1].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
    sortInfo[1].num_of_values = 0U;

    sortInfo[2].sort_criteria = CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME;
    sortInfo[2].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[2].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 3, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST;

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

    status = SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);


    status = SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo[1].value.str_handle);
    free(filterInfo[2].value.str_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit : test_cmdc_service_offer_list_request");

}


static void test_cmdc_region_information_request(void)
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
    uint8_t                                  test_url[] = "/cmdc/region/123?version=2.4";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 related_service_count = 0;
    CMDC_API_Object_Handle                   related_service_handles[10];
    uint32_t                                 related_service_indx;

    uint32_t                                 region_object_count = 0;
    CMDC_API_Object_Handle                   region_object_handles[10];
    uint32_t                                 region_object_indx;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_region_information_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 4;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID;
    prop_ids[1] = CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY;
    prop_ids[2] = CMDC_API_PROPERTY_RELATED_SERVICE_S_PAYLOAD;

    prop_ids[3] = CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"123", sizeof("123"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_VERSION;
    filterInfo[1].num_of_values = 1U;
    filterInfo[1].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"2.4", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[1].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_REGION_INFORMATION;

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

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_related_service.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_REGION_LIST,
                                            CMDC_API_PROPERTY_REGION_OBJECT,
                                            0,
                                            &region_object_count,
                                            &region_object_handles[0]);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(region_object_indx = 0; region_object_indx < region_object_count; region_object_indx++)
            {
                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        region_object_handles[region_object_indx],
                                                        CMDC_API_PROPERTY_REGION_OBJECT,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        region_object_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    region_object_handles[region_object_indx],
                                                    CMDC_API_PROPERTY_REGION_OBJECT,
                                                    CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT,
                                                    0,
                                                    &related_service_count,
                                                    &related_service_handles[0]);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                if(status != TEST_CMDC_STATUS_FAILED)
                {
                    for(related_service_indx = 0; related_service_indx < related_service_count; related_service_indx++)
                    {
                        status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                related_service_handles[related_service_indx],
                                                                CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT,
                                                                num_prop_ids,
                                                                prop_ids,
                                                                related_service_indx);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    }
                }
            }
        }
    }

    status = SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    status = SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.str_handle);

    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit : test_cmdc_region_information_request");

}
static void test_cmdc_service_list_request_with_syslng_properties(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Sort_Info_t                     *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 services_count = 0;
    CMDC_API_Object_Handle                   services_handles[10];

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services?region=ind&filter=genre~F~2&sort=%2bservice&sort=%2bname&sort=%2btype&sort=%2blogicalChannelNumber";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_service_list_request_with_syslng_properties"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 33;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SERVICE_S_ID;
    prop_ids[1] = CMDC_API_PROPERTY_SERVICE_S_NAME;
    prop_ids[2] = CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION;
    prop_ids[3] = CMDC_API_PROPERTY_SERVICE_S_PROVIDER;
    prop_ids[4] = CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM;
    prop_ids[5] = CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL;
    prop_ids[6] = CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS;
    prop_ids[7] = CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED;
    prop_ids[8] = CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE;
    prop_ids[9] = CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE;
    prop_ids[10] = CMDC_API_PROPERTY_SERVICE_B_HIDDEN;
    prop_ids[11] = CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL;
    prop_ids[12] = CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL;
    prop_ids[13] = CMDC_API_PROPERTY_SERVICE_S_TYPE;

    prop_ids[14] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[15] = CMDC_API_PROPERTY_SERVICE_GENRE_I_ID;
    prop_ids[16] = CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE;

    prop_ids[17] = CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI;
    prop_ids[18] = CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE;
    prop_ids[19] = CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_WINDOW;

    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;

    prop_ids[23] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[24] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[25] = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[28] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[29] = CMDC_API_PROPERTY_CONTENT_S_GENRE;

    prop_ids[30] = CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN;

    prop_ids[31] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE;
    prop_ids[32] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));


    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"ind", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_SERVICE_GENRE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"F~2", sizeof("F~2"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    sortInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_ORDER;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_NAME;
    sortInfo[1].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[1].num_of_values = 0U;

    sortInfo[2].sort_criteria = CMDC_API_PB_SORT_TYPE_SERVICE_TYPE;
    sortInfo[2].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[2].num_of_values = 0U;

    sortInfo[3].sort_criteria = CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER;
    sortInfo[3].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[3].num_of_values = 0U;

    status = CMDC_API_Set_SortParams(request_handle, 4, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_service_list.cfg",&result_handle);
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
                                                TEST_CMDC_OBJECT_TYPE_SERVICE_LIST,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                0,
                                                &services_count,
                                                &services_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            /*Close test results*/

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        }
    }

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static const char *gTestCaseNames[] =
{
    "SERVICE LIST TESTS",
    "SERVICE OFFER LIST API",
    "REGION INFORMATION API",
    "SERVICE LIST TESTS WITH SYSTEMLANG PROPERTIES"
};

static const CU_TestFunc gTestsArr[] =
{
    test_cmdc_service_list_request,
    test_cmdc_service_offer_list_request,
    test_cmdc_region_information_request,
    test_cmdc_service_list_request_with_syslng_properties
};

CU_ErrorCode test_v2_cmdc_add_test_suite_service_list_api(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_service_list_api"));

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


