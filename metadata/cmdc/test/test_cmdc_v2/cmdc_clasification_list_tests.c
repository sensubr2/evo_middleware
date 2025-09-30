#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void Test_classification_request_1(void);
static void Test_classification_request_Using_Headend_Specific_Protocol(void);
static void Test_classification_clone_destroy_object(void);
static void Test_classification_detail_request(void);
static void Test_classification_search_request(void);
static void Test_classification_help_video_material_classification(void);
static void Test_classification_expanded_classification(void);
static void test_classification_objects(uint32_t class_count, TEST_CMDC_RESULT_HANDLE result_handle,
                                        CMDC_API_Object_Handle *class_handles, uint32_t num_props,
                                        uint32_t *prop_ids, uint32_t expIndx);


static void Test_classification_request_1(void)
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
    uint32_t                              media_indx = 0;
    uint32_t                              classification_indx, i;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint32_t                              material_count = 0, material_index;
    CMDC_API_Object_Handle                material_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_request_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);
    (void)CMDC_Update_SystemLocator(1);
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
    num_prop_ids = 22;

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
    prop_ids[21] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;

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
                for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            classification_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    /*testing sortDirection*/

                    {
                        uint32_t numElmts = 1, values;

                        status = CMDC_API_Get_PropertyInt(classification_handles[classification_indx],
                                                          CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION,
                                                          0U, &numElmts, &values);

                        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

                        if(classification_indx == 0)
                        {
                            CU_ASSERT_EQUAL(values, CMDC_API_PB_DIRECTION_FORWARD);
                        }
                        else if(classification_indx == 1)
                        {
                            CU_ASSERT_EQUAL(values, CMDC_API_PB_DIRECTION_BACKWARD);
                        }
                    }

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify media object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                            classification_indx,
                                                            &media_count,
                                                            &media_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < media_count; i++)
                            {
                                 media_indx = (classification_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CLASSIFICATION) + i;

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

                        /*Verify material object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            classification_indx,
                                                            &material_count,
                                                            &material_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                        {
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                        }
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < material_count; i++)
                            {
                                material_index = classification_indx*2 + i;
                                /*Verify response of material object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        material_handles[i],
                                                                        CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                        num_prop_ids,
                                                                        prop_ids,
                                                                        material_index);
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
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_classification_clone_destroy_object(void)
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

   TEST_CMDC_RESULT_HANDLE                result_handle;
    uint32_t                              classification_count = 0;
    CMDC_API_Object_Handle                classification_handles[10];
    uint32_t                              classification_indx;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";
    CMDC_API_Object_Handle                classification_clone_handles[10];

    CMDC_TEST_DECLARE_FUNC(("Test_classification_clone_destroy_object"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    (void)CMDC_Update_SystemLocator(2);
    urlgenerate(url_str,test_url);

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
    num_prop_ids = 15;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;

    prop_ids[10] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[12] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;
    prop_ids[13] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID;
    prop_ids[14] = CMDC_API_PROPERTY_CLASSIFICATION_B_HAS_CONTENT;

/*classification -> sort is not retrieved properly, disabling now till actual schema is known*/
#if 0
    prop_ids[14] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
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

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Test_classification_clone : SYSTEMLANG_MapIso639 failed"));
    }

    /*CMDC_API_FILTER_S_CATALOGUE_ID*/

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Test_classification_clone : CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("Test_classification_clone : CMDC_API_SetFilterParams : Success"));
    }
    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Test_classification_clone : CMDC_API_Set_SortParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("Test_classification_clone : CMDC_API_Set_SortParams : Success"));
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
        CMDC_TEST_ERROR(("Test_classification_clone : CMDC_API_Request_Configure : Filed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("Test_classification_clone : CMDC_API_Set_SortParams : Success"));
    }

    /*Perform request*/

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Test_classification_clone : CMDC_API_Request_Perform : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("Test_classification_clone : CMDC_API_Set_SortParams : Success"));
    }
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("Test_classification_clone : URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("Test_classification_clone : URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    /*Open test result file and obtain handle*/
    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_classification_1.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
        {
            CMDC_TEST_ERROR(("Test_classification_clone : TEST_CMDC_OpenTestResults : Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("Test_classification_clone : TEST_CMDC_OpenTestResults : Success"));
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
                CMDC_TEST_ERROR(("Test_classification_clone : TEST_CMDC_VerifyNumObjects : Failed"));
            }
            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
                {

                    status = CMDC_API_Clone_Object(classification_handles[classification_indx],
                                                   &classification_clone_handles[classification_indx]);
                    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            classification_clone_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            classification_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                }
            }

            /*Close test results*/

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            if(TEST_CMDC_STATUS_OK != status)
            {
                CMDC_TEST_ERROR(("Test_classification_clone : TEST_CMDC_CloseTestResults : Failed"));
            }
            else
            {
                CMDC_TEST_DEBUG(("Test_classification_clone : TEST_CMDC_CloseTestResults : Success"));
            }
        }
    }

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
    {
        status = CMDC_API_Destroy_Object(client_handle,classification_clone_handles[classification_indx]);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_classification_clone : Exit");

}

