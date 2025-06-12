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
static int avcuClientTestCdm_Init_GenerateKey_3(void);
static int avcuClientTestCdm_Term_GenerateKey_3(void);

static void avcuClientTestCdm_RunMediaKey_ManyTimes_4_1(void);
static void avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2(void);

static SYSTEM_STATUS avcuClientTestCdm_Init_DecrypterData(void);

static SYSTEM_STATUS avcuClientTestCdm_Term_DecrypterData(void);

static SYSTEM_STATUS avcuClientTestCdm_FindIdxFromDecrypterHandle(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, uint32_t *p_idx);

typedef enum e_avcuClientTestCdm_Type
{
    e_avcuClientTestCdm_RunMediaKey_ManyTimes_4_1,
    e_avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2
} e_avcuClientTestCdm_Type;

static char *g_avcuClientTestCdm_TestCaseName[] =
{
    "avcuClientTestCdm_RunMediaKey_ManyTimes_4_1",
    "avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2"
};
static e_avcuClientTestCdm_Type g_e_avcuClientTestCdm_TestCaseName;
static uint32_t g_avcuClientTestCdm_TestCaseIter;
static char *g_p_avcuClientTestCdm_TestCaseName;
static uint32_t *g_userData = (uint32_t *) 0xAABBCCDD;

static void avcuClientTestCdm_GenerateKey_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen);

static void avcuClientTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen);
static void avcuClientTestCdm_InstanceCallback (AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                               SYSTEM_EXCEPTION_Type exception,
                                               SYSTEMOBJECT_HANDLE objectHandle);

/* Extern */
extern MEMMAN_API_MemoryPoolHandle  *avcu_cdm_client_memory_pool; /* AVCU CDM client memory pool handle */

typedef struct
{
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle;
    SYSTEMUTIL_SYNC_Sem_t sem_generatekey;
    SYSTEMUTIL_SYNC_Sem_t sem_keyupdate;
    AVCU_CDM_API_EventType expected_event_generatekey;
    AVCU_CDM_API_EventType expected_event_keyupdate;
    uint32_t               expected_sz_generatekey;
    char *                 expected_data_generatekey;
    uint32_t               mkupdt_len;
    char *                 mkupdt_data;
    bool                   already_processed;
    bool                   duplicate_decrypter;
} AVCU_CDM_TEST_DECRYPTER_DATA;

