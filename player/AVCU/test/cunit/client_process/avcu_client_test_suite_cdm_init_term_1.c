#define AVCU_CDM_CLIENT_TEST

#include "avcu_cdm_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_client_test_suites.h"
#include "systemutil_sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include <semaphore.h>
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
static int avcuClientTestCdm_Init_InitTerm_1(void);
static int avcuClientTestCdm_Term_InitTerm_1(void);

static void avcuClientTestCdm_InitTerm_Once_1_1(void);
static void avcuClientTestCdm_InitTerm_ManyTimes_1_2(void);
static void avcuClientTestCdm_InitTerm_Multiple_1_3(void);
static void avcuClientTestCdm_TermWithoutInit_1_4(void);
static void avcuClientTestCdm_KeySystemsSupported_1_5(void);

typedef enum e_avcuClientTestCdm_Type
{
    e_avcuClientTestCdm_Init_InitTerm_1,
    e_avcuClientTestCdm_Term_InitTerm_1,
    e_avcuClientTestCdm_InitTerm_Once_1_1,
    e_avcuClientTestCdm_InitTerm_ManyTimes_1_2,
    e_avcuClientTestCdm_InitTerm_Multiple_1_3,
    e_avcuClientTestCdm_TermWithoutInit_1_4,
    e_avcuClientTestCdm_KeySystemSupported_1_5
} e_avcuClientTestCdm_Type;

static char *g_avcuClientTestCdm_TestCaseName[] =
{
    "avcuClientTestCdm_Init_InitTerm_1",
    "avcuClientTestCdm_Term_InitTerm_1",
    "avcuClientTestCdm_InitTerm_Once_1_1",
    "avcuClientTestCdm_InitTerm_ManyTimes_1_2",
    "avcuClientTestCdm_InitTerm_Multiple_1_3",
    "avcuClientTestCdm_TermWithoutInit_1_4",
    "avcuClientTestCdm_KeySystemsSupported_1_5",
};
static e_avcuClientTestCdm_Type g_e_avcuClientTestCdm_TestCaseName;
static uint32_t g_avcuClientTestCdm_TestCaseIter;
static char *g_p_avcuClientTestCdm_TestCaseName;

/* Extern */
extern MEMMAN_API_MemoryPoolHandle  *avcu_cdm_client_memory_pool; /* AVCU CDM client memory pool handle */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_CDM_TEST_DECLARE_LOGGING_ID

#define AVCU_CDM_DIAG_SEG_ID                    AVCU_CDM_TEST_LOGGING_ID

#define AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS      20
#define AVCU_CDM_TEST_RUN_INIT_TERM_NUM_TIMES       100

