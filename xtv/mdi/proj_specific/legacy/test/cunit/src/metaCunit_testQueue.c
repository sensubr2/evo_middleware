/*===========================================================================*/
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
/*===========================================================================*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"metaCunit_testQueue.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "porting.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "metaCunit_testQueue.h"


#define NUM_OF_QUEUES	4

#define MAX_SEM_COUNT	1

#define META_WAIT_TIMEOUT	10000
static int acquire =0;
static int release =0;

/******************** TYPE DEFINITIONS ****************************************/

typedef struct _MDI_TEST_QUEUE
{
	QUEUE_EVENT		queueEvents[MAX_EVENTS_PER_QUEUE];	/* cyclic array of events */
	int				firstEvent;							/* first ("oldest") event in 
														   queue - event to read */
    int				nextFreeEvent;						/* free "slot" in queue
														   to write the event to */
}MDI_TEST_QUEUE;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

META_STATUS isValidQueueHandle(META_QUEUE_HANDLE queueHandle);
META_STATUS	isQueueEmpty(META_QUEUE_HANDLE	queueHandle,
						 XBOOL				*pQueueEmpty);


/******************** MODULE-LEVEL DATA ***************************************/
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
#endif

static META_OS_SEMAPHORE			queueSem;
static HANDLE						synchTestSemHandle;

static MDI_TEST_QUEUE				aTestQueues[NUM_OF_QUEUES]; /* an array of queues, queue per task */

/*	An array of queue handles.
	Passive calls that can read from more than one queue, 
	will access this array.
	The index in the array is the relevant passive call */
