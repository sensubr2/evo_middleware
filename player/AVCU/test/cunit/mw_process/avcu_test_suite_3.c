#include "avcu_test_common.h"
#include "avcu_test_suites.h"
#include "avcu_test_utils.h"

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

/*****************************************************************************\
 *  *   \Functions prototypes
 *   *   \*****************************************************************************/
static int avcuTestSuiteInit_3(void);
static int avcuTestSuiteCleanup_3(void);

static void avcuTest3_0(void);
static void avcuTest3_1(void);
static void avcuTest3_2(void);

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);
static void* sendSamples(void *args);
static void avcuTest_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, uint32_t expSamples);

#define INITIAL_TIME_POS  (123456U)

#define AUDIO_STREAM_ID  (5U)
#define VIDEO_STREAM_ID  (9U)


/*****************************************************************************\
 *  *   \Variables
 *   *   \*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

typedef enum 
{
    TEST_GET_CURRENT_FRAME_EOS_CASE1             = 0, /* Send EOS with numSamples = 0 */
    TEST_GET_CURRENT_FRAME_ERROR_CASE2           = 1, /* Send Error with numSamples = 0 */
    TEST_GET_CURRENT_FRAME_EOS_CASE3             = 2, /* Send EOS on first request with numSamples = 5 */
    TEST_GET_CURRENT_FRAME_EOS_CASE4             = 3, /* Send EOS on the first request with numSamples = 10 */
    TEST_GET_CURRENT_FRAME_EOS_CASE5             = 4, /* Complete 2 request and send EOS on the third request with numSamples = 5 */
    TEST_GET_CURRENT_FRAME_EOS_EXIT              = 5,  /* Exit the current frame EOS test */
    TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE1    = 6, /* Send invalid metadata in first samples request, check seek doesn't reset failure status */
    TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE2    = 7, /* Send invalid metadata in 3rd request for samples */
    TEST_GET_CURRENT_FRAME_BAD_METADATA_EXIT     = 8  /* Exit the current frame bad metadata test */
}AVCU_TEST_EOS_TESTCASE;

static AVCU_TEST_EOS_TESTCASE g_test_eos_case_num = TEST_GET_CURRENT_FRAME_EOS_CASE1;
static uint8_t *avcuShmBaseAddr = NULL;
static AVCU_API_SESSION_EVENT g_event;
static SYSTEMUTIL_SYNC_Sem_t    g_send_samples_sem;
static uint32_t g_sessionHandle;
static uint32_t g_expSamples = 0;
static pthread_t g_sendSamples_thread;

static const CU_TestInfo avcuTestSuiteTestsArray_3[] = {
        { "[3.0] AVCU GetStreamInfo with EOS/ERROR tests", avcuTest3_0 },
        { "[3.1] AVCU GetCurrentFrame with EOS/ERROR tests", avcuTest3_1 },
        { "[3.2] AVCU GetCurrentFrame with corrupt metadata tests", avcuTest3_2 },
};

/* Fill the metadata in memory */
static void populateMetaData(uint32_t *pMetadata, uint32_t sampleOffset, uint32_t len, bool isAudio)
{
    static uint32_t time_pos = INITIAL_TIME_POS;

    DIAG_DECLARE_FUNCTION("populateMetadata");

    /* Write Metadata Data */
    *pMetadata++ = sampleOffset;
    *pMetadata++ = len;
    *pMetadata++ = time_pos++;
    *pMetadata++ = 0U;
    *pMetadata++ = isAudio ? AUDIO_STREAM_ID: VIDEO_STREAM_ID;
    *pMetadata++ = isAudio ? SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS : SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC; /* stream_type */
    *pMetadata++ = isAudio ? 50 : 0; /* sample_duration */
    *pMetadata++ = 0U; /* language */
    *pMetadata++ = 0U; /* extra_data_size */
    pMetadata += 8; /* extra_data[32] */

    if (isAudio)
    {
        *pMetadata++ = 44100U; /* sample_rate */
        *pMetadata++ = 2U;     /* channels_num */
    }
    else
    {
        *pMetadata++ = 1920U; /* width */
        *pMetadata++ = 1080U; /* height */
    }
}

/* Fill the sample in memory */
static void populateSample(uint8_t* pSample, uint32_t len, bool isAudio)
{
    DIAG_DECLARE_FUNCTION("populateSample");

    if(isAudio == true)
    {
        memset(pSample, 'A', len);
    }
    else
    {
        memset(pSample, 'V', len);
    }
}

