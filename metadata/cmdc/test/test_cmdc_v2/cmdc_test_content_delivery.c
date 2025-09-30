#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

void Test_Content_Delivery_Request_With_TVA(void);
void Test_Content_Delivery_Request_With_HEADEND_SPECIFIC(void);
static void Test_Content_Delivery_response_deliveryType_udpspts_rtpspts(void);


void Test_Content_Delivery_Request_With_TVA()
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    uint32_t                              num_filter_params;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_delivery_count = 0;
    CMDC_API_Object_Handle                content_delivery_handles[10];
    uint32_t                              content_delivery_indx;


    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/3222~56/10/uri?caSystemId=12345&catalogueId=CATAlOUGE&clientId=CLIENTS&isPlayable&isPurchasable";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";


    CMDC_TEST_DECLARE_FUNC(("Test_Content_Delivery_Request_With_TVA"));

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

    num_prop_ids = 8;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));
#if 0
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID;
#endif
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE;
    prop_ids[7] = CMDC_API_PROPERTY_OFFER_I_ID;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    /*Initialize filter parameters*/

    num_filter_params = 8U;

    filterInfo = malloc(num_filter_params * sizeof(CMDC_API_Filter_Info_t));

    (filterInfo[0].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3222") != SYSTEMLOCATOR_STATUS_OK)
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
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, (uint8_t *)"56") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[2].num_of_values = 1U;
    filterInfo[2].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 10U;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[3].num_of_values = 1U;
    filterInfo[3].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 12345U;

    filterInfo[4].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_Create((uint8_t *)"CATAlOUGE", 9U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[4].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_Create((uint8_t *)"CLIENTS", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[5].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create  failed"));
    }

    filterInfo[6].filter_param_id = CMDC_API_FILTER_B_IS_PLAYABLE;
    filterInfo[6].num_of_values = 1;
    filterInfo[6].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[6].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[7].value.bool_value) = CMDC_API_BOOLEAN_TRUE;


    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, num_filter_params, filterInfo);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));


    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = (CMDC_API_UserTag)100;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;

    /*Configure request*/

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    /*Perform request*/

    status = CMDC_API_Perform_Request(request_handle);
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

    /*Open test result file and obtain handle*/
    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        status = TEST_CMDC_OpenTestResults((uint8_t *)"cmdc_test_content_delivery.cfg", &result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {

            /*Obtain content handle and count*/

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST,
                                                CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                0,
                                                &content_delivery_count,
                                                &content_delivery_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_delivery_indx = 0; content_delivery_indx < content_delivery_count; content_delivery_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_delivery_handles[content_delivery_indx],
                                                            CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_delivery_indx);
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
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 8U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    (void)cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

    return;
}

