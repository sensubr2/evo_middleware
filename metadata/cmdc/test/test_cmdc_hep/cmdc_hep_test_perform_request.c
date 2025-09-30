#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;

static void cmdc_hep_test_perform_request_purchase_transaction(void);
static void cmdc_hep_test_perform_request_viewed_event(void);
static void cmdc_hep_test_perform_request_with_invalid_request_handle(void);
static void cmdc_hep_test_perform_request_before_cmdc_hep_init(void);

static void cmdc_hep_test_perform_request_purchase_transaction(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_API_PurchaseTransactionResponse_t *purchase_response = NULL;
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_perform_request_purchase_transaction"));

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

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_perform_request_purchase_transaction : EXIT");

}

static void cmdc_hep_test_perform_request_viewed_event(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    SYSTEMLOCATOR_Handle                    cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_perform_request_viewed_event"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(g_cmdc_hep_client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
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

        CU_ASSERT_EQUAL(cmdc_hep_response_status_flag, CMDC_HEP_API_STATUS_OK);

        if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
        {
            CMDC_HEP_TEST_ERROR(("Reporting of Viewed Event to Server is success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("Reporting of Viewed Event to Server is failed"));
        }

        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

        cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle, request_handle);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_perform_request_viewed_event : Exit");
}

static void cmdc_hep_test_perform_request_with_invalid_request_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t                  request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_perform_request_with_invalid_request_handle"));

    cmdc_hep_test_init_all();

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_perform_request_with_invalid_request_handle : Exit");
}

static void cmdc_hep_test_perform_request_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 200;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_perform_request_with_invalid_request_handle"));

    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_PerformRequest failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_perform_request_with_invalid_request_handle : Exit");
}

static const char *gTestCaseNames[] =
{
    "PERFORM REQUEST FOR PURCHASE TRANSACTION",
    "PERFORM REQUEST FOR VIEWED EVENT",
    "PERFORM REQUEST WITH INVALID REQUEST HANDLE",
    "PERFORM REQUEST BEFORE CMDC_HEP INIT"
};

static const CU_TestFunc gPerformRequestTestsArr[] =
{
    cmdc_hep_test_perform_request_purchase_transaction,
    cmdc_hep_test_perform_request_viewed_event,
    cmdc_hep_test_perform_request_with_invalid_request_handle,
    cmdc_hep_test_perform_request_before_cmdc_hep_init
};

CU_ErrorCode cmdc_hep_test_add_test_suite_perform_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_perform_request"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPerformRequestTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}
