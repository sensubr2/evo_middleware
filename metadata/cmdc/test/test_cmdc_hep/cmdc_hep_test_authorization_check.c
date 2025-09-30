#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern SYSTEM_STATUS                     cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;

static void cmdc_hep_test_create_auth_check_success_single_offerId(void);
static void cmdc_hep_test_create_auth_check_success_multiple_offerId(void);
static void cmdc_hep_test_create_auth_check_destroy_request_before_perform(void);
static void cmdc_hep_test_create_auth_check_error_single_offerId(void);

void verifyItemObjectforSingleOfferId(CMDC_HEP_API_ObjectHandle_t objHdl);

void verifyItemObject1(CMDC_HEP_API_ObjectHandle_t objHdl);
void verifyItemObject2(CMDC_HEP_API_ObjectHandle_t objHdl);
void verifyItemObject3(CMDC_HEP_API_ObjectHandle_t objHdl);

static void* test_hep_AllocMem(uint32_t size)
{
    return ((void *)malloc(size));
}

static SYSTEM_STATUS test_hep_FreeMem(void *ptr)
{
    free(ptr);
    return CMDC_HEP_API_STATUS_OK;
}

static void cmdc_hep_test_create_auth_check_success_single_offerId(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "10";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_auth_check_success_single_offerId"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Configure request */
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle, 
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offer_id"));
    }
    else
    {
        /* Setting filter params */
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info.num_of_values = 1;
        filter_info.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info.value.str_handle[0] = str_handle_1;
        
        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Perform the request */
        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
        CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

        if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
        {
            uint32_t numElmts = 0U;
            CMDC_HEP_API_ObjectHandle_t values;

            status = CMDC_HEP_API_Get_PropertyCount(g_cmdc_hep_response_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                    &numElmts);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(1, numElmts);

            status = CMDC_HEP_API_Get_PropertyObject(g_cmdc_hep_response_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                    0U,
                                                    &numElmts,
                                                    &values);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(1, numElmts);

            if(1 == numElmts)
            {
                verifyItemObjectforSingleOfferId(values);
            }
        }
        else
        {
            cmdc_hep_test_destroy_error_response();
        }
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_auth_check_success_single_offerId : Exit");
}

void verifyItemObjectforSingleOfferId(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t numBool = 1U, num_string = 1U;
    CMDC_HEP_API_BooleanType_t boolValue;
    SYSTEMSTRING_Handle strHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED,
                                       0U,
                                       &numBool,
                                       &boolValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numBool);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_TRUE, boolValue);

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "10");

    SYSTEMTIME_TIMEDATE timeVal = 0U;

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyTime(objHdl,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_SYSTIME_EXPIRATION_DATE,
                                              0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);
    CU_ASSERT_EQUAL(1385890200, timeVal);

}

static void cmdc_hep_test_create_auth_check_success_multiple_offerId(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "12345";
    char                                    offerStr2[] = "34567";
    char                                    offerStr3[] = "87678";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    SYSTEMSTRING_Handle                     str_handle_2;
    SYSTEMSTRING_Handle                     str_handle_3;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_auth_check_success_multiple_offerId"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Configure request */
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle, 
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offerStr1"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr2, (uint16_t)strlen((char *)offerStr2), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_2) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offerStr2"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr3, (uint16_t)strlen((char *)offerStr3), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_3) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offerStr3"));
    }
    else
    {
        /* Setting filter params */
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info.num_of_values = 3;

        filter_info.value.str_handle = test_hep_AllocMem(3 * sizeof(SYSTEMSTRING_Handle));
        filter_info.value.str_handle[0] = str_handle_1;
        filter_info.value.str_handle[1] = str_handle_2;
        filter_info.value.str_handle[2] = str_handle_3;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Perform the request */
        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
        CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

        CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

        if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
        {
            uint32_t numElmts = 0U;
            CMDC_HEP_API_ObjectHandle_t values[3] = {0U};

            status = CMDC_HEP_API_Get_PropertyCount(g_cmdc_hep_response_handle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                           &numElmts);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(3, numElmts);

            status = CMDC_HEP_API_Get_PropertyObject(g_cmdc_hep_response_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                    0U,
                                                    &numElmts,
                                                    values);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(3, numElmts);

            verifyItemObject1(values[0]);
            verifyItemObject2(values[1]);
            verifyItemObject3(values[2]);

        }

    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);
    (void)SYSTEMSTRING_Destroy(str_handle_2);
    (void)SYSTEMSTRING_Destroy(str_handle_3);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_auth_check_success_multiple_offerId : Exit");
}