void Test_Content_Delivery_Request_With_HEADEND_SPECIFIC()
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
    uint32_t                              num_filter_params;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_delivery_count = 0;
    CMDC_API_Object_Handle                content_delivery_handles[10];
    uint32_t                              content_delivery_indx;


    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/programid%3A%21%212F%21%212F3222~programid%3A%21%212F%21%212F56/12345/uri?caSystemId=12345&catalogueId=CATAlOUGE&clientId=CLIENTS&isPlayable&isPurchasable";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";


    CMDC_TEST_DECLARE_FUNC(("Test_Content_Delivery_Request_With_HEADEND_SPECIFIC"));


    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    g_response_handle = CMDC_API_INVALID_HANDLE;
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 8;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));
#if 0/*Commented as implementation is not complete for instance id */
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID;
#endif
    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE;
    prop_ids[2] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID;
    prop_ids[3] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL;
    prop_ids[4] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE;
    prop_ids[5] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN;
    prop_ids[6] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE ;
    prop_ids[7] = CMDC_API_PROPERTY_OFFER_I_ID;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    /*Initialize filter parameters*/

    num_filter_params = 8U;

    filterInfo = malloc(num_filter_params * sizeof(CMDC_API_Filter_Info_t));

    (filterInfo[0].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_CONTENT_ID, 3222) != SYSTEMLOCATOR_STATUS_OK)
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
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, 56) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[2].num_of_values = 1U;
    filterInfo[2].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 12345U;

    filterInfo[3].filter_param_id = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[3].num_of_values = 1U;
    filterInfo[3].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = 12345U;

    filterInfo[4].filter_param_id  = CMDC_API_FILTER_S_CATALOGUE_ID;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_Create((uint8_t *)"CATAlOUGE", 9U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[4].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }

    filterInfo[5].filter_param_id  = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[5].num_of_values    = 1U;
    filterInfo[5].value.str_handle= malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_Create((uint8_t *)"CLIENTS", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, (SYSTEMSTRING_Handle *)&(filterInfo[5].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create  failed"));
    }

    filterInfo[6].filter_param_id = CMDC_API_FILTER_B_IS_PLAYABLE;
    filterInfo[6].num_of_values = 1;
    filterInfo[6].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[6].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[7].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[7].value.bool_value) = CMDC_API_BOOLEAN_TRUE;


    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, num_filter_params, filterInfo);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));


    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = (CMDC_API_UserTag)100;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;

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

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"cmdc_test_content_delivery.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Success"));


        if(status == TEST_CMDC_STATUS_OK)
        {

            /*Obtain content handle and count*/

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST,
                                                CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                0,
                                                &content_delivery_count,
                                                &content_delivery_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_delivery_indx = 0; content_delivery_indx < content_delivery_count; content_delivery_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_delivery_handles[content_delivery_indx],
                                                            CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_delivery_indx);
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
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[5].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 8U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    (void)cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

    return;
}

static void Test_Content_Delivery_response_deliveryType_udpspts_rtpspts(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids = NULL;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    uint32_t                              num_filter_params;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              content_delivery_count = 0;
    CMDC_API_Object_Handle                content_delivery_handles[10];
    uint32_t                              content_delivery_indx;


    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/eventid~programid%3A%21%212F%21%212F56/12345/uri?";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";


    CMDC_TEST_DECLARE_FUNC(("Test_Content_Delivery_response_deliveryType_udpspts_rtpspts"));


    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");
    g_response_handle = CMDC_API_INVALID_HANDLE;
    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create property for which there is no ID in cmdc_property.h*/

    /*Create collection of property*/

    num_prop_ids = 2;

    prop_ids = malloc(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE;
    prop_ids[1] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    num_filter_params = 3U;

    filterInfo = malloc(num_filter_params * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;
    filterInfo[0].value.sysloc_handle = malloc(sizeof(SYSTEMLOCATOR_Handle));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed\n"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventid") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed\n"));
    }

    (filterInfo[1].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
    filterInfo[1].num_of_values = 1U;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, 56) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterInfo[2].filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[2].num_of_values = 1U;
    filterInfo[2].value.int_value = malloc(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 12345U;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, num_filter_params, filterInfo);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));


    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = (CMDC_API_UserTag)100;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;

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

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_content_instance_delivery_type.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Success"));


        if(status == TEST_CMDC_STATUS_OK)
        {

            /*Obtain content handle and count*/

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_CONTENT_INSTANCE_DELIVERY_LIST,
                                                CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                0,
                                                &content_delivery_count,
                                                &content_delivery_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


            if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(content_delivery_indx = 0; content_delivery_indx < content_delivery_count; content_delivery_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            content_delivery_handles[content_delivery_indx],
                                                            CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            content_delivery_indx);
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
    SYSTEMLOCATOR_Delete(filterInfo[0].value.sysloc_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[1].value.sysloc_handle[0]);
    free(filterInfo[2].value.int_value);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);

    (void)cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

    return;
}


static const char *gTestCaseNames[] =
{
    "Content Delivery Request using TVA Protocol",
    "Content Delivery Request using Headend Specific Protocol",
    "Content Delivery Request Using DELIVERY TYPE"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_Content_Delivery_Request_With_TVA,
    Test_Content_Delivery_Request_With_HEADEND_SPECIFIC,
    Test_Content_Delivery_response_deliveryType_udpspts_rtpspts
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ContentDelivery(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ContentDelivery"));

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

