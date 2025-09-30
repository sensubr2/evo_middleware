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

#include "asm_test_common.h"
#include <sys/select.h>
#include "asm_test_debug.h"

ASM_TEST_DEFINE_LOGGING_ID


/********************** functions ***************************/

ASM_TEST_SYSTEMITC_API_QUEUE* ASM_TEST_asyncEventQueue_getQueue(void){
	return ASM_TEST_asyncEventQueue_getQueueByNum(ASM_TEST_QUEUE_MAIN);
}
/*===========================================================================*/
ASM_TEST_SYSTEMITC_API_QUEUE* ASM_TEST_asyncEventQueue_getQueueByNum(ASM_TEST_Queue queue){
	char fifo_name[] = "/fifo/asm_test_itc000"; /* good for up to 1000 queues! */
	static ASM_TEST_SYSTEMITC_API_QUEUE eventQueue[ASM_TEST_QUEUE_LAST];
	static bool eventQueueCreated[ASM_TEST_QUEUE_LAST]; /* static variables are initialized to 0 */

	DIAG_DECLARE_FUNCTION("ASM_TEST_asyncEventQueue_getQueueByNum");

	if (!eventQueueCreated[queue]){
		sprintf(fifo_name, "/fifo/asm_test_itc%d", queue);
        ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_CreateEventQueue(&(eventQueue[queue]), fifo_name));
		eventQueueCreated[queue] = true;
		ASM_TEST_Time_Delay_One_Sec();
	}
	return &(eventQueue[queue]);
}
/*===========================================================================*/
void ASM_TEST_DeleteTestQueues(void) {
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	ASM_TEST_Queue queue;

  DIAG_DECLARE_FUNCTION("ASM_TEST_DeleteTestQueues");

	for (queue = 0; queue < ASM_TEST_QUEUE_LAST; queue++) {
		stat = ASM_TEST_SYSTEMITC_API_DeleteEventQueue(ASM_TEST_asyncEventQueue_getQueueByNum(queue));
		ASM_TEST_LOG_LOW_REPORT_2("closing queue %d, stat=0x%x", queue, stat);
	}
}
/*===========================================================================*/
void ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload){
	uint32_t payloadSize = expectedPayloadsize;
	uint32_t event;

  DIAG_DECLARE_FUNCTION("ASM_TEST_asyncEventQueue_readEvent");

	ASM_TEST_LOG_LOW_REPORT_2("expected event:%u, expected payload size:%u", (uint32_t)expectedEvent, expectedPayloadsize);

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PendEvent(qhandle, ASM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME));
	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_ReadEvent(qhandle, &event, payload, &payloadSize));
	
	if (event != (uint32_t)expectedEvent){
		ASM_TEST_LOG_ERROR_2("expected event:%u got event:%u", (uint32_t)expectedEvent, event);
	}
	if (payloadSize != expectedPayloadsize){
		ASM_TEST_LOG_ERROR_2("expected payload size:%u got payload size:%u", expectedPayloadsize, payloadSize);
	}
	CU_ASSERT_FATAL(event == (uint32_t)expectedEvent && payloadSize == expectedPayloadsize);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_TEST_asyncEventQueue_readEventWithTimeout(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE expectedEvent, uint32_t expectedPayloadsize, void *payload, int timeout){
	uint32_t payloadSize = expectedPayloadsize;
	uint32_t event;
	SYSTEM_STATUS status;

  DIAG_DECLARE_FUNCTION("ASM_TEST_asyncEventQueue_readEventWithTimeout");

	ASM_TEST_LOG_LOW_REPORT_3("expected event:%u, expected payload size:%u, timeout = 0x%x", (uint32_t)expectedEvent, expectedPayloadsize, timeout);

	status = ASM_TEST_SYSTEMITC_API_PendEvent(qhandle, timeout);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_ReadEvent(qhandle, &event, payload, &payloadSize));
		if (event != (uint32_t)expectedEvent){
			ASM_TEST_LOG_ERROR_2("expected event:%u got event:%u", (uint32_t)expectedEvent, event);
		}
		if (payloadSize != expectedPayloadsize){
			ASM_TEST_LOG_ERROR_2("expected payload size:%u got payload size:%u", expectedPayloadsize, payloadSize);
		}
		CU_ASSERT_FATAL(event == (uint32_t)expectedEvent && payloadSize == expectedPayloadsize);
	}
	return status;
}

/*===========================================================================*/

void ASM_TEST_asyncEventQueue_readUnknownEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, ASM_TEST_ASYNC_EVENT_TYPE *event, uint32_t *payloadSize, void *payload){
    
	DIAG_DECLARE_FUNCTION("ASM_TEST_asyncEventQueue_readUnknownEvent");

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PendEvent(qhandle, ASM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME));
	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_ReadEvent(qhandle, (uint32_t*)event, payload, payloadSize));
}

void ASM_TEST_asyncEventQueue_noEventToRead(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle){
	CU_ASSERT_FATAL(ASM_TEST_SYSTEMITC_API_PendEvent(qhandle, ASM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME)==SYSTEMITC_TIMEOUT);
}

/*===========================================================================*/
void ASM_TEST_Time_Delay_One_Sec( void )
{
    struct timeval to;

    DIAG_DECLARE_FUNCTION("ASM_TEST_Time_Delay_One_Sec");

    to.tv_sec = 1;
    to.tv_usec = 0;
	ASM_TEST_LOG_LOW_REPORT_2( "ASM_TEST_Time_Delay_One_Sec: Go to sleep! %d sec, %d usec",
			to.tv_sec,
			to.tv_usec );

	select(0, NULL, NULL, NULL, &to);
	ASM_TEST_LOG_LOW_REPORT_0( "ASM_TEST_Time_Delay_One_Sec: I woke!" );
}

/*===========================================================================*/

void ASM_TEST_Time_Delay(uint32_t seconds)
{
    struct timeval to;

    to.tv_sec = seconds;
    to.tv_usec = 0;
	printf( "ASM_TEST_Time_Delay: Go to sleep! %d sec, %d usec \n",
			to.tv_sec,
			to.tv_usec );

	select(0, NULL, NULL, NULL, &to);
	printf( "ASM_TEST_Time_Delay: I woke! \n" );
}

void ASM_TEST_Time_DelayMilli(uint32_t milli)
{
    struct timeval to;

    to.tv_sec = 0;
    to.tv_usec = milli*1000;
	printf( "ASM_TEST_Time_DelayMilli: Go to sleep! %d sec, %d usec \n",
			to.tv_sec,
			to.tv_usec );

	select(0, NULL, NULL, NULL, &to);
	printf( "ASM_TEST_Time_DelayMilli: I woke! \n" );
}
