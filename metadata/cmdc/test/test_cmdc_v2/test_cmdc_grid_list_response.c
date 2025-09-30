#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void test_cmdc_grid_list_request(void);

static SYSTEM_STATUS verify_service_content_response(uint32_t *prop_ids, uint32_t numpropIds, TEST_CMDC_RESULT_HANDLE test_result ,
                                    CMDC_API_Object_Handle  parent_obj_hdl, uint32_t   parent_type);

static SYSTEM_STATUS verify_service_content_response(uint32_t *prop_ids, uint32_t numpropIds, TEST_CMDC_RESULT_HANDLE test_result ,
                                    CMDC_API_Object_Handle  parent_obj_hdl, uint32_t   parent_type)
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
                                        parent_type,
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


static void test_cmdc_grid_list_request(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    uint32_t                                 num_prop_ids;
    uint32_t                                 *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle       prop_coll_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE                  result_handle;
    uint32_t                                 i;

    uint32_t                                 service_count = 0;
    CMDC_API_Object_Handle                   service_handles[10];
    uint32_t                                 service_indx = 0U;

    uint32_t                                 media_count = 0;
    CMDC_API_Object_Handle                   media_handles[10];
    uint32_t                                 media_indx;

    uint32_t                                 genre_count = 0;
    CMDC_API_Object_Handle                   genre_handles[10];
    uint32_t                                 genre_indx;

    uint32_t                                 operator_specific_count = 0;
    CMDC_API_Object_Handle                   operator_specific_handles[10];

    uint32_t                                 drm_count = 0;
    CMDC_API_Object_Handle                   drm_handles[10];

    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/services/schedule/60000000~700000000?&pset=Group1";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_grid_list_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 38;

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


    prop_ids[17] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE;
    prop_ids[18] = CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA;

    prop_ids[19] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU;

    prop_ids[20] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
    prop_ids[21] = CMDC_API_PROPERTY_CONTENT_B_ADULT;
    prop_ids[22] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;

    prop_ids[23] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE;

    prop_ids[24] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
    prop_ids[25] = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    prop_ids[26] = CMDC_API_PROPERTY_CONTENT_S_URI;
    prop_ids[27] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
    prop_ids[28] = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    prop_ids[29] = CMDC_API_PROPERTY_CONTENT_S_GENRE;

    prop_ids[30] = CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN;


    prop_ids[31] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV;
    prop_ids[32] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV;
    prop_ids[33] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
    prop_ids[34] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
    prop_ids[35] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM;
    prop_ids[36] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE;
    prop_ids[37] = CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[0].value.time_value) = 60000U;

    filterInfo[1].filter_param_id   = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.time_value= malloc(sizeof(SYSTEMTIME_TIMEDATE));
    *(filterInfo[1].value.time_value) = 700000U;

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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_GRID_LIST;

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

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cfg_file_grid_list.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {                                                
            /*Verify service object*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_SERVICE_LIST,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                0,
                                                &service_count,
                                                &service_handles[0]);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(i = 0; i < service_count; i++)
                {
                     service_indx = i;

                     /*verify service properties*/
                     status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                             service_handles[i],
                                                             CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                             num_prop_ids,
                                                             prop_ids,
                                                             service_indx);
                     CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            /*Verify service genre object*/

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                service_handles[service_indx],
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



            /*Verify services->contents*/

            status = verify_service_content_response(prop_ids, num_prop_ids, result_handle ,
            service_handles[service_indx], CMDC_API_PROPERTY_SERVICE_OBJECT);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                /*Verify MEDIA object*/

                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    service_handles[service_indx],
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
                         media_indx = i;

                         /*verify service genre properties*/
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

                /*Verify operator specific object*/
                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    service_handles[service_indx],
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
                                                    service_handles[service_indx],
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

    free(filterInfo[0].value.time_value);
    free(filterInfo[1].value.time_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

CU_ErrorCode test_v2_cmdc_add_test_suite_grid_list_api(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_grid_list_api"));

    if (NULL == CU_add_test(pSuite, "GRID LIST TEST", test_cmdc_grid_list_request))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;

}

