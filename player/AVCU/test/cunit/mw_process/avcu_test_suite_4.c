#include "avcu_test_common.h"
#include "avcu_test_suites.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <errno.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_sync.h"
#include "system_stream_types.h"
#include "avcu_config.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_test_server_api.h"
#include "avcu_test_utils.h"
#include "avcu_cdm_server.h"

/*****************************************************************************\
 * Functions prototypes
 *****************************************************************************/
static int avcuTestSuiteInit_4(void);
static int avcuTestSuiteCleanup_4(void);

static void avcuTest4_0(void);
extern void avcuTest0_99(void);

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);
static void* sendSamples(void *args);
static SYSTEM_STATUS avcuTest_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, uint32_t expSamples);
static SYSTEM_STATUS avcuTest_Seek(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction);

extern uint32_t *gUserData;

#define INITIAL_TIME_POS  (123456U)

#define AUDIO_STREAM_ID  (5U)
#define VIDEO_STREAM_ID  (9U)

#ifdef AVCU_METADATA_USE_V2
static AVCU_TEST_EXPECTED_SAMPLE avcuExpectedBuffer;
#endif
/*****************************************************************************\
 * Variables
 *****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

typedef enum
{
    TEST_SEEK_CASE1   = 0, /* Send seek during second samples request */
    TEST_SEEK_CASE2   = 1, /* Send Seek when no sample request; */
    TEST_SEEK_CASE3   = 2, /* Send seek during first sample request */
    TEST_SEEK_CASE4   = 3, /* Send sequence of seeks one after another */
    TEST_SEEK_CASE5   = 4, /* Send Seek followed by EOS */
    TEST_SEEK_EXIT      /* Exit the SEEK test */
}AVCU_TEST_SEEK_TESTCASE;

/* Seek status */
typedef enum
{
    SEEK_INITIATED = 0, /* Set when Seek_in_progress is sent in sendSamples */
    SEEK_STARTED = 1,
    SEEK_COMPLETED = 2
}AVCU_TEST_SEEK_STATUS;

static AVCU_TEST_SEEK_TESTCASE g_test_seek_case_num = TEST_SEEK_CASE1;
static uint8_t *avcuShmBaseAddr = NULL;
static AVCU_API_SESSION_EVENT g_event;
static SYSTEMUTIL_SYNC_Sem_t    g_send_samples_sem;
static SYSTEMUTIL_SYNC_Sem_t    g_seek_sync_sem;
static SYSTEMUTIL_SYNC_Sem_t    g_seek_get_frame_sync_sem;
static bool g_session_destroying = false;
static uint32_t g_seek_position = 0;

static uint32_t g_sessionHandle;
static uint32_t g_expSamples = 0;
static uint32_t g_SendSeekInRequestNum = 0;
static AVCU_TEST_SEEK_STATUS g_SeekStatus = 0;
static uint32_t g_NumTimesSamplesRequested = 0;
static bool g_exitSendSamplesThread = 0;
static pthread_t g_sendSamples_thread;

static const CU_TestInfo avcuTestSuiteTestsArray_4[] = {
        { "[4.0] AVCU Seek tests", avcuTest4_0 },
        { "[0.99] avcu term test process", avcuTest0_99}
};

#ifdef AVCU_METADATA_USE_V2
static void avcuTestCdm_KeyRun_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("avcuTestCdm_KeyRun_CB");

    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuSvrTestCdm_KeyRun_CB(): CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    CU_ASSERT_EQUAL(gUserData,userData);
}

static void avcuTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    DIAG_DECLARE_FUNCTION("avcuTestCdm_KeyUpdate_CB");

    DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    CU_ASSERT_EQUAL(gUserData,userData);
}
#endif

