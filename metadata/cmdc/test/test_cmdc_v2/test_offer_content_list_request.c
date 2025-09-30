#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

void test_offer_content_list_request(void);

void test_offer_content_list_request(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/offer/20/content?currency=INR&lang=eng&clientId=987";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_offer_content_list_request"));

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

    filterInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Filter_Info_t));
    /*Setting the filterInfo*/
    filterInfo[0].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"INR", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    /*Check*/
    (SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[1].value.syslang_handle)) == CMDC_API_STATUS_OK)?\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 PASSED")):\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 FAILED"));

    filterInfo[2].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"987", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[2].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[3].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[4].filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
    filterInfo[4].num_of_values = 1U;
    filterInfo[4].value.int_value = malloc(sizeof(uint32_t));

    *(filterInfo[4].value.int_value) = 20U;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 5, filterInfo);
    /*DEBUG CHECK*/
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    /*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    SYSTEMSTRING_Destroy(filterInfo[2].value.str_handle[0]);
    free(filterInfo[2].value.str_handle);
    free(filterInfo[1].value.syslang_handle);
    free(filterInfo[3].value.bool_value);
    free(filterInfo[4].value.int_value);

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST;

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

    free(filterInfo);

    CMDC_API_Destroy_Request(request_handle);
    cmdc_pb_test_destroy_all(client_handle);
}

static const char *gTestCaseNames[] =
{
    "OFFER CONTENT LIST REQUEST"
};

static const CU_TestFunc gTestsArr[] =
{
    test_offer_content_list_request
};

CU_ErrorCode test_v2_cmdc_add_test_suite_OfferContentList(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_OfferContentList"));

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

