#define AVCU_CDM_CLIENT_TEST

#include "avcu_test_common_cdm.h"
#include "avcu_client_test_decrypters_common_cdm.h"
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

#define AUDIO_STREAM_ID  (5U)
#define VIDEO_STREAM_ID  (9U)

#define AVCU_CDM_DIAG_SEG_ID                    AVCU_CDM_TEST_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int avcuClientTestCdm_Init_CreateDestroyDecrypter_2(void);
static int avcuClientTestCdm_Term_CreateDestroyDecrypter_2(void);

static void avcuClientTestCdm_CreateDestroyInstance_Once_2_1(void);
static void avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2(void);
static void avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3(void);
static void avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4(void);
static void avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1(void);
static void avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2(void);
static void avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3(void);
static void avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4(void);
#ifdef CDM_ENABLE_VGCDRM
static void avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1(void);
#endif
static void avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1(void);

typedef enum e_avcuClientTestCdm_Type
{
    e_avcuClientTestCdm_CreateDestroyInstance_Once_2_1,
    e_avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2,
    e_avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3,
    e_avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4,
    e_avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1,
    e_avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2,
    e_avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3,
    e_avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4,
#ifdef CDM_ENABLE_VGCDRM
    e_avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1,
#endif    
    e_avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1
} e_avcuClientTestCdm_Type;

static char *g_avcuClientTestCdm_TestCaseName[] =
{
    "avcuClientTestCdm_CreateDestroyInstance_Once_2_1",
    "avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2",
    "avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3",
    "avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4",
    "avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1",
    "avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2",
    "avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3",
    "avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4",
#ifdef CDM_ENABLE_VGCDRM
    "avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1",
#endif
    "avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1"
};

static e_avcuClientTestCdm_Type g_e_avcuClientTestCdm_TestCaseName;
static uint32_t g_avcuClientTestCdm_TestCaseIter;
static char *g_p_avcuClientTestCdm_TestCaseName;
static void avcuClientTestCdm_InstanceCallback (AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                               SYSTEM_EXCEPTION_Type exception,
                                               SYSTEMOBJECT_HANDLE objectHandle);

/* Extern */
extern MEMMAN_API_MemoryPoolHandle  *avcu_cdm_client_memory_pool; /* AVCU CDM client memory pool handle */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_CDM_TEST_DECLARE_LOGGING_ID

#define AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS      20
#define AVCU_CDM_TEST_RUN_CREATE_INSTANCE_NUM_TIMES 100

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[] = {
    { "[2.1] AVCU-CDM Client Create/Destroy Instance Once", avcuClientTestCdm_CreateDestroyInstance_Once_2_1 },
    { "[2.2] AVCU-CDM Client Create Instance Test Fail Once", avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2 },
    { "[2.3] AVCU-CDM Client Create/Destroy Instance Many times", avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3 },
    { "[2.4] AVCU-CDM Client Create Multiple instances", avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4 },
    { "[3.1] AVCU-CDM Client Create/Destroy Decrypter Instance once", avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1 },
    { "[3.2] AVCU-CDM Client Create/Destroy Decrypter Instance many times", avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2 },
    { "[3.3] AVCU-CDM Client Create Multiple Decrypters", avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3 },
    { "[3.4] AVCU-CDM Client Decrypters Mem Test", avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4 },
#ifdef CDM_ENABLE_VGCDRM
    { "[4.1] AVCU-CDM Client Create/Destroy VGCDRM Decrypter Instance once", avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1 },
#endif /* CDM_ENABLE_VGCDRM */
    { "[5.1] AVCU-CDM Client Create/Destroy PlayReady Decrypter Instance once", avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1 },

};


/* For create Decrypter tests */
/* ========== AVCU_CDM_API_CreateDecrypterInstance() / AVCU_CDM_API_MediaKeyClose() / AVCU_CDM_API_MediaKeyRemove ========== */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void avcuClientTestCdm_InstanceCallback (AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                               SYSTEM_EXCEPTION_Type exception,
                                               SYSTEMOBJECT_HANDLE objectHandle)
{
}

/* ========== AVCU_CDM_API_CreateInstance() / AVCU_CDM_API_DestroyInstance() ========== */
/* init/term instance only once */
static void avcuClientTestCdm_CreateDestroyInstance_Once_2_1(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle = 0;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyInstance_Once_2_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyInstance_Once_2_1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_CHECK_TRUE(CdmInstanceHandle != 0);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);


E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

/* Test Failure for AVCU_CDM_API_CreateInstance() */
static void avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle = 0;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyInstance_TestFail_Once_2_2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_NULL, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_ERROR);

    AVCU_CDM_CHECK_TRUE(CdmInstanceHandle == 0);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);


