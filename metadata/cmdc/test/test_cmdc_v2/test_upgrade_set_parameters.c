#include "test_cmdc_v2.h"
#include "cmdc_test.h"
#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

static void filter_listener_Cb(CMDC_API_Notify_Response_t    *response);
static void Test_update_set_parameter(void);
void updateSetParameter(CMDC_API_Request_Handle       rhandle,SYSTEMLANG_ISO639 dlang);
static void filter_listener_Cb(CMDC_API_Notify_Response_t    *response)
{
        return;
}

void updateSetParameter(CMDC_API_Request_Handle rhandle, SYSTEMLANG_ISO639 dlang)
{
    SYSTEM_STATUS           status;
    CMDC_API_Filter_Info_t  *filterInfo = NULL;
    CMDC_API_Sort_Info_t    *sortInfo   = NULL;
    uint32_t count;

    CMDC_TEST_DECLARE_FUNC(("updateSetParameter"));

    filterInfo = malloc(3 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"group", 6U, SYSTEMSTRING_ENCODING_UTF8, dlang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_BROADCASTER ;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_UTF8, dlang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"SUPER", 6U, SYSTEMSTRING_ENCODING_UTF8, dlang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    /*Set filter parameters with the same request handle*/
    status = CMDC_API_Set_FilterParams(rhandle, 3,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
       CMDC_TEST_ERROR(("Test_update_set_parameter :updateSetParameter: CMDC_API_SetFilterParams : Failed"));
    else
       CMDC_TEST_DEBUG(("Test_update_set_parameter :updateSetParameter: CMDC_API_SetFilterParams : Success"));

    /*Initialize sort parameters*/
    sortInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;
    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sortInfo[1].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[1].num_of_values = 1U;
    sortInfo[1].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"SUPER", 6U, SYSTEMSTRING_ENCODING_UTF8, dlang, true, &(sortInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }


    /*Set sort parameters with the same request handle*/
    status = CMDC_API_Set_SortParams(rhandle, 2, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
         CMDC_TEST_ERROR(("Test_update_set_parameter :updateSetParameter: CMDC_API_Request_Configure : Filed"));
    else
         CMDC_TEST_DEBUG(("Test_update_set_parameter :updateSetParameter: CMDC_API_Request_Configure : Success"));


    for(count = 0; count < 3; count++)
    {
        SYSTEMSTRING_Destroy(filterInfo[count].value.str_handle[0]);
        free(filterInfo[count].value.str_handle);
    }

    SYSTEMSTRING_Destroy(sortInfo[1].value.str_handle[0]);
    free(sortInfo[1].value.str_handle);

    free(filterInfo);
    free(sortInfo);
    CMDC_TEST_FUNC_EXIT(0);
}


static void Test_update_set_parameter(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Client_Handle                client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t  *filterInfo = NULL;
    CMDC_API_Sort_Info_t  *sortInfo   = NULL;
    uint32_t count;


    CMDC_API_Request_Config_Params_t      config_params;
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?serviceType=SUPER&filter=broadcaster~UPC&sort=alpha&sort=relevancy~SUPER";
    uint32_t                              dif;
    uint8_t url_str[1000] = "";
    SYSTEMLANG_ISO639 default_lang;


    CMDC_TEST_DECLARE_FUNC(("Test_update_set_parameter"));
    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
       CMDC_TEST_ERROR(("Test_update_set_parameter : CMDC_API_Create_Request_Handle : Failed"));
    else
       CMDC_TEST_DEBUG(("Test_update_set_parameter : CMDC_API_Create_Request_Handle : Success"));

    filterInfo = malloc(5 * sizeof(CMDC_API_Filter_Info_t));


    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"groAp", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"group", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[2].filter_param_id  = CMDC_API_FILTER_S_BROADCASTER ;
    filterInfo[2].num_of_values    = 1U;
    filterInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[3].filter_param_id  = CMDC_API_FILTER_S_BROADCASTER;
    filterInfo[3].num_of_values    = 1U;
    filterInfo[3].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"UPK", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[3].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterInfo[4].filter_param_id  = CMDC_API_FILTER_S_SERVICE_TYPE;
    filterInfo[4].num_of_values    = 1U;
    filterInfo[4].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"SUPER", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[4].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    /*Set filter parameters*/
    status = CMDC_API_Set_FilterParams(request_handle, 5, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
       CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
       CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));
    /*Initialize sort parameters*/
    sortInfo = CMDC_MALLOC(5 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;
    sortInfo[1].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[1].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[1].num_of_values = 0U;
    sortInfo[2].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sortInfo[2].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[2].num_of_values = 1U;
    sortInfo[2].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"SUPER", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sortInfo[2].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    sortInfo[3].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sortInfo[3].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[3].num_of_values = 1U;
    sortInfo[3].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"SUPER", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sortInfo[3].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    sortInfo[4].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
    sortInfo[4].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[4].num_of_values = 1U;
    sortInfo[4].value.str_handle = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((uint8_t *)"Duper", 6U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(sortInfo[4].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }



    status = CMDC_API_Set_SortParams(request_handle, 5, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
         CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
         CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

   /*update filter params and sort params*/
    updateSetParameter(request_handle,default_lang);

   /*Initialize configuration parameters*/

    config_params.prop_collection_handle = 0U;
    config_params.callback = filter_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
       CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Filed"));
    else
       CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    urlgenerate(url_str, test_url);
    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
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

    for(count = 0; count < 5; count++)
    {
        SYSTEMSTRING_Destroy(filterInfo[count].value.str_handle[0]);
        free(filterInfo[count].value.str_handle);
    }

    for(count = 2; count < 5; count++)
    {
        SYSTEMSTRING_Destroy(sortInfo[count].value.str_handle[0]);
        free(sortInfo[count].value.str_handle);
    }

    status = CMDC_API_Destroy_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
       CMDC_TEST_ERROR(("CMDC_API_Destroy_Request : Failed"));
    }
    else
    {
       CMDC_TEST_ERROR(("CMDC_API_Destroy_Request : Success"));
    }



    free(filterInfo);
    free(sortInfo);
    cmdc_pb_test_destroy_all(client_handle);
    CMDC_TEST_FUNC_EXIT("Exit");

}

static const char *gTestCaseNames[] =
{
    "TEST UPGRADE SET PARAMETER"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_update_set_parameter
};

CU_ErrorCode test_v2_cmdc_add_test_suite_upgradesetparameter(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_upgradesetparameter"));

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


