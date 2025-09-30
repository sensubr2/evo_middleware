#include "cmdc_hep_test.h"

static void cmdc_hep_test_destroy_response_with_invalid_response_handle(void);
static void cmdc_hep_test_destroy_response_before_cmdc_hep_init(void);

static void cmdc_hep_test_destroy_response_with_invalid_response_handle(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t                   response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_response_with_invalid_response_handle"));

    cmdc_hep_test_init_all();

    status = CMDC_HEP_API_DestroyResponse(response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse failed"));
    }
    
    response_handle = (CMDC_HEP_API_ObjectHandle_t)1234;    
    status = CMDC_HEP_API_DestroyResponse(response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse failed"));
    }
    
    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_destroy_response_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t                   response_handle = (CMDC_HEP_API_ObjectHandle_t)180;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_response_before_cmdc_hep_init"));

    status = CMDC_HEP_API_DestroyResponse(response_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse  success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse  failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}


static const char *gTestCaseNames[] =
{
    "CMDC_HEP DESTROY RESPONSE WITH INVALID RESPONSE HANDLE",
    "CMDC_HEP DESTROY RESPONSE BEFORE CMDC_HEP INIT"
};

static const CU_TestFunc gDestroyResponseTestsArr[] =
{
    cmdc_hep_test_destroy_response_with_invalid_response_handle,
    cmdc_hep_test_destroy_response_before_cmdc_hep_init
};

CU_ErrorCode cmdc_hep_test_add_test_suite_destroy_response(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_destroy_request"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gDestroyResponseTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