E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

/* init/term instance many time */
static void avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle = 0;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    for(i=0; i<AVCU_CDM_TEST_RUN_CREATE_INSTANCE_NUM_TIMES; i++)
    {
        g_avcuClientTestCdm_TestCaseIter = i;

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3-START: Iter: %d", i) );

        AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

        AVCU_CDM_CHECK_TRUE(CdmInstanceHandle != 0);

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

        AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_ManyTimes_2_3-END  : Iter: %d", i) );
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}



/* init/term instance multiple times */
static void avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE arrCdmInstanceHandle[AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS] = {0};
    uint32_t i;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    for(i=0; i<AVCU_CDM_TEST_NUM_MULTIPLE_ALLOCATIONS; i++)
    {
        g_avcuClientTestCdm_TestCaseIter = i;

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4-START: Iter: %d", i) );

        status = AVCU_CDM_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &arrCdmInstanceHandle[i], avcuClientTestCdm_InstanceCallback);

        if(i < MAX_NUMBER_OF_CDM_INSTANCES)
        {
            /* should return OK here */
            AVCU_CDM_CHECK_TRUE_DONT_EXIT(status == AVCU_CDM_API_STATUS_OK);
        }
        else
        {
            /* should return fail here */
            AVCU_CDM_CHECK_TRUE_DONT_EXIT(status != AVCU_CDM_API_STATUS_OK);
        }

        if(status != AVCU_CDM_API_STATUS_OK)
        {
            break;
        }

        AVCU_CDM_CHECK_TRUE(arrCdmInstanceHandle[i] != 0);
    }

    while(i>0)
    {
        i--;

        g_avcuClientTestCdm_TestCaseIter = i;

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(arrCdmInstanceHandle[i]), AVCU_CDM_API_STATUS_OK);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_Multiple_2_4-END  : Iter: %d", i) );
    }

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

static void avcuClientTestCdm_AvcuSessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_AvcuSessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);
    DIAG_LOG_PARAMS(AVCU_CDM_TEST_LOGGING_ID, ("sessionHandle=%d event=%d", event.eventType));

    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, 0);
}


/* ========== AVCU_CDM_API_CreateDecrypterInstance() / AVCU_CDM_API_MediaKeyClose() / AVCU_CDM_API_MediaKeyRemove ========== */
/* init/term instance only once */
static void avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle;

    char *      mediaKeySystem  = "org.w3.clearkey";
    char *      initData        = "init data abc \0 def \0 ghi";
    uint32_t    initDataLen     = 25; // 25 characters in above
    char *      appData         = "app data small";
    uint32_t    appDataLen      = strlen(appData);

    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_API_SESSION_HANDLE_ILLEGAL, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

    /* Set valid AVCU session for invalid CDM Instance handle */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(0U, sessionInfo.sessionHandle), AVCU_CDM_API_STATUS_ERROR);

    /* Set valid AVCU session for valid CDM Instance handle */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(CdmInstanceHandle, sessionInfo.sessionHandle), AVCU_CDM_API_STATUS_OK);

    /* Set invalid AVCU session for valid CDM Instance handle */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(CdmInstanceHandle, 0U), AVCU_CDM_API_STATUS_ERROR);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1: H: 0x%x, mks: 0x%x, idata: 0x%x, idatalen: %d, appdata: 0x%x, appdatalen: %d\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen) );

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateDecrypterInstance(CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    (const uint8_t *) appData,
                                                    appDataLen,
                                                    &CdmDecrypterHandle),
                                                    AVCU_CDM_API_STATUS_OK);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_Once_3_1: H: 0x%x, mks: %s, idata: %s, idatalen: %d, appdata: %s, appdatalen: %d, cdmhandle: 0x%x\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen,
                                                    CdmDecrypterHandle) );

    AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);

    /* Set undef AVCU session for valid CDM Instance handle - Reset AVCU session*/
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(CdmInstanceHandle, AVCU_API_SESSION_HANDLE_ILLEGAL), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(SYSTEM_STATUS_IS_OK(status));
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


