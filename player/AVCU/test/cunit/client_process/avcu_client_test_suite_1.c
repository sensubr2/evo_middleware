#include "avcu_test_common.h"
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
#define AVCU_DEFAULT_CM_LENGTH      (1024 * 1024)
#define AUDIO_STREAM_ID  (5U)
#define VIDEO_STREAM_ID  (9U)

static int avcuClientTestSuiteInit_1(void);
static int avcuClientTestSuiteCleanup_1(void);

static void avcuClientTest1_0(void);
static void avcuClientTest1_1(void);
static void avcuClientTest1_2(void);
static void avcuClientTest1_3(void);

static SYSTEMUTIL_SYNC_Sem_t    g_block_client_sem;

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

/* Session Creation Info */
AVCU_API_SESSION_CREATION_INFO g_sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};

AVCU_API_SESSION_EVENT g_event;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

int cmfd; /* Contigoud memory file descriptor */

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo avcuTestSuiteTestsArray_1[] = {
    { "[1.0] Create Client AVCU Session", avcuClientTest1_0 },
    { "[1.1] Test Client Session Send Samples", avcuClientTest1_1 },
    { "[1.2] Destroy Client AVCU Session", avcuClientTest1_2 },
    { "[1.3] Test Create AVCU Session - Negative Tests", avcuClientTest1_3 },
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void sessionCb(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    int i = 0;
    uint32_t *pMetaData = (uint32_t*)((uint8_t*)g_sessionInfo.deviceInstance + event.payload.requestSamples.payload.V1.metadataSegmentOffset);

    DIAG_DECLARE_FUNCTION("sessionCb");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    DIAG_LOG_PARAMS(AVCU_TEST_LoggingId, ("sessionHandle=%d event=%d\n", sessionHandle, event.eventType));

    g_event = event;
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("pMetaData = 0x%x, deviceInstance = 0x%x, offset = 0x%x\n", pMetaData, g_sessionInfo.deviceInstance, event.payload.requestSamples.payload.V1.metadataSegmentOffset));
    /* Fill the metadata for 1 frame */
    for(i = 0; i < event.payload.requestSamples.numSamples; i++)
    {
         *pMetaData++ = i;
         *pMetaData++ = 123456U;
         *pMetaData++ = 0;
         *pMetaData++ = 5U;
         *pMetaData++ = 0x0000000AU;
         *pMetaData++ = 0;
         *pMetaData++ = 0;
         pMetaData+=8;
         *pMetaData++ = 44100U;
         *pMetaData++ = 2U;
         pMetaData = (uint32_t*)((uint8_t*)pMetaData + event.payload.requestSamples.payload.V1.metadataEntryLength);
    }
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Invoking the semaphore\n"));
    AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_block_client_sem));
E_EXIT:
   DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

static void avcuClientTest1_0(void)
{
    uint8_t url[AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH];
    int rv;
    SYSTEM_STATUS status;

#if !defined(FRAME_INJECTION_USES_SHARED_MEMORY)
    CMMapperConfigure config;
#endif
    uint32_t numStreams = 2U;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuClientTest1_0");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &g_sessionInfo));

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("sessionInfo:\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  hdl                   = %d\n", g_sessionInfo.sessionHandle));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  urlSysLocHdl          = %x\n", g_sessionInfo.url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  deviceInstance        = %d\n", g_sessionInfo.deviceInstance));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("  regiondId             = %d\n", g_sessionInfo.regionId));

    AVCU_TEST_TRY(SYSTEMLOCATOR_GetStringProperty(g_sessionInfo.url, SYSTEMLOCATOR_PROPID_S_URI, AVCU_API_MAX_FRAME_INJECTION_URL_LENGTH, url));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("url=%s\n", url));
    AVCU_TEST_TRY(SYSTEMLOCATOR_Delete(g_sessionInfo.url));
    g_sessionInfo.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
 
    /* Open the shared memory */