static void Test_classification_request_Using_Headend_Specific_Protocol(void)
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
    uint32_t                              media_indx = 0;
    uint32_t                              classification_indx, i;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification/1/classification?lang=eng&catalogueId=12345";
    uint32_t                              dif, uiIndex;
    uint32_t                              num_filters;
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_request_Using_Headend_Specific_Protocol"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");


    urlgenerate(url_str,test_url);
    (void)CMDC_Update_SystemLocator(2);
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
    num_prop_ids = 12;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;

    prop_ids[10] = CMDC_API_PROPERTY_MEDIA_S_URI;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

/*classification -> sort is not retrieved properly, disabling now till actual schema is known*/
#if 0
    prop_ids[12] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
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

    num_filters = 3U;
    filterInfo = malloc(num_filters * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if(SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID, 1U) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else
    {
        /*MISRA*/
    }
    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"12345", 5U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, num_filters, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_classification_2.cfg",&result_handle);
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
                for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            classification_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify media object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                            classification_indx,
                                                            &media_count,
                                                            &media_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < media_count; i++)
                            {
                                 media_indx = (classification_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CLASSIFICATION) + i;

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
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 3; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void Test_classification_detail_request(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Client_Handle                client_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification/claskey,classkey1?lang=eng";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_detail_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = malloc(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_CLASSIFICATION_KEY;
    filterInfo[1].num_of_values    = 2U;
    filterInfo[1].value.str_handle    = CMDC_MALLOC(2 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"claskey", sizeof("claskey"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = SYSTEMSTRING_CreateLong((uint8_t *)"classkey1", sizeof("classkey1"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[1]));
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

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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

    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[1]);

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo[1].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_classification_detail_request");

}

static void Test_classification_search_request(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification/search/channel~dvb%3A%21%212F%21%212F000a.0014.001e?lang=eng&region=123&catalogueId=catalogId1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_search_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = malloc(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLOC_CHANNEL;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));
    Get_systemLocator_Channels(&(filterInfo[0].value.sysloc_handle[0]), 10, 20, 30);

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    status = SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[1].value.syslang_handle);
    CU_ASSERT_EQUAL(SYSTEMLANG_STATUS_OK, status);

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"123", sizeof("123"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[3].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"catalogId1", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[3].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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

    free(prop_ids);

    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo[1].value.syslang_handle);

    status = SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);

    status = SYSTEMSTRING_Destroy(filterInfo[3].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);


    free(filterInfo[2].value.str_handle);
    free(filterInfo[3].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_classification_search_request");

}

static void Test_classification_help_video_material_classification(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

   TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              classification_count = 0;
    CMDC_API_Object_Handle                classification_handles[10];
    uint32_t                              classification_indx, i;

    uint32_t                              material_count = 0, material_index;
    CMDC_API_Object_Handle                material_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?lang=eng";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_request_1"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create collection of property*/
    num_prop_ids = 4;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[1] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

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
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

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
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));


    /*Perform request*/

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_clasificationn_help_video.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {


            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                0,
                                                &classification_count,
                                                &classification_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(classification_indx = 0; classification_indx < classification_count; classification_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            classification_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify material object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            classification_handles[classification_indx],
                                                            CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                            CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                            classification_indx,
                                                            &material_count,
                                                            &material_handles[0]);

                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                        if(status != TEST_CMDC_STATUS_OK)
                            CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));
                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < material_count; i++)
                            {
                                material_index = classification_indx*2 + i;
                                /*Verify response of material object*/
                                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                        material_handles[i],
                                                                        CMDC_API_PROPERTY_MATERIAL_OBJECT,
                                                                        num_prop_ids,
                                                                        prop_ids,
                                                                        material_index);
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

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

static void test_classification_objects(uint32_t class_count, TEST_CMDC_RESULT_HANDLE result_handle,
                                        CMDC_API_Object_Handle *class_handles, uint32_t num_props,
                                        uint32_t *prop_ids, uint32_t expIndx)
{
    uint32_t                              class_indx = 0, i = 0, media_indx = 0;
    SYSTEM_STATUS                         status;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handles[10];

    for(class_indx = 0; class_indx < class_count; class_indx++)
    {

        status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                class_handles[class_indx],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                num_props,
                                                prop_ids,
                                                (expIndx + class_indx));
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_FAILED)
        {
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                class_handles[class_indx],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                (expIndx + class_indx),
                                                &media_count,
                                                &media_handles[0]);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(i = 0; i < media_count; i++)
                {
                     media_indx = (class_indx * TEST_MAX_NUM_MEDIA_OBJECTS_PER_CLASSIFICATION) + i + expIndx;

                     status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                             media_handles[i],
                                                             CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                             num_props,
                                                             prop_ids,
                                                             media_indx);
                     CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }
        }
    }
}