// In GenerateKey (media key run), mw will only return license_request for keys which are not yet available
// in its keytable database. If kid has already been processed by an earlier decrypter, then that won't be sent to client.
// This means, we need to take care in which order GenerateKey is being called for different decrypters.
// We are not supporting all the combinations in the test code yet, and just using a fixed pattern of known order.
// Hence, we are using initdataidx instead of using max_cdm_decrypter_session
//#define AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION              ((MAX_CDM_DECRYPTER_SESSION <= 16) ? MAX_CDM_DECRYPTER_SESSION : 16) /* max 16 at a time to save memory */
#define AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION                AVCU_CDM_CDD_NUM_INITDATA

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuClientTestCdm_TestsArray_GenerateKey_3[] = {
    { "[4.1] AVCU-CDM Client Generate Key/Update One at a time", avcuClientTestCdm_RunMediaKey_ManyTimes_4_1 },
    { "[4.2] AVCU-CDM Client Generate Key/Update Multiple keys active", avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2 },
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_CDM_TEST_DECLARE_LOGGING_ID

static AVCU_CDM_TEST_DECRYPTER_DATA decrypter_data_s[AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION];

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
static void avcuClientTestCdm_InstanceCallback (AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                               SYSTEM_EXCEPTION_Type exception,
                                               SYSTEMOBJECT_HANDLE objectHandle)
{
}

/* Helper functions */
static SYSTEM_STATUS avcuClientTestCdm_Init_DecrypterData(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t decryp_handle_idx;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_Init_DecrypterData");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    for(decryp_handle_idx=0; decryp_handle_idx<AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION; decryp_handle_idx++)
    {
        decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle = AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE;
        decrypter_data_s[decryp_handle_idx].expected_event_generatekey = AVCU_CDM_API_EventType_UNDEF;
        decrypter_data_s[decryp_handle_idx].expected_event_keyupdate = AVCU_CDM_API_EventType_UNDEF;
        decrypter_data_s[decryp_handle_idx].expected_sz_generatekey = 0;
        decrypter_data_s[decryp_handle_idx].expected_data_generatekey = NULL;
        decrypter_data_s[decryp_handle_idx].mkupdt_len          = 0U;
        decrypter_data_s[decryp_handle_idx].mkupdt_data         = NULL;
        decrypter_data_s[decryp_handle_idx].already_processed   = false;
        decrypter_data_s[decryp_handle_idx].duplicate_decrypter = false;

        AVCU_CDM_TEST_TRY_STRICT( SYSTEMUTIL_SYNC_SemInit(&decrypter_data_s[decryp_handle_idx].sem_generatekey, false, 0U), SYSTEMUTIL_STATUS_OK );
        AVCU_CDM_TEST_TRY_STRICT( SYSTEMUTIL_SYNC_SemInit(&decrypter_data_s[decryp_handle_idx].sem_keyupdate, false, 0U), SYSTEMUTIL_STATUS_OK );
    }

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
    return status;
}


static SYSTEM_STATUS avcuClientTestCdm_Term_DecrypterData(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t decryp_handle_idx;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_Term_DecrypterData");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    for(decryp_handle_idx=0; decryp_handle_idx<AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION; decryp_handle_idx++)
    {
        decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle = AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE;
        decrypter_data_s[decryp_handle_idx].expected_event_generatekey = AVCU_CDM_API_EventType_UNDEF;
        decrypter_data_s[decryp_handle_idx].expected_event_keyupdate = AVCU_CDM_API_EventType_UNDEF;
        decrypter_data_s[decryp_handle_idx].expected_sz_generatekey = 0;
        decrypter_data_s[decryp_handle_idx].expected_data_generatekey = NULL;
        decrypter_data_s[decryp_handle_idx].mkupdt_len          = 0U;
        decrypter_data_s[decryp_handle_idx].mkupdt_data         = NULL;
        decrypter_data_s[decryp_handle_idx].already_processed   = false;
        decrypter_data_s[decryp_handle_idx].duplicate_decrypter = false;
        AVCU_CDM_TEST_TRY_STRICT( SYSTEMUTIL_SYNC_SemDestroy(&decrypter_data_s[decryp_handle_idx].sem_generatekey), SYSTEMUTIL_STATUS_OK );
        AVCU_CDM_TEST_TRY_STRICT( SYSTEMUTIL_SYNC_SemDestroy(&decrypter_data_s[decryp_handle_idx].sem_keyupdate), SYSTEMUTIL_STATUS_OK );
    }

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
    return status;
}

static SYSTEM_STATUS avcuClientTestCdm_FindIdxFromDecrypterHandle(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle, uint32_t *p_idx)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;
    uint32_t decryp_handle_idx;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_FindIdxFromDecrypterHandle");
    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    /* we don't want to look for invalid decrypter handle */
    if(cdmDecrypterHandle != AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE)
    {
        for(decryp_handle_idx=0; decryp_handle_idx<AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION; decryp_handle_idx++)
        {
            if((decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle == cdmDecrypterHandle) &&
               (decrypter_data_s[decryp_handle_idx].already_processed == false))
            {
                decrypter_data_s[decryp_handle_idx].already_processed = true;
                *p_idx = decryp_handle_idx;
                status = AVCU_CDM_API_STATUS_OK;
                break;
            }
        }
    }

    if(status != AVCU_CDM_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_FindIdxFromDecrypterHandle(): CdmDecrypterHandle: 0x%x not found!",
            cdmDecrypterHandle) );
    }

    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);

    return status;
}


