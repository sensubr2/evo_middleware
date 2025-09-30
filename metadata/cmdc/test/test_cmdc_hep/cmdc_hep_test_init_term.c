#include "cmdc_hep_test.h"

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "parser_wrapper.h"

static void cmdc_hep_test_init_term(void);
static void cmdc_hep_test_init_twice(void);
static void cmdc_hep_test_term_without_init(void);
static void cmdc_hep_test_init_once_term_twice(void);
static void cmdc_hep_test_multiple_init_term(void);
static void cmdc_hep_test_terminate_before_destroy_req_resp(void);

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern SYSTEM_STATUS                     cmdc_hep_response_status_flag;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;


extern SYSTEM_STATUS CMDC_HEP_RemoveClient(CMDC_HEP_API_ClientHandle_t clientHdl);
extern SYSTEM_STATUS CMDC_HEP_CancelDownload(HTTP_API_Handle_t *sessionHandle);
extern bool CMDC_HEP_IsClientRegistered(CMDC_HEP_API_ClientHandle_t clientHdl);
extern SYSTEM_STATUS CMDC_HEP_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList);
extern SYSTEM_STATUS CMDC_HEP_ClientHandleCreate(uint8_t *componentName, CMDC_HEP_API_ClientHandle_t *clientHdl);
extern SYSTEM_STATUS CMDC_HEP_ClientHandleDestroy(CMDC_HEP_API_ClientHandle_t clientHdl);
extern SYSTEM_STATUS CMDC_HEP_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList);
#if 0
extern size_t CMDC_HEP_ReadCB(char *buffer, size_t size, size_t nitems, void *instream);
#endif
extern void unregisterParserAPIs(parserAPI_t* pParserAPI);
extern void* cJSON_wrapperGetArray (const void *object, const char *string);
extern void *cJSON_wrapperCreateArray(const void *object, const char *string);
extern void *cJSON_wrapperCreateItem(int type, const void *val);
extern void CMDC_HEP_Rcm_DeleteRequestInfo(const CMDC_HEP_Request_Data_Instance *pCmdc_HepReqDataInstance);
extern int CMDC_HEP_ResponseMgr_AsciiToInt(const char * a);

static void* test_hep_AllocMem(uint32_t size)
{
    return ((void *)malloc(size));
}

static SYSTEM_STATUS test_hep_FreeMem(void *ptr)
{
    free(ptr);
    return CMDC_HEP_API_STATUS_OK;
}

static void cmdc_hep_test_init_term(void)
{
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_term"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    /* Added for code coverage */
    CMDC_HEP_RemoveClient(0U);
    CMDC_HEP_CancelDownload(NULL);
    CMDC_HEP_IsClientRegistered(1234U);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    /* Added to improve the code coverage */
    CMDC_HEP_HandleInitFailure(CMDC_HEP_SYSTEMLOCATOR_INIT_FAILURE);
    CMDC_HEP_HandleInitFailure(CMDC_HEP_INIT_FAILURE_LAST);
    CMDC_HEP_RCM_Request_Configure(10U, 
            CMDC_HEP_API_REQUEST_CONFIG_PARAMS, 
            NULL);
    CMDC_HEP_HttpResponseListDestroy(NULL);
    CMDC_HEP_HandleDestroy(0U);
    CMDC_HEP_GetSysLocString(SYSTEMLOCATOR_NULL_HANDLE, 1U, NULL, 0U);
    CMDC_HEP_ClientHandleCreate(NULL, NULL);
    CMDC_HEP_ClientHandleDestroy(0U);
    CMDC_HEP_HttpResponseListCreate(NULL);
#if 0
    CMDC_HEP_ReadCB(NULL, 0, 0, NULL);
#endif
    unregisterParserAPIs(NULL);
    cJSON_wrapperGetArray(NULL,NULL);
    cJSON_wrapperCreateArray(NULL, NULL);
    cJSON_wrapperCreateItem(0, NULL);
    CMDC_HEP_RCM_UpdateRequestInfo(0U, NULL);
    {
        CMDC_HEP_Request_Data_Instance cmdc_HepReqDataInstance = {0};
        CMDC_HEP_Rcm_DeleteRequestInfo(&cmdc_HepReqDataInstance);
    }

    CMDC_HEP_ResponseMgr_AsciiToInt("1234abcd");
    CMDC_HEP_ResponseMgr_AsciiToInt("1234567890");
        
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_init_twice(void)
{
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_twice"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_term_without_init(void)
{
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_term_without_init"));

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_init_once_term_twice(void)
{
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_once_term_twice"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_multiple_init_term(void)
{
    SYSTEM_STATUS  status;
    uint32_t repeat_count = 4;
    uint32_t i;
    
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_multiple_init_term"));

    for(i = 0;i < repeat_count;i++)
    {
        status = CMDC_HEP_API_Init();
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
        }

        status = CMDC_HEP_API_Terminate();
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_terminate_before_destroy_req_resp(void)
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
    }

    test_hep_FreeMem(filter_info.value.str_handle);
    (void)SYSTEMSTRING_Destroy(str_handle_1);
    (void)SYSTEMSTRING_Destroy(str_handle_2);
    (void)SYSTEMSTRING_Destroy(str_handle_3);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    test_cmdc_hep_sem_destroy();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_auth_check_success_multiple_offerId : Exit");
}



static const char *gTestCaseNames[] =
{
    "CMDC_HEP INITIALISATION AND TERMINATION",
    "INTIALISE CMDC_HEP TWICE",
    "TERMINATE CMDC_HEP WITHOUT INITIALISATION",
    "INIT CMDC_HEP ONCE AND TERMINATE TWICE",
    "MULTIPLE CMDC_HEP INITIALISATION AND TERMINATION",
    "TERMINATE BEFORE DESTROY REQUES AND RESPONSE"
};

static const CU_TestFunc gInitTermTestsArr[] =
{
    cmdc_hep_test_init_term,
    cmdc_hep_test_init_twice,
    cmdc_hep_test_term_without_init,
    cmdc_hep_test_init_once_term_twice,
    cmdc_hep_test_multiple_init_term,
    cmdc_hep_test_terminate_before_destroy_req_resp
};

CU_ErrorCode cmdc_hep_test_add_test_suite_init_term(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_init_term"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gInitTermTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}
