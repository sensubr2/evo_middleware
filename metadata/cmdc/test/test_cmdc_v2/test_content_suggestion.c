#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern CMDC_API_Object_Handle         g_response_handle;

extern SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE  hdl, uint8_t **string);

static void Test_Content_suggestion(void);
static void Test_Verify_ContenSuggestion_Response(void);
static void Test_Verify_ContenSuggestion_Response_A(void);

static void Test_Content_suggestion_title_empty_string(void);

static void Test_Content_suggestion(void)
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
    uint32_t                              suggestion_count = 0;
    CMDC_API_Object_Handle                suggestion_handles[10];
    uint32_t                              suggestion_indx, i;

    uint32_t                              keyword_indx = 0;
    uint32_t                              keyword_count = 0;
    CMDC_API_Object_Handle                keyword_handles[10];

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/search/title~a/content/suggest?";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

     uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_suggestion"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create collection of property*/

    num_prop_ids = 3;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS;
    prop_ids[1] = CMDC_API_PROPERTY_KEYWORD_S_KEY;
    prop_ids[2] = CMDC_API_PROPERTY_KEYWORD_I_VALUE;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_TITLE;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"a", 1U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 2,filterInfo);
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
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

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE == g_response_handle)
    {
        CMDC_TEST_ERROR(("Response is not Received"));
    }
    else
    {
    /*Open test result file and obtain handle*/

    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_cmdc_content_suggestions.cfg",&result_handle);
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
                                            TEST_CMDC_OBJECT_TYPE_SUGGESTIONS_LIST,
                                            CMDC_API_PROPERTY_SUGGESTION_OBJECT,
                                            0,
                                            &suggestion_count,
                                            &suggestion_handles[0]);

        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
                CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

        if(status != TEST_CMDC_STATUS_FAILED)
        {
            for(suggestion_indx = 0; suggestion_indx < suggestion_count; suggestion_indx++)
            {

                /*Verify response*/

                status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                        suggestion_handles[suggestion_indx],
                                                        TEST_CMDC_OBJECT_TYPE_SUGGESTIONS,
                                                        num_prop_ids,
                                                        prop_ids,
                                                        suggestion_indx);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                if(status != TEST_CMDC_STATUS_FAILED)
                {

                    /*Verify keywords object*/

                    status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                        suggestion_handles[suggestion_indx],
                                                        TEST_CMDC_OBJECT_TYPE_SUGGESTIONS,
                                                        CMDC_API_PROPERTY_KEYWORD_OBJECT,
                                                        suggestion_indx,
                                                        &keyword_count,
                                                        &keyword_handles[0]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {
                        for(i = 0; i < keyword_count; i++)
                        {
                             keyword_indx = (suggestion_indx * TEST_MAX_NUM_KEYWORD_OBJECTS_PER_SUGGESTIONS) + i;

                             status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                     keyword_handles[i],
                                                                     CMDC_API_PROPERTY_KEYWORD_OBJECT,
                                                                     num_prop_ids,
                                                                     prop_ids,
                                                                     keyword_indx);
                             CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                        }
                    }
                }
            }

        }

        /*Verification for CMDC_API_Create_PropertyString is working for an array of string handles*/
        Test_Verify_ContenSuggestion_Response_A();
        Test_Verify_ContenSuggestion_Response();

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
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    for(i = 0; i < 2; i++)
    {
        free(filterInfo[i].value.int_value);
    }

    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("Test_Content_suggestion : Exit");


}

static void Test_Verify_ContenSuggestion_Response(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_OK;
    SYSTEMSTRING_Handle     *property_value = NULL;
    uint32_t                property_count1 = 0U, property_count2 = 0U;
    uint8_t                 *lTempStr = NULL;
    uint32_t                strCmpRes = 0U, i = 0U, j = 0U;
    uint32_t                lIndex = 5U;

    /*Expected result would be coming from JSON(copied from JSONresponse)*/
    char *lExpectedStr[]={  "a",
                            "b",
                            "c",
                            "d",
                            "f",
                            "g",
                            "h",
                            "i",
                            "k",
                            "l",
                            "m",
                            "n",
                            "p",
                            "r",
                            "s",
                            "t",
                            "u",
                            "v",
                            "y"};

    CMDC_API_Object_Handle         objectHandle = 0U;

    CMDC_TEST_DECLARE_FUNC(("Test_Verify_ContenSuggestion_Response"));

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        property_count1 = 1;
        status = CMDC_API_Get_PropertyObject(g_response_handle, CMDC_API_PROPERTY_SUGGESTION_OBJECT,
                                             0U, &property_count1, &objectHandle);

        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_Get_PropertyObject success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject failed : Error Code = %x", status));
        }

        status = CMDC_API_Get_PropertyCount(objectHandle, CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS, &property_count1);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_GetPropertyCount for Content suggestion letters count = %d", property_count1));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_GetPropertyCount for failed : Error Code = %x", status));
        }

        property_count2 = property_count1 - 5U;

        property_value = malloc(property_count2 * sizeof(SYSTEMSTRING_Handle));

        status = CMDC_API_Create_PropertyString(objectHandle,
                                                CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS, lIndex,
                                                &property_count2, property_value);

        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        for(j = lIndex,i = 0U; (i < property_count2) && (j < property_count1); i++,j++)
        {
            status = test_cmdc_GetStringFromHandle(property_value[i], &lTempStr);

            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

            if(status != CMDC_API_STATUS_OK)
            {
                CMDC_TEST_ERROR(("test_cmdc_GetStringFromHandle failed"));
            }

            strCmpRes = strcmp((char *)lExpectedStr[j], (char *)lTempStr);

            if(0U == strCmpRes)
            {
                CMDC_TEST_ERROR(("*****************************************"));
                CMDC_TEST_ERROR(("*Response value:-->%s                   *", lTempStr));
                CMDC_TEST_ERROR(("*actual value  :-->%s                   *", lExpectedStr[j]));
                CMDC_TEST_ERROR(("*****************************************"));

                status = CMDC_API_STATUS_OK;
            }

            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


        }
    }
    for(i = 0U; i < property_count2; i++)
    {
        status = SYSTEMSTRING_Destroy(property_value[i]);
        CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    }
    free(property_value);
    CMDC_TEST_FUNC_EXIT("Test_Verify_ContenSuggestion_Response : Exit");

}