static void avcuClientTestCdm_GenerateKey_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    SYSTEM_STATUS status;
    uint32_t decryp_handle_idx;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_GenerateKey_CB");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_GenerateKey_CB(): CdmDecrypterHandle: 0x%x, evt: %d, licsz: %d, lic: \"%s\"",
        cdmDecrypterHandle, eventType, licenseRequestLen, licenseRequestData) );

    AVCU_CDM_TEST_TRY(avcuClientTestCdm_FindIdxFromDecrypterHandle(cdmDecrypterHandle, &decryp_handle_idx));

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_GenerateKey_CB(): CdmDecrypterHandle: 0x%x, decryp_handle_idx: %d\n",
        cdmDecrypterHandle, decryp_handle_idx) );

    /* Check the received userData pointer as same as the one when sent */
    AVCU_CDM_CHECK_TRUE(userData == g_userData);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_GenerateKey_CB(): CdmDecrypterHandle: 0x%x, evt: %d, licsz: %d, exp_licsz: %d, lic: \"%s\", exp_lic: \"%s\"",
        cdmDecrypterHandle, eventType,
        licenseRequestLen, decrypter_data_s[decryp_handle_idx].expected_sz_generatekey,
        licenseRequestData, decrypter_data_s[decryp_handle_idx].expected_data_generatekey) );

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID,("expected %s", decrypter_data_s[decryp_handle_idx].expected_data_generatekey));
    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("=1=> GenerateKey_CB: RECEIVED_EVENT: idx: %d, %u expected: %u", decryp_handle_idx, eventType,  decrypter_data_s[decryp_handle_idx].expected_event_generatekey) );

    AVCU_CDM_CHECK_TRUE_DONT_EXIT(decrypter_data_s[decryp_handle_idx].expected_sz_generatekey == licenseRequestLen );
    AVCU_CDM_CHECK_TRUE_DONT_EXIT((!memcmp(decrypter_data_s[decryp_handle_idx].expected_data_generatekey, licenseRequestData, licenseRequestLen)) );

    AVCU_CDM_TEST_TRY_STRICT(SYSTEMUTIL_SYNC_SemPost(&decrypter_data_s[decryp_handle_idx].sem_generatekey), SYSTEMUTIL_STATUS_OK);

    AVCU_CDM_CHECK_TRUE(eventType == decrypter_data_s[decryp_handle_idx].expected_event_generatekey);

    /* No need to send update on KeyError or when license_response length is 0; simply unblock the test */
    if(eventType == AVCU_CDM_API_EventType_KeyError || (decrypter_data_s[decryp_handle_idx].mkupdt_len == 0) )
    {
        /* let the test continue if AVCU_CDM_API_MediaKeyUpdate() fails */
        AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT(SYSTEMUTIL_SYNC_SemPost(&decrypter_data_s[decryp_handle_idx].sem_keyupdate), SYSTEMUTIL_STATUS_OK);
    }
    else
    {
        decrypter_data_s[decryp_handle_idx].already_processed = false; // to allow find to be called again (from media key update)

        AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT(AVCU_CDM_API_MediaKeyUpdate(cdmDecrypterHandle,
                    g_userData,
                    avcuClientTestCdm_KeyUpdate_CB,
                    (const uint8_t *) decrypter_data_s[decryp_handle_idx].mkupdt_data,
                    decrypter_data_s[decryp_handle_idx].mkupdt_len), AVCU_CDM_API_STATUS_OK);

        if(status != AVCU_CDM_API_STATUS_OK)
        {
            /* let the test continue if AVCU_CDM_API_MediaKeyUpdate() fails */
            AVCU_CDM_TEST_TRY_STRICT_DONT_EXIT(SYSTEMUTIL_SYNC_SemPost(&decrypter_data_s[decryp_handle_idx].sem_keyupdate), SYSTEMUTIL_STATUS_OK);
        }
    }
E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
}

static void avcuClientTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    SYSTEM_STATUS status;
    uint32_t decryp_handle_idx;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_KeyUpdate_CB");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_TRY(avcuClientTestCdm_FindIdxFromDecrypterHandle(cdmDecrypterHandle, &decryp_handle_idx));

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_KeyUpdate_CB(): CdmDecrypterHandle: 0x%x, decryp_handle_idx: %d\n",
        cdmDecrypterHandle, decryp_handle_idx) );

    /* Check the received userData pointer as same as the one when sent */
    AVCU_CDM_CHECK_TRUE(userData == g_userData);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("=2=> UpdateKey_CB: RECEIVED_EVENT: idx: %d, %u expected: %u", decryp_handle_idx, eventType,  decrypter_data_s[decryp_handle_idx].expected_event_keyupdate) );

    AVCU_CDM_TEST_TRY_STRICT(SYSTEMUTIL_SYNC_SemPost(&decrypter_data_s[decryp_handle_idx].sem_keyupdate), SYSTEMUTIL_STATUS_OK);

    AVCU_CDM_CHECK_TRUE(eventType == decrypter_data_s[decryp_handle_idx].expected_event_keyupdate);

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);

}

static void avcuClientTestCdm_AvcuSessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_AvcuSessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);
    DIAG_LOG_PARAMS(AVCU_CDM_TEST_LOGGING_ID, ("sessionHandle=%d event=%d", event.eventType));

    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, 0);
}

