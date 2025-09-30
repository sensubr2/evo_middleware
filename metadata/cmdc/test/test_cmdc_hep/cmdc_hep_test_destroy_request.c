#include "cmdc_hep_test.h"

static void cmdc_hep_test_destroy_request_with_invalid_request_handle(void);

static void cmdc_hep_test_destroy_request_with_wrong_request_handle(void);

static void cmdc_hep_test_destroy_request_before_cmdc_hep_init(void);

static void cmdc_hep_test_destroy_request_with_invalid_request_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t                  request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_request_with_invalid_request_handle"));

    cmdc_hep_test_init_all();

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  failed"));
    }

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_destroy_request_with_invalid_request_handle : Exit");
}

static void cmdc_hep_test_destroy_request_with_wrong_request_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 111;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_request_with_wrong_request_handle"));

    cmdc_hep_test_init_all();

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  failed"));
    }

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_destroy_request_with_invalid_request_handle : Exit");
}

static void cmdc_hep_test_destroy_request_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 130;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_request_before_cmdc_hep_init"));

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_destroy_request_before_cmdc_hep_init : Exit");
}


static const char *gTestCaseNames[] =
{
    "CMDC_HEP DESTROY REQUEST WITH INVALID REQUEST HANDLE",
    "CMDC_HEP DESTROY REQUEST WITH WRONG REQUEST HANDLE",
    "CMDC_HEP DESTROY REQUEST BEFORE CMDC_HEP INIT"
};

static const CU_TestFunc gDestroyRequestTestsArr[] =
{
    cmdc_hep_test_destroy_request_with_invalid_request_handle,
    cmdc_hep_test_destroy_request_with_wrong_request_handle,
    cmdc_hep_test_destroy_request_before_cmdc_hep_init
};

CU_ErrorCode cmdc_hep_test_add_test_suite_destroy_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_destroy_request"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gDestroyRequestTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

