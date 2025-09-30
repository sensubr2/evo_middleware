#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

extern SYSTEM_STATUS test_cmdc_GetStringFromHandle(TEST_CMDC_STRING_TYPE  hdl, uint8_t **string);
extern CMDC_API_Error_Response_t      error_response;

static void Test_error_response(void);
static void Test_error_response_with_no_description(void);
static void Test_error_with_invalid_server_addr(void);
static void Test_error_with_empty_response(void);
static void Test_Get_ExtendeErrorInfo_null_param(void);
static void Test_Get_ExtendeErrorInfo_without_cmdc_init(void);
/*static void Test_Get_ExtendeErrorInfo_success(void);*/
static void Test_Free_ExtendeErrorInfo_null_param(void);
/*static void Test_Free_ExtendeErrorInfo_success(void);*/
void test_serverBusyError(void);

static void Test_error_response(void)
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
    uint32_t                              i;

    /*Test response*/
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?filter=adult~true&sort=alpha";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t                               *error_des = NULL;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_error_response"));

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
    num_prop_ids = 17;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_I_ROOT_TYPE;
    prop_ids[10] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[12] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[13] = CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL;
    prop_ids[14] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID;
    prop_ids[15] = CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME;
    prop_ids[16] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_B_ADULT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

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
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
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
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("Test case did not get the response"));
        return;
    }

    CMDC_TEST_DEBUG(("ERROR ID = %d\n",error_response.errorId));
    CMDC_TEST_DEBUG(("ERROR SOURCE = %d\n",error_response.errorSource));

    for(i = 0; i < error_response.num_of_description; i++)
    {
        status = test_cmdc_GetStringFromHandle(error_response.description[i], &error_des);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("test_cmdc_GetStringFromHandle Failed"));
            break;
        }
        if(NULL == error_des)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("Error Description is NULL"));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_ERROR(("Error Description : %s\n",error_des));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
    }


    for(i = 0; i < error_response.num_of_description; i++)
    {
        SYSTEMSTRING_Destroy(error_response.description[i]);
    }

    if(NULL != error_des)
        free(error_des);

    free(prop_ids);
    free(filterInfo[0].value.bool_value);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_error_response : Exit");
}

static void Test_error_response_with_no_description(void)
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
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/classification?filter=adult~true";
    uint32_t                              dif;
    SYSTEMLANG_ISO639   default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_error_response_with_no_description"));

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
    num_prop_ids = 17;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_I_ROOT_TYPE;
    prop_ids[10] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    prop_ids[11] = CMDC_API_PROPERTY_MEDIA_S_URI;

    prop_ids[12] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;

    prop_ids[13] = CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL;
    prop_ids[14] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID;
    prop_ids[15] = CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME;
    prop_ids[16] = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_B_ADULT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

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
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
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
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("Test case did not get the response"));
        return;
    }

    CMDC_TEST_DEBUG(("ERROR ID = %d\n",error_response.errorId));
    CMDC_TEST_DEBUG(("ERROR SOURCE = %d\n",error_response.errorSource));

    free(prop_ids);
    free(filterInfo[0].value.bool_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_error_response_with_no_description : Exit");
}

static void cmdc_pb_invalid_server_set(void)
{
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       default_lang;
    SYSTEM_STATUS           status;

    CMDC_TEST_DECLARE_FUNC("cmdc_server_set");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t *)"http://optimus.in.nds.com:9765", strlen((char *)"http://optimus.in.nds.com:9765"), SYSTEMSTRING_ENCODING_UTF8, default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));
    }

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_SetServerLocation success"));

    SYSTEMSTRING_Destroy(handle);

    CMDC_TEST_FUNC_EXIT(0);
}