/* Fill the metadata in memory */
#ifdef AVCU_METADATA_USE_V2
static void populateMetaData (uint8_t *pMetadata, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleOffset, uint32_t len, bool isAudio)
#else
static void populateMetaData(uint32_t *pMetadata, uint32_t sampleOffset, uint32_t len, bool isAudio)
#endif
{
    static uint32_t time_pos = INITIAL_TIME_POS;
    uint32_t *pMetadata_LONG = NULL;

    DIAG_DECLARE_FUNCTION("populateMetadata");

    if(pMetadata == NULL
#ifdef AVCU_METADATA_USE_V2
    || pSubsampleInfo == NULL
#endif
    )
    {
       DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid params"));
    }
    else
    {
        pMetadata_LONG = (uint32_t *)pMetadata;

        /* Write Metadata Data */
        *pMetadata_LONG++ = sampleOffset;
        *pMetadata_LONG++ = len;
        *pMetadata_LONG++ = time_pos++;
        *pMetadata_LONG++ = 0U;
        *pMetadata_LONG++ = isAudio ? AUDIO_STREAM_ID: VIDEO_STREAM_ID;
        *pMetadata_LONG++ = isAudio ? SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS : SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC; /* stream_type */
        *pMetadata_LONG++ = isAudio ? 50 : 0; /* sample_duration */
        *pMetadata_LONG++ = 0U; /* language */
        *pMetadata_LONG++ = 0U; /* extra_data_size */
        pMetadata_LONG += 8; /* extra_data[32] */

        if (isAudio)
        {
            *pMetadata_LONG++ = 44100U; /* sample_rate */
            *pMetadata_LONG++ = 2U;     /* channels_num */
        }
        else
        {
            *pMetadata_LONG++ = 1920U; /* width */
            *pMetadata_LONG++ = 1080U; /* height */
        }
#ifdef AVCU_METADATA_USE_V2
        *pMetadata_LONG++ = sampleOffset + len; /* Offset to the location of the Key Id */
        *pMetadata_LONG++ = AVCU_CDM_TEST_KEY_ID_2_LEN; /* Length of Key Id */
        *pMetadata_LONG++ = sampleOffset + len + AVCU_CDM_TEST_KEY_ID_2_LEN; /* Offset to the location of the initialization vector */
        *pMetadata_LONG++ = AVCU_TEST_IV_LEN; /* Length of initialization vector */
        *pMetadata_LONG++ = sampleOffset + len + AVCU_CDM_TEST_KEY_ID_2_LEN + AVCU_TEST_IV_LEN; /* Offset to the location of the sub sample info table */
        *pMetadata_LONG++ = pSubsampleInfo->subsampleInfoLength; /* Length of sub-sample Info table */
#endif
    }
}

/* Fill the sample in memory */
#ifdef AVCU_METADATA_USE_V2
static void populateSample(FILE *fp, uint8_t *pSample, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t len, bool isAudio, uint32_t *pExtraSampleLength)
#else
static void populateSample(uint8_t* pSample, uint32_t len, bool isAudio)
#endif
{
    DIAG_DECLARE_FUNCTION("populateSample");

#ifndef AVCU_METADATA_USE_V2
    if(isAudio == true)
    {
        memset(pSample, 'A', len);
    }
    else
    {
        memset(pSample, 'V', len);
    }
#else
    avcuTestBufferData_populateEncDecSample(fp, pSample, pSubsampleInfo, len);
    avcuTestBufferData_populateMetaDataSample(pSample + len, pSubsampleInfo, pExtraSampleLength);

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("avcuTestBufferData_populateMetaDataSample invoked len =%d extraSampleLength=%d\n", len, *pExtraSampleLength));

#endif
}

/* Update the metadata and samples in the contiguous memory */
static void populateShmBuffer(uint32_t numSamples,
                              uint32_t sampleSegmentOffset,
                              uint32_t sampleSegmentLength,
                              uint32_t metadataSegmentOffset,
                              uint32_t metadataEntryLength)
{
    int samples = 0;
    uint32_t sampleOffset = sampleSegmentOffset;
    uint8_t *pSample = NULL;
    uint8_t *pMetaData;
    uint32_t len = 512;
    bool isAudio = false;
#ifdef AVCU_METADATA_USE_V2
    AVCU_TEST_SUBSAMPLE_INFO subsampleInfo = {};
    uint32_t extraSampleLength = 0U;
#ifdef AVCU_TEST_WRITE_TO_FILE
    size_t file_pos = 0U;
#endif
#endif

    DIAG_DECLARE_FUNCTION("populateNextShmBuffer");

#ifdef AVCU_TEST_WRITE_TO_FILE
    if((avcuExpectedBuffer.fp = fopen(AVCU_TEST_EXPECTED_STREAM_FILE_2, "a+b")) == NULL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (" Failed to open test expected buffer file"));
    }
#endif

    pMetaData  = avcuShmBaseAddr + metadataSegmentOffset;
    pSample = avcuShmBaseAddr + sampleSegmentOffset;

