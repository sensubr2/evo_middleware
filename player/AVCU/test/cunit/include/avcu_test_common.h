/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _AVCU_TEST_COMMON_H_
#define _AVCU_TEST_COMMON_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <sys/wait.h>

#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "systemlocator.h"
#include "avcu_api.h"

#define AVCU_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME (1000*5) //5 sec
#define ALL_SUITE_TESTS (-1)

#define AVCU_TEST_TRACE_ALL ( \
					          (uint32_t)DIAG_CMN_TRACE_ASSERT | \
					          (uint32_t)DIAG_CMN_TRACE_FATAL | \
                    (uint32_t)DIAG_CMN_TRACE_ERROR | \
                    (uint32_t)DIAG_CMN_TRACE_WARN | \
                    (uint32_t)DIAG_CMN_TRACE_INFO  | \
                    (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | \
                    (uint32_t)DIAG_CMN_TRACE_FN_EXIT  | \
                    (uint32_t)DIAG_CMN_TRACE_EVENT    | \
                    (uint32_t)DIAG_CMN_TRACE_PARAMS   | \
                    (uint32_t)DIAG_CMN_TRACE_RETURN   )

#define AVCU_TEST_NAME					"AVCU_TEST"   /*!< \brief Name of the AVCU component */

#define	AVCU_TEST_DECLARE_LOGGING_ID		uint32_t AVCU_TEST_LoggingId;
#define	AVCU_TEST_DEFINE_LOGGING_ID		extern uint32_t AVCU_TEST_LoggingId;
#define	AVCU_TEST_REGISTER_LOGGING_ID()	\
	DIAG_LOG_RegisterTraceSegment(AVCU_TEST_NAME, (uint32_t)strlen(AVCU_TEST_NAME), NULL, (DIAG_LOG_uiSegmentId_t*)&AVCU_TEST_LoggingId)
#define	AVCU_TEST_SET_TRACE_SETTINGS()	\
	DIAG_LOG_SetTraceSettings(AVCU_TEST_LoggingId, AVCU_TEST_TRACE_ALL)




#if 1