static void avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle = 0;
    uint32_t mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx = 0;
    SYSTEM_STATUS expected_status;
    bool test_passed=true;
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {  AVCU_API_SESSION_HANDLE_ILLEGAL, 0,
                                                    0,
                                                    0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    for(mediakeysystem_idx = 0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)
    {
        for(appdata_idx = 0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)
        {
            for(initdata_idx = 0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)
            {
                g_avcuClientTestCdm_TestCaseIter = test_case_idx;

                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2-START: Iter: %d", test_case_idx) );

                //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

                AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

                AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(sessionInfo.sessionHandle, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

                AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

                /* main test */
                expected_status = avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(&mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx]);

                status = avcuClientTestCdm_CreateDecrypterInstance(
                    g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,
                    CdmInstanceHandle,
                    mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, 0, expected_status,
                    &mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx],
                    CdmDecrypterHandle,
                    &CdmDecrypterHandle);

                if(status != expected_status)
                {
                    test_passed = false;
                }

                if(SYSTEM_STATUS_IS_OK(status))
                {
                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);
                }

                AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

                AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

                AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

                //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_ManyTimes_3_2-END  : Iter: %d", test_case_idx) );

                test_case_idx++;
            }
        }
    }

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(test_passed);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

/* create multiple decrypters */
static void avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE LastCdmDecrypterHandle = 0;
    uint32_t mediakeysystem_idx, initdata_idx, appdata_idx;
    uint32_t decryp_handle_idx = 0;
    uint32_t test_case_idx = 0;
    int i;
    SYSTEM_STATUS expected_status;
    bool test_passed = true;
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {  AVCU_API_SESSION_HANDLE_ILLEGAL, 0,
                                                    0,
                                                    0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    //#define AVCU_CDM_CDD_ALL_DECRYP_HANDLES               (AVCU_CDM_CDD_NUM_KEYS * AVCU_CDM_CDD_NUM_INITDATA * AVCU_CDM_CDD_NUM_APPDATA)
    #define AVCU_CDM_CDD_ALL_DECRYP_HANDLES                 (MAX_CDM_DECRYPTER_SESSION > 32 ? 32 : MAX_CDM_DECRYPTER_SESSION) /* not enough memory for all too many decrypters, so store upto 32 */
    AVCU_CDM_API_DECRYPTER_HANDLE arrCdmDecrypterHandle[AVCU_CDM_CDD_ALL_DECRYP_HANDLES];

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3);

    for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_ALL_DECRYP_HANDLES; mediakeysystem_idx++)
    {
        arrCdmDecrypterHandle[mediakeysystem_idx]= AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE;
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(sessionInfo.sessionHandle, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

    for(mediakeysystem_idx = 0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)
    {
        for(appdata_idx = 0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)
        {
            for(initdata_idx = 0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)
            {
                g_avcuClientTestCdm_TestCaseIter = test_case_idx;

                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3-START: Iter: %d", test_case_idx) );

                /* main test */
                expected_status = avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(&mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx]);

                status = avcuClientTestCdm_CreateDecrypterInstance(
                    g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,
                    CdmInstanceHandle,
                    mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx, expected_status,
                    &mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx],
                    LastCdmDecrypterHandle,
                    &arrCdmDecrypterHandle[decryp_handle_idx]);

                if(status != expected_status)
                {
                    test_passed = false;
                }

                LastCdmDecrypterHandle = arrCdmDecrypterHandle[decryp_handle_idx];

                if(SYSTEM_STATUS_IS_OK(status))
                {
                    /* set flag in handle for existing decrypter */
                    for(i = decryp_handle_idx;true; i--)
                    {
                        if(arrCdmDecrypterHandle[decryp_handle_idx] == arrCdmDecrypterHandle[i] && i != decryp_handle_idx)
                        {
                            arrCdmDecrypterHandle[i] |= AVCU_CDM_TEST_EXISTS_FLAG;
                        }
                        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("decr: 0x%x", arrCdmDecrypterHandle[i] ) );
                        if(i == 0) break;
                    }

                    /* increment only if decrypter was created successfully */
                    decryp_handle_idx++;

                    if(decryp_handle_idx == AVCU_CDM_CDD_ALL_DECRYP_HANDLES)
                    {
                        g_avcuClientTestCdm_TestCaseIter = test_case_idx - (AVCU_CDM_CDD_ALL_DECRYP_HANDLES - decryp_handle_idx);

                        /* free all decrypters once we reach full capacity */
                        while(decryp_handle_idx)
                        {
                            g_avcuClientTestCdm_TestCaseIter = test_case_idx - (AVCU_CDM_CDD_ALL_DECRYP_HANDLES - decryp_handle_idx);

                            decryp_handle_idx--;
                            DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("decr: 0x%x", arrCdmDecrypterHandle[decryp_handle_idx] ) );

                            if(!(arrCdmDecrypterHandle[decryp_handle_idx] & AVCU_CDM_TEST_EXISTS_FLAG))
                            {
                                AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(arrCdmDecrypterHandle[decryp_handle_idx]), AVCU_CDM_API_STATUS_OK);
                                AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(arrCdmDecrypterHandle[decryp_handle_idx]), AVCU_CDM_API_STATUS_OK);
                            }

                            DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3-END  : Iter: %d", g_avcuClientTestCdm_TestCaseIter) );
                        }

                    }   /* if(decryp_handle_idx == AVCU_CDM_CDD_ALL_DECRYP_HANDLES) */
                }       /* if(SYSTEM_STATUS_IS_OK(status))                          */

                test_case_idx++;

            }           /* for(appdata_idx=0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)                */
        }               /* for(initdata_idx=0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)               */
    }                   /* for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)                   */

    /* free all remaining decrypters */
    while(decryp_handle_idx > 0)
    {
        g_avcuClientTestCdm_TestCaseIter = test_case_idx - (AVCU_CDM_CDD_ALL_DECRYP_HANDLES - decryp_handle_idx);

        decryp_handle_idx--;

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(arrCdmDecrypterHandle[decryp_handle_idx]), AVCU_CDM_API_STATUS_OK);

        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(arrCdmDecrypterHandle[decryp_handle_idx]), AVCU_CDM_API_STATUS_OK);

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyDecrypterInstance_MultipleDecrypters_3_3-END  : Iter: %d", g_avcuClientTestCdm_TestCaseIter) );
    }   /* while(decryp_handle_idx > 0)                             */

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

