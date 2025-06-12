#include "avcu_test_common_cdm.h"
#include "avcu_client_test_suites.h"
#include "systemutil_sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>
#include <contiguousmemory.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <cmmapper.h>
#include "system_stream_types.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuClientTestSuiteInit_cdm_0(void);
static int avcuClientTestSuiteCleanup_cdm_0(void);

static void avcuClientTestCdm_StartLogging_0_0(void);
static void avcuClientTestCdm_StopLogging_0_1(void);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_CDM_TEST_DEFINE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_cdm[] = {
    { "[0.0] AVCU CDM Client Test Start Logging", avcuClientTestCdm_StartLogging_0_0 },
    { "[0.1] AVCU CDM Client Test Stop Logging", avcuClientTestCdm_StopLogging_0_1 },
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
static void avcuClientTestCdm_StartLogging_0_0(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_StartLogging_0_0");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LoggingId);

    AVCU_CDM_TEST_TRY_S(AVCU_CDM_TEST_REGISTER_LOGGING_ID());

    AVCU_CDM_TEST_TRY_S(AVCU_CDM_TEST_SET_TRACE_SETTINGS());

    E_EXIT:

    return;
}

static void avcuClientTestCdm_StopLogging_0_1(void)
{
    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_StopLogging_0_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LoggingId);

    CU_ASSERT(true);

    return;
}




/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_cdm_0(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestSuiteInit_cdm_0, avcuClientTestSuiteCleanup_cdm_0);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_cdm)/sizeof(avcuTestSuiteTestsArray_cdm[0])); i++)
        {
            CU_add_test(pSuite, avcuTestSuiteTestsArray_cdm[i].pName, avcuTestSuiteTestsArray_cdm[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_cdm[testNumber].pName, avcuTestSuiteTestsArray_cdm[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestSuiteInit_cdm_0(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestSuiteCleanup_cdm_0(void)
{
    return 0; /* SUCCESS */
}

