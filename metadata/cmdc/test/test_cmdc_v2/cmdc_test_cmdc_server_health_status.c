#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"


static void Cmdc_Test_Cmdc_Server_Running(void);
static void Cmdc_Test_Cmdc_Server_Error(void);

/*Callback for CMDC server Running*/
static void CMDC_Health_Status_Running_Cb(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag);
static void CMDC_Health_Status_Error_Cb(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag);

static void CMDC_Health_Status_Running_Cb(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("CMDC_Health_Status_Running_Cb"));

    CU_ASSERT_EQUAL(127, userTag);
    CU_ASSERT_EQUAL(CMDC_SERVER_STATUS_RUNNING, CMDCServerStatus);

    CMDC_TEST_FUNC_EXIT(0);
}

static void CMDC_Health_Status_Error_Cb(CMDC_API_Server_Status_t  CMDCServerStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("CMDC_Health_Status_Error_Cb"));

    CU_ASSERT_EQUAL(130, userTag);
    CU_ASSERT_EQUAL(CMDC_SERVER_STATUS_ERROR, CMDCServerStatus);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Cmdc_Test_Cmdc_Server_Running(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Client_Handle clientHandle;
    SYSTEMSTRING_Handle handle;
    uint8_t lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639 default_lang;
    uint32_t userTag = 127;

    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Cmdc_Server_Running"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t *)"http://optimus.in.nds.com:8081", strlen((char *)"http://optimus.in.nds.com:8081"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));
    }

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    status = CMDC_API_CMDCServerHealth(clientHandle, CMDC_Health_Status_Running_Cb, userTag);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    sleep(200);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Cmdc_Test_Cmdc_Server_Error(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Client_Handle clientHandle;
    SYSTEMSTRING_Handle handle;
    uint8_t lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639 default_lang;
    uint32_t userTag = 130;

    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Cmdc_Server_Error"));

    cmdc_pb_test_init_all(&clientHandle, &default_lang, "1234", "101");

    if (SYSTEMLANG_MapIso639(lang_buf, &default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t *)"http://invalid.Server", strlen((char *)"http://invalid.Server"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));
    }

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    status = CMDC_API_CMDCServerHealth(clientHandle, CMDC_Health_Status_Error_Cb, userTag);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    sleep(200);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "CMDC HEALTH STATUS SERVER RUNNING",
    "CMDC HEALTH STATUS SERVER ERROR"
};

static const CU_TestFunc gTestsArr[] =
{
    Cmdc_Test_Cmdc_Server_Running,
    Cmdc_Test_Cmdc_Server_Error
};

CU_ErrorCode test_v2_cmdc_test_add_test_suite_CMDCServerHealthAPI(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_test_add_test_suite_CMDCServerHealthAPI"));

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

