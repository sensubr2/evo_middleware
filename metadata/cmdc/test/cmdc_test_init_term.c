#include "cmdc_test.h"
#include "cmdc_test_init_term.h"
#include "cmdc_api.h"
#include "CUnit.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


static void test_cmdc_init_term(void);
static void test_cmdc_init_twice(void);
static void test_cmdc_term_noInit(void);
static void test_cmdc_init_termTwice(void);
static void test_cmdc_multiple_init_term(void);



void test_cmdc_init_term_cunit(void)
{
    test_cmdc_init_term();
}

void test_cmdc_init_twice_cunit(void)
{
    test_cmdc_init_twice();
}

void test_cmdc_term_noInit_cunit(void)
{
    test_cmdc_term_noInit();
}

void test_cmdc_init_termTwice_cunit(void)
{
    test_cmdc_init_termTwice();
}

void test_cmdc_multiple_init_term_cunit(void)
{
    test_cmdc_multiple_init_term();
}

static void test_cmdc_init_term(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_init_term"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_INIT success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_init_twice(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_init_twice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_INIT success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_INIT success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_term_noInit(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_term_noInit"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate failed"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_init_termTwice(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_init_termTwice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_multiple_init_term(void)
{
    SYSTEM_STATUS status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_multiple_init_term"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

