/*
	Copyright (c) NDS Limited 2006-2008

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef SYSTEMITC_H
#define SYSTEMITC_H

/*****************************************************************************/
/************************* I N C L U D E S ***********************************/
/*****************************************************************************/
#include <stdint.h>
#include "systemitc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
@if STANDALONE_ICD
@mainpage SYSTEMITC_API ICD Main Page
@par Darwin Platform Components
- @ref SYSTEMITC_API
@endif
*/

/**
 * @defgroup SYSTEMITC_API SYSTEMITC_API: The SYSTEMITC defines and functions
 */

/**
@addtogroup SYSTEMITC_API

The SYSTEMITC library allows message queues to be created for communication between threads.

@par Usage

The below example code shall demonstrate the usage of SYSTEMITC API. Thread 1 initialises
SYSTEMITC and creates a SYSTEMITC queue. This queue handle is used to post the messages
on the queue.

The queue handle should be shared with another thread (for example, via global variable between
two threads) which needs to read these messages and process them.

This thread waits for an event to be posted onto the message queue and then reads it.
It waits until an event appears on the event queue or an optional timeout occurs. Thread 2 Usage 1
below explains this case.

There is also another way by which a thread can get a POSIX file descriptor for the queue and
use with select or poll.

First the thread needs to retrieve the POSIX file descriptor associated with the specified event
queue. Then depending on the successful poll, it needs to read the message on the queue.
This procedure is explained in Thread 2 Usage 2 in the below example code.

@par Example Code
@par
Example of SYSTEMITC Usage
@code

// Message IDs within the component
#define COMP_MSG_ID 0x01

Thread 1 - Initialisation, Termination and Message Send:
-----------------------------------------------
SYSTEMITC_API_QUEUE g_Comp_EvQueue;

// Component Initialisation code
void COMP_Init(void)
{
	//...Initialisation code...
	if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
	{
		// Log Error
	}
	else if (SYSTEMITC_API_CreateEventQueue(&g_Comp_EvQueue) != SYSTEMITC_OK)
	{
	   // Log Error
	}
	else
	{
		//... Other Initialisation code ...
	}

	// Start COMP_tasks_function (given below in Usage 1) as a separate thread to monitor the message queue
	// OR
	// A separate thread needs to poll on the queue fd as shown in the example Usage 2.
}

// Component Terminate function
void COMP_Term(void)
{
	// Other Terminate code in the order the initialisation was carried out
	if (SYSTEMITC_OK != SYSTEMITC_API_DeleteEventQueue(&g_Comp_EvQueue))
	{
		// Log Error
	}

	if (SYSTEMITC_API_Term() != SYSTEMITC_OK)
	{
		// Log Error
	}

	// Other Terminate code in the order the initialisation was carried out
}

// Function to send SYSTEMITC message
void COMP_SendMessage()
{
	uint32 dummy_message = 0x01;
	if (SYSTEMITC_API_PostEvent(&g_Comp_EvQueue,
								COMP_MSG_ID,
								&dummy_message,
								sizeof(dummy_message)) != SYSTEMITC_OK)
	{
		// Log and return Error
	}
}

Thread 2 Usage 1: Pending on Queue
-------------------------------
extern SYSTEMITC_API_QUEUE g_Comp_EvQueue;

void COMP_tasks_function()
{
	SYSTEM_STATUS status;
	uint32 event, payloadsize;
	uint8* payload;

	while(condition)
	{
		status = SYSTEMITC_API_PendEvent(&g_Comp_EvQueue, SYSTEMITC_API_PEND_FOREVER);

		if (status == SYSTEMITC_OK)
		{
			payload_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
			// Allocate sufficient memory for payload
			status = SYSTEMITC_API_ReadEvent(&g_Comp_EvQueue, &event, &payload, &payload_size);

			if(status == SYSTEMITC_OK)
			{
				// process message
			}
		}
	}
}


Thread 2 Usage 2: Polling on Queue
------------------------------
extern SYSTEMITC_API_QUEUE g_Comp_EvQueue;
struct pollfd;
uint32 comp_num_polls = 0;

void COMP_Poll_Init()
{
	pollfd.events = POLLIN;
	pollfd.revents = 0;
	comp_num_polls++;
}

void COMP_Poll()
{
	SYSTEM_STATUS status;

	poll(&pollfd, comp_num_polls, SYSTEMITC_API_PEND_FOREVER);

	if (((uint16)pollfd.revents & (uint16_t)POLLIN) ||
			 ((uint16)pollfd.revents & (uint16_t)POLLPRI))
	{
		int inFd;
		(void)SYSTEMITC_API_GetFileDescriptor(&g_Comp_EvQueue, &inFd);

		if (pollfd.fd == inFd)
		{
			// Read the message as described in Usage 1 example code
		}
		else
		{
			// Error handling
		}
	}
}

@endcode

 * @{
 */

