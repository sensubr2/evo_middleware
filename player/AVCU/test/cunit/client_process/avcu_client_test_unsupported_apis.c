#include "avcu_test_common.h"
#include "avcu_client_test_suites.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuClientTestSuiteInit(void);
static int avcuClientTestSuiteCleanup(void);

static void avcuClientTestUnSupportedAPIs(void);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray[] = {
    { "[1.0] Test Unsupported AVCU APIs", avcuClientTestUnSupportedAPIs }
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void avcuClientTestUnSupportedAPIs(void)
{
    AVCU_API_CONTEXT_HANDLE contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    AVCU_API_TIME_STAMP pos = AVCU_API_TIME_STAMP_ILLEGAL;
    AVCU_API_SEEK_DIRECTION direction = AVCU_API_SEEK_DIRECTION_UNDEF;
    AVCU_API_PARAM_USER_DATA data = NULL;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC err_notify_func;
    AVCU_API_PARAM_ERROR_NOTIFY_FUNC_EX err_notify_func_ex;
    AVCU_API_PARAM_FILE_SIZE file_size = 0U;
    AVCU_API_PARAM_FILE_DURATION file_duration = 0U;
    AVCU_API_STREAM_ID streamId = AVCU_API_STREAM_ID_ILLEGAL;
    AVCU_API_TIME_OFFSET offset = 0;

    DIAG_DECLARE_FUNCTION("avcuClientTestUnSupportedAPIs");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_CreateContext(NULL, NULL, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_StallContext(contextHandle, true), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_HaltContext(contextHandle, false), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_DestroyContext(contextHandle), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_ReadStreamInfo(contextHandle, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_FreeStreamInfo(contextHandle, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SelectStreamInfo(contextHandle, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_GetCurrentFrame(contextHandle, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_AdvanceFrame(contextHandle), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_Seek(contextHandle, pos, direction), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetStreamOffset(contextHandle, streamId, offset), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_GetDuration(contextHandle, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_InitParameterBag(NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagPcmMimeType(NULL, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagAdditionalInfo(NULL, NULL), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagUserData(NULL, data), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagErrNotifyFunc(NULL, err_notify_func), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagErrNotifyFuncEx(NULL, err_notify_func_ex), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagFileSize(NULL, file_size), AVCU_API_STATUS_NOT_SUPPORTED);

    AVCU_TEST_FAILURE_CHECK(AVCU_API_SetParameterBagFileDuration(NULL, file_duration), AVCU_API_STATUS_NOT_SUPPORTED);
E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
    return;

}

/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_UnSupportedAPIs(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestSuiteInit, avcuClientTestSuiteCleanup);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray)/sizeof(avcuTestSuiteTestsArray[0])); i++)
        {
            CU_add_test(pSuite, avcuTestSuiteTestsArray[i].pName, avcuTestSuiteTestsArray[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray[testNumber].pName, avcuTestSuiteTestsArray[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestSuiteInit(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestSuiteCleanup(void)
{
    return 0; /* SUCCESS */
}