static void Test_Verify_ContenSuggestion_Response_A(void)
{
    SYSTEM_STATUS       status;
    SYSTEMSTRING_Handle letter;
    uint32_t            property_count1 = 0, property_count2 = 0;
    uint8_t             *lTempStr;
    uint32_t            strCmpRes,i = 0U;

    /*Expected result would be coming from JSON(copied from JSONresponse)*/
    char *lExpectedStr[]={"a",
                    "b",
                    "c",
                    "d",
                    "f",
                    "g",
                    "h",
                    "i",
                    "k",
                    "l",
                    "m",
                    "n",
                    "p",
                    "r",
                    "s",
                    "t",
                    "u",
                    "v",
                    "y",};

    CMDC_API_Object_Handle         objectHandle;

    CMDC_TEST_DECLARE_FUNC(("Test_Verify_ContenSuggestion_Response"));

    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        property_count1 = 1;
        status = CMDC_API_Get_PropertyObject(g_response_handle, CMDC_API_PROPERTY_SUGGESTION_OBJECT,
                                             0U, &property_count1, &objectHandle);

        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_Get_PropertyObject success"));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject failed : Error Code = %x", status));
        }

        status = CMDC_API_Get_PropertyCount(objectHandle, CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS, &property_count1);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        if(status == CMDC_API_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("CMDC_API_GetPropertyCount for Content suggestion letters count = %d", property_count1));
        }
        else
        {
            CMDC_TEST_ERROR(("CMDC_API_GetPropertyCount for failed : Error Code = %x", status));
        }

        /*one by one property strings will be taken, from an array of strings*/
        property_count2 = 1;

        /*property_count1 times loop will run to create property string "CMDC_API_Create_PropertyString"*/
        for(i = 0U; i < property_count1; i++)
        {
            status = CMDC_API_Create_PropertyString(objectHandle,
                                        CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS, i,
                                        &property_count2, &letter);

            status = test_cmdc_GetStringFromHandle(letter, &lTempStr);
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

            if(status != CMDC_API_STATUS_OK)
            {
                CMDC_TEST_ERROR(("Cmdc_GetStringFromHandle failed"));
            }


            strCmpRes = strcmp((char *)lExpectedStr[i], (char *)lTempStr);
            CMDC_TEST_ERROR(("lExpectedStr:->%s \tlTempStr:-->%s", lExpectedStr[i],lTempStr));
            if(0U == strCmpRes)
            {
                CMDC_TEST_ERROR(("*****************************************"));
                CMDC_TEST_ERROR(("*Response value:-->%s                   *", lTempStr));
                CMDC_TEST_ERROR(("*actual value  :-->%s                   *", lExpectedStr[i]));
                CMDC_TEST_ERROR(("*****************************************"));
                status = CMDC_API_STATUS_OK;
            }
            CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

           SYSTEMSTRING_Destroy(letter);
           letter = 0;
        }


    }

    CMDC_TEST_FUNC_EXIT("Test_Content_suggestion_A : Exit");
}

static void Test_Content_suggestion_title_empty_string(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/search/title~/content/suggest?";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;

     uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_Content_suggestion_title_empty_string"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SEARCH_TITLE;

    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"", 0U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 2,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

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
    free(filterInfo[1].value.str_handle);
    free(filterInfo[0].value.int_value);

    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("Test_Content_suggestion_title_empty_string : Exit");


}
CU_ErrorCode test_v2_cmdc_add_test_suite_content_suggestion(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_content_suggestion"));

    if (NULL == CU_add_test(pSuite, "CONTENT SUGGESTION TEST", Test_Content_suggestion))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    if (NULL == CU_add_test(pSuite, "CONTENT SUGGESTION TEST TITLE EMPTY", Test_Content_suggestion_title_empty_string))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

