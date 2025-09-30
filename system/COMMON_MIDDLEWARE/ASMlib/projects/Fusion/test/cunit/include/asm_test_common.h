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

#ifndef _ASM_TEST_COMMON_H_
#define _ASM_TEST_COMMON_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>

#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "systemobject.h"
#include "systemlocator.h"
#include "asm_test_itc.h"
#include "asm.h"

#define ASM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME (1000*5) //5 sec
#define ALL_SUITE_TESTS (-1)

#ifdef ASM_CONFIG_DEBUG_ON

#define ASM_TEST_TRY(func) \
    do { \
		SYSTEM_STATUS	ASM_TEST_TRY_stat = func; \
		CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(ASM_TEST_TRY_stat)); \
		if (!SYSTEM_STATUS_IS_OK(ASM_TEST_TRY_stat)) \
		{ \
			ASM_TEST_LOG_ERROR_1("**** TEST FAILED **** ASM_TEST_TRY: %s failed", #func); \
		} \
    } while(0)

#define ASM_TEST_FAILURE(func) \
    do { \
		SYSTEM_STATUS	ASM_TEST_FAILURE_stat = func; \
		CU_ASSERT_FATAL(!SYSTEM_STATUS_IS_OK(ASM_TEST_FAILURE_stat)); \
		if (SYSTEM_STATUS_IS_OK(ASM_TEST_FAILURE_stat)) \
		{ \
			ASM_TEST_LOG_ERROR_1("**** TEST FAILED **** ASM_TEST_FAILURE: %s failed", #func); \
		} \
    } while(0)

#define ASM_CHECK_TRUE(bool_value) \
    do { \
		if ((bool_value) == false) \
		{ \
			ASM_TEST_LOG_ERROR_1("**** TEST FAILED **** ASM_CHECK_TRUE: %s failed", #bool_value); \
		} \
		CU_ASSERT_FATAL(bool_value); \
    } while(0)

#else /* ASM_CONFIG_DEBUG_ON */
#define ASM_TEST_TRY(func) CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(func))
#define ASM_TEST_FAILURE(func) CU_ASSERT_FATAL(!SYSTEM_STATUS_IS_OK(func))
#define ASM_CHECK_TRUE(bool_value) CU_ASSERT_FATAL(bool_value)
#endif


typedef enum ASM_TEST_ASYNC_EVENT_TYPE_TAG {
	ASM_TEST_ASYNC_EVENT_TYPE_UNDEF = 0,
	ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
	ASM_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
	ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
	ASM_TEST_ASYNC_EVENT_TYPE_SignalArrivedNotify_CALLED,
	ASM_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,
	ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
	ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,
	ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED,
	ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED,
	ASM_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED,
	ASM_TEST_ASYNC_EVENT_MSM_DATA_SAVED,
	ASM_TEST_ASYNC_EVENT_TYPE_LAST
} ASM_TEST_ASYNC_EVENT_TYPE;


typedef enum {
	ASM_TEST_QUEUE_MAIN = 0,
	ASM_TEST_QUEUE_LAST /* number of different queues to create */
} ASM_TEST_Queue;


ASM_TEST_SYSTEMITC_API_QUEUE* ASM_TEST_asyncEventQueue_getQueue(void);
ASM_TEST_SYSTEMITC_API_QUEUE* ASM_TEST_asyncEventQueue_getQueueByNum(ASM_TEST_Queue queue);

void ASM_TEST_DeleteTestQueues(void);
void ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload);
SYSTEM_STATUS ASM_TEST_asyncEventQueue_readEventWithTimeout(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload, int timeout);
void ASM_TEST_asyncEventQueue_readUnknownEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE *event, uint32_t *payloadSize, void *payload);
void ASM_TEST_asyncEventQueue_noEventToRead(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle);

void ASM_TEST_Time_Delay_One_Sec(void);
void ASM_TEST_Time_Delay(uint32_t seconds);
void ASM_TEST_Time_DelayMilli(uint32_t milli);


#define	ASMLIB_CONFIG_NAME			"/NDS/config/asmlib.cfg"
#define	STAR_ASMLIB_CONFIG_NAME		"/NDS/config/asmlib_STAR.cfg"
#define	BCK_ASMLIB_CONFIG_NAME		"/NDS/config/asmlib_backup.cfg"
#define	CHANGE_ASMLIB_CONFIG_NAME	"/NDS/config/asmlib_change.cfg"
#define ENABLE_FALSE_ASMLIB_CONFIG_NAME "/NDS/config/asmlib_enable_false.cfg"
#define ENABLE_RECORDING_CUES_ASMLIB_CONFIG_NAME "/NDS/config/asmlib_enable_recording_adsmart_cues.cfg"

#define	ASM_CONFIG_NAME				"/NDS/config/asm.cfg"
#define	STAR_ASM_CONFIG_NAME		"/NDS/config/asm_STAR.cfg"
#define	BCK_ASM_CONFIG_NAME			"/NDS/config/asm_backup.cfg"

#define	SYSTEMCOMMON_CFG_FILE		 "/NDS/config/systemcommon.cfg"
#define	BCK_SYSTEMCOMMON_CONFIG_FILE "/NDS/config/systemcommon_BCK.cfg"
#define	SKY_SYSTEMCOMMON_CONFIG_FILE "/NDS/config/systemcommon_SKY.cfg"

#define	STD_CONFIG_NAME				 "/NDS/config/bsysconfig.bin"
#define	BAK_CONFIG_NAME				 "/NDS/config/bsysconfig.bin.bak"
#define	BAD1_CONFIG_NAME			 "/NDS/config/bsysconfig.bin.bad1"
#define	CHANGE_CONFIG_NAME			 "/NDS/config/bsysconfig.bin.change"
#define	ENABLE_FALSE_CONFIG_NAME	 "/NDS/config/bsysconfig.bin.enable_false"
#define	STAR_CONFIG_NAME			 "/NDS/config/bsysconfig.bin.STAR"
#define	SKY_SYSTEMCOMMON_CONFIG_NAME "/NDS/config/bsysconfig.bin.SKY"
#define	ENABLE_RECORDING_CUES_CONFIG_NAME	 "/NDS/config/bsysconfig.bin.enable_recording_adsmart_cues"

/* update callback message */
typedef struct _ASM_TEST_PLAYLIST_UPDATED_MSG
{
	ASM_COMMON_SESSION_HANDLE	m_hSession;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nBeforeTransitionEntryID;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nAfterTransitionEntryID;
	const void* m_pUserData;
}ASM_TEST_PLAYLIST_UPDATED_MSG;


/* fetch callback message */
typedef struct _ASM_TEST_FETCH_LISTENER_MSG
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	ASM_COMMON_PLAYLIST_FETCH_STATUS m_eFetchStatus;
	SYSTEM_STATUS m_nStatus;
	ASM_COMMON_PLAYLIST_ENTRY_ID m_nCurrentEntryID;
	const void* m_pUserData;
}ASM_TEST_FETCH_LISTENER_MSG;


/* fetch completion callback message */
typedef struct _ASM_TEST_COMPLETION_CLBK_MSG
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	SYSTEM_STATUS m_nStatus;
	const void* m_pUserData;
}ASM_TEST_COMPLETION_CLBK_MSG;


#endif /* _ASM_TEST_COMMON_H_ */
