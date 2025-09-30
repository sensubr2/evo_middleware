#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;
extern SYSTEM_STATUS                    cmdc_hep_response_status_flag;

static void cmdc_hep_test_get_purchase_response_success(void);
static void cmdc_hep_test_get_purchase_response_with_invalid_response_handle(void);
static void cmdc_hep_test_get_purchase_response_with_NULL_response_buffer(void);
static void cmdc_hep_test_get_purchase_response_before_cmdc_hep_init(void);
static void cmdc_hep_test_resp_term_hep_without_destroying_resp_hdl(void);
static void cmdc_hep_test_resp_unreg_term_hep_without_destroying_resp_hdl(void);

static void cmdc_hep_test_get_purchase_response_success(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_API_PurchaseTransactionResponse_t *purchase_response = NULL;
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_get_purchase_response_success"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(g_cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            status = SYSTEMLOCATOR_GetStringProperty(purchase_response->cmdc_hep_purchase_id,SYSTEMLOCATOR_PROPID_S_PURCHASE_ID,TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE,cmdc_hep_purchase_id_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
            if(SYSTEMLOCATOR_STATUS_OK != status)
            {
                CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
            }
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_purchase_id   : %s\n",cmdc_hep_purchase_id_string));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_offer_id      : %d\n",purchase_response->cmdc_hep_offer_id));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_rental_period : %d\n",purchase_response->cmdc_hep_rental_period));
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
        }
    }
    else if(CMDC_HEP_API_STATUS_FAILED== cmdc_hep_response_status_flag)
    {
        cmdc_hep_test_print_error_response();
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP Server Error"));
    }

    if(NULL != purchase_response)
    {
        free(purchase_response);
    }

    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle,request_handle);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);

}

static void cmdc_hep_test_get_purchase_response_with_invalid_client_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_get_purchase_response_with_invalid_client_handle"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(1234U,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED== status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_get_purchase_response_with_invalid_response_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t                   cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_API_PurchaseTransactionResponse_t *purchase_response = NULL;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_get_purchase_response_with_invalid_response_handle"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
        }
    }

    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle, request_handle);
    if(NULL != purchase_response)
    {
        free(purchase_response);
    }

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);

}
static void cmdc_hep_test_get_purchase_response_with_NULL_response_buffer(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t             response_handle = (CMDC_HEP_API_ObjectHandle_t)100;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_get_purchase_response_with_NULL_response_buffer"));

        status = CMDC_HEP_API_GetPurchaseResponse(response_handle, NULL);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse successfully returned Error Code"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
        }

    CMDC_HEP_TEST_FUNC_EXIT(0);

}
static void cmdc_hep_test_get_purchase_response_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t                   cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)100;
    CMDC_HEP_API_PurchaseTransactionResponse_t purchase_response;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_get_purchase_response_before_cmdc_hep_init"));

    status = CMDC_HEP_API_GetPurchaseResponse(cmdc_hep_response_handle, &purchase_response);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse successfully returned Error Code"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_resp_term_hep_without_destroying_resp_hdl(void)
{
    SYSTEM_STATUS                                status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t           config_param;
    CMDC_HEP_API_RequestHandle_t                 request_handle = 0;
    uint32_t                                     cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_API_PurchaseTransactionResponse_t   *purchase_response = NULL;
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_resp_term_hep_without_destroying_resp_hdl"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest failed"));
    }

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(g_cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            status = SYSTEMLOCATOR_GetStringProperty(purchase_response->cmdc_hep_purchase_id,SYSTEMLOCATOR_PROPID_S_PURCHASE_ID,TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE,cmdc_hep_purchase_id_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
            if(SYSTEMLOCATOR_STATUS_OK != status)
            {
                CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
            }
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_purchase_id   : %s\n",cmdc_hep_purchase_id_string));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_offer_id      : %d\n",purchase_response->cmdc_hep_offer_id));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_rental_period : %d\n",purchase_response->cmdc_hep_rental_period));
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_GetPurchaseResponse failed"));
        }
    }
    else if(CMDC_HEP_API_STATUS_FAILED== cmdc_hep_response_status_flag)
    {
        cmdc_hep_test_print_error_response();
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP Server Error"));
    }

    if(NULL != purchase_response)
    {
        free(purchase_response);
    }

    status =  CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }
    /*Commenting mem check as response handle is not freed */
    //cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);

}

static void cmdc_hep_test_resp_unreg_term_hep_without_destroying_resp_hdl(void)
{
    SYSTEM_STATUS                                status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t           config_param;
    CMDC_HEP_API_RequestHandle_t                 request_handle = 0;
    uint32_t                                     cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_API_PurchaseTransactionResponse_t   *purchase_response = NULL;
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_resp_unreg_term_hep_without_destroying_resp_hdl"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest failed"));
    }

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(g_cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            status = SYSTEMLOCATOR_GetStringProperty(purchase_response->cmdc_hep_purchase_id,SYSTEMLOCATOR_PROPID_S_PURCHASE_ID,TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE,cmdc_hep_purchase_id_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
            if(SYSTEMLOCATOR_STATUS_OK != status)
            {
                CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
            }
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_purchase_id   : %s\n",cmdc_hep_purchase_id_string));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_offer_id      : %d\n",purchase_response->cmdc_hep_offer_id));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_rental_period : %d\n",purchase_response->cmdc_hep_rental_period));
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_GetPurchaseResponse failed"));
        }
    }
    else if(CMDC_HEP_API_STATUS_FAILED== cmdc_hep_response_status_flag)
    {
        cmdc_hep_test_print_error_response();
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP Server Error"));
    }

    if(NULL != purchase_response)
    {
        free(purchase_response);
    }

    status =  CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }

    /*Commenting mem check as response handle is not freed */
    //cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);

}


static const char *gTestCaseNames[] =
{
    "SUCCESSFUL EXECUTION OF GET PURCHASE RESPONSE",
    "GET PURCHASE RESPONSE WITH INVALID RESPONSE HANDLE",
    "GET PURCHASE RESPONSE WITH NULL PURCHASE RESPONSE BUFFER",
    "GET PURCHASE RESPONSE BEFORE CMDC_HEP INIT",
    "AFTER GETTING RESPONSE TERMINATE HEP WITHOUT DESTRYING RESP HDL AND UNREG CLIENT",
    "AFTER GETTING RESPONSE UNREG CLIENT AND TERMINATE HEP WITHOUT DESTROYING RESP HDL",
    "WITH INVALID CLIENT HANDLE"
};

static const CU_TestFunc gPurchaseResponseTestsArr[] =
{
    cmdc_hep_test_get_purchase_response_success,
    cmdc_hep_test_get_purchase_response_with_invalid_response_handle,
    cmdc_hep_test_get_purchase_response_with_NULL_response_buffer,
    cmdc_hep_test_get_purchase_response_before_cmdc_hep_init,
    cmdc_hep_test_resp_term_hep_without_destroying_resp_hdl,
    cmdc_hep_test_resp_unreg_term_hep_without_destroying_resp_hdl,
    cmdc_hep_test_get_purchase_response_with_invalid_client_handle
};

CU_ErrorCode cmdc_hep_test_add_test_suite_get_purchase_response(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_get_purchase_response"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPurchaseResponseTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