static void avcuClientTestCdm_RunMediaKey_ManyTimes_4_1(void)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS mk_status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle = 0;
    uint32_t mediakeysystem_idx, initdata_idx, appdata_idx;
    uint32_t test_case_idx = 0;
    uint32_t decryp_handle_idx = 0;
    SYSTEM_STATUS expected_status;
    bool test_passed = true;
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {
                                                AVCU_API_SESSION_HANDLE_ILLEGAL, 0,
                                                0,
                                                0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_RunMediaKey_ManyTimes_4_1");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_RunMediaKey_ManyTimes_4_1);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_ManyTimes_4_1: TEST STARTED") );

    AVCU_CDM_TEST_TRY(avcuClientTestCdm_Init_DecrypterData());

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)
    {
        for(appdata_idx=0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)
        {
            for(initdata_idx=0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)
            {
                expected_status = avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(&mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx]);
                if(SYSTEM_STATUS_IS_OK(expected_status))
                {
                    g_avcuClientTestCdm_TestCaseIter = test_case_idx;

                    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_ManyTimes_4_1-START: Iter: %d - %d,%d, %d", test_case_idx, mediakeysystem_idx, appdata_idx, initdata_idx) );

                   // AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);

                    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(sessionInfo.sessionHandle, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

                    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

                    /* run the test only if we expect create decrypter to pass */
                    status = avcuClientTestCdm_CreateDecrypterInstance(
                        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,
                        CdmInstanceHandle,
                        mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx, expected_status,
                        &mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx],
                        CdmDecrypterHandle,
                        &CdmDecrypterHandle);

                    if(status != expected_status)
                    {
                        test_passed = false;
                    }

                    if(SYSTEM_STATUS_IS_OK(status))
                    {
                        /* main test start */
                        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("Bef GenerateKey: mediakeysystem_idx: %d, initdata_idx: %d, appdata_idx: %d, test_case_idx: %d, decryp_handle_idx: %d, CdmDecrypterHandle: 0x%x",
                            mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx, CdmDecrypterHandle) );

                        decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle          = CdmDecrypterHandle;
                        decrypter_data_s[decryp_handle_idx].expected_event_generatekey  = licenseRequestPosNeg_4_1_s[initdata_idx].eventType;
                        decrypter_data_s[decryp_handle_idx].expected_event_keyupdate    = licenseRequestPosNeg_4_1_s[initdata_idx].mkupdt_eventType;
                        decrypter_data_s[decryp_handle_idx].expected_sz_generatekey     = licenseRequestPosNeg_4_1_s[initdata_idx].len;
                        decrypter_data_s[decryp_handle_idx].expected_data_generatekey   = licenseRequestPosNeg_4_1_s[initdata_idx].data;
                        decrypter_data_s[decryp_handle_idx].mkupdt_len                  = licenseRequestPosNeg_4_1_s[initdata_idx].mkupdt_len;
                        decrypter_data_s[decryp_handle_idx].mkupdt_data                 = licenseRequestPosNeg_4_1_s[initdata_idx].mkupdt_data;
                        decrypter_data_s[decryp_handle_idx].already_processed           = false;
                        decrypter_data_s[decryp_handle_idx].duplicate_decrypter         = false;

                        if(generatekey_exp_ret_initdata[initdata_idx] == AVCU_CDM_TEST_PASS)
                        {
                            mk_status = AVCU_CDM_API_STATUS_OK;
                        }
                        else
                        {
                            mk_status = AVCU_CDM_API_STATUS_ERROR;
                        }

                        AVCU_CDM_TEST_TRY_STRICT( AVCU_CDM_API_GenerateKey(CdmDecrypterHandle, g_userData, avcuClientTestCdm_GenerateKey_CB), mk_status );
                        AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&decrypter_data_s[decryp_handle_idx].sem_generatekey, AVCU_CDM_TEST_SEM_TIMEOUT));
                        AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&decrypter_data_s[decryp_handle_idx].sem_keyupdate, AVCU_CDM_TEST_SEM_TIMEOUT));

                        /* main test end */

                        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

                        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(CdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

                        AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

                        /* using single decrypter/key, so don't increment decryp_handle_idx */

                    }   /* if(SYSTEM_STATUS_IS_OK(status))                      */

                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);

                    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

                    //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

                    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_ManyTimes_4_1-END  : Iter: %d", test_case_idx) );

                    /* inc test case idx */
                    test_case_idx++;

                }       /* if(SYSTEM_STATUS_IS_OK(expected_status))             */
            }           /* for(appdata_idx=0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)            */
        }               /* for(initdata_idx=0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)           */
    }                   /* for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)               */

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(test_passed);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
    avcuClientTestCdm_Term_DecrypterData();
}

