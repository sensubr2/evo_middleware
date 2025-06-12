#include "avcu_test_common_cdm.h"
#include "avcu_test_suites.h"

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
#include <pthread.h>
#include <fcntl.h>
#include <spawn.h>

#include "avcu_cdm_api.h"
#include "avcu_cdm_test_common.hpp"




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuTestSuiteInit_cdm(void);
static int avcuTestSuiteCleanup_cdm(void);
static void avcuTestCdm_VgcSetUnsetKey(void);
static void avcuTestCdm_Decrypter(void);
#if 0
static void avcuTestCdm_0(void);
static void avcuTestCdm_Session(void);
static void avcuTestCdm_FSM(void);
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DECLARE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_legacy[] = {
    { "[5.0] CDM Test Vgc Set/Unset Key", avcuTestCdm_VgcSetUnsetKey },
    { "[5.1] CDM Test Decrypter", avcuTestCdm_Decrypter }
#if 0
    ,
    { "[5.1] CDM Test Start",   avcuTestCdm_0 },
    { "[5.2] CDM Test Session", avcuTestCdm_Session },
    { "[5.3] CDM Test FSM", avcuTestCdm_FSM }
#endif
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
#if 0
static void avcuTestCdm_0(void)
{
    DIAG_DECLARE_FUNCTION("avcuTestCdm_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    CU_ASSERT(true);

    return;
}


static void avcuTestCdm_Session(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTestCdm_Session");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    status = Test_CdmClearKeySession();
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = Test_CdmPlayReadySession();
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));



    return;
}


static void avcuTestCdm_FSM(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTestCdm_FSM");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    status = Test_CdmFSM();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));


    return;
}
#endif

static void avcuTestCdm_VgcSetUnsetKey(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("avcuTestCdm_VgcSetUnsetKey");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    status = Test_CdmVgcSetUnsetKey();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));



    return;

}


static void avcuTestCdm_Decrypter(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("avcuTestCdm_Decrypter");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    status = Test_CdmDecrypter();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));



    return;

}

/*===========================================================================*/
void AVCU_TEST_addSuite_cdm(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_cdm, avcuTestSuiteCleanup_cdm);

    if (numOfTests == -1){
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_legacy)/sizeof(avcuTestSuiteTestsArray_legacy[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_legacy[i].pName, avcuTestSuiteTestsArray_legacy[i].pTestFunc);
        }
    }
    else{
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++){
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_legacy[testNumber].pName, avcuTestSuiteTestsArray_legacy[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuTestSuiteInit_cdm(void)
{
    avcuTestCdm_UpdateStringLengths();

    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_cdm(void)
{
    return 0; /* SUCCESS */
}




