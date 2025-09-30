#include "cmdc_hep_test.h"


extern CMDC_HEP_API_ClientHandle_t  g_cmdc_hep_client_handle;
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;

static void cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit(void);

static void cmdc_hep_test_request_filter_config_SetFilterWithNullParams(void);

static void cmdc_hep_test_request_filter_config_SetFilterWithFailure(void);

static void cmdc_hep_test_request_filter_config_SetSameFilterMultipleTimes(void);

static void cmdc_hep_test_request_filter_config_ClearFilterBeforeHepInit(void);

static void cmdc_hep_test_request_filter_config_ClearFilterWithSingleFilter(void);

static void cmdc_hep_test_request_filter_config_ClearFilterWithMultipleValuesForAFilter(void);

static void* test_hep_AllocMem(uint32_t size)
{
    return ((void *)malloc(size));
}

static SYSTEM_STATUS test_hep_FreeMem(void *ptr)
{
    free(ptr);
    return CMDC_HEP_API_STATUS_OK;
}

static void cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit"));

    status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit : Exit");
}

static void cmdc_hep_test_request_filter_config_SetFilterWithNullParams(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetFilterWithNullParams"));

    cmdc_hep_test_init_all();

    status = CMDC_HEP_API_Set_FilterParam(request_handle, NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_SetFilterWithNullParams : Exit");
}

static void cmdc_hep_test_request_filter_config_SetFilterWithFailure(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "12345";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetFilterWithFailure"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, false, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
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
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);

    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_SetFilterWithFailure : Exit");
}

static void cmdc_hep_test_request_filter_config_SetSameFilterMultipleTimes(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info_1, filter_info_2;
    char                                    offerStr1[] = "12345";
    char                                    offerStr2[] = "34567";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    SYSTEMSTRING_Handle                     str_handle_2;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetSameFilterMultipleTimes"));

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
    else
    {
        /* Setting filter params */
        filter_info_1.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info_1.num_of_values = 1;

        filter_info_1.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info_1.value.str_handle[0] = str_handle_1;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info_1);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        /* Setting filter params */
        filter_info_2.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info_2.num_of_values = 1;

        filter_info_2.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info_2.value.str_handle[0] = str_handle_2;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info_2);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Perform the request */
        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    }

    test_hep_FreeMem(filter_info_1.value.str_handle);
    test_hep_FreeMem(filter_info_2.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);
    (void)SYSTEMSTRING_Destroy(str_handle_2);

    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_SetSameFilterMultipleTimes : Exit");
}

static void cmdc_hep_test_request_filter_config_ClearFilterBeforeHepInit(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Params_t            filter_param = CMDC_HEP_API_FILTER_LAST;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit"));

    status = CMDC_HEP_API_Clear_Filter(request_handle, filter_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_ClearFilterBeforeHepInit : Exit");
}

static void cmdc_hep_test_request_filter_config_ClearFilterWithSingleFilter(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info;
    char                                    offerStr1[] = "12345";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    CMDC_HEP_API_Filter_Params_t            filter_param;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_ClearFilterWithSingleFilter"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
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
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);

    filter_param = CMDC_HEP_API_FILTER_S_OFFER_ID;

    status = CMDC_HEP_API_Clear_Filter(request_handle, filter_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_ClearFilterWithSingleFilter : Exit");
}

static void cmdc_hep_test_request_filter_config_ClearFilterWithMultipleValuesForAFilter(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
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
    CMDC_HEP_API_Filter_Params_t            filter_param;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_ClearFilterWithMultipleValuesForAFilter"));

    cmdc_hep_test_init_all();

    /* Create request handle */
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong((const uint8_t *)offerStr1, (uint16_t)strlen((char *)offerStr1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle_1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed for offer_id"));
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
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);
    (void)SYSTEMSTRING_Destroy(str_handle_2);
    (void)SYSTEMSTRING_Destroy(str_handle_3);

    filter_param = CMDC_HEP_API_FILTER_S_OFFER_ID;

    status = CMDC_HEP_API_Clear_Filter(request_handle, filter_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_ClearFilterWithMultipleValuesForAFilter : Exit");
}

static void cmdc_hep_test_request_filter_config_SetClearAndSetFilter(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    CMDC_HEP_API_Filter_Info_t              filter_info_1, filter_info_2;
    char                                    offerStr1[] = "12345";
    char                                    offerStr2[] = "34567";
    SYSTEMLANG_ISO639                       cmdc_hep_default_lang;
    uint8_t                                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMSTRING_Handle                     str_handle_1;
    SYSTEMSTRING_Handle                     str_handle_2;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_request_filter_config_SetClearAndSetFilter"));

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
    else
    {
        /* Setting filter params */
        filter_info_1.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info_1.num_of_values = 1;

        filter_info_1.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info_1.value.str_handle[0] = str_handle_1;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info_1);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        status = CMDC_HEP_API_Clear_Filter(request_handle, CMDC_HEP_API_FILTER_S_OFFER_ID);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

        /* Setting filter params */
        filter_info_2.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
        filter_info_2.num_of_values = 1;

        filter_info_2.value.str_handle = test_hep_AllocMem(1 * sizeof(SYSTEMSTRING_Handle));
        filter_info_2.value.str_handle[0] = str_handle_2;

        status = CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info_2);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

         /* Perform the request */
        status = CMDC_HEP_API_PerformRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    }

    test_hep_FreeMem(filter_info_1.value.str_handle);
    test_hep_FreeMem(filter_info_2.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);
    (void)SYSTEMSTRING_Destroy(str_handle_2);

    CMDC_HEP_API_DestroyRequest(request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_request_filter_config_SetClearAndSetFilter : Exit");
}

static const char *fTestCaseNames[] =
{
    "SET FILTER BEFORE HEP INIT",

    "SET FILTER WITH NULL PARAMS",
    "SET FILTER WITH FILTERS FAILING",
    "SET FILTER WITH SAME FILTERS MULTIPLE TIMES",

    "CLEAR FILTER BEFORE HEP INIT",
    "CLEAR FILTER WITH SINGLE FILTER",
    "CLEAR FILTER WITH MULTIPLE VALUES FOR A FILTER",
    " SET CLEAR AND SET FILTER "
    
};

static const CU_TestFunc fSettingFilterTestsArr[] =
{
    cmdc_hep_test_request_filter_config_SetFilterBeforeHepInit,

    cmdc_hep_test_request_filter_config_SetFilterWithNullParams,
    cmdc_hep_test_request_filter_config_SetFilterWithFailure,
    cmdc_hep_test_request_filter_config_SetSameFilterMultipleTimes,

    cmdc_hep_test_request_filter_config_ClearFilterBeforeHepInit,
    cmdc_hep_test_request_filter_config_ClearFilterWithSingleFilter,
    cmdc_hep_test_request_filter_config_ClearFilterWithMultipleValuesForAFilter,
    cmdc_hep_test_request_filter_config_SetClearAndSetFilter
    
};

CU_ErrorCode cmdc_hep_test_add_test_suite_setting_filter_configuration(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_setting_filter_configuration"));

    lMax = sizeof(fTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test(pSuite, fTestCaseNames[lCount], fSettingFilterTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