/* We are supporting 2 key systems presently */
#define AVCU_CDM_TEST_KEY_SYSTEM_SUPPORTED_COUNT    1

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuClientTestCdm_TestsArray_InitTerm_1[] = {
    { "[1.1] AVCU-CDM Client Init-Term Once", avcuClientTestCdm_InitTerm_Once_1_1 },
    { "[1.2] AVCU-CDM Client Init-Term Many times", avcuClientTestCdm_InitTerm_ManyTimes_1_2 },
    { "[1.3] AVCU-CDM Client Init-Term Multiple times", avcuClientTestCdm_InitTerm_Multiple_1_3 },
    { "[1.4] AVCU-CDM Client Extra Term", avcuClientTestCdm_TermWithoutInit_1_4 },
    { "[1.5] AVCU-CDM Client Key System Supported", avcuClientTestCdm_KeySystemsSupported_1_5 },
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* ========== AVCU_CDM_API_Init() / AVCU_CDM_API_Term() ========== */
/* init/term only once */
static void avcuClientTestCdm_InitTerm_Once_1_1(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_InitTerm_Once_1_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_InitTerm_Once_1_1);

    //AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

    //AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


static void avcuClientTestCdm_InitTerm_ManyTimes_1_2(void)
{
    SYSTEM_STATUS status;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_InitTerm_ManyTimes_1_2");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_InitTerm_ManyTimes_1_2);

    for(i=0; i<AVCU_CDM_TEST_RUN_INIT_TERM_NUM_TIMES; i++)
    {
        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_InitTerm_ManyTimes_1_2-START: Iter: %d", i) );

        //AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

        //AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_InitTerm_ManyTimes_1_2-END  : Iter: %d", i) );
    }

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


/* init/term multiple times */
static void avcuClientTestCdm_InitTerm_Multiple_1_3(void)
{
    SYSTEM_STATUS status;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_InitTerm_Multiple_1_3");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_InitTerm_Multiple_1_3);

    //AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    /* init n times */
    for(i=0; i< AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS; i++)
    {
        g_avcuClientTestCdm_TestCaseIter = i;

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_InitTerm_Multiple_1_3-START: Iter: %d", i) );

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);
    }

    /* term n times */
    for(i=0; i< AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS; i++)
    {
        g_avcuClientTestCdm_TestCaseIter = i;

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_InitTerm_Multiple_1_3-END  : Iter: %d", i) );
    }

    //AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

/* term without doing init */
static void avcuClientTestCdm_TermWithoutInit_1_4(void)
{
    SYSTEM_STATUS status;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_TermWithoutInit_1_4");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_TermWithoutInit_1_4);

    //AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    for(i=0; i< AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS; i++)
    {
        g_avcuClientTestCdm_TestCaseIter = i;

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_TermWithoutInit_1_4-START/END: Iter: %d", i) );

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_ERROR);
    }

    //AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_ERROR);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


/* Test key systems supported */
static void avcuClientTestCdm_KeySystemsSupported_1_5(void)
{
    SYSTEM_STATUS status;
    uint32_t NbKeySystemsSupported=0;
    uint32_t idxKeySystemSupported=0;
    SYSTEMSTRING_Handle sKeySystemHandle;
    uint32_t keySystemSupportedNameLen=0;
    uint32_t keySystemSupportedNameExpectedLen=0;
    uint8_t  keySystemSupportedName[AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_MAX_LENGTH];
    const char *avcuClientTestCdm_KeySystemSupported[AVCU_CDM_TEST_KEY_SYSTEM_SUPPORTED_COUNT] =
    {
        "org.w3.clearkey"
#if 0
        "com.microsoft.playready"
#endif        
    };

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_KeySystemsSupported_1_5");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_KeySystemSupported_1_5);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    /* 1. Test with valid params */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_GetNumberKeySystemsSupported(&NbKeySystemsSupported), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_CHECK_TRUE(NbKeySystemsSupported == AVCU_CDM_TEST_KEY_SYSTEM_SUPPORTED_COUNT);

    for(idxKeySystemSupported=0; idxKeySystemSupported < NbKeySystemsSupported; idxKeySystemSupported++)
    {
        /* Call into AVCU-CDM to get key system supported */
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_GetKeySystemByIndex(idxKeySystemSupported, &sKeySystemHandle), AVCU_CDM_API_STATUS_OK);

        /* Cvt from systemstring to char */
        AVCU_CDM_TEST_TRY_STRICT(SYSTEMSTRING_GetBytes(sKeySystemHandle,
                                                      SYSTEMSTRING_ENCODING_ISO_8859_1,
                                                      AVCU_CDM_KEY_SYSTEM_SUPPORTED_NAME_MAX_LENGTH,
                                                      &keySystemSupportedNameLen,
                                                      keySystemSupportedName), SYSTEMSTRING_STATUS_OK);

        /* null terminate it, as systemstring does not null terminate it */
        keySystemSupportedName[keySystemSupportedNameLen] = '\0';

        keySystemSupportedNameExpectedLen = strlen(avcuClientTestCdm_KeySystemSupported[idxKeySystemSupported]);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("idx: %d, len_rcd: %d, len_exp: %d, key_rcd: '%s', key_exp: '%s'",
                            idxKeySystemSupported,
                            keySystemSupportedNameExpectedLen,
                            keySystemSupportedNameLen,
                            keySystemSupportedName,
                            avcuClientTestCdm_KeySystemSupported[idxKeySystemSupported]));

        /* Check if we received the key system as expected */
        AVCU_CDM_CHECK_TRUE(keySystemSupportedNameLen == keySystemSupportedNameExpectedLen);
        AVCU_CDM_CHECK_TRUE(!strncmp((const char *)keySystemSupportedName, avcuClientTestCdm_KeySystemSupported[idxKeySystemSupported], keySystemSupportedNameLen));
    }


    /* 2. Test with invalid params */
    /* 2a. Invalid index */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_GetKeySystemByIndex((AVCU_CDM_TEST_KEY_SYSTEM_SUPPORTED_COUNT+1), &sKeySystemHandle), AVCU_CDM_API_STATUS_ERROR);

    /* 2b. Invalid count */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_GetNumberKeySystemsSupported(NULL), AVCU_CDM_API_STATUS_ERROR);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_cdm_init_term_1(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestCdm_Init_InitTerm_1, avcuClientTestCdm_Term_InitTerm_1);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuClientTestCdm_TestsArray_InitTerm_1)/sizeof(avcuClientTestCdm_TestsArray_InitTerm_1[0])); i++)
        {
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_InitTerm_1[i].pName, avcuClientTestCdm_TestsArray_InitTerm_1[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_InitTerm_1[testNumber].pName, avcuClientTestCdm_TestsArray_InitTerm_1[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestCdm_Init_InitTerm_1(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestCdm_Term_InitTerm_1(void)
{
    return 0; /* SUCCESS */
}

/* ==================== Helper Functions ============= */


