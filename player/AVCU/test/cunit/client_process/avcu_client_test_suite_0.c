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
#include "systemutil_thread.h"



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuClientTestSuiteInit_0(void);
static int avcuClientTestSuiteCleanup_0(void);

static void avcuClientTest0_0(void);
static void avcuClientTest0_99(void);


/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DECLARE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_0[] = {
    { "[0.0] avcu client init test process", avcuClientTest0_0 },
    { "[0.99] avcu client term test process", avcuClientTest0_99}
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void avcuClientTest0_0(void)
{
    DIAG_DECLARE_FUNCTION("avcuClientTest0_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(SYSTEMUTIL_THR_Init());

    AVCU_TEST_TRY(SYSTEMUTIL_THR_SetProcessName("client_process", strlen("client_process")));

    AVCU_TEST_TRY(SYSTEMLOCATOR_Init());

    AVCU_TEST_TRY(AVCU_API_Init());

    AVCU_TEST_TRY(AVCU_TEST_REGISTER_LOGGING_ID());
    AVCU_TEST_TRY(AVCU_TEST_SET_TRACE_SETTINGS());
E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


static void avcuClientTest0_99(void)
{
    DIAG_DECLARE_FUNCTION("avcuClientTest0_99");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_Term());
E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}


/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_0(const char *suiteName, int numOfTests, ...)
{
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestSuiteInit_0, avcuClientTestSuiteCleanup_0);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_0)/sizeof(avcuTestSuiteTestsArray_0[0])); i++)
        {
            CU_add_test(pSuite, avcuTestSuiteTestsArray_0[i].pName, avcuTestSuiteTestsArray_0[i].pTestFunc);
	}
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_0[testNumber].pName, avcuTestSuiteTestsArray_0[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestSuiteInit_0(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestSuiteCleanup_0(void)
{
    return 0; /* SUCCESS */
}