//    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(test_passed);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

/* init/term instance multiple times */
static void avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4(void)
{
    SYSTEM_STATUS status;
    char *      mediaKeySystem  = "org.w3.clearkey";
    char *      initData        = "init data abc \0 def \0 ghi";
    uint32_t    initDataLen     = 25; // 25 characters in above
    char *      appData         = "app data small";
    uint32_t    appDataLen      = strlen(appData);
    AVCU_CDM_API_INSTANCE_HANDLE arrCdmInstanceHandle[MAX_NUMBER_OF_CDM_INSTANCES] = {};
    AVCU_CDM_API_DECRYPTER_HANDLE arrCdmDecrypterHandle[MAX_NUMBER_OF_CDM_INSTANCES][MAX_CDM_DECRYPTER_SESSION] = {};
    uint32_t cdminstance_idx, decrypter_idx, tot_sessions_idx;
    int i;
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {  AVCU_API_SESSION_HANDLE_ILLEGAL, 0,
                                                    0,
                                                    0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4);

//    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    tot_sessions_idx = 0;
    for(cdminstance_idx=0; cdminstance_idx<MAX_NUMBER_OF_CDM_INSTANCES; cdminstance_idx++)
    {
        g_avcuClientTestCdm_TestCaseIter = cdminstance_idx;

        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4-START: Iter: %d", cdminstance_idx) );

        status = AVCU_CDM_API_CreateInstance(sessionInfo.sessionHandle, &arrCdmInstanceHandle[cdminstance_idx], avcuClientTestCdm_InstanceCallback);

        /* should return OK here */
        AVCU_CDM_CHECK_TRUE_DONT_EXIT(status == AVCU_CDM_API_STATUS_OK);

        if(status != AVCU_CDM_API_STATUS_OK)
        {
            break;
        }

        AVCU_CDM_CHECK_TRUE(arrCdmInstanceHandle[cdminstance_idx] != 0);

        for(decrypter_idx=0; decrypter_idx<MAX_CDM_DECRYPTER_SESSION; decrypter_idx++)
        {
            DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4-CreateDecrypter: Iter: %d, %d, %d", tot_sessions_idx, cdminstance_idx, decrypter_idx ));

            tot_sessions_idx++;

            AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT(AVCU_CDM_API_CreateDecrypterInstance(arrCdmInstanceHandle[cdminstance_idx],
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    (const uint8_t *) appData,
                                                    appDataLen,
                                                    &arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx]),
                                                    AVCU_CDM_API_STATUS_OK);

            AVCU_CDM_CHECK_TRUE_DONT_EXIT(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx] != 0);

            /* set flag in handle for existing decrypter */
            for(i = decrypter_idx;; i--)
            {
                if(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx] == arrCdmDecrypterHandle[cdminstance_idx][i] && i != decrypter_idx)
                {
                    arrCdmDecrypterHandle[cdminstance_idx][i] |= AVCU_CDM_TEST_EXISTS_FLAG;
                }
                if(i == 0) break;
            }

            if((status != AVCU_CDM_API_STATUS_OK) || (arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx] == 0) )
            {
                goto CLEANUP;
            }

        }
    }