#ifdef AVCU_METADATA_USE_V2
    memset(&subsampleInfo, 0U, sizeof(AVCU_TEST_SUBSAMPLE_INFO));

    if(!avcuGenerateSubsampleTable(&subsampleInfo, len))
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("avcuGenerateSubsampleTable Failed"));
    }
#endif

    for(samples = 0; samples < numSamples; samples++)
    {
        if(samples%4)
        {
            isAudio = true;
        }
        else
        {
            isAudio = false;
        }
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Populating the buffer samples = 0x%x, numSamples = 0x%x, isAudio = 0x%x",
                                               samples, numSamples, isAudio));
#ifdef AVCU_METADATA_USE_V2
        populateMetaData (pMetaData, &subsampleInfo, sampleOffset, len, isAudio);
        populateSample (avcuExpectedBuffer.fp, pSample, &subsampleInfo, len, isAudio, &extraSampleLength);

        pMetaData += metadataEntryLength;
        pSample += len + extraSampleLength;
        sampleOffset += len + extraSampleLength;
#else
        populateMetaData((uint32_t*)pMetaData, sampleOffset, len, isAudio);
        populateSample(pSample, len, isAudio);

        pMetaData += metadataEntryLength;
        pSample += len;
        sampleOffset += len;
#endif
    }

#ifdef AVCU_TEST_WRITE_TO_FILE
    if((file_pos = ftell(avcuExpectedBuffer.fp)) == -1)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ftell failed with %d", errno));
    }
    else
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Expected stream file size %u", file_pos));
    }

    /* Close the expected sample file */
    if(avcuExpectedBuffer.fp)
    {
        (void)fclose(avcuExpectedBuffer.fp);
    }
#endif

}

/* Callback registered during create session and called by AVCU server mainly for requesting samples */
static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{

    DIAG_DECLARE_FUNCTION("sessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_PARAMS(AVCU_TEST_LoggingId, ("sessionHandle=%d event=%d, testcasenum = 0x%x", sessionHandle, event.eventType, g_test_seek_case_num));

    if(event.eventType == AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES)
    {
        g_event = event;
        switch(g_test_seek_case_num)
        {
            case TEST_SEEK_CASE1:
            case TEST_SEEK_CASE2:
            case TEST_SEEK_CASE4:
            case TEST_SEEK_CASE5:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Calling populateShmBuffer requestId=%d", event.payload.requestSamples.requestId));
                populateShmBuffer(g_expSamples,
                              event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                              event.payload.requestSamples.payload.V1.sampleSegmentLength,
                              event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                              event.payload.requestSamples.payload.V1.metadataEntryLength);
                break;
            case TEST_SEEK_CASE3:
                break; /* Do nothing */
            default:
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("No need to fill the buffer for testcase = %d", g_test_seek_case_num));
                break;
        }

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Posting the semaphore"));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_send_samples_sem));
    }
    else if(event.eventType == AVCU_API_SESSION_EVENT_TYPE_SEEK_STARTED)
    {
        if(g_SeekStatus == SEEK_INITIATED)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got seek started event"));
            AVCU_CHECK_TRUE(g_seek_position == event.payload.seek.position);
            g_SeekStatus = SEEK_STARTED;
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got unexpected seek started event"));
        }
    }
    else if (event.eventType == AVCU_API_SESSION_EVENT_TYPE_SEEK_COMPLETED)
    {
        if(g_SeekStatus == SEEK_STARTED)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got seek completed event"));
            AVCU_CHECK_TRUE(g_seek_position == event.payload.seek.position);
            g_SeekStatus = SEEK_COMPLETED;
            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_sync_sem));
        }
        else
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got unexpected seek completed event"));
        }
    }