static META_QUEUE_HANDLE			aPassiveCallQueueToReadFrom[NUM_OF_SHARED_QUEUES];

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS McQInit()
{
	META_STATUS		metaStatus;
	int				osStatus;
	int				i;
	int				j;

	metaStatus = META_SUCCESS;
	for (i=0;i<NUM_OF_QUEUES;i++)
	{
		aTestQueues[i].firstEvent = 0;
		aTestQueues[i].nextFreeEvent = 0;
		for (j=0;j<MAX_EVENTS_PER_QUEUE;j++)
		{
			aTestQueues[i].queueEvents[j].eventId = EVENT_NOT_INIT;
		}
	}
	
	for (i=0;i<NUM_OF_SHARED_QUEUES;i++)
	{
		aPassiveCallQueueToReadFrom[i] = INVALID_QUEUE;
	}

	if ((osStatus = NDS_OS_CreateSemaphore(&queueSem, 1)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_ERROR, "McQInit: NDS_OS_CreateSemaphore returned status %d for queueSem!",
					  osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	if (metaStatus == META_SUCCESS)
	{
		synchTestSemHandle = CreateSemaphore(NULL,MAX_SEM_COUNT,MAX_SEM_COUNT,NULL);
	    if (synchTestSemHandle == NULL) 
	    {
			META_PRINT_0(META_MESSAGE_ERROR, "McQInit: CreateSemaphore failed for synchTestSem!");
			metaStatus = META_FAIL_RTOS;
	    }
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McQAcquireSynchTestSem(void)
{
	META_STATUS				metaStatus;
	XULONG					waitResult;

	metaStatus = META_SUCCESS;

	acquire++;
	META_PRINT_2 (META_MESSAGE_DEBUG,"acquiring acquire=%d, releas=%d",acquire, release);
	waitResult = WaitForSingleObject(synchTestSemHandle, INFINITE /*META_WAIT_TIMEOUT*/); /* should be INFINITE when running with debugger */
	if (waitResult != WAIT_OBJECT_0)
	{
		if (waitResult == WAIT_TIMEOUT)
		{
			/* The time-out interval elapsed, and the object's state is nonsignaled. */
			META_PRINT_0(META_MESSAGE_ERROR,
						 "McQAcquireSynchTestSem: "
						 "WaitForSingleObject returned WAIT_TIMEOUT!");
			metaStatus = META_FAIL_RTOS;
		}
		else
			/* WAIT_FAILED */
			{
				META_PRINT_1(META_MESSAGE_ERROR,
							 "McQAcquireSynchTestSem: "
							 "WaitForSingleObject returned WAIT_FAILED! status =%d",GetLastError());
				metaStatus = META_FAIL_RTOS;
			}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS McQReleaseSynchTestSem(void)
{
	META_STATUS			metaStatus;

	release++;
	META_PRINT_2 (META_MESSAGE_DEBUG,"releasing acquire=%d, releas=%d",acquire, release);
	metaStatus = META_SUCCESS;

	if (!ReleaseSemaphore(synchTestSemHandle,1,NULL))
	{
		META_PRINT_1  (META_MESSAGE_ERROR,
					  "McQReleaseSynchTestSem: "
					  "ReleaseSemaphore failed! status =%d",GetLastError());
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS McQWriteEventToQueue(META_QUEUE_HANDLE		queueHandle, 
								  QUEUE_EVENT			*pEventQueue)
{
	META_STATUS			metaStatus;
	int					osStatus;
	MDI_TEST_QUEUE		*pTestQueue;
	int					eventIndex;

	metaStatus = isValidQueueHandle(queueHandle);

	if (metaStatus == META_SUCCESS)
	{
		if ((osStatus = NDS_OS_RequestSemaphore(queueSem)) != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_ERROR,
						  "McQWriteEventToQueue: NDS_OS_RequestSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}
		else
		{
			pTestQueue = &aTestQueues[queueHandle];

			eventIndex = pTestQueue->nextFreeEvent;
			
			if (pTestQueue->queueEvents[eventIndex].eventId != EVENT_NOT_INIT)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "McQWriteEventToQueue: nextFreeEvent=%d in queue=%s, is not free...",
							 eventIndex,
							 queueNametoStrings[queueHandle]);
				metaStatus = META_FAILURE;
			}
			else
			{
				META_PRINT_3(META_MESSAGE_DEBUG,
							 "McQWriteEventToQueue: nextFreeEvent=%d in queue=%s, eventId=%s",
							 eventIndex,
							 queueNametoStrings[queueHandle],
							 eventNameToString[pEventQueue->eventId]);
				
				pTestQueue->queueEvents[eventIndex] = *pEventQueue;
				pTestQueue->nextFreeEvent = (pTestQueue->nextFreeEvent+1)%MAX_EVENTS_PER_QUEUE;
			}
			
			if ((osStatus = NDS_OS_ReleaseSemaphore(queueSem)) != NDS_OS_STATUS_OK)
			{
				META_PRINT_1  (META_MESSAGE_ERROR,
							  "McQWriteEventToQueue: NDS_OS_RequestSemaphore returned status %d!",
							   osStatus);
				metaStatus = META_FAIL_RTOS;
			}
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McQReadEventFromQueue(META_QUEUE_HANDLE	queueHandle, 
								   QUEUE_EVENT			*pEventQueue)
{
	META_STATUS			metaStatus;
	int					osStatus;
	MDI_TEST_QUEUE	    *pTestQueue;
	int					eventIndex;
	XBOOL				bIsEmpty;

	metaStatus = isValidQueueHandle(queueHandle);

	if (metaStatus == META_SUCCESS)
	{
		/* the semaphore will be released at McQAreAllQueuesEmpty */
		if ((osStatus = NDS_OS_RequestSemaphore(queueSem)) != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_ERROR,
						  "McQReadEventFromQueue: NDS_OS_RequestSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}
		else
		{
			metaStatus = isQueueEmpty(queueHandle,&bIsEmpty);
			if (bIsEmpty == XTRUE)
			{
				/* queue is empty - can't read event. return failure */
				metaStatus = META_FAILURE;
			}
			else
			{
				pTestQueue = &aTestQueues[queueHandle];

				eventIndex = pTestQueue->firstEvent;
				
				if (pTestQueue->queueEvents[eventIndex].eventId == EVENT_NOT_INIT)
				{
					META_PRINT_2(META_MESSAGE_ERROR,
								"McQReadEventFromQueue: firstEvent=%d in queue=%s, is not initalized...",
								eventIndex,
								queueNametoStrings[queueHandle]);
					metaStatus = META_FAILURE;
				}
				else
				{
					META_PRINT_3(META_MESSAGE_DEBUG,
								 "McQReadEventFromQueue: firstEvent=%d in queue=%s, eventId=%s",
								 eventIndex,
								 queueNametoStrings[queueHandle],
								 eventNameToString[pTestQueue->queueEvents[eventIndex].eventId]);
					*pEventQueue = pTestQueue->queueEvents[eventIndex];
					pTestQueue->queueEvents[eventIndex].eventId = EVENT_NOT_INIT;
					pTestQueue->firstEvent = (pTestQueue->firstEvent+1)%MAX_EVENTS_PER_QUEUE;
				}
			}
					}
	}

	return (metaStatus);
}

/*****************************************************************************/
META_STATUS	McQAreAllQueuesEmpty(XBOOL		*pQueueEmpty)
{
	META_STATUS		metaStatus;
	int				queueHandle;
	int				osStatus;
	XBOOL			bIsEmpty;

	metaStatus = META_SUCCESS;
	bIsEmpty = XTRUE;
	for (queueHandle=0; (queueHandle<NUM_OF_QUEUES) && (bIsEmpty == XTRUE) && (metaStatus==META_SUCCESS); queueHandle++)
	{
		metaStatus = isQueueEmpty(queueHandle,&bIsEmpty);
	}

	if (metaStatus == META_SUCCESS)
	{
		*pQueueEmpty = bIsEmpty;
	}

	/* releasing the semaphore, assuming that the semaphore was acquired while reading from the queue */
	if ((osStatus = NDS_OS_ReleaseSemaphore(queueSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_ERROR,
							"McQAreAllQueuesEmpty: NDS_OS_RequestSemaphore returned status %d!",
							osStatus);
		metaStatus = META_FAIL_RTOS;
	}
		
	return (metaStatus);
}

/*****************************************************************************/
META_STATUS McQSetPassiveCallQueueToReadFrom(
									META_PASSIVE_HANDLE	passiveCallHandle,
									META_QUEUE_HANDLE	queueHandle)
{
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;
	if (	(passiveCallHandle < NUM_OF_SHARED_QUEUES)
		&&	(passiveCallHandle >= 0)
		)
	{
		if (queueHandle != INVALID_QUEUE)
		{
			metaStatus = isValidQueueHandle(queueHandle);
		}
		if (	(metaStatus == META_SUCCESS)
			||	(queueHandle == INVALID_QUEUE)
			)
		{
			aPassiveCallQueueToReadFrom[passiveCallHandle] = queueHandle;
		}
	}
	else
	{
		META_PRINT_1 (META_MESSAGE_ERROR,
					  "McQSetPassiveCallQueueToReadFrom: invalid passiveCallHandle=%d",
					  passiveCallHandle);
		metaStatus = META_FAILURE;
	}

	return (metaStatus);
}

/*****************************************************************************/
META_STATUS McQGetPassiveCallQueueToReadFrom(
									META_PASSIVE_HANDLE	passiveCallHandle,
									META_QUEUE_HANDLE	*pQueueHandle)
{
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;
	if (	(passiveCallHandle < NUM_OF_SHARED_QUEUES)
		&&	(passiveCallHandle >= 0)
		)
	{
		if (metaStatus == META_SUCCESS)
		{
			*pQueueHandle = aPassiveCallQueueToReadFrom[passiveCallHandle];
		}
	}
	else
	{
		META_PRINT_1 (META_MESSAGE_ERROR,
					  "McQGetPassiveCallQueueToReadFrom: invalid passiveCallHandle=%d",
					  passiveCallHandle);
		metaStatus = META_FAILURE;
	}

	return (metaStatus);
}

/*****************************************************************************/
META_STATUS McQPrintAllTestQueues()
{
	META_STATUS			metaStatus;
	META_QUEUE_HANDLE	queueHandle;

	META_PRINT_0(moduleDebug, "McQPrintAllTestQueues: start");
	
	for (queueHandle=0;queueHandle<NUM_OF_QUEUES;queueHandle++)
	{
		metaStatus = McQPrintTestQueue(queueHandle);
	}

	META_PRINT_0(moduleDebug, "McQPrintAllTestQueues: finish");
	
	return (metaStatus);
}

/*****************************************************************************/
META_STATUS McQPrintTestQueue(META_QUEUE_HANDLE	queueHandle)
{
	META_STATUS		metaStatus;
	int				osStatus;
	int				j;
	XBOOL			bIsEmpty;

	metaStatus = isValidQueueHandle(queueHandle);

	if (metaStatus == META_SUCCESS)
	{
		if ((osStatus = NDS_OS_RequestSemaphore(queueSem)) != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_ERROR,
						  "McQPrintTestQueue: NDS_OS_RequestSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}
		else
		{
			META_PRINT_0(moduleDebug,"*******************************");
			META_PRINT_1 (moduleDebug,
						  "queueHandle = %s",
						  queueNametoStrings[queueHandle]);

			metaStatus = isQueueEmpty(queueHandle,&bIsEmpty);
			if (bIsEmpty == XFALSE)
			{
				META_PRINT_3(moduleDebug,
							 "%s: firstEvent=%d, nextFreeEvent=%d",
							 queueNametoStrings[queueHandle],
							 aTestQueues[queueHandle].firstEvent,
							 aTestQueues[queueHandle].nextFreeEvent);

				META_PRINT_1(moduleDebug,
							 "%s event's list:",
							 queueNametoStrings[queueHandle]);

				for (j=0;j<MAX_EVENTS_PER_QUEUE;j++)
				{
					META_PRINT_2(moduleDebug,
								 "%d - %s",
								 j,
								 eventNameToString[aTestQueues[queueHandle].queueEvents[j].eventId]);
				}
			}
			else
			{
				META_PRINT_1(moduleDebug,"Queue=%s is empty",
					queueNametoStrings[queueHandle]);
			}

			if ((osStatus = NDS_OS_ReleaseSemaphore(queueSem)) != NDS_OS_STATUS_OK)
			{
				META_PRINT_1  (META_MESSAGE_ERROR,
							  "McQPrintTestQueue: NDS_OS_RequestSemaphore returned status %d!",
							   osStatus);
				metaStatus = META_FAIL_RTOS;
			}
		}
	}

	return (metaStatus);
}

/******************************************************************************
 *
 * isValidQueueHandle -- Checks if the queue handle is valid
 *
 * INPUTS
 *		queueHandle				-> queue handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if handle is valid,
 *							META_FAILURE if handle is invalid
 *
 ******************************************************************************/
META_STATUS isValidQueueHandle(META_QUEUE_HANDLE queueHandle)
{
	META_STATUS		metaStatus;

	if (	(queueHandle < NUM_OF_QUEUES)
		&&	(queueHandle >= 0)
		)
	{
		metaStatus = META_SUCCESS;
	}
	else
	{
		META_PRINT_1 (META_MESSAGE_ERROR,
					  "isValidQueueHandle: Invalid queue handle %d",
					  queueHandle);
		metaStatus = META_FAILURE;
	}

	return (metaStatus);
}

/*===========================================================================
 *
 *	isQueueEmpty - Check if queue is empty (i.e no events in queue)
 *
 *	*** Assumes that queueSem is already acquired ****
 *
 *	 @param[in]   queueHandle   queue handle - an index to the queue's 
 *								global array
 *	 @param[out]  queueEmpty	XTRUE - if queue is empty
 *								XFALSE - if queue is not empty
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*****************************************************************************/
META_STATUS	isQueueEmpty(META_QUEUE_HANDLE	queueHandle,
						 XBOOL				*pQueueEmpty)
{
	META_STATUS		metaStatus;
	
	metaStatus = isValidQueueHandle(queueHandle);

	if (metaStatus == META_SUCCESS)
	{
		if (aTestQueues[queueHandle].firstEvent == aTestQueues[queueHandle].nextFreeEvent)
		{
			*pQueueEmpty = XTRUE;
			/*META_PRINT_1(moduleDebug,"isQueueEmpty: Queue=%s is empty",
						 queueNametoStrings[queueHandle]);*/
		}
		else
		{
			*pQueueEmpty = XFALSE;
/*			META_PRINT_1(moduleDebug,"isQueueEmpty: Queue=%s is NOT empty",
						 queueNametoStrings[queueHandle]);*/
		}
	}

	return (metaStatus);
}