extern SYSTEM_STATUS                  response_status_flag;
static void Test_error_with_invalid_server_addr(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;

    CMDC_TEST_DECLARE_FUNC(("Test_error_with_invalid_server_addr"));

    status  = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status , CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Register_Client((char *)"TEST", &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));

    test_cmdc_sem_init();

    cmdc_pb_invalid_server_set();

    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_B_ADULT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));


    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    /*Perform request*/

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
#if 0
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_NOT_EQUAL(response_status_flag, CMDC_API_STATUS_OK);
#endif
    if(CMDC_API_STATUS_FAILED == response_status_flag)
    {
        CMDC_TEST_ERROR(("SUCCESSFULLY GOT SERVER CONNECT TIMEOUT"));
    }
    else
    {
        CMDC_TEST_ERROR(("FAILED TO GET SERVER TIMEOUT"));
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    status = CMDC_API_UnRegister_Client(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_error_with_empty_response(void)
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    SYSTEMLANG_ISO639                     default_lang;

    CMDC_TEST_DECLARE_FUNC(("Test_error_with_empty_response"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");


    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));


    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_B_ADULT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_B_COLLAPSE;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[1].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));


    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));

    /*Perform request*/

    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));

    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CU_ASSERT_EQUAL(response_status_flag, CMDC_API_STATUS_FAILED);

    if(CMDC_API_STATUS_FAILED == response_status_flag)
    {
        CMDC_TEST_ERROR(("we got status failed succesfully"));
    }

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void Test_Get_ExtendeErrorInfo_null_param(void)
{
    CMDC_API_Request_Handle               request_handle = 0U;
    SYSTEM_STATUS                         status = CMDC_API_STATUS_OK;

    CMDC_TEST_DECLARE_FUNC(("Test_Get_ExtendeErrorInfo_null_param"));

    status = CMDC_API_Get_ExtendedErrorInfo(request_handle, NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    CMDC_TEST_FUNC_EXIT (0);

}

static void Test_Get_ExtendeErrorInfo_without_cmdc_init(void)
{
    CMDC_API_Request_Handle               request_handle = 0U;
    SYSTEM_STATUS                         status = CMDC_API_STATUS_OK;
    CMDC_API_Extended_Error_Response_t    *ext_err_resp = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_Get_ExtendeErrorInfo_without_cmdc_init"));

    status = CMDC_API_Get_ExtendedErrorInfo(request_handle, &ext_err_resp);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    CMDC_TEST_FUNC_EXIT (0);

}

void test_serverBusyError(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_API_Client_Handle                client_handle;
    uint32_t                              i;

    /*Test response*/
    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content?filter=adult~true";
    uint32_t                              dif;
    SYSTEMLANG_ISO639                     default_lang;
    uint8_t                               *error_des = NULL;
    uint8_t                               url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_serverBusyError"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_B_ADULT;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.bool_value = malloc(sizeof(CMDC_API_Boolean_Type_t));

    *(filterInfo[0].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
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
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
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
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("Test case did not get the response"));
        return;
    }

    CMDC_TEST_ERROR(("ERROR ID = %d\n", error_response.errorId));
    CMDC_TEST_ERROR(("ERROR SOURCE = %d\n", error_response.errorSource));

    CU_ASSERT_EQUAL(CMDC_API_ERROR_ID_SERVER_TOO_BUSY, error_response.errorId);
    CU_ASSERT_EQUAL(CMDC_API_ERROR_SOURCE_HEP, error_response.errorSource);

    for(i = 0; i < error_response.num_of_description; i++)
    {
        status = test_cmdc_GetStringFromHandle(error_response.description[i], &error_des);
        CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("test_cmdc_GetStringFromHandle Failed"));
            break;
        }
        if(NULL == error_des)
        {
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            CMDC_TEST_ERROR(("Error Description is NULL"));
            CMDC_TEST_ERROR(("*************************************************************************************\n"));
            break;
        }
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_TEST_ERROR(("Error Description : %s\n",error_des));
        CMDC_TEST_ERROR(("*************************************************************************************\n"));
    }


    for(i = 0; i < error_response.num_of_description; i++)
    {
        SYSTEMSTRING_Destroy(error_response.description[i]);
    }

    if(NULL != error_des)
        free(error_des);

    free(filterInfo[0].value.bool_value);
    free(filterInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Test_error_response : Exit");
}


#if 0/* commented as extended error is not applicable in fusion*/
static void Test_Get_ExtendeErrorInfo_success(void)
{
    CMDC_API_Request_Handle               request_handle = 0U;
    SYSTEM_STATUS                         status = CMDC_API_STATUS_OK;
    CMDC_API_Extended_Error_Response_t    *ext_err_resp = NULL;
    SYSTEMLANG_ISO639   default_lang;
    CMDC_ClientRegister_Handle client_handle;

    CMDC_TEST_DECLARE_FUNC(("Test_Get_ExtendeErrorInfo_success"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Get_ExtendedErrorInfo(request_handle, &ext_err_resp);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT (0);

}
#endif

static void Test_Free_ExtendeErrorInfo_null_param(void)
{
    SYSTEM_STATUS                         status = CMDC_API_STATUS_OK;

    CMDC_TEST_DECLARE_FUNC(("Test_Free_ExtendeErrorInfo_null_param"));

    status = CMDC_API_Free_ExtendedErrorInfo(NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    CMDC_TEST_FUNC_EXIT (0);

}

#if 0/* commented as extended error is not applicable in fusion*/
static void Test_Free_ExtendeErrorInfo_success(void)
{
    SYSTEM_STATUS                         status = CMDC_API_STATUS_OK;
    CMDC_API_Extended_Error_Response_t    ext_err_resp = {0};

    CMDC_TEST_DECLARE_FUNC(("Test_Free_ExtendeErrorInfo_success"));

    status = CMDC_API_Free_ExtendedErrorInfo(&ext_err_resp);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT (0);

}
#endif
static const char *gTestCaseNames[] =
{
    "ERROR RESPONSE TEST",
    "ERROR_RESPONSE_WITH_NO_DESCRIPTION",
    "TEST ERROR WITH INVALID SERVER ADDR",
    "TEST ERROR WITH EMPTY RESPONSE",
    "TEST GET EXTENDED ERROR INFO NULL PARAM",
    "TEST GET EXTENDED ERROR INFO BEFORE INIT",
/*  "TEST GET EXTENDED ERROR INFO SUCCESS", */
    "TEST FREE EXTENDED ERROR INFO NULL PARAM",
/*
    "TEST FREE EXTENDED ERROR INFO SUCCESS"
*/
    "TEST SERVER BUSY ERROR CODE"
};

static const CU_TestFunc gErrorTestsArr[] =
{
    Test_error_response,
    Test_error_response_with_no_description,
    Test_error_with_invalid_server_addr,
    Test_error_with_empty_response,
    Test_Get_ExtendeErrorInfo_null_param,
    Test_Get_ExtendeErrorInfo_without_cmdc_init,
/*  Test_Get_ExtendeErrorInfo_success, */
    Test_Free_ExtendeErrorInfo_null_param,
/*   Test_Free_ExtendeErrorInfo_success */
    test_serverBusyError
};

CU_ErrorCode test_v2_cmdc_add_test_suite_negative_response(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_negative_response"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gErrorTestsArr[lCount]))
        {
            CU_cleanup_registry();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