static void avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2(void)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle = 0;
    uint32_t mediakeysystem_idx, initdata_idx, appdata_idx;
    uint32_t test_case_idx = 0;
    uint32_t decryp_handle_idx = 0;
    SYSTEM_STATUS expected_status;
    bool test_passed = true;
    uint32_t bytes_in_flight=0; /* previous init data + new init data + app data */
    uint32_t bytes_in_cur_msg=0;
    int i;
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    AVCU_API_SESSION_CREATION_INFO sessionInfo = {
                                                AVCU_API_SESSION_HANDLE_ILLEGAL, 0,
                                                0,
                                                0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    AVCU_CDM_TEST_SET_CASE_NAME(e_avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2);

    AVCU_CDM_TEST_TRY(avcuClientTestCdm_Init_DecrypterData());

    //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Init(), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Init(), AVCU_API_STATUS_OK);

    AVCU_CDM_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, avcuClientTestCdm_AvcuSessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 1);

    for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)
    {
        for(appdata_idx=0U; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)
        {
            AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_CreateInstance(sessionInfo.sessionHandle, &CdmInstanceHandle, avcuClientTestCdm_InstanceCallback), AVCU_CDM_API_STATUS_OK);

            AVCU_CDM_MEMPOOL_INIT(avcu_cdm_client_memory_pool, 2);

            for(initdata_idx=0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)
            {
                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2: mediakeysystem_idx=%d,initdata_idx=%d, appdata_idx=%d",
                                mediakeysystem_idx, initdata_idx, appdata_idx));

                expected_status = avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(&mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx]);
                if(SYSTEM_STATUS_IS_OK(expected_status))
                {
                    g_avcuClientTestCdm_TestCaseIter = decryp_handle_idx;

                    bytes_in_cur_msg = mediaKeySystemPosNeg_s[mediakeysystem_idx].len
                                        + initDataPosNeg_s[initdata_idx].len
                                        + appDataPosNeg_s[appdata_idx].len;

                    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2-START: Iter: %d, mem_used: %d, bytes_in_flight: %d, bytes_in_cur_msg: %d",
                        test_case_idx, (bytes_in_flight + bytes_in_cur_msg), bytes_in_flight, bytes_in_cur_msg) );

                    /* run the test only if we expect create decrypter to pass */
                    status = avcuClientTestCdm_CreateDecrypterInstance(
                        g_p_avcuClientTestCdm_TestCaseName, g_avcuClientTestCdm_TestCaseIter,
                        CdmInstanceHandle,
                        mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx, expected_status,
                        &mediaKeySystemPosNeg_s[mediakeysystem_idx], &initDataPosNeg_s[initdata_idx], &appDataPosNeg_s[appdata_idx],
                        CdmDecrypterHandle,
                        &CdmDecrypterHandle);

                    if(status != expected_status)
                    {
                        test_passed = false;
                    }

                    if(SYSTEM_STATUS_IS_OK(status))
                    {
                        /* main test start */
                        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("Bef GenerateKey: mediakeysystem_idx: %d, initdata_idx: %d, appdata_idx: %d, test_case_idx: %d, decryp_handle_idx: %d, CdmDecrypterHandle: 0x%x",
                            mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx, CdmDecrypterHandle) );

                        decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle          = CdmDecrypterHandle;
                        decrypter_data_s[decryp_handle_idx].expected_event_generatekey  = licenseRequestPosNeg_4_2_s[initdata_idx].eventType;

                        decrypter_data_s[decryp_handle_idx].expected_event_keyupdate    = licenseRequestPosNeg_4_2_s[initdata_idx].mkupdt_eventType;
                        decrypter_data_s[decryp_handle_idx].expected_sz_generatekey     = licenseRequestPosNeg_4_2_s[initdata_idx].len;
                        decrypter_data_s[decryp_handle_idx].expected_data_generatekey   = licenseRequestPosNeg_4_2_s[initdata_idx].data;
                        decrypter_data_s[decryp_handle_idx].mkupdt_len                  = licenseRequestPosNeg_4_2_s[initdata_idx].mkupdt_len;
                        decrypter_data_s[decryp_handle_idx].mkupdt_data                 = licenseRequestPosNeg_4_2_s[initdata_idx].mkupdt_data;
                        decrypter_data_s[decryp_handle_idx].already_processed           = false;
                        decrypter_data_s[decryp_handle_idx].duplicate_decrypter         = false;

                        /* check if the new decrypter is duplicate (already exists) */
                        for(i = 0; i<decryp_handle_idx; i++)
                        {
                            if(decrypter_data_s[i].cdmDecrypterHandle == CdmDecrypterHandle)
                            {
                                /* mark as duplicate, so not freed twice */
                                decrypter_data_s[decryp_handle_idx].duplicate_decrypter = true;
                                break;
                            }
                        }

                        bytes_in_flight = decrypter_data_s[decryp_handle_idx].expected_sz_generatekey;
                        AVCU_CDM_TEST_TRY_STRICT( AVCU_CDM_API_GenerateKey(CdmDecrypterHandle, g_userData, avcuClientTestCdm_GenerateKey_CB), AVCU_CDM_API_STATUS_OK );

                        /* increment decryp_handle_idx */
                        decryp_handle_idx++;
                        DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("decryp_handle_idx=%d, max keys in op=%d", decryp_handle_idx, AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION));
                    }   /* if(SYSTEM_STATUS_IS_OK(status))                      */
                    else
                    {
                        bytes_in_flight = 0;
                    }

                    /* inc test case idx */
                    test_case_idx++;

                }       /* if(SYSTEM_STATUS_IS_OK(expected_status))             */
            }           /* for(appdata_idx=0; appdata_idx<AVCU_CDM_CDD_NUM_APPDATA; appdata_idx++)            */

            /* free all keys once we reach full capacity */
            while(decryp_handle_idx > 0)
            {
                AVCU_CDM_API_DECRYPTER_HANDLE delCdmDecrypterHandle;

                g_avcuClientTestCdm_TestCaseIter = test_case_idx - (AVCU_CDM_CDD_MAX_KEYS_IN_OPERATION - decryp_handle_idx);

                decryp_handle_idx--;

                delCdmDecrypterHandle = decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle;

                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("Wait for generate_key/update_key to complete (%d). decryp_handle_idx=%d, CdmDecrypterHandle=0x%x", decryp_handle_idx, decryp_handle_idx, delCdmDecrypterHandle));

                AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&decrypter_data_s[decryp_handle_idx].sem_generatekey, AVCU_CDM_TEST_SEM_TIMEOUT));
                AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&decrypter_data_s[decryp_handle_idx].sem_keyupdate, AVCU_CDM_TEST_SEM_TIMEOUT));

                if(decrypter_data_s[decryp_handle_idx].duplicate_decrypter == false)
                {
                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyClose(delCdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);

                    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_MediaKeyRemove(delCdmDecrypterHandle), AVCU_CDM_API_STATUS_OK);
                }

                decrypter_data_s[decryp_handle_idx].cdmDecrypterHandle = AVCU_CDM_TEST_INVALID_DECRYPTER_HANDLE;
                DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("avcuClientTestCdm_RunMediaKey_MultipleKeys_4_2-END  : Iter: %d", g_avcuClientTestCdm_TestCaseIter) );
            }

            AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 2);

            AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DestroyInstance(CdmInstanceHandle), AVCU_CDM_API_STATUS_OK);
        }               /* for(initdata_idx=0; initdata_idx<AVCU_CDM_CDD_NUM_INITDATA; initdata_idx++)           */
    }                   /* for(mediakeysystem_idx=0; mediakeysystem_idx<AVCU_CDM_CDD_NUM_KEYS; mediakeysystem_idx++)               */

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_client_memory_pool, 1);

    //AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_Term(), AVCU_CDM_API_STATUS_OK);

    if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        AVCU_CDM_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));
    }

    AVCU_CDM_TEST_TRY_STRICT(AVCU_API_Term(), AVCU_API_STATUS_OK);

E_EXIT:
    AVCU_CDM_TEST_PRINT_TEST_FINISHED(test_passed);
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);
    avcuClientTestCdm_Term_DecrypterData();
}

/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_cdm_generate_key_3(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestCdm_Init_GenerateKey_3, avcuClientTestCdm_Term_GenerateKey_3);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuClientTestCdm_TestsArray_GenerateKey_3)/sizeof(avcuClientTestCdm_TestsArray_GenerateKey_3[0])); i++)
        {
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_GenerateKey_3[i].pName, avcuClientTestCdm_TestsArray_GenerateKey_3[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuClientTestCdm_TestsArray_GenerateKey_3[testNumber].pName, avcuClientTestCdm_TestsArray_GenerateKey_3[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestCdm_Init_GenerateKey_3(void)
{
    avcuTestCdm_UpdateStringLengths();

    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestCdm_Term_GenerateKey_3(void)
{
    return 0; /* SUCCESS */
}

/* ==================== Helper Functions ============= */