/* Update the metadata and samples in the contiguous memory */
static void populateShmBuffer(uint32_t numSamples,
                              uint32_t sampleSegmentOffset,
                              uint32_t sampleSegmentLength,
                              uint32_t metadataSegmentOffset,
                              uint32_t metadataEntryLength, 
                              bool isAudio,
                              bool badOffset,
                              bool badLength)
{
    int samples = 0;
    uint32_t sampleOffset = sampleSegmentOffset;
    uint32_t badSampleOffset = sampleSegmentOffset-1;
    uint8_t *pSample = NULL;
    uint8_t *pMetaData;
    uint32_t len = 512;
    uint32_t lenToSend;
    uint32_t offsetToSend;

    DIAG_DECLARE_FUNCTION("avcuTestBufferData_populateNextShmBuffer");

    pMetaData  = avcuShmBaseAddr + metadataSegmentOffset;
    pSample = avcuShmBaseAddr + sampleSegmentOffset;

    for(samples = 0; samples < numSamples; samples++)
    {
        lenToSend    = badLength?len+sampleSegmentLength:len;
        offsetToSend = badOffset?badSampleOffset:sampleOffset;

        populateMetaData((uint32_t*)pMetaData, offsetToSend, lenToSend, isAudio);

        populateSample(pSample, len, isAudio);
        pMetaData += metadataEntryLength;
        pSample += len;
        sampleOffset += len;
    }
}

/* Callback registered during create session and called by AVCU server mainly for requesting samples */
static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    static int callback_count = 0;
    static uint32_t numSamplesSentEos = 0;
    static uint32_t numRequestsBadMetadata = 0;
    uint32_t samples;

    DIAG_DECLARE_FUNCTION("sessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_PARAMS(AVCU_TEST_LoggingId, ("sessionHandle=%d event=%d, testcasenum = 0x%x", sessionHandle, event.eventType, g_test_eos_case_num));

    g_event = event;
    if(event.eventType == AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES)
    {
        switch(g_test_eos_case_num)
        {
            case TEST_GET_CURRENT_FRAME_EOS_CASE3:
            case TEST_GET_CURRENT_FRAME_EOS_CASE4:
                populateShmBuffer(g_expSamples,
                              event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                              event.payload.requestSamples.payload.V1.sampleSegmentLength,
                              event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                              event.payload.requestSamples.payload.V1.metadataEntryLength, false, false, false);
                break;
            case TEST_GET_CURRENT_FRAME_EOS_CASE5:
                if((g_expSamples - numSamplesSentEos) > event.payload.requestSamples.numSamples)
                {
                    samples = event.payload.requestSamples.numSamples;
                }
                else
                {
                    samples = g_expSamples - numSamplesSentEos;
                }
                populateShmBuffer(samples, event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                              event.payload.requestSamples.payload.V1.sampleSegmentLength,
                              event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                              event.payload.requestSamples.payload.V1.metadataEntryLength, callback_count == 0?true:false, false, false);
                numSamplesSentEos += samples;
                break;
            case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE1:
                populateShmBuffer(g_expSamples,
                              event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                              event.payload.requestSamples.payload.V1.sampleSegmentLength,
                              event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                              event.payload.requestSamples.payload.V1.metadataEntryLength, false, false, true);
                break;
            case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE2:
                populateShmBuffer(g_expSamples,
                              event.payload.requestSamples.payload.V1.sampleSegmentOffset,
                              event.payload.requestSamples.payload.V1.sampleSegmentLength,
                              event.payload.requestSamples.payload.V1.metadataSegmentOffset,
                              event.payload.requestSamples.payload.V1.metadataEntryLength, false, numRequestsBadMetadata==2?true:false, false);
                if (numRequestsBadMetadata > 2)
                {
                    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("numRequestsBadMetadata=%d, don't send any more data", numRequestsBadMetadata));
            	    return;
                }
                numRequestsBadMetadata++;
                break;
            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected testcase = %d", g_test_eos_case_num));
                break;
        }
    }
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Posting the semaphore"));
    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_send_samples_sem));

E_EXIT:
   DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/* Send the samples back to AVCU server from different thread */