void verifyItemObject1(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t numBool = 1U, num_string = 1U;
    CMDC_HEP_API_BooleanType_t boolValue;
    SYSTEMSTRING_Handle strHandle;
    SYSTEMTIME_TIMEDATE timeVal = 0U;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED,
                                       0U,
                                       &numBool,
                                       &boolValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numBool);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_TRUE, boolValue);

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "123456");

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyTime(objHdl,
                                              CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_SYSTIME_EXPIRATION_DATE,
                                              0U,
                                              &num_string,
                                              &timeVal);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);
    CU_ASSERT_EQUAL(1385890200, timeVal);
}

void verifyItemObject2(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t numBool = 1U, num_string = 1U;
    CMDC_HEP_API_BooleanType_t boolValue;
    SYSTEMSTRING_Handle strHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED,
                                       0U,
                                       &numBool,
                                       &boolValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numBool);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_TRUE, boolValue);

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "45284");

}

void verifyItemObject3(CMDC_HEP_API_ObjectHandle_t objHdl)
{

    uint32_t numBool = 1U, num_string = 1U;
    CMDC_HEP_API_BooleanType_t boolValue;
    SYSTEMSTRING_Handle strHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    numBool = 1U;
    status = CMDC_HEP_API_Get_PropertyBool(objHdl,
                                       CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED,
                                       0U,
                                       &numBool,
                                       &boolValue);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, numBool);
    CU_ASSERT_EQUAL(CMDC_HEP_API_BOOLEAN_FALSE, boolValue);

    num_string = 1U;

    status = CMDC_HEP_API_Create_PropertyString(objHdl,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID,
                                                0U,
                                                &num_string,
                                                &strHandle);
    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
    CU_ASSERT_EQUAL(1, num_string);
    assert_systemString(strHandle, "69547");
}

static void cmdc_hep_test_create_auth_check_destroy_request_before_perform(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "12345";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_auth_check_destroy_request_before_perform"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Configure request */
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle, 
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offer_id"));
    }
    else
    {
        /* Setting filter params */
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info.num_of_values = 1;
        filter_info.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info.value.str_handle[0] = str_handle_1;
        
        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Destroy the request */
        status = CMDC_HEP_API_DestroyRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_auth_check_destroy_request_before_perform : Exit");
}

static void cmdc_hep_test_create_auth_check_error_single_offerId(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "5989";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_auth_check_success_single_offerId"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /* Configure request */
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_Configure_Request(request_handle, 
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offer_id"));
    }
    else
    {
        /* Setting filter params */
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info.num_of_values = 1;
        filter_info.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info.value.str_handle[0] = str_handle_1;
        
        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Perform the request */
        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
        CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

        if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
        {
            uint32_t numElmts = 0U;
            CMDC_HEP_API_ObjectHandle_t values;

            status = CMDC_HEP_API_Get_PropertyCount(g_cmdc_hep_response_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                    &numElmts);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(1, numElmts);

            status = CMDC_HEP_API_Get_PropertyObject(g_cmdc_hep_response_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_OBJECT,
                                                    0U,
                                                    &numElmts,
                                                    &values);
            CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, status);
            CU_ASSERT_EQUAL(1, numElmts);

            if(1 == numElmts)
            {
                verifyItemObjectforSingleOfferId(values);
            }
        }
        else
        {
            cmdc_hep_test_destroy_error_response();
        }
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_auth_check_success_single_offerId : Exit");
}

static const char *fTestCaseNames[] =
{
    "SUCCESSFUL EXECUTION OF AUTHORIZATION CHECK FOR SINGLE OFFER ID",
    "SUCCESSFUL EXECUTION OF AUTHORIZATION CHECK FOR MULTIPLE OFFER ID",
    "SUCCESSFUL EXECUTION OF AUTHORIZATION CHECK WITH DESTROY WITHOUT PERFORM REQUEST",
    "Error case EXECUTION OF AUTHORIZATION CHECK FOR SINGLE OFFER ID"
};

static const CU_TestFunc fAuthCheckTestsArr[] =
{
    cmdc_hep_test_create_auth_check_success_single_offerId,
    cmdc_hep_test_create_auth_check_success_multiple_offerId,
    cmdc_hep_test_create_auth_check_destroy_request_before_perform,
    cmdc_hep_test_create_auth_check_error_single_offerId
};

CU_ErrorCode cmdc_hep_test_add_test_suite_authorization_check_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_authorization_check_request"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, fTestCaseNames[lCount], fAuthCheckTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

