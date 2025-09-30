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

#include "systemutil_thread.h"
#include "systemutil_sync.h"

#include "atm_test_common.h"
#include "atm_common.h"
#include "atm_test_debug.h"
#include <sys/select.h>


ATM_TEST_DEFINE_LOGGING_ID

static SYSTEMUTIL_THR_Mutex_t  f_ATM_TEST_mockWaitCondMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_SYNC_Cond_t  f_ATM_TEST_mockWaitCond;
static uint32_t f_ATM_TEST_mockFuncCount[ATM_TEST_MOCK_FUNC_Last];

/********************** functions ***************************/

/*************************** ATM Mock Function checking functions first ****************************/

const char* ATM_TEST_MOCK_FUNC_Name(ATM_TEST_MOCK_FUNC mock)
{
    char* res = 0;
	
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_TEST_MOCK_FUNC_Name")
    
    switch(mock)
    {
        case ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName:
        res = "ATM_TEST_MOCK_FUNC_MHC_API_ACNM_OpenModuleByName";
		break;
        case ATM_TEST_MOCK_FUNC_MHC_API_SESSION_CreateSession:
        res = "ATM_TEST_MOCK_FUNC_MHC_API_SESSION_CreateSession";
		break;
        default:
        /* Error - each enum value mut be represented here */
        ATM_TEST_LOG_FATAL_0("undefined ATM_TEST_MOCK_FUNC value string");
    }
	
    return res;
}

void ATM_Test_InitialiseMocks(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_Test_InitialiseMocks")
    
    ATM_TEST_LOG_MIL_0("call SYSTEMUTIL_THR_Init");
    (void)SYSTEMUTIL_THR_Init();

    ATM_TEST_LOG_MIL_0("call SYSTEMUTIL_SYNC_CondInit");
    if(SYSTEMUTIL_SYNC_CondInit(&f_ATM_TEST_mockWaitCond, 0) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("SYSTEMUTIL_SYNC_CondInit failed for f_SPM_TEST_mockWaitCond");
    }

    (void)memset(f_ATM_TEST_mockFuncCount, 0, sizeof(f_ATM_TEST_mockFuncCount));
}

void ATM_Test_UnInitialiseMocks(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_Test_UnInitialiseMocks")
    (void)SYSTEMUTIL_THR_Term();
 

    ATM_TEST_LOG_MIL_0("call SYSTEMUTIL_SYNC_CondDestroy");
    (void)SYSTEMUTIL_SYNC_CondDestroy(&f_ATM_TEST_mockWaitCond);
}

/**
 * @brief Waits for a given mock function to be called by SPM a certain number of times
 * @param[in] mockFunc mock function you want to wait for
 * @param[in] timeout time out value in seconds
 * @param[in] nb_of_times how many times the mock function has to be called
 * @return ATM_STATUS_OK on success
 * @return ATM_STATUS_ERROR on error
 * @pre Call ATM_TEST_ResetMockFuncExecutedCount() to reset how many times the function was previously called.
 */
SYSTEM_STATUS ATM_TEST_WaitForMock(ATM_TEST_MOCK_FUNC mockFunc, uint32_t timeout, uint32_t nb_of_times)
{
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_TEST_WaitForMock")
    SYSTEM_STATUS condWaitStatus = SYSTEMUTIL_STATUS_OK, status = ATM_STATUS_OK;
    SYSTEMUTIL_SYNC_timespec absTime;

    if (SYSTEMUTIL_THR_MutexLock(&f_ATM_TEST_mockWaitCondMutex) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("IMC - SYSTEMUTIL_THR_MutexLock failed");
    }

    ATM_TEST_LOG_REPORT_3("timeout %d - The function %s was called %d times before", timeout, ATM_TEST_MOCK_FUNC_Name(mockFunc), f_ATM_TEST_mockFuncCount[mockFunc]);

    if (nb_of_times <= f_ATM_TEST_mockFuncCount[mockFunc])
    {
        ATM_TEST_LOG_REPORT_2("The function has already been called %d times (>= %d)", f_ATM_TEST_mockFuncCount[mockFunc], nb_of_times);
    }
    else if (SYSTEMUTIL_SYNC_GetTime(&absTime) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("SYSTEMUTIL_SYNC_GetTime failed");
    }
    else
    {
        absTime.tv_sec += (time_t)timeout;
 
        while ((status == ATM_STATUS_OK) && (nb_of_times > f_ATM_TEST_mockFuncCount[mockFunc]))
        {
            condWaitStatus = SYSTEMUTIL_SYNC_CondTimedWait(&f_ATM_TEST_mockWaitCond, &f_ATM_TEST_mockWaitCondMutex, &absTime);

            if (condWaitStatus == SYSTEMUTIL_STATUS_OK)
            {
                /* some mock function was called. */
                ATM_TEST_LOG_REPORT_3("Waiting for nb_of_times = %d, got %s = %d times",
                        nb_of_times, ATM_TEST_MOCK_FUNC_Name(mockFunc), f_ATM_TEST_mockFuncCount[mockFunc]);
            }
            else if (condWaitStatus == SYSTEMUTIL_STATUS_TIMEDOUT)
            {
                ATM_TEST_LOG_ERROR_4("Condition wait timed out! Called %d times while waiting for %d times, when waiting for mockFunc = %s (%d)",
                        f_ATM_TEST_mockFuncCount[mockFunc], nb_of_times, ATM_TEST_MOCK_FUNC_Name(mockFunc), mockFunc);
                status = ATM_STATUS_ERROR;
            }
            else
            {
                ATM_TEST_LOG_ERROR_1("SYSTEMUTIL_SYNC_CondTimedWait failed with status = 0x%X", condWaitStatus);
                status = ATM_STATUS_ERROR;
            }
        }
    }

    if (SYSTEMUTIL_THR_MutexUnlock(&f_ATM_TEST_mockWaitCondMutex) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("IMC - SYSTEMUTIL_THR_MutexUnlock failed");
    }

    return status;
}
/**
 * @brief Reset the mock function executed count
 * @param[in] mockFunc mock function
 */