static void* sendSamples(void *args)
{
    static int callback_count = 0;
    bool exit_thread = false;
    static uint32_t numSamplesSent = 0;
    uint32_t samples;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("sendSamples");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    while(exit_thread == false)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Going to wait on the semaphore"));
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_send_samples_sem));
        if ((g_test_eos_case_num == TEST_GET_CURRENT_FRAME_EOS_EXIT) ||
            (g_test_eos_case_num == TEST_GET_CURRENT_FRAME_BAD_METADATA_EXIT))
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Exiting the send samples thread"));
            exit_thread = true;
            break;
        }
        switch(g_event.eventType)
        {
            case  AVCU_API_SESSION_EVENT_TYPE_REQUEST_SAMPLES:
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Sending samples for test case = 0x%x", g_test_eos_case_num));
                switch(g_test_eos_case_num)
                {
                    case TEST_GET_CURRENT_FRAME_EOS_CASE1:
                        AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0, g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_EOS));
                        break;
                    case TEST_GET_CURRENT_FRAME_ERROR_CASE2:
                        AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, 0, g_event.payload.requestSamples.requestId,
                                                                            AVCU_API_STREAM_STATUS_FAILURE));
                        break;
                    case TEST_GET_CURRENT_FRAME_EOS_CASE3:
                    case TEST_GET_CURRENT_FRAME_EOS_CASE4:
                        AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_expSamples, g_event.payload.requestSamples.requestId,
                                                                            AVCU_API_STREAM_STATUS_EOS));
                        break;
                    case TEST_GET_CURRENT_FRAME_EOS_CASE5:
                        if((g_expSamples - numSamplesSent) > g_event.payload.requestSamples.numSamples)
                        {
                            samples = g_event.payload.requestSamples.numSamples;
                        }
                        else
                        {
                            samples = g_expSamples - numSamplesSent;
                        }
                        AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, samples, g_event.payload.requestSamples.requestId,
                                                         callback_count < 3 ? AVCU_API_STREAM_STATUS_OK: AVCU_API_STREAM_STATUS_EOS));
                        numSamplesSent += samples;
                        if(callback_count == 3)
                        {
                            callback_count = 0;
                        }
                        else
                        {
                            callback_count++;
                        }
                        break;
                    case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE1:
                    case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE2:
                        AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionHandle, g_event.payload.requestSamples.numSamples,
                                                                  g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_OK));
                        break;
                    default:
                        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected testcase = %d", g_test_eos_case_num));
                        AVCU_CHECK_TRUE(false);
                        break;
                    E_EXIT:
                        break; 
                }
                break;
            }
            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Unexpected Event = %d", g_event.eventType));
                CU_ASSERT(false);
                break;
        }
    };

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
    pthread_exit("SUCCESS");
    return NULL;
}

static void avcuTest3_0(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    AVCU_API_STREAM_INFO* pStreamInfo;
    uint32_t numTests = 4U;
    AVCU_API_ES_STREAM_INFO streamInfo[3U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS},
                                              {123U, 123U /* INVALID */}};
    uint32_t idx;
    uint32_t test_idx;
    uint32_t numStreamsExpected = 0U;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest3_0");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Starting test for GetStreamInfo"));

    for(test_idx = 0; test_idx < numTests; test_idx++)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Executing test case number = 0x%x", test_idx));
        /* Create an AVCU session */
        AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, test_idx, streamInfo, &sessionInfo));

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

        AVCU_TEST_TRY(AVCU_API_ReadStreamInfo(contextHandle, &pStreamInfo));

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("pStreamInfo:"));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  contextCaps             = %d", pStreamInfo->contextCaps));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  esNumber                = %d", pStreamInfo->esNumber));

        /* The number of streams read should match the requested index up to a maximum of 2 */
        numStreamsExpected = test_idx > 2U ? 2U : test_idx;
        AVCU_CHECK_TRUE(pStreamInfo->esNumber == numStreamsExpected);

        for (idx =0U; idx < pStreamInfo->esNumber; idx++)
        {
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  [%d]......................", idx));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    streamId              = %d", pStreamInfo->esArray[idx].streamId));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    streamType            = %d", pStreamInfo->esArray[idx].streamType));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    encodingType          = %d", pStreamInfo->esArray[idx].encodingType));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    language              = '%s'", pStreamInfo->esArray[idx].language));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    extraDataSize         = %d", pStreamInfo->esArray[idx].extraDataSize));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    frame_rate            = %f", pStreamInfo->esArray[idx].frame_rate));

            if (pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_VIDEO)
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Video: width        = %d", pStreamInfo->esArray[idx].width));
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Video: height       = %d", pStreamInfo->esArray[idx].height));

                /* Verify some of the video data */
                AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamId == VIDEO_STREAM_ID);
                AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_VIDEO);
            }
            else
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: sign         = %d", pStreamInfo->esArray[idx].sign));
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: endian       = %d", pStreamInfo->esArray[idx].endian));
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: sample_rate  = %d", pStreamInfo->esArray[idx].sample_rate));
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("      Audio: channels_num = %d", pStreamInfo->esArray[idx].channels_num));

                /* Verify some of the audio data */
                AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamId == AUDIO_STREAM_ID);
                AVCU_CHECK_TRUE(pStreamInfo->esArray[idx].streamType == AVCU_API_STREAM_TYPE_AUDIO);
            }
        }