static void Test_classification_expanded_classification(void)
{
    /*Test request*/
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              class_count_1 = 0, class_count_2 = 0, class_count_3 = 0, class_count_4 = 0, class_count_5 = 0;
    CMDC_API_Object_Handle                class_handles_1[10], class_handles_2[10], class_handles_3[10], class_handles_4[10], class_handles_5[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?expanded=4&region=5555";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_expanded_classification"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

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
    num_prop_ids = 4;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;

    prop_ids[3] = CMDC_API_PROPERTY_MEDIA_S_URI;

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

    filterInfo = malloc(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_I_EXPANDED;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[0].value.int_value) = 4U;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"5555", sizeof("5555"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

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

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 5;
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

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_expanded_classification.cfg",&result_handle);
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
            /*1st level of class*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CLASSIFICATION_LIST,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                0,
                                                &class_count_1,
                                                &class_handles_1[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status == TEST_CMDC_STATUS_OK)
            {
                test_classification_objects(class_count_1, result_handle, class_handles_1, num_prop_ids, prop_ids, 0);
            }


            /*2nd level of class*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                class_handles_1[2],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                2,
                                                &class_count_2,
                                                &class_handles_2[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status == TEST_CMDC_STATUS_OK)
            {
                test_classification_objects(class_count_2, result_handle, class_handles_2, num_prop_ids, prop_ids, 10);
            }

            /*3rd level of class*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                class_handles_2[1],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                11,
                                                &class_count_3,
                                                &class_handles_3[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status == TEST_CMDC_STATUS_OK)
            {
                test_classification_objects(class_count_3, result_handle, class_handles_3, num_prop_ids, prop_ids, 20);
            }

            /*4th level of class*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                class_handles_3[0],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                20,
                                                &class_count_4,
                                                &class_handles_4[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status == TEST_CMDC_STATUS_OK)
            {
                test_classification_objects(class_count_4, result_handle, class_handles_4, num_prop_ids, prop_ids, 30);
            }

            /*5th level of class*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                class_handles_4[1],
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT,
                                                31,
                                                &class_count_5,
                                                &class_handles_5[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status == TEST_CMDC_STATUS_OK)
            {
                test_classification_objects(class_count_5, result_handle, class_handles_5, num_prop_ids, prop_ids, 40);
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
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    free(filterInfo[1].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("Exit");

}
static void Test_classification_search_request_with_serviceId(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification/search/serviceId~101?lang=eng&region=123&catalogueId=catalogId1";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_classification_search_request_with_serviceId"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    num_prop_ids = 1;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    filterInfo = malloc(4 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.sysloc_handle    = malloc(sizeof(SYSTEMLOCATOR_Handle));
     if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_NMSI, SYSTEMLOCATOR_TYPE_SERVICE, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_SERVICE_KEY, (uint8_t *)"101") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.syslang_handle = malloc(sizeof(SYSTEMLANG_ISO639));
    status = SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[1].value.syslang_handle);
    CU_ASSERT_EQUAL(SYSTEMLANG_STATUS_OK, status);

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_REGION_ID;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle    = CMDC_MALLOC(1 * sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"123", sizeof("123"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    filterInfo[3].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"catalogId1", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (filterInfo[3].value.str_handle));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));

    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    urlgenerate(url_str,test_url);

    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
        CMDC_TEST_ERROR(("PASS[CMDC_URL] : %s",cmdc_url));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
        CMDC_TEST_ERROR(("FAIL[CMDC_URL]\t:\t%s",cmdc_url));
        CMDC_TEST_ERROR(("FAIL[URL_STR]\t:\t%s",url_str));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    free(prop_ids);
    status = SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);
    free(filterInfo[0].value.sysloc_handle);
    free(filterInfo[1].value.syslang_handle);
    status = SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    status = SYSTEMSTRING_Destroy(filterInfo[3].value.str_handle[0]);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    free(filterInfo[2].value.str_handle);
    free(filterInfo[3].value.str_handle);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_classification_search_request_with_serviceId");

}
static const char *gTestCaseNames[] =
{
    "MAKING CLASSIFICATION REQUEST AND VALIDATING THE RESPONSE",
    "MAKING CLASSIFICATION REQUEST USING HEADEND SPECIFIC PROTOCOL",
    "CLONE,DESTROY CLASSIFICATION OBJECT",
    "CLASSIFICATION DETAIL REQUEST",
    "CLASSIFICATION SEARCH API",
    "CLASSIFICATION HELP VIDEO RELATED MATERIAL",
    "EXPANDED CLASSIFICATION TEST",
    "CLASSIFICATION SEARCH API USING SERVICE ID"
};

static const CU_TestFunc gClassificationTestsArr[] =
{
    Test_classification_request_1,
    Test_classification_request_Using_Headend_Specific_Protocol,
    Test_classification_clone_destroy_object,
    Test_classification_detail_request,
    Test_classification_search_request,
    Test_classification_help_video_material_classification,
    Test_classification_expanded_classification,
    Test_classification_search_request_with_serviceId
};

CU_ErrorCode test_v2_cmdc_add_test_suite_classification_api(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_classification_api"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gClassificationTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