void ATM_TEST_ResetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc)
{
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_TEST_ResetMockFuncExecutedCount")

    ATM_TEST_LOG_REPORT_2("Reset function %s (%d)", ATM_TEST_MOCK_FUNC_Name(mockFunc), mockFunc);

    f_ATM_TEST_mockFuncCount[mockFunc] = 0U;

}

/**
 * @brief Increment the mock function executed count
 *        This function must be called by the mocks which are in the ATM_TEST_MOCK_FUNC enum.
 * @param[in] mockFunc mock function
 */
void ATM_TEST_IncrementMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc)
{
    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_TEST_IncrementMockFuncExecutedCount")

    if (SYSTEMUTIL_THR_MutexLock(&f_ATM_TEST_mockWaitCondMutex) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("IMC - SYSTEMUTIL_THR_MutexLock failed");
    }

    f_ATM_TEST_mockFuncCount[mockFunc]++;

    ATM_TEST_LOG_REPORT_2("Incremented function %s (%d)", ATM_TEST_MOCK_FUNC_Name(mockFunc), mockFunc);

    if (SYSTEMUTIL_SYNC_CondBroadcast(&f_ATM_TEST_mockWaitCond) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("IMC - SYSTEMUTIL_SYNC_CondBroadcast failed");
    }

    if (SYSTEMUTIL_THR_MutexUnlock(&f_ATM_TEST_mockWaitCondMutex) != SYSTEMUTIL_STATUS_OK)
    {
        ATM_TEST_LOG_ERROR_0("IMC - SYSTEMUTIL_THR_MutexUnLock failed");
    }

}

SYSTEM_STATUS ATM_TEST_CheckMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc, uint32_t expectedCount)
{
    SYSTEM_STATUS status = ATM_STATUS_OK;

    ATM_TEST_DEBUG_DEFINE_FUNC("ATM_TEST_CheckMockFuncExecutedCount")

    if (expectedCount != f_ATM_TEST_mockFuncCount[mockFunc])
    {
        ATM_TEST_LOG_ERROR_4("The mock function %s (%d) has been called %d times when %d were expected",
                ATM_TEST_MOCK_FUNC_Name(mockFunc), mockFunc, f_ATM_TEST_mockFuncCount[mockFunc], expectedCount);
        status = ATM_STATUS_ERROR;
    }

    return (status);
}

/**
 * @brief Get the mock function executed count
 * @param[in] mockFunc mock function
 * @param[out] callCount execution count
 */
void ATM_TEST_GetMockFuncExecutedCount(ATM_TEST_MOCK_FUNC mockFunc, uint32_t *callCount)
{
    *callCount = f_ATM_TEST_mockFuncCount[mockFunc];

}

/*************************** end of mock function sync support functions *******************************/