/** @cond PUBLIC_API */

/*****************************************************************************/
/*************************** M A C R O S  ************************************/
/*****************************************************************************/
#define SYSTEMITC_API_NAME_NULL_CHARACTER_LEN	 (1) /*!< @brief length of terminating NULL character */
#define SYSTEMITC_API_MAX_INTERFACE_NAME_LEN	  (40+SYSTEMITC_API_NAME_NULL_CHARACTER_LEN) /*!< @brief The maximum length of a queue name */
#define SYSTEMITC_API_MAX_PIPE_NAME_LEN		   (40+SYSTEMITC_API_NAME_NULL_CHARACTER_LEN) /*!<@brief The maximum length of the queue name */
#define SYSTEMITC_API_MAX_PAYLOAD_SIZE			(500U) /*!< @brief The maximum size of message payload that can be passed across ITC */
#define SYSTEMITC_API_PEND_FOREVER				(-1) /*!< @brief Using this constant causes #SYSTEMITC_API_PendEvent() to never time out. */


/*****************************************************************************/
/************************* D E F I N I T I O N S *****************************/
/*****************************************************************************/

/** @brief SYSTEMITC_API_QUEUE Queue structure
 * This structure contains the information required to use an ITC queue.  It
 * should be stored in memory allocated for the duration of the use of the ITC
 * queue, so it is recommended to allocate structures of this type statically.
 *
 * A pointer to this structure is passed to #SYSTEMITC_API_CreateEventQueue() to
 * initialise it, and then the same pointer to this structure is passed to
 * #SYSTEMITC_API_PostEvent(), #SYSTEMITC_API_PendEvent(), #SYSTEMITC_API_ReadEvent() and
 * SYSTEMITC_API_DeleteEventQueue().  It is an error to copy this structure or modify
 * it in any way other than by #SYSTEMITC_API_CreateEventQueue() or
 * #SYSTEMITC_API_DeleteEventQueue().  After #SYSTEMITC_API_DeleteEventQueue() has been called
 * the structure needs to be re-initialised with #SYSTEMITC_API_CreateEventQueue() before
 * it can be reused.
 */
typedef struct SYSTEMITC_API_QueueTag
{
	int read_fd;	/*!< @brief File descriptor for read side of queue. */
	int write_fd;   /*!< @brief File descriptor for write side of queue. */
	uint32_t index; /*!< @brief Queue index used to build fifo name. */
	uint32_t pid;   /*!< @brief Pid used to build fifo name. */
}SYSTEMITC_API_QUEUE;

/*****************************************************************************/
/************************** P U B L I C  A P I *******************************/
/*****************************************************************************/
void  SYSTEMITC_API_SetFifoRoot(char *root);

/**  @brief Terminates SYSTEMITC's interface API.
  *  Terminates SYSTEMITC's interface API.
  *  @retval #SYSTEMITC_OK
  *  @retval #SYSTEMITC_NOT_OK
  */
