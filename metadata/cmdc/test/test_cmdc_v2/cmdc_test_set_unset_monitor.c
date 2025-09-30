#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "cmdc_api_common.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


static void test_cmdc_set_nullCallback(void);
static void test_cmdc_set_before_init(void);
static void test_cmdc_unset_after_term(void);
static void test_cmdc_unset_beforeInit(void);
static void test_cmdc_unset_withoutset(void);
static void test_cmdc_set_unset(void);
static void test_cmdc_set_twice(void);
static void test_cmdc_set_unsetTwice(void);
static void CMDC_API_MonitorErrorCallbackTestV2(  CMDC_API_Error_Response_t *errResponse,
                                                uint32_t                  httpResonseCode,
                                                uint8_t                   *compName);


static void CMDC_API_MonitorErrorCallbackTestV2(  CMDC_API_Error_Response_t *errResponse,      /* Decoded Error */
                                                uint32_t                  httpResonseCode,   /* http Response Code */
                                                uint8_t                   *compName)         /* Name */
{
    CMDC_TEST_DECLARE_FUNC(("CMDC_API_MonitorErrorCallbackTestV2"));

    CMDC_TEST_DEBUG(("CMDC_API_PB_Init Callback Received "));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_nullCallback(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_nullCallback"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_SetErrorMonitorCallback(NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_set_before_init(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_before_init"));

    status = CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallbackTestV2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unset_after_term(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_after_term"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_unset_beforeInit(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_beforeInit"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_unset_withoutset(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_withoutset"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_set_unset(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_unset"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallbackTestV2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_set_twice(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_twice"));

    status = CMDC_API_PB_Init();
   CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallbackTestV2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallbackTestV2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);


    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);


    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_set_unsetTwice(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_unsetTwice"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallbackTestV2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    CMDC_TEST_FUNC_EXIT(0);

}

static const char *gTestCaseNames[] =
{
    "TEST_CMDC_SET_NULL_ERROR_MONITOR_CALLBACK",
    "TEST_CMDC_SET_ERROR_MONITOR_CALLBACK_BEFORE_INIT",
    "TEST_CMDC_UNSET_ERROR_MONITOR_CALLBACK_AFTER_TERM",
    "TEST_CMDC_UNSET_ERROR_MONITOR_CALLBACK_BEFORE_INIT",
    "TEST_CMDC_UNSET_ERROR_MONITOR_CALLBACK_WITHOUT_SET",
    "TEST_CMDC_SET_UNSET_ERROR_MONITOR_CALLBACK",
    "TEST_CMDC_SET_ERROR_MONITOR_CALLBACK_TWICE",
    "TEST_CMDC_SET_UNSET_ERROR_MONITOR_CALLBACK_TWICE"
};

static const CU_TestFunc gTestsArr[] =
{
    test_cmdc_set_nullCallback,
    test_cmdc_set_before_init,
    test_cmdc_unset_after_term,
    test_cmdc_unset_beforeInit,
    test_cmdc_unset_withoutset,
    test_cmdc_set_unset,
    test_cmdc_set_twice,
    test_cmdc_set_unsetTwice
};

CU_ErrorCode test_v2_cmdc_add_test_suite_set_unset_monitor_callback(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_set_unset_monitor_callback"));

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