#if defined(FRAME_INJECTION_USES_SHARED_MEMORY)  
    cmfd = shm_open("/cmdevice", O_RDWR , S_IRUSR | S_IWUSR);
    if(cmfd == -1)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("shm_open failed\n"));
    }
    else
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("shm_open passes\n"));
        /* Set size of the shared memory file and map it into memory */
        rv = ftruncate(cmfd, (off_t)AVCU_DEFAULT_CM_LENGTH);
        if(rv == -1)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("ftruncate failed\n"));
        }  
        else
        {  
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("ftruncate passes\n"));
            g_sessionInfo.deviceInstance = (uint32_t)mmap(NULL, AVCU_DEFAULT_CM_LENGTH, PROT_READ | PROT_WRITE, O_RDWR, cmfd, 0);
            if((int32_t)g_sessionInfo.deviceInstance == (int32_t)MAP_FAILED)
            {
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("MAP failed\n"));
            }
            else
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("MAP passes\n"));
            }
        }
    }
#else
    cmfd = open("/dev/nds/cmmapper", O_RDWR);
    if(cmfd < 0)
    { 
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Error opening the CM mapper device\n"));
    }
    else
    {
        config.deviceInstance = g_sessionInfo.deviceInstance;
        config.regionID = g_sessionInfo.regionId;
        config.length = 0u;
        config.memoryType = 0u;
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("CM mapper devie successfully opened\n"));
        rv = ioctl(cmfd, CM_MAPPER_CONFIGURE, &config);
        if(rv < 0)
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("CM mapper ioctl failed, err = %d\n", rv));
        }
        else
        {
            g_sessionInfo.deviceInstance = mmap(NULL, AVCU_DEFAULT_CM_LENGTH, PROT_READ | PROT_WRITE, O_RDWR, cmfd, 0);
            if(g_sessionInfo.deviceInstance == (uint32_t)MAP_FAILED)
            {
                DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("MAP failed\n"));
            }
            else
            {
                DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("MAP passes\n"));
            }
        }
     }
#endif
E_EXIT:
    if(g_sessionInfo.url !=  SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(g_sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
        }
    }
}

static void avcuClientTest1_3(void)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo = {AVCU_API_SESSION_HANDLE_ILLEGAL, 0, 0, 0, SYSTEMLOCATOR_ILLEGAL_HANDLE};
    uint32_t numStreams = 2U;
    SYSTEM_STATUS status;
    AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, SYSTEM_STREAM_TYPE_VIDEO_ENC_MPEG4_AVC},
                                              {AUDIO_STREAM_ID, SYSTEM_STREAM_TYPE_AUDIO_ENC_AAC_ADTS}};

    DIAG_DECLARE_FUNCTION("avcuClientTest1_3");

    /* Negative tests - invalid paramters */
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_UNDEF, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_LAST, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_LAST+2, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_UNDEF-1, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, NULL, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, NULL));

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

    /* Create a second session and it should fail */
    AVCU_TEST_FAILURE(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb,numStreams, streamInfo,  &sessionInfo));

    AVCU_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));

    AVCU_TEST_TRY(SYSTEMLOCATOR_Delete(sessionInfo.url));
 
    sessionInfo.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    sessionInfo.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    AVCU_TEST_TRY(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, sessionCb, numStreams, streamInfo, &sessionInfo));

    AVCU_TEST_TRY(AVCU_API_DestroySession(sessionInfo.sessionHandle));

E_EXIT:
    if(sessionInfo.url !=  SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        status = SYSTEMLOCATOR_Delete(sessionInfo.url);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("SYSTEMLOCATOR_Delete failed with status = 0x%x", status));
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
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}
 