E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/* Send the samples back to AVCU server from different thread */
static void* sendSamples(void *args)
{
    bool exit_thread = false;

    DIAG_DECLARE_FUNCTION("sendSamples");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    while(exit_thread == false)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Going to wait on the semaphore"));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_send_samples_sem));
        if (g_exitSendSamplesThread == true)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Exiting the send samples thread"));
            exit_thread = true;
            break;
        }
        switch(g_event.eventType)
        {
            case  AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES:
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending samples for test case = 0x%x", g_test_seek_case_num));
                if(g_session_destroying == true)
                {
                    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Session Destroying so not completing SendSamples request"));
                    break;
                }
                switch(g_test_seek_case_num)
                {
                    case TEST_SEEK_CASE1:
                        g_NumTimesSamplesRequested++;
                        if(g_NumTimesSamplesRequested == g_SendSeekInRequestNum)
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending seek in progress"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0,
                                                      g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS));
                            g_NumTimesSamplesRequested = 0;
                        }
                        else
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending normal samples"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_OK));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_get_frame_sync_sem));
                        }
                        break;
                    case TEST_SEEK_CASE2:
                        g_NumTimesSamplesRequested++;
                        if(g_NumTimesSamplesRequested == g_SendSeekInRequestNum)
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Posting the semaphore"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId,
                                                    AVCU_API_STREAM_STATUS_OK));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_sync_sem));
                            g_NumTimesSamplesRequested = 0;
                        }
                        else
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending normal samples"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId,
                                                                            AVCU_API_STREAM_STATUS_OK));
                        }
                        break;
                    case TEST_SEEK_CASE3:
                        if(!g_SendSeekInRequestNum)
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending seek in progress"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0,
                                                             g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_get_frame_sync_sem));
                        }
                        else
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending normal samples"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId,
                                                                                AVCU_API_STREAM_STATUS_OK));
                        }
                        break;
                    case TEST_SEEK_CASE4:
                        g_NumTimesSamplesRequested++;
                        if(g_NumTimesSamplesRequested > g_SendSeekInRequestNum)
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending normal samples"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId,
                                                                            AVCU_API_STREAM_STATUS_OK));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_get_frame_sync_sem));
                        }
                        else
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending seek in progress"));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_get_frame_sync_sem));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0,
                                                             g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS));
                        }
                        break;
                    case TEST_SEEK_CASE5:
                        g_NumTimesSamplesRequested++;
                        if(g_NumTimesSamplesRequested == 1)
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending seek in progress"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0,
                                                             g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS));
                        }
                        else
                        {
                            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending EOS"));
                            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0,
                            g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_EOS));
                            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_seek_get_frame_sync_sem));
                        }
                        break;
                    default:
                        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected testcase = %d", g_test_seek_case_num));
                        AVCU_CHECK_TRUE(false);
                        break;
                }
                break;
            }
            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected Event = %d", g_event.eventType));
                AVCU_CHECK_TRUE(false);
        break;
        }
    };
E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
    pthread_exit("SUCCESS");
    return NULL;
}


static void avcuTest4_0(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    uint32_t pos = 0;
    int rv = 0;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    int i = 0;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};
#ifdef AVCU_METADATA_USE_V2
    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = 0U;
    AVCU_CDM_API_INSTANCE_HANDLE tempCdmInstanceHandle = 0U;
    AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle = 0U;
#endif

    DIAG_DECLARE_FUNCTION("avcuTest4_0");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Starting Seek test"));

    for(g_test_seek_case_num = TEST_SEEK_CASE2; g_test_seek_case_num < TEST_SEEK_EXIT; g_test_seek_case_num++)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("executing test case number = 0x%x", g_test_seek_case_num));

        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_send_samples_sem, false, 0));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_seek_sync_sem, false, 0));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_seek_get_frame_sync_sem, false, 0));

        g_exitSendSamplesThread = false;
        g_NumTimesSamplesRequested = 0;
        g_session_destroying = false;

        rv = pthread_create(&g_sendSamples_thread, NULL, sendSamples, NULL);
        AVCU_CHECK_TRUE(!rv);

        /* Create an AVCU session */
        AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));