E_EXIT:
        /* Free Context and session */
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

    }
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

static void avcuTest3_1(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    int rv = 0;
    AVCU_API_FRAME frame;
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest3_1");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Starting EOS test for GetCurrentFrame"));

    for(g_test_eos_case_num = TEST_GET_CURRENT_FRAME_EOS_CASE1; g_test_eos_case_num < TEST_GET_CURRENT_FRAME_EOS_EXIT; g_test_eos_case_num++)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("executing test case number = 0x%x", g_test_eos_case_num));

        rv = pthread_create(&g_sendSamples_thread, NULL, sendSamples, NULL);
        if(rv != 0)
        {  
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("pthread_create failed!!!!!"));
            return;
        }

        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_send_samples_sem, false, 0)); 

        /* Create an AVCU session */
        sessionInfo.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
        contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;

        AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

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

        switch(g_test_eos_case_num)
        {
            case TEST_GET_CURRENT_FRAME_EOS_CASE1:
            case TEST_GET_CURRENT_FRAME_ERROR_CASE2:
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetFrame(contextHandle, &frame), AVCU_API_STATUS_EOF_REACHED);
                break;
            case TEST_GET_CURRENT_FRAME_EOS_CASE3:
                g_expSamples = 5;
                avcuTest_GetCurrentFrame(contextHandle, g_expSamples);
                break;
            case TEST_GET_CURRENT_FRAME_EOS_CASE4:
                g_expSamples = 10;
                avcuTest_GetCurrentFrame(contextHandle, g_expSamples);
                break;
            case TEST_GET_CURRENT_FRAME_EOS_CASE5:
                g_expSamples = 35;
                avcuTest_GetCurrentFrame(contextHandle, g_expSamples);
                break;
            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ERROR: Invalid test stream info case = 0x%x", g_test_eos_case_num));
                break;
        }
E_EXIT:
        g_test_eos_case_num = TEST_GET_CURRENT_FRAME_EOS_EXIT;
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_send_samples_sem));
        rv = pthread_join(g_sendSamples_thread, NULL);
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_send_samples_sem));

        /* Free Context and session */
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
    }
}

