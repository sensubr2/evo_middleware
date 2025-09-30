#include "test_cmdc_v2.h"
#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"


extern CMDC_API_Object_Handle         g_response_handle;

void test_labeled_suggestion_requests_response(void);
void test_labeled_suggestion_response(void);

void test_labeled_suggestion_requests_response()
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
    uint8_t                               test_url[] = "/cmdc/suggest/ASS/labelledSuggestion?labelCount=10&searchField=title,cast,keyword&region=24580&catalogueId=2";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    CMDC_API_PB_Localization_Info_t       localizationInfo;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_labeled_suggestion_requests_response"));

    /*Intialization of test as to get client handle*/
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    localizationInfo.catalogue_id = (uint32_t)2;
    localizationInfo.regionID = malloc(strlen("24580"));
    strcpy((char *)localizationInfo.regionID, "24580");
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
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    }

    num_prop_ids    = 3;
    prop_ids        = (uint32_t *) malloc(sizeof(uint32_t) * num_prop_ids);
    prop_ids[0]     = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE;
    prop_ids[1]     = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST;
    prop_ids[2]     = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_KEYWORD;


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


    filterInfo = malloc(4 * sizeof(CMDC_API_Filter_Info_t));

    /*Setting the filterInfo*/
    filterInfo[0].filter_param_id   = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[0].num_of_values     = 1U;
    filterInfo[0].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"ASS", 8U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id    = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
    filterInfo[1].num_of_values      = 1;
    filterInfo[1].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD;


    filterInfo[2].filter_param_id    = CMDC_API_FILTER_I_LABEL_COUNT;
    filterInfo[2].num_of_values      = 1;
    filterInfo[2].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[2].value.int_value) = 10;

    filterInfo[3].filter_param_id    = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[3].num_of_values      = 1U;
    filterInfo[3].value.int_value    = malloc(sizeof(uint32_t));
    *(filterInfo[3].value.int_value) = (CMDC_API_PB_CONTENT_SEARCH_TITLE | CMDC_API_PB_CONTENT_SEARCH_CAST | CMDC_API_PB_CONTENT_SEARCH_KEYWORD);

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
    config_params.reqId                  = CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION;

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
    test_labeled_suggestion_response();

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


void test_labeled_suggestion_response()
{
    SYSTEM_STATUS                         status;
    SYSTEMSTRING_Handle                   suggested_title_string[5];
    SYSTEMSTRING_Handle                   suggested_cast_string[5];
    uint32_t                              no_result_elems = 0,suggestion_count = 5;
    uint8_t                               *lTitleTempStr;
    uint8_t                               *lCastTempStr;
    uint32_t                              strCmpRes;
    uint32_t                              property_element_index = 0U;
    uint32_t                              prop_index = 0U;
    uint32_t                              idx = 0U;
    CMDC_API_Object_Handle                labelled_obj_handle;
    char *lExpectedTitleStr[]={
                                 "Asset_05019_Stream_Dwld168hrs 01-12-2013",
                                 "ASSET13_IPPV",
                                 "Asset_5009_oecm_test 11-07-2014",
                                 "Asset_05014_Stream_Dwld24hrs 01-12-2013",
                                 "Asset_05013_Stream_noDwld 01-12-2013"
                              };
    char *lExpectedCastStr[]={
                                 "ASSET_Name1",
                                 "ASSET_Name2",
                                 "ASSET_Name3",
                                 "ASSET_Name4",
                                 "ASSET_Name5"
                             };

    CMDC_TEST_DECLARE_FUNC(("test_labeled_suggestion_response"));

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {

        no_result_elems = 1;

        if (CMDC_API_STATUS_OK == (status = CMDC_API_Get_PropertyObject(
                                                    g_response_handle,
                                                    CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_OBJECT,
                                                    0U,
                                                    &no_result_elems,
                                                    &labelled_obj_handle)))
        {

            for (property_element_index = 0U; property_element_index < no_result_elems; property_element_index++)
            {
                status = CMDC_API_Create_PropertyString(labelled_obj_handle,
                                                        CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE,
                                                        0U,
                                                        &suggestion_count,
                                                        &(suggested_title_string[0]));

                status |= CMDC_API_Create_PropertyString(labelled_obj_handle,
                                                        CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST,
                                                        0U,
                                                        &suggestion_count,
                                                        &(suggested_cast_string[0]));

                if (CMDC_API_STATUS_OK == status)
                {
                    for (idx = 0; idx < suggestion_count; idx++)
                    {
                        status = test_cmdc_GetStringFromHandle(suggested_title_string[idx], &lTitleTempStr);
                        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

                        status = test_cmdc_GetStringFromHandle(suggested_cast_string[idx], &lCastTempStr);
                        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

                        if(status != CMDC_API_STATUS_OK)
                        {
                            CMDC_TEST_ERROR(("Cmdc_GetStringFromHandle failed"));
                        }

                        strCmpRes = strcmp((char *)lExpectedTitleStr[idx], (char *)lTitleTempStr);
                        CMDC_TEST_DEBUG(("Expected_suggested_title_string:->%s\t response_suggested_title_string:-->%s", 
                            lExpectedTitleStr[idx], lTitleTempStr));
                        strCmpRes = strcmp((char *)lExpectedCastStr[idx], (char *)lCastTempStr);
                        CMDC_TEST_DEBUG(("Expected_suggested_cast_string:->%s\t response_suggested_cast_string:-->%s", 
                            lExpectedCastStr[idx], lCastTempStr));

                        if(0U != strCmpRes)
                        {
                            CMDC_TEST_DEBUG(("***********************************************"));
                            CMDC_TEST_DEBUG(("*Response Title str:-->%s                   *", lTitleTempStr));
                            CMDC_TEST_DEBUG(("*Actual Title str  :-->%s                   *", lExpectedTitleStr[idx]));
                            CMDC_TEST_DEBUG(("*Response Cast str:-->%s                   *", lCastTempStr));
                            CMDC_TEST_DEBUG(("*Actual Cast str  :-->%s                   *", lExpectedCastStr[idx]));
                            CMDC_TEST_DEBUG(("***********************************************"));
                            status = CMDC_API_STATUS_OK;
                        }
                        CU_ASSERT_EQUAL(0, strCmpRes);
                        SYSTEMSTRING_Destroy(suggested_title_string[idx]);
                        SYSTEMSTRING_Destroy(suggested_cast_string[idx]);

                        
                    }
                }
            }
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyCount failed"));
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        }
    }
    CMDC_TEST_FUNC_EXIT(0);
}


static const char *gTestCaseNames[] =
{
    "LABELED SUGGESTION REQUEST RESPONSE"
};

static const CU_TestFunc gTestsArr[] =
{
    test_labeled_suggestion_requests_response
};

CU_ErrorCode test_v2_cmdc_add_test_suite_LabeledSuggestion(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_LabeledSuggestion"));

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