#ifdef AVCU_METADATA_USE_V2
        AVCU_TEST_TRY(AVCU_CDM_Test_API_CreateInstance(AVCU_API_SESSION_HANDLE_ILLEGAL, NULL, &cdmInstanceHandle));

        /* Set AVCU session for the CDM instance */
        DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Set AVCU session(0x%x) for the CDM instance(0x%x)", sessionInfo.sessionHandle, cdmInstanceHandle));
        
        AVCU_TEST_TRY(AVCU_CDM_API_SetAVCUSession(cdmInstanceHandle, sessionInfo.sessionHandle));
		
       /* Verify the set AVCU session is successful by retrieving it */
        tempCdmInstanceHandle = AVCU_CDM_Server_GetInstanceHandleForAvcuSession(sessionInfo.sessionHandle);   
        DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Retrieved CDM instance(0x%x) for AVCU session(0x%x)", tempCdmInstanceHandle, sessionInfo.sessionHandle));

        AVCU_CHECK_TRUE(cdmInstanceHandle == tempCdmInstanceHandle);
        
        AVCU_TEST_TRY(AVCU_CDM_Test_API_CreateDecrypterInstance(cdmInstanceHandle,
                    (const uint8_t *) MEDIA_KEY_SYSTEM_CLEARKEY_NAME,
                    (const uint8_t *) AVCU_CDM_TEST_INITDATA_2,
                    AVCU_CDM_TEST_FIND_LEN(AVCU_CDM_TEST_INITDATA_2_LEN, (const char *)AVCU_CDM_TEST_INITDATA_2),
                    (const uint8_t *) AVCU_CDM_TEST_APPDATA_1,
                    AVCU_CDM_TEST_APPDATA_1_LEN,
                    &cdmDecrypterHandle ) );

        AVCU_TEST_TRY(AVCU_CDM_Test_API_GenerateKey(cdmDecrypterHandle,
                    gUserData,
                    avcuTestCdm_KeyRun_CB) );

        AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyUpdate(cdmDecrypterHandle,
                    gUserData,
                    avcuTestCdm_KeyUpdate_CB,
                    (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D,
                    AVCU_CDM_TEST_FIND_LEN(AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D_LEN,(const char *)AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D)) );

#endif /* AVCU_METADATA_USE_V2 */

        g_sessionHandle = sessionInfo.sessionHandle;

        /* Output the session data */
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d", sessionInfo.sessionHandle));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %#x", sessionInfo.url));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  deviceInstance        = %#x", sessionInfo.deviceInstance));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  regiondId             = %d", sessionInfo.regionId));
        AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  url=%s", url));

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("CreateSession Success!!!"));
        /* Save the base address of the SHM area */
        avcuShmBaseAddr = (uint8_t *)sessionInfo.deviceInstance;

        /* Create an AVCU context for this URL */
        AVCU_TEST_TRY(AVCU_API_InitParameterBag(&avcu_param_bag));
        AVCU_TEST_TRY(AVCU_API_CreateContext((const char *)url, &avcu_param_bag, &contextHandle));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("CreateContext Success!!!"));

        switch(g_test_seek_case_num)
        {
            case TEST_SEEK_CASE1:
                g_expSamples = 10;
                g_SendSeekInRequestNum = 2;
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, g_expSamples), AVCU_API_STATUS_OPERATION_HALTED);
                g_SendSeekInRequestNum = 10;
                AVCU_TEST_TRY(avcuTest_Seek(contextHandle, 100, AVCU_API_SEEK_DIRECTION_CURRENT));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_get_frame_sync_sem));
                AVCU_TEST_TRY(avcuTest_GetCurrentFrame(contextHandle, g_expSamples));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_sync_sem));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_get_frame_sync_sem));
                break;
            case TEST_SEEK_CASE2:
                g_expSamples = 10;
                g_SendSeekInRequestNum = 2;
                AVCU_TEST_TRY(avcuTest_GetCurrentFrame(contextHandle, 1));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_sync_sem));
                AVCU_TEST_TRY(avcuTest_Seek(contextHandle, 50000, AVCU_API_SEEK_DIRECTION_NEXT_KEY));
                g_SendSeekInRequestNum = 4;
                AVCU_TEST_TRY(avcuTest_GetCurrentFrame(contextHandle, g_expSamples));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_sync_sem));
                break;
            case TEST_SEEK_CASE3:
                g_expSamples = 10;
                g_SendSeekInRequestNum = 0;
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, 1), AVCU_API_STATUS_OPERATION_HALTED);
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_get_frame_sync_sem));
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, g_expSamples), AVCU_API_STATUS_OPERATION_HALTED);
                g_SendSeekInRequestNum = 10;
                status = avcuTest_Seek(contextHandle, 100, AVCU_API_SEEK_DIRECTION_CURRENT);
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_sync_sem));
                AVCU_TEST_TRY(avcuTest_GetCurrentFrame(contextHandle, g_expSamples));
                break;

            case TEST_SEEK_CASE4:
                g_expSamples = 5;
                g_SendSeekInRequestNum = 3;
                pos = 23456;
                for(i = 0; i < g_SendSeekInRequestNum; i++)
                {
                    AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, g_expSamples), AVCU_API_STATUS_OPERATION_HALTED);
                    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_get_frame_sync_sem));
                    AVCU_TEST_TRY(avcuTest_Seek(contextHandle, pos,  AVCU_API_SEEK_DIRECTION_CURRENT));
                    pos = pos *pos;
                    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_sync_sem));

                }
                AVCU_TEST_TRY(avcuTest_GetCurrentFrame(contextHandle, g_expSamples));
                break;
            case TEST_SEEK_CASE5:
                g_expSamples = 10;
                g_SendSeekInRequestNum = 1;
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, g_expSamples), AVCU_API_STATUS_OPERATION_HALTED);
                g_SendSeekInRequestNum = 5;
                AVCU_TEST_TRY(avcuTest_Seek(contextHandle, pos,  AVCU_API_SEEK_DIRECTION_CURRENT));
                AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_seek_get_frame_sync_sem));
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetCurrentFrame(contextHandle, 20), AVCU_API_STATUS_EOF_REACHED);
                break;

            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ERROR: Invalid test stream info case = 0x%x", g_test_seek_case_num));
                break;
        }
