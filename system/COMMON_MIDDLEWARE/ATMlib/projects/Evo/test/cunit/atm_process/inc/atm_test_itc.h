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



#ifndef _ATM_TEST_ITC_H_
#define _ATM_TEST_ITC_H_

#include <stdint.h>
#include <pthread.h>
#include "system_common.h"

/**
@file systemitc_api.h
@brief SYSTEMITC Interface

Inter Thread Communications (SYSTEMITC) api definition.
*/


/******************************************************************************/

/**
 * @defgroup common Common Declarations
 *
 * Declarations of commonly used contants
 *
 * @{
 */

/******************************************************************************/
/** Common API ID for SYSTEMITC error codes */
#define SYSTEMITC_COMMON_ID (1)

/** Component ID for SYSTEMITC.
    TODO Define this in system_common.h */
#ifndef SYSTEMITC_COMP_ID
#define SYSTEMITC_COMP_ID (99)
#endif /* SYSTEMITC_COMP_ID */

/** Default return for success. */
#define SYSTEMITC_OK                                  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_NONE,      0))
/** Error return where there is not a more suitable specific error values available */
#define SYSTEMITC_NOT_OK                              (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   1))
/** A bad parameter has been passed to one of the SYSTEMITC functions.  Often caused when a NULL queue pointer is passed. */
#define SYSTEMITC_ERR_PARAMETER                       (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   2))
/** This return value indicates that SYSTEMITC_PendEvent() has timed out without a message having been received. */
#define SYSTEMITC_TIMEOUT                             (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, SYSTEMITC_COMMON_ID, SEVERITY_WARNING,   3))


/** The length of a terminating NUL character */
#define SYSTEMITC_API_NAME_NULL_CHARACTER_LEN         (1)
/** The maximum length of a queue name */
#define SYSTEMITC_API_MAX_INTERFACE_NAME_LEN      (40+SYSTEMITC_API_NAME_NULL_CHARACTER_LEN)
/** The maximum length of the queue name */
#define SYSTEMITC_API_MAX_PIPE_NAME_LEN           (40+SYSTEMITC_API_NAME_NULL_CHARACTER_LEN)
/** The maximum size of message payload that can be passed across ITC */
#define SYSTEMITC_API_MAX_PAYLOAD_SIZE            (500)
/** Using this constant causes SYSTEMITC_PendEvent() to never time out. */
#define SYSTEMITC_API_PEND_FOREVER                (-1)
/* @} */


/******************************************************************************/

/**
 * @defgroup types Declarations of basic types
 *
 * @{
 */

/** ATM_TEST_SYSTEMITC_API_QUEUE Queue structure

This structure contains the information required to use an ITC queue.  It
should be stored in memory allocated for the duration of the use of the ITC
queue, so it is probably a mistake to allocate this structure on the stack as
an automatic variable.

A pointer to this structure is passed to ATM_TEST_SYSTEMITC_API_CreateEventQueue() to
initialise it, and then the same pointer to this structure is passed to
ATM_TEST_SYSTEMITC_API_PostEvent(), ATM_TEST_SYSTEMITC_API_PendEvent(), ATM_TEST_SYSTEMITC_API_ReadEvent() and
ATM_TEST_SYSTEMITC_API_DeleteEventQueue().  It is an error to copy this structure or modify
it in any way other than by ATM_TEST_SYSTEMITC_API_CreateEventQueue() or
ATM_TEST_SYSTEMITC_API_DeleteEventQueue().  After ATM_TEST_SYSTEMITC_API_DeleteEventQueue() has been called
the structure needs to be re-initialised with ATM_TEST_SYSTEMITC_API_CreateEventQueue() before
it can be reused.

*/
typedef struct ATM_TEST_SYSTEMITC_API_QueueTag
{
    pthread_mutex_t write_mutex;	/*!< @brief mutex protects against multiple simultaneous message sends. */
    int read_fd;	/*!< @brief File descriptor for read side of queue. */
    int write_fd;	/*!< @brief File descriptor for write side of queue/ */
}ATM_TEST_SYSTEMITC_API_QUEUE;

/* @} */

/******************************************************************************/

/**
 * @defgroup functions Function Declarations
 *
 * @{
 */

/** @brief Create an event queue.
  * @param[out] qhandle         Pointer to the structure to be used to access the queue.
  * @return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
  * 
  * Initialises an event queue structure with a given name.
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_CreateEventQueue(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, char *event_queue_name);

/** @brief Post an event to an event queue.
  * @param[in] qhandle     Pointer to a queue structure.
  * @param[in] event       The event tag.  Reappears as the event parameter to ATM_TEST_SYSTEMITC_API_ReadEvent().
  * @param[in] payload     The payload of the event. {SIZEPARAM(payloadsize) SIZECONST(SYSTEMITC_API_MAX_PAYLOAD_SIZE)}
  * @param[in] payloadsize The length of the payload in bytes.  Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
  * @return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
  * 
  * Posts an event to an event queue and returns immediately.  The event can be
  * retrieved from the event queue with ATM_TEST_SYSTEMITC_API_ReadEvent().
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t event, void *payload, uint32_t payloadsize);

/** @brief Wait for an event to be posted onto an event queue
  * @param[in] qhandle Pointer to a queue structure.
  * @param[in] timeout The length of time in milliseconds to wait before timing out.  Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
  * @return SYSTEMITC_OK if a message is found in the queue, SYSTEMITC_API_TIMEOUT on timeout, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
  * 
  * Waits until an event appears on the event queue or an optional timeout occurs.
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_PendEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, int32_t timeout);


/** @brief Get POSIX file descriptor for use with select or poll
  * @param[in] qhandle Pointer to the queue structure.
  * @param[out] fd File descriptor to the event queue.
  * @return SYSTEMITC_OK or SYSTEMITC_ERR_PARAMETER.
  * 
  * Retrieves the POSIX file descriptor associated with the specified event queue.  This is useful for using poll or select
  * instead of ATM_TEST_SYSTEMITC_API_PendEvent.
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_GetFileDescriptor(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, int *fd);

/** @brief Retrieve an event and its payload from the event queue.
  * @param[in] qhandle         Pointer to the queue structure.
  * @param[out] event          The tag of the event that was posted.  Can be used to differentiate between different event types.
  * @param[out] payload        Should point to a buffer of up to #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
  *                            {SIZEPARAM(payloadsize) SIZECONST(SYSTEMITC_API_MAX_PAYLOAD_SIZE)}
  * @param[in,out] payloadsize Input the maximum length of the payload; if the message is longer than the specified length it will be
  *                            discarded.  Returns the actual length of the payload.
  * @return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
  * 
  * When an event has been posted to a queue with ATM_TEST_SYSTEMITC_API_PostEvent() the event identifier posted
  * and the attached payload can be retrieved with this function.
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_ReadEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t *event, void *payload, uint32_t *payloadsize);

/** @brief Destroy an event queue.
  * @param[in] qhandle Pointer to the structure to be destroyed.
  * @return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
  * 
  * Destroys an event queue structure with a given name and frees up the system
  * resources associated with it.
  */
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_DeleteEventQueue(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle);

/* @} */

#endif  /* _ATM_TEST_ITC_H_ */