CLEANUP:
    tot_sessions_idx = 0;
    for(cdminstance_idx=0; cdminstance_idx<MAX_NUMBER_OF_CDM_INSTANCES; cdminstance_idx++)
    {
        for(decrypter_idx=0; decrypter_idx<MAX_CDM_DECRYPTER_SESSION; decrypter_idx++)
        {
            DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4-DestroyDecrypter: Iter: %d, %d, %d", tot_sessions_idx, cdminstance_idx, decrypter_idx ));
            tot_sessions_idx++;

            if(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx])
            {
                if(!(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx] & AVCU_CDM_TEST_EXISTS_FLAG))
                {
                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx]), AVCU_CDM_API_STATUS_OK);
                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(arrCdmDecrypterHandle[cdminstance_idx][decrypter_idx]), AVCU_CDM_API_STATUS_OK);
                }
            }
        }
        if(arrCdmInstanceHandle[cdminstance_idx])
        {
            AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(arrCdmInstanceHandle[cdminstance_idx]), AVCU_CDM_API_STATUS_OK);
            DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyInstance_MemTest_3_4-END  : Iter: %d", cdminstance_idx) );
        }
    }

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

//    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(SYSTEM_STATUS_IS_OK(status));
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

#ifdef CDM_ENABLE_VGCDRM
static void avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle;

    char *      mediaKeySystem  = "VGCDRM";
    char *      initData        = "init data abc \0 def \0 ghi";
    uint32_t    initDataLen     = 25; // 25 characters in above
    char *      appData         = "app data small";
    uint32_t    appDataLen      = strlen(appData);

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyVGCDRMDecrypterInstance_Once_4_1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("H: 0x%x, mks: 0x%x, idata: 0x%x, idatalen: %d, appdata: 0x%x, appdatalen: %d\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen) );

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateDecrypterInstance(CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    (const uint8_t *) appData,
                                                    appDataLen,
                                                    &CdmDecrypterHandle),
                                                    AVCU_CDM_API_STATUS_OK);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("H: 0x%x, mks: %s, idata: %s, idatalen: %d, appdata: %s, appdatalen: %d, cdmhandle: 0x%x\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen,
                                                    CdmDecrypterHandle) );

    AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(status == AVCU_CDM_API_STATUS_OK);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}
#endif

/* ========== AVCU_CDM_API_CreateDecrypterInstance() / AVCU_CDM_API_MediaKeyClose() / AVCU_CDM_API_MediaKeyRemove ========== */
/* init/term instance only once */
static void avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle;

    char *      mediaKeySystem  = "com.microsoft.playready";
    char *      initData        = "init data abc \0 def \0 ghi";
    uint32_t    initDataLen     = 25; // 25 characters in above
    char *      appData         = "app data small";
    uint32_t    appDataLen      = strlen(appData);

    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(AVCU_API_SESSION_HANDLE_ILLEGAL, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

    /* Set valid AVCU session for valid CDM Instance handle */
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(CdmInstanceHandle, sessionInfo.sessionHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1: H: 0x%x, mks: 0x%x, idata: 0x%x, idatalen: %d, appdata: 0x%x, appdatalen: %d\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen) );

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateDecrypterInstance(CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    (const uint8_t *) appData,
                                                    appDataLen,
                                                    &CdmDecrypterHandle),
                                                    AVCU_CDM_API_STATUS_OK);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_CreateDestroyPlayReadyDecrypterInstance_Once_5_1: H: 0x%x, mks: %s, idata: %s, idatalen: %d, appdata: %s, appdatalen: %d, cdmhandle: 0x%x\n",
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) mediaKeySystem,
                                                    (const uint8_t *) initData,
                                                    initDataLen,
                                                    appData,
                                                    appDataLen,
                                                    CdmDecrypterHandle) );

    AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);

    /* Set undef AVCU session for valid CDM Instance handle - Reset AVCU session*/
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_SetAVCUSession(CdmInstanceHandle, AVCU_API_SESSION_HANDLE_ILLEGAL), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(SYSTEM_STATUS_IS_OK(status));
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}


/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_cdm_create_destroy_decrypter_2(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestCdm_Init_CreateDestroyDecrypter_2, avcuClientTestCdm_Term_CreateDestroyDecrypter_2);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2)/sizeof(avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[0])); i++)
        {
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[i].pName, avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[testNumber].pName, avcuClientTestCdm_TestsArray_CreateDestroyDecrypter_2[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestCdm_Init_CreateDestroyDecrypter_2(void)
{
    avcuTestCdm_UpdateStringLengths();

    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestCdm_Term_CreateDestroyDecrypter_2(void)
{
    return 0; /* SUCCESS */
}

/* ==================== Helper Functions ============= */


