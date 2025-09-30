#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

static void test_offer_detail_request(void);
static void verify_Offer_priority(void);

extern CMDC_API_Object_Handle         g_response_handle;

static void test_offer_detail_request(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/programid%3A%21%212F%21%212F33010~programid%3A%21%212F%21%212F33010/offer/1?caSystemId=2476";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_offer_detail_request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    /*Generation of testURL*/
    urlgenerate(url_str,test_url);

    /*creating request handle*/
    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    filterInfo = CMDC_MALLOC(4 * sizeof(CMDC_API_Filter_Info_t));

    (filterInfo[0].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[0].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[0].num_of_values = 1U;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[0].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[0].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_CONTENT_ID, 33010) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    (filterInfo[1].value.sysloc_handle) = malloc(sizeof(SYSTEMLOCATOR_Handle));
    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
    filterInfo[1].num_of_values = 1U;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[1].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(filterInfo[1].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, 33010) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterInfo[2].filter_param_id     = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[2].num_of_values       = 1U;
    filterInfo[2].value.int_value  = malloc(sizeof(uint32_t));

   *(filterInfo[2].value.int_value)  = 1;

    filterInfo[3].filter_param_id     = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[3].num_of_values       = 1U;
    filterInfo[3].value.int_value  = malloc(sizeof(uint32_t));

   *(filterInfo[3].value.int_value)  = 2476;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);

    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Genterate RequestURL for testing purpose*/
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));
    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    else
        CMDC_TEST_ERROR(("URL Validation : Failed"));

    /*Free Request Url*/
    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


    /*Perform request*/
    status=CMDC_API_Perform_Request(request_handle);

    /*(A) DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    /*Wait for response*/
    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    /*Open test result file and obtain handle*/
    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        verify_Offer_priority();
    }

    status = SYSTEMLOCATOR_Delete((SYSTEMLOCATOR_Handle)(*(filterInfo[0].value.sysloc_handle)));
    CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);
    status = SYSTEMLOCATOR_Delete((SYSTEMLOCATOR_Handle)(*(filterInfo[1].value.sysloc_handle)));
    CU_ASSERT_EQUAL(SYSTEMLOCATOR_STATUS_OK, status);
    free(filterInfo[2].value.int_value);
    free(filterInfo[3].value.int_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("test_offer_detail_request");

}


static void verify_Offer_priority(void)
{

    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_FAILED;
    uint32_t                              num_act_objs   = 0U, num_elmts =1, i =0U;
    CMDC_API_Object_Handle                offer_handle   = 0U;
    CMDC_API_Object_Handle                drm_handles[4] = {0U};
    xuint64_t                             act_prop_value = 0, exp_prop_value = 234567;
    xuint64_t                             arrInt64[2] = {0}, verifyInt64[2] = {45678, 12345};

    CMDC_TEST_DECLARE_FUNC(("verify_Offer_priority"));

    do
    {

        lStatus = CMDC_API_Get_PropertyCount(g_response_handle,
                                            (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT,
                                            &num_act_objs);
        CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyCount Failed"));
            break;
        }
        CU_ASSERT_EQUAL(num_act_objs, 1);

        if(1 != num_act_objs)
        {
            CMDC_TEST_ERROR(("Expected Num Of Objs and Actual Num Of Objs are not equal"));
            break;
        }

        /*Get the object handles*/
        if((lStatus = CMDC_API_Get_PropertyObject(g_response_handle,
                                                  (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT,
                                                  0,
                                                  &num_act_objs,
                                                  &offer_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));
            break;
        }

        lStatus = CMDC_API_Get_PropertyCount(offer_handle,
                                            (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES,
                                            &num_act_objs);
        CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyCount Failed"));
            break;
        }
        CU_ASSERT_EQUAL(num_act_objs, 4);

        if(4 != num_act_objs)
        {
            CMDC_TEST_ERROR(("Expected Num Of Objs and Actual Num Of Objs are not equal"));
            break;
        }

        /*Get the object handles*/
        if((lStatus = CMDC_API_Get_PropertyObject(offer_handle,
                                                  (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES,
                                                  0,
                                                  &num_act_objs,
                                                  drm_handles)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));
            break;
        }

        lStatus = CMDC_API_Get_PropertyInt64(drm_handles[0],
                                            CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
                                            0,
                                            &num_elmts,
                                            &act_prop_value);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyInt Failed"));
        }
        CU_ASSERT_EQUAL(act_prop_value, exp_prop_value);

        num_elmts = 2U;

        lStatus = CMDC_API_Get_PropertyInt64(drm_handles[1],
                                            CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
                                            0,
                                            &num_elmts,
                                            arrInt64);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyInt Failed"));
        }
        CU_ASSERT_EQUAL(num_elmts, 2);
        CU_ASSERT_EQUAL(arrInt64[0], verifyInt64[0]);
        CU_ASSERT_EQUAL(arrInt64[1], verifyInt64[1]);

        /* i = 2, price property is string, which is not as per shema, hence will fail*/
        /* i = 3, price property is array of string which is not as per schema, hence will fail*/

        for(i = 2; i < 4; i++)
        {
            num_elmts = 1U;
            lStatus = CMDC_API_Get_PropertyInt64(drm_handles[i],
                                                CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE,
                                                0,
                                                &num_elmts,
                                                &act_prop_value);
            CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
        }
    }while(0);

        CMDC_TEST_FUNC_EXIT("verify_Offer_priority");

}

static const char *gTestCaseNames[] =
{
    "OFFER DETAIL REQUEST"
};

static const CU_TestFunc gTestsArr[] =
{
    test_offer_detail_request
};

CU_ErrorCode test_v2_cmdc_add_test_suite_OfferDetail(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_OfferDetail"));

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