ATM_TEST_SYSTEMITC_API_QUEUE* ATM_TEST_asyncEventQueue_getQueue(void)
{
	return ATM_TEST_asyncEventQueue_getQueueByNum(ATM_TEST_QUEUE_MAIN);
}
/*===========================================================================*/
ATM_TEST_SYSTEMITC_API_QUEUE* ATM_TEST_asyncEventQueue_getQueueByNum(ATM_TEST_QUEUE queue){
	char fifo_name[] = "/fifo/atm_test_itc000"; /* good for up to 1000 queues! */
	static ATM_TEST_SYSTEMITC_API_QUEUE eventQueue[ATM_TEST_QUEUE_LAST];
	static bool eventQueueCreated[ATM_TEST_QUEUE_LAST]; /* static variables are initialized to 0 */
	if (!eventQueueCreated[queue]){
		sprintf(fifo_name, "/fifo/atm_test_itc%d", queue);
        ATM_TEST_TRY(ATM_TEST_SYSTEMITC_API_CreateEventQueue(&(eventQueue[queue]), fifo_name));
		eventQueueCreated[queue] = true;
		ATM_TEST_Time_Delay(1,0);
	}
	return &(eventQueue[queue]);
}
/*===========================================================================*/
void ATM_TEST_DeleteTestQueues(void) 
{
	ATM_TEST_DEBUG_DEFINE_FUNC(DeleteTestQueues)
	
	SYSTEM_STATUS stat = ATM_STATUS_OK;
	ATM_TEST_QUEUE queue;
	for (queue = 0; queue < ATM_TEST_QUEUE_LAST; queue++) {
		stat = ATM_TEST_SYSTEMITC_API_DeleteEventQueue(ATM_TEST_asyncEventQueue_getQueueByNum(queue));
		ATM_TEST_LOG_REPORT_2("closing queue:[%d], stat:[0x%x]", queue, stat);
	}
}
/*===========================================================================*/
void ATM_TEST_asyncEventQueue_readEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, 
										ATM_TEST_ASYNC_EVENT_TYPE expectedEvent, 
										uint32_t expectedPayloadsize, void *payload)
{	
	ATM_TEST_DEBUG_DEFINE_FUNC(asyncEventQueue_readEvent)
	
	uint32_t payloadSize = expectedPayloadsize;
	uint32_t event;

	ATM_TEST_LOG_REPORT_2("expected event:%u, expected payload size:%u", (uint32_t)expectedEvent, expectedPayloadsize);

	ATM_TEST_TRY(ATM_TEST_SYSTEMITC_API_PendEvent(qhandle, ATM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME));
	ATM_TEST_TRY(ATM_TEST_SYSTEMITC_API_ReadEvent(qhandle, &event, payload, &payloadSize));
	if (event != (uint32_t)expectedEvent){
		ATM_TEST_LOG_ERROR_2("error: expected event:%u got event:%u", (uint32_t)expectedEvent, event);
	}
	if (payloadSize != expectedPayloadsize){
		ATM_TEST_LOG_ERROR_2("error: expected payload size:%u got payload size:%u", expectedPayloadsize, payloadSize);
	}
	CU_ASSERT_FATAL(event == (uint32_t)expectedEvent && payloadSize == expectedPayloadsize);
}
/*===========================================================================*/

void ATM_TEST_asyncEventQueue_readUnknownEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, 
											   ATM_TEST_ASYNC_EVENT_TYPE *event, 
											   uint32_t *payloadSize, 
											   void *payload)
{
	ATM_TEST_TRY(ATM_TEST_SYSTEMITC_API_PendEvent(qhandle, ATM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME));
	ATM_TEST_TRY(ATM_TEST_SYSTEMITC_API_ReadEvent(qhandle, (uint32_t*)event, payload, payloadSize));
}
/*===========================================================================*/
void ATM_TEST_asyncEventQueue_checkNoEventReceived(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(checkNoEventReceived)	
	SYSTEM_STATUS stat = ATM_STATUS_OK;

	ATM_TEST_LOG_REPORT_0("Start");

    stat = ATM_TEST_SYSTEMITC_API_PendEvent(qhandle, 400);
	ATM_TEST_LOG_REPORT_0("End");
    
	CU_ASSERT(stat == SYSTEMITC_TIMEOUT);
    
}
/*===========================================================================*/
void ATM_TEST_Time_Delay(uint32_t sec, uint16_t milly)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Time_Delay)
	
	struct timeval to;

    to.tv_sec = sec;
    to.tv_usec = milly * 1000;
	ATM_TEST_LOG_REPORT_2( "Go to sleep! %d sec, %d usec",
			to.tv_sec,
			to.tv_usec );

	select(0, NULL, NULL, NULL, &to);
	ATM_TEST_LOG_REPORT_0( "I woke!" );
}