static void avcuClientTest1_1(void)
{
    int32_t fd_fifo_message = -1;
    int32_t fd_fifo_reply = -1;
    AVCU_TEST_IPC_MSG msg;
    int bytes_read;
    
    DIAG_DECLARE_FUNCTION("avcuClientTest1_1");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    fd_fifo_message = open("/fifo/test_avcu_ipc_message", O_RDWR);
    if (fd_fifo_message == -1)
    {
         
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (("Cannot open /fifo/test_avcu_ipc_message")));
    }
    else if((fd_fifo_reply = open("/fifo/test_avcu_ipc_reply", O_RDWR)) == -1)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot open /fifo/test_avcu_ipc_reply\n"));
    }
    else if (g_sessionInfo.sessionHandle == AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Invalid Session Handle so not executing the client test"));
        msg.type = AVCU_TEST_CLIENT_COMPLETE; 
        if(write(fd_fifo_message, &msg, sizeof(msg)) != sizeof(msg))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot write 0x%x byest into fifo\n", sizeof(msg)));
        }
    }
    else
    {
        AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_block_client_sem, false, 0));

        msg.type = AVCU_TEST_CALL_GET_CURRENT_FRAME_API;
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Hijack: g_sessionInfo.sessionHandle = 0x%x\n", g_sessionInfo.sessionHandle));
        msg.msg_data = g_sessionInfo.sessionHandle;
        /* Send test results to MW process */
        if (write(fd_fifo_message, &msg, sizeof(msg)) != sizeof(msg))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot write 0x%x bytes into fifo\n", sizeof(msg)));
        }
        else
        {
            /* Wait for the callback to be invoked */
            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemWait(&g_block_client_sem));
            DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Invoke Session Send samples\n"));
            AVCU_TEST_TRY(AVCU_API_SessionSendSamples(g_sessionInfo.sessionHandle, 0 /*g_event.payload.requestSamples.numSamples*/, g_event.payload.requestSamples.requestId, AVCU_API_STREAM_STATUS_EOS));
            AVCU_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_block_client_sem));
            /* Wait for signal from server GET FRAME API completion. */ 
            bytes_read = read(fd_fifo_reply, (void*)&msg, sizeof(msg));
                
        }
   }
E_EXIT:
   if(fd_fifo_message != -1)
   {
       close(fd_fifo_message);
   }
   if(fd_fifo_reply != -1)
   {
       close(fd_fifo_reply);
   }

}

static void avcuClientTest1_2(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuClientTest1_2");

    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);
    
    /* Call Destroy session with invalid handle */
    AVCU_TEST_FAILURE(AVCU_API_DestroySession(-1));
  
    AVCU_TEST_FAILURE(AVCU_API_DestroySession(3));

    close(cmfd);
    AVCU_TEST_TRY(AVCU_API_DestroySession(g_sessionInfo.sessionHandle));
    g_sessionInfo.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;

    AVCU_TEST_FAILURE(AVCU_API_DestroySession(g_sessionInfo.sessionHandle));
E_EXIT:
    if(g_sessionInfo.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
    {
        status = AVCU_API_DestroySession(g_sessionInfo.sessionHandle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("AVCU_API_DestroySession failed with status = 0x%x", status));
        }
    }
    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, 0);
}

/*===========================================================================*/
void AVCU_CLIENT_TEST_addSuite_1(const char *suiteName, int numOfTests, ...){
    int testNumber = 0;
    int i = 0;
    CU_pSuite pSuite = NULL;
    va_list argumentPointer;

    pSuite = CU_add_suite(suiteName, avcuClientTestSuiteInit_1, avcuClientTestSuiteCleanup_1);

    if (numOfTests == -1)
    {
        for (i=0; i<(sizeof(avcuTestSuiteTestsArray_1)/sizeof(avcuTestSuiteTestsArray_1[0])); i++)
        {
            CU_add_test(pSuite, avcuTestSuiteTestsArray_1[i].pName, avcuTestSuiteTestsArray_1[i].pTestFunc);
        }
    }
    else
    {
        va_start(argumentPointer, numOfTests);
        for (i=1; i<=numOfTests; i++)
        {
            testNumber = va_arg(argumentPointer, int);
            CU_add_test(pSuite, avcuTestSuiteTestsArray_1[testNumber].pName, avcuTestSuiteTestsArray_1[testNumber].pTestFunc);
        }
        va_end(argumentPointer);
    }
}

/*===========================================================================*/
static int avcuClientTestSuiteInit_1(void)
{
    return 0; /* SUCCESS */
}
/*===========================================================================*/
static int avcuClientTestSuiteCleanup_1(void)
{
    return 0; /* SUCCESS */
}
