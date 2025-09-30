#include "test_cmdc_v2.h"
#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"


extern CMDC_API_Object_Handle         g_response_handle;



void test_multiword_suggestion_requests_response(void);
void test_multiword_suggestion_response(void);

void test_multiword_suggestion_requests_response()
{
    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/suggest/IronMan3?offset=10&searchField=title&region=6453~321&catalogueId=12";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    CMDC_API_PB_Localization_Info_t       localizationInfo;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_multiword_suggestion_requests_response"));

    /*Intialization of test as to get client handle*/
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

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

    num_prop_ids    = 1;
    prop_ids        = malloc(sizeof(uint32_t));
    prop_ids[0]     = CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS;


    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    filterInfo = malloc(4 * sizeof(CMDC_API_Filter_Info_t));

    /*Setting the filterInfo*/
    filterInfo[0].filter_param_id   = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"IronMan3", 8U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id    = CMDC_API_FILTER_I_OFFSET;
    filterInfo[1].num_of_values      = 1;
    filterInfo[1].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 10;

    filterInfo[2].filter_param_id    = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[2].num_of_values      = 1U;
    filterInfo[2].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_TITLE;

    filterInfo[3].filter_param_id    = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
    filterInfo[3].num_of_values      = 1;
    filterInfo[3].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD;

    /*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 4, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));

   /*Initialize configuration parameters*/
    config_params.prop_collection_handle = 0U;
    config_params.callback               = cmdc_response_listener_Cb;
    config_params.prop_set_id            = NULL;
    config_params.user_tag               = 20;
    config_params.reqId                  = CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));


    /*Perform request*/
    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Perform_Request\t:\tSuccess"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Perform_Request\t:\tFailed"));

    /*Genterate RequestURL for testing purpose*/
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_URLG_GenerateRequestURL_test : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_URLG_GenerateRequestURL_test : Failed"));


    /*compare test request url and api created request url formation.*/
    dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);
    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL Validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL Validation : Failed"));
        CMDC_TEST_DEBUG(("Fail: TEST_URL: %s", url_str));
        CMDC_TEST_DEBUG(("Fail: CMDC_URL: %s", cmdc_url));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    test_multiword_suggestion_response();

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);

    /*Free allocated memory for filters*/
    free(filterInfo[0].value.str_handle);
    free(filterInfo[1].value.int_value);
    free(filterInfo[2].value.int_value);
    free(filterInfo[3].value.int_value);
    free(filterInfo);
    free(prop_ids);
    free(localizationInfo.regionID);

    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}


void test_multiword_suggestion_response()
{
    SYSTEM_STATUS                         status;
    SYSTEMSTRING_Handle                   suggested_string;
    uint32_t                              suggestion_count = 0,suggestion_count_ = 0;
    uint32_t                              suggestion_index = 0U;
    uint8_t                               *lTempStr;
    uint32_t                              strCmpRes;

   char *lExpectedStr[]={
                             "IronMan Civil War",
                             "IronMan Secret Invasion",
                             "IronMan Dark Reign",
                             "IronMan Siege",
                             "IronMan Heroic Age"
                         };

    CMDC_TEST_DECLARE_FUNC(("test_multiword_suggestion_response"));

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        status = CMDC_API_Get_PropertyCount(g_response_handle,
                                            CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS,
                                            &suggestion_count);
        CMDC_TEST_DEBUG(("suggestion_count -> %d", suggestion_count));

        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_GetPropertyCount for Content suggestion letters count" ));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_GetPropertyCount for failed : Error Code = %x", status));
        }
        /*one by one property strings will be taken, from an array of strings*/
         suggestion_count_ = 1;
        /*property_count1 times loop will run to create property string "CMDC_API_Create_PropertyString"*/
        for(suggestion_index = 0U; suggestion_index < suggestion_count; suggestion_index++)
        {
            status = CMDC_API_Create_PropertyString(g_response_handle,
                                                    CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS,
                                                    suggestion_index,
                                                    &suggestion_count_,
                                                    &suggested_string);
            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

            if(CMDC_API_STATUS_OK == status)
            {
                status = test_cmdc_GetStringFromHandle(suggested_string, &lTempStr);
                CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
                if(status != CMDC_API_STATUS_OK)
                {
                    CMDC_TEST_ERROR(("Cmdc_GetStringFromHandle failed"));
                }

                strCmpRes = strcmp((char *)lExpectedStr[suggestion_index], (char *)lTempStr);
                CMDC_TEST_DEBUG(("Expected_suggested_string:->%s\tresponse_suggested_string:-->%s", lExpectedStr[suggestion_index], lTempStr));

                if(0U != strCmpRes)
                {
                    CMDC_TEST_DEBUG(("*****************************************"));
                    CMDC_TEST_DEBUG(("*Response value:-->%s                   *", lTempStr));
                    CMDC_TEST_DEBUG(("*actual value  :-->%s                   *", lExpectedStr[suggestion_index]));
                    CMDC_TEST_DEBUG(("*****************************************"));
                    status = CMDC_API_STATUS_OK;
                }
                CU_ASSERT_EQUAL(0, strCmpRes);
                SYSTEMSTRING_Destroy(suggested_string);
                suggested_string = 0;
            }

       }
    }
    CMDC_TEST_FUNC_EXIT(0);
}
static const char *gTestCaseNames[] =
{
    "MULTIWORD SUGGESTION REQUEST RESPONSE"
};

static const CU_TestFunc gTestsArr[] =
{
    test_multiword_suggestion_requests_response
};

CU_ErrorCode test_v2_cmdc_add_test_suite_MultiwordSuggestion(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_MultiwordSuggestion"));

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