E_EXIT:
        g_exitSendSamplesThread = true;
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_send_samples_sem));
        rv = pthread_join(g_sendSamples_thread, NULL);

        /* Free Context and session */
        g_session_destroying = true;
        if(sessionInfo.url !=  SYSTEMLOCATOR_ILLEGAL_HANDLE)
        {
            status = SYSTEMLOCATOR_Delete(sessionInfo.url);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
            }
        }

        if(contextHandle != AVCU_API_CONTEXT_HANDLE_ILLEGAL)
        {
            status = AVCU_API_DestroyContext(contextHandle);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroyContext failed with status = 0x%x", status));
            }
        }

        if(sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
        {
            status = AVCU_API_DestroySession(sessionInfo.sessionHandle);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
            }
        }
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_seek_sync_sem));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_seek_get_frame_sync_sem));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_send_samples_sem));

#ifdef AVCU_METADATA_USE_V2
        AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyClose(cdmDecrypterHandle));
        AVCU_TEST_TRY(AVCU_CDM_Test_API_MediaKeyRemove(cdmDecrypterHandle));
        AVCU_TEST_TRY(AVCU_CDM_Test_API_DestroyInstance(cdmInstanceHandle));
#endif

    }
}

static SYSTEM_STATUS avcuTest_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, uint32_t expSamples)
{
    int i = 0;
    AVCU_API_FRAME frame;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest_GetCurrentFrame");

    for(i = 0; i < expSamples; i++)
    {
        status = avcuTest_GetFrame(contextHandle, &frame);

        if(status == AVCU_API_STATUS_OPERATION_HALTED)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got status as AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS"));
            break;
        }
        else if (status == AVCU_API_STATUS_OK)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("frame:"));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  streamId                 = %d", frame.streamId));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  timePosition             = %d", frame.timePosition));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  is_timeposition_accurate = %d", frame.is_timeposition_accurate));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  pBuffer                  = %p", frame.pBuffer));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  bufferSize               = %d", frame.bufferSize));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    data                   = %c...", *((uint8_t *)(frame.pBuffer))));

            AVCU_TEST_TRY(AVCU_API_AdvanceFrame(contextHandle));
        }
        else if(status == AVCU_API_STATUS_EOF_REACHED)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got status as AVCU_API_STATUS_EOF_REACHED"));
        }
        else
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Got unexpected status = 0x%x", status));
            break;
        }
      }
E_EXIT:
      return status;
}

static SYSTEM_STATUS avcuTest_Seek(AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_TIME_STAMP position, AVCU_API_SEEK_DIRECTION direction)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest_Seek");

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got status as AVCU_API_STREAM_STATUS_SEEK_IN_PROGRESS"));
    g_SeekStatus = SEEK_INITIATED;
    g_seek_position = position;
    status = AVCU_API_Seek(contextHandle, position, direction);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Return value of AVCU_API_Seek = 0x%x", status));
    return status;
}

/*===========================================================================*/
void AVCU_TEST_addSuite_4(const char *suiteName, int numOfTests, ...)
{
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_4, avcuTestSuiteCleanup_4);

    if (numOfTests == -1){
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_4)/sizeof(avcuTestSuiteTestsArray_4[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_4[i].pName, avcuTestSuiteTestsArray_4[i].pTestFunc);
        }
    }
    else{
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++){
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_4[testNumber].pName, avcuTestSuiteTestsArray_4[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuTestSuiteInit_4(void)
{
        return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_4(void)
{
        return 0; /* SUCCESS */
}