static void avcuTest3_2(void)
{
    AVCU_API_SESSION_CREATION_INFO  sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    AVCU_API_CONTEXT_HANDLE contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    AVCU_API_PARAM_BAG avcu_param_bag;
    int rv = 0;
    AVCU_API_FRAME frame;
    uint32_t numStreams = 2U;
    uint32_t frameNumber;
    SYSTEM_STATUS status;
    bool gotFailure = false;
    SYSTEM_STATUS temp_stat;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuTest3_2");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    DIAG_LOG_INFO(AVCU_TEST_LoggingId,("Starting bad metadata test for GetCurrentFrame"));

    g_test_eos_case_num = TEST_GET_CURRENT_FRAME_EOS_CASE1;
    rv = pthread_create(&g_sendSamples_thread, NULL, sendSamples, NULL);
    if(rv != 0)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("pthread_create failed!!!!!"));
        return;
    }

    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_send_samples_sem, false, 0));

    for(g_test_eos_case_num = TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE1; g_test_eos_case_num < TEST_GET_CURRENT_FRAME_BAD_METADATA_EXIT; g_test_eos_case_num++)
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("executing test case number = 0x%x", g_test_eos_case_num));

        sessionInfo.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
        contextHandle = AVCU_API_CONTEXT_HANDLE_ILLEGAL;

        /* Create an AVCU session */
        AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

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

        switch(g_test_eos_case_num)
        {
            case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE1:
                g_expSamples = 10;
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetFrame(contextHandle, &frame), AVCU_API_STATUS_FAILURE);
                AVCU_TEST_TRY(AVCU_API_Seek(contextHandle, 1000, AVCU_API_SEEK_DIRECTION_CURRENT));
                AVCU_TEST_FAILURE_CHECK(avcuTest_GetFrame(contextHandle, &frame), AVCU_API_STATUS_FAILURE);
                break;
            case TEST_GET_CURRENT_FRAME_BAD_METADATA_CASE2:
                g_expSamples = 10;

                /* We should be able to read between 0 and 20 valid frames, then get a FAILURE status (i.e. 2 sets of 10 valid */
                /* samples followed by a set containing bad metadata)                                                          */
                for (frameNumber = 0; frameNumber < (g_expSamples * 2 + 1); frameNumber++)
                {
                    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("waiting frame %d", frameNumber));

                    status = avcuTest_GetFrame(contextHandle, &frame);
                    if (status == AVCU_API_STATUS_OK)
                    {
                        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got valid frame %d", frameNumber));
                        AVCU_CHECK_TRUE(!gotFailure); /* Check we don't get a valid frame after failure */

                        temp_stat = avcuTest_AdvanceFrame (contextHandle);
                        AVCU_CHECK_TRUE(SYSTEM_STATUS_IS_OK(temp_stat) || (temp_stat == AVCU_API_STATUS_FAILURE));
                    }
                    else if (status == AVCU_API_STATUS_FAILURE)
                    {
                        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Got failure @ frame %d", frameNumber));
                        gotFailure = true;
                        AVCU_TEST_FAILURE_CHECK(AVCU_API_AdvanceFrame(contextHandle), AVCU_API_STATUS_FAILURE);
                    }
                    else
                    {
                        AVCU_CHECK_TRUE(false);
                    }
                }
                AVCU_CHECK_TRUE(gotFailure); /* Check we got failure within 21 frames*/
                break;
            default:
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ERROR: Invalid test stream info case = 0x%x", g_test_eos_case_num));
                break;
        }

E_EXIT:
        /* Free Context and session */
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
    }
    g_test_eos_case_num = TEST_GET_CURRENT_FRAME_BAD_METADATA_EXIT;
    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_send_samples_sem));
    rv = pthread_join(g_sendSamples_thread, NULL);
    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_send_samples_sem));
}

static void avcuTest_GetCurrentFrame(AVCU_API_CONTEXT_HANDLE contextHandle, uint32_t expSamples)
{
    int i = 0;
    AVCU_API_FRAME frame;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest_GetCurrentFrame");

    for(i = 0; i < expSamples; i++)
    {
        
        AVCU_TEST_TRY(avcuTest_GetFrame(contextHandle, &frame));

        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("frame:"));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  streamId                 = %d", frame.streamId));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  timePosition             = %d", frame.timePosition));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  is_timeposition_accurate = %d", frame.is_timeposition_accurate));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  pBuffer                  = %p", frame.pBuffer));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  bufferSize               = %d", frame.bufferSize));
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("    data                   = %c...", *((uint8_t *)(frame.pBuffer))));
        AVCU_TEST_TRY(AVCU_API_AdvanceFrame(contextHandle));
    }
    AVCU_TEST_FAILURE_CHECK(AVCU_API_GetCurrentFrame(contextHandle, &frame), AVCU_API_STATUS_EOF_REACHED);

E_EXIT:
   DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
void AVCU_TEST_addSuite_3(const char *suiteName, int numOfTests, ...)
{
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuTestSuiteInit_3, avcuTestSuiteCleanup_3);

    if (numOfTests == -1){
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_3)/sizeof(avcuTestSuiteTestsArray_3[0])); i++){
            CU_add_test(pSuite, avcuTestSuiteTestsArray_3[i].pName, avcuTestSuiteTestsArray_3[i].pTestFunc);
        }
    }
    else{
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++){
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_3[testNumber].pName, avcuTestSuiteTestsArray_3[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuTestSuiteInit_3(void)
{
        return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuTestSuiteCleanup_3(void)
{
        return 0; /* SUCCESS */
}