SYSTEM_STATUS SYSTEMITC_API_Term(void);

/**  @brief Initialises SYSTEMITC's interface API.
  *  Initialises SYSTEMITC's interface API.
  *  @retval #SYSTEMITC_OK
  *  @retval #SYSTEMITC_NOT_OK
  */
SYSTEM_STATUS SYSTEMITC_API_Init(void);

/** @brief Create an event queue.
  * Initialises an event queue structure with a given name.The name is of the format /fifo/itc_pxxxxxxxx_qyyyy
  * where xxxxxxxx is the PID in hexadecimal and yyyy is the index in decimal. The queue needs a name since it
  * represents a file in the filesystem.
  * @param[out] qhandle		 Pointer to the structure to be used to access the queue.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  * @retval #SYSTEMITC_NOT_OK
  */
SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue(SYSTEMITC_API_QUEUE *qhandle);

/** @brief Post an event to an event queue.
  * Posts an event to an event queue and returns immediately.  The event can be
  * retrieved from the event queue with #SYSTEMITC_API_ReadEvent().
  * @param[in] qhandle	 Pointer to a queue structure.
  * @param[in] event	   The event tag.  Reappears as the event parameter to #SYSTEMITC_API_ReadEvent().
  * @param[in] payload	 The payload of the event.
  * @param[in] payloadsize The length of the payload in bytes.  Must be less than or equal to #SYSTEMITC_API_MAX_PAYLOAD_SIZE.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_NOT_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  */
SYSTEM_STATUS SYSTEMITC_API_PostEvent(const SYSTEMITC_API_QUEUE *qhandle, uint32_t event, const void *payload, uint32_t payloadsize);

/** @brief Wait for an event to be posted onto an event queue.
  * Waits until an event appears on the event queue or an optional timeout occurs.
  * @param[in] qhandle Pointer to a queue structure.
  * @param[in] timeout The length of time in milliseconds to wait before timing out.  Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_TIMEOUT
  * @retval #SYSTEMITC_NOT_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  */
SYSTEM_STATUS SYSTEMITC_API_PendEvent(const SYSTEMITC_API_QUEUE *qhandle, int32_t timeout);


/** @brief Get POSIX file descriptor for use with select or poll.
  * Retrieves the POSIX file descriptor associated with the specified event queue.
  * This is useful for using poll or select instead of #SYSTEMITC_API_PendEvent.
  * @param[in] qhandle Pointer to the queue structure.
  * @param[out] fd File descriptor to the event queue.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  */
SYSTEM_STATUS SYSTEMITC_API_GetFileDescriptor(const SYSTEMITC_API_QUEUE *qhandle, int *fd);

/** @brief Retrieve an event and its payload from the event queue, return status #SYSTEMITC_NOT_OK if the queue is empty.
  * When an event has been posted to a queue with #SYSTEMITC_API_PostEvent() the event identifier posted
  * and the attached payload can be retrieved with this function.
  * @param[in] qhandle		 Pointer to the queue structure.
  * @param[out] event		  The tag of the event that was posted.  Can be used to differentiate between different event types.
  * @param[out] payload		Should point to a buffer of up to #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
  *
  * @param[in,out] payloadsize Input the maximum length of the payload; Returns the actual length of the payload. If the message is
  *							longer than the specified length it will be discarded and #SYSTEMITC_ERR_PARAMETER error code will be returned.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  * @retval #SYSTEMITC_NOT_OK
  */
SYSTEM_STATUS SYSTEMITC_API_ReadEvent(const SYSTEMITC_API_QUEUE *qhandle, uint32_t *event, void *payload, uint32_t *payloadsize);

/** @brief Destroy an event queue.
  * Destroys an event queue structure with a given name and frees up the system
  * resources associated with it.
  * @param[in] qhandle Pointer to the structure to be destroyed.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_NOT_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  */
SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle);

/** @endcond */

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif  /* SYSTEMITC_H */