#define AVCU_TEST_TRY(func) \
    do { \
		SYSTEM_STATUS	AVCU_TEST_TRY_stat = func; \
		CU_ASSERT(SYSTEM_STATUS_IS_OK(AVCU_TEST_TRY_stat)); \
		if (!SYSTEM_STATUS_IS_OK(AVCU_TEST_TRY_stat)) \
		{ \
			DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_TEST_TRY: %s failed", #func)); \
			goto E_EXIT; \
		} \
    } while(0)

#define AVCU_TEST_FAILURE(func) \
    do { \
		SYSTEM_STATUS	AVCU_TEST_FAILURE_stat = func; \
		CU_ASSERT(!SYSTEM_STATUS_IS_OK(AVCU_TEST_FAILURE_stat)); \
		if (SYSTEM_STATUS_IS_OK(AVCU_TEST_FAILURE_stat)) \
		{ \
			DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_TEST_FAILURE: %s failed", #func)); \
			goto E_EXIT; \
		} \
    } while(0)

#define AVCU_CHECK_TRUE(bool_value) \
    do { \
		CU_ASSERT(bool_value); \
		if ((bool_value) == false) \
		{ \
			DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_CHECK_TRUE: %s failed", #bool_value)); \
		        goto E_EXIT; \
		} \
    } while(0)

#define AVCU_TEST_FAILURE_CHECK(func, exp_status) \
    do { \
                SYSTEM_STATUS   AVCU_TEST_FAILURE_stat = func; \
                CU_ASSERT(AVCU_TEST_FAILURE_stat == exp_status); \
                if (AVCU_TEST_FAILURE_stat != exp_status) \
                { \
                        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("**** TEST FAILED **** AVCU_TEST_FAILURE: %s failed", #func)); \
		        goto E_EXIT; \
                } \
    } while(0)

#else
#define AVCU_TEST_TRY(func) CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(func))
#define AVCU_TEST_FAILURE(func) CU_ASSERT_FATAL(!SYSTEM_STATUS_IS_OK(func))
#define AVCU_TEST_FAILURE_CHECK(func, exp_status) CU_ASSERT_FATAL(!SYSTEM_STATUS_IS_OK(func))
#define AVCU_CHECK_TRUE(bool_value) CU_ASSERT_FATAL(bool_value)
#endif


//typedef enum AVCU_TEST_ASYNC_EVENT_TYPE_TAG {
//	AVCU_TEST_ASYNC_EVENT_TYPE_UNDEF = 0,
//	AVCU_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_SignalArrivedNotify_CALLED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
//	AVCU_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,
//	AVCU_TEST_ASYNC_EVENT_FETCH_COMPLETED,
//	AVCU_TEST_ASYNC_EVENT_FETCH_CANCELLED,
//	AVCU_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED,
//	AVCU_TEST_ASYNC_EVENT_MSM_DATA_SAVED,
//	AVCU_TEST_ASYNC_EVENT_TYPE_LAST
//} AVCU_TEST_ASYNC_EVENT_TYPE;
//
//
//typedef enum {
//	AVCU_TEST_QUEUE_MAIN = 0,
//	AVCU_TEST_QUEUE_LAST /* number of different queues to create */
//} AVCU_TEST_Queue;
//
//
//AVCU_TEST_SYSTEMITC_API_QUEUE* AVCU_TEST_asyncEventQueue_getQueue(void);
//AVCU_TEST_SYSTEMITC_API_QUEUE* AVCU_TEST_asyncEventQueue_getQueueByNum(AVCU_TEST_Queue queue);
//
//void AVCU_TEST_DeleteTestQueues(void);
//void AVCU_TEST_asyncEventQueue_readEvent(AVCU_TEST_SYSTEMITC_API_QUEUE *qhandle, AVCU_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload);
//SYSTEM_STATUS AVCU_TEST_asyncEventQueue_readEventWithTimeout(AVCU_TEST_SYSTEMITC_API_QUEUE *qhandle, AVCU_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload, int timeout);
//void AVCU_TEST_asyncEventQueue_readUnknownEvent(AVCU_TEST_SYSTEMITC_API_QUEUE *qhandle, AVCU_TEST_ASYNC_EVENT_TYPE *event, uint32_t *payloadSize, void *payload);
//void AVCU_TEST_asyncEventQueue_noEventToRead(AVCU_TEST_SYSTEMITC_API_QUEUE *qhandle);


int avcuTestMain(int argc, char* argv[]);
int avcuclientTestMain(void);

typedef enum
{
   AVCU_TEST_CLIENT_COMPLETE = 0,
   AVCU_TEST_CALL_GET_CURRENT_FRAME_API = 1,
   AVCU_TEST_GET_CURRENT_FRAME_API_COMPLETED = 2
}AVCU_TEST_IPC_MSG_TYPE;

typedef struct
{
   AVCU_TEST_IPC_MSG_TYPE type;
   uint32_t msg_data;
}AVCU_TEST_IPC_MSG;

#ifdef AVCU_METADATA_USE_V2

#define AVCU_TEST_IV_LEN  16U

#define AVCU_TEST_MAX_SS_LENGTH   (256)
#define AVCU_TEST_DIVISOR         (8)
#define AVCU_TEST_NUM_OF_WORDS_TO_FETCH  (2)
#define AVCU_TEST_WORD_SIZE              (4)
#define AVCU_TEST_KEY_ID        "MwVHf8JLtPrv2GUXFW4v+A"
/* Only for debugging */
#define AVCU_TEST_WRITE_TO_FILE

#ifdef AVCU_TEST_WRITE_TO_FILE
#define AVCU_TEST_EXPECTED_STREAM_FILE_1  "/NDS/test_expected_media_1.log"
#define AVCU_TEST_EXPECTED_STREAM_FILE_2  "/NDS/test_expected_media_4.log"
#endif

typedef struct AVCU_TEST_SUBSAMPLE_INFO_t
{
   uint32_t subsampleInfo[AVCU_TEST_MAX_SS_LENGTH];
   uint32_t subsampleInfoLength;
}AVCU_TEST_SUBSAMPLE_INFO;

typedef struct AVCU_TEST_EXPECTED_SAMPLE_t
{
   FILE *fp;
   uint32_t size;
   uint32_t offset;

}AVCU_TEST_EXPECTED_SAMPLE;

bool avcuGenerateSubsampleTable(AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleLength);
void avcuTestPrintBuf(uint8_t *buf, uint32_t size);
void avcuTestBufferData_populateEncDecSample(FILE *fp, uint8_t *pSample, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t sampleLength);
void avcuTestBufferData_populateMetaDataSample(uint8_t *pMetadata, AVCU_TEST_SUBSAMPLE_INFO *pSubsampleInfo, uint32_t *len);
void get_word(uint8_t *addr, uint32_t offset, uint32_t *length);
#ifdef AVCU_TEST_WRITE_TO_FILE
int avcuTestWriteExpectedFrame(FILE *fp, uint8_t *data, uint32_t length, bool isEncrypted );
bool avcuTestCompareFrames(FILE *fp, uint8_t *data, uint32_t length, uint32_t file_offset);
#endif

#endif /* AVCU_METADATA_USE_V2 */

#endif /* _AVCU_TEST_COMMON_H_ */
