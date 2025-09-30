#ifndef SYSTEMITC_H
#define SYSTEMITC_H

#include "systemitc_common.h"

/** \defgroup SYSTEMITC SYSTEMITC

  */

/** \addtogroup SYSTEMITC
  * \{
  */

/** \defgroup SYSTEMITC_API

  */

/** \addtogroup SYSTEMITC_API
  * \{
  */


/** @brief The maximum size of message payload that can be passed across ITC */
#ifndef SYSTEMITC_API_MAX_PAYLOAD_SIZE
#define SYSTEMITC_API_MAX_PAYLOAD_SIZE            (2048U)
#endif

/**
 * \brief Using this constant causes #SYSTEMITC_API_PendEvent() to never time out.
 *
 */
#define SYSTEMITC_API_PEND_FOREVER                (-1)
#define SYSTEMITC_API_INVALID_PEEK_EVENT          (0xFFFFFFFF) /*!< @brief Identifier for invalid peek event */

/** @brief SYSTEMITC_API_QUEUE Queue structure.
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
    int read_fd;    /*!< \brief File descriptor for read side of queue. */
    int write_fd;   /*!< \brief File descriptor for write side of queue. */
    uint32_t index; /*!< \brief Queue index used to build fifo name. */
    uint32_t pid;   /*!< \brief Pid used to build fifo name. */
    uintptr_t peeked_event;
}SYSTEMITC_API_QUEUE;

/*===========================================================================*/
/**
 * \brief Initialise SYSTEMITC's interface API.
 * Initialises SYSTEMITC's interface API.
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Init(void);

/*===========================================================================*/
/**
 * \brief Terminate SYSTEMITC's interface API.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Term(void);

/*===========================================================================*/
/**
 * \brief Create an event queue.
 *       Initialise an event queue structure with a given name.
 *
 * \param[out] qhandle Pointer to the structure to be used to access the queue.
 *
 * \retval SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue(SYSTEMITC_API_QUEUE *qhandle);

/*===========================================================================*/
/**
 * \brief Post an event to an event queue.
 *        Posts an event to an event queue and returns immediately.
 *        The event can be retrieved from the queue with SYSTEMITC_API_ReadEvent().
 *
 * \param[in] qhandle     Pointer to a queue structure.
 * \param[in] event       The event tag.
              Reappears as the event parameter to SYSTEMITC_API_ReadEvent().
 * \param[in] payload     The payload of the event.
 * \param[in] payloadsize The length of the payload in bytes.
 *            Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
 *
 * \retval SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_PostEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        uintptr_t event,
                        const void *payload,
                        size_t payloadsize );

/*===========================================================================*/
/**
 * \brief Wait for an event to be posted onto an event queue.
 *        Waits until an event appears on the event queue or
 *        an optional timeout occurs.
 *
 * \param[in] qhandle Pointer to a queue structure.
 * \param[in] timeout The length of time in millisec to wait before timing out.
 *            Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_TIMEOUT
 * \retval #SYSTEMITC_NOT_OK
 * \retval #SYSTEMITC_ERR_PARAMETER
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_PendEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        int32_t timeout );

/*===========================================================================*/
/**
 * \brief Retrieve an event and its payload from the event queue,
 *        return status #SYSTEMITC_NOT_OK if the queue is empty.
 *        When an event has been posted to a queue with
 *        #SYSTEMITC_API_PostEvent() the event identifier posted
 *        and the attached payload can be retrieved with this function.
 *
 * \param[in]  qhandle  Pointer to the queue structure.
 * \param[out] event   The tag of the event that was posted.
 *             Can be used to differentiate between different event types.
 * \param[out] payload Should point to a buffer
 *
 * \param[in,out] payloadsize Input the maximum length of the payload;
 *                Returns the actual length of the payload.
 *                If the message is longer than the specified length it will
 *                be discarded and #SYSTEMITC_ERR_PARAMETER will be returned.
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_ERR_PARAMETER
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_ReadEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        uintptr_t *event,
                        void *payload,
                        size_t *payloadsize );

/*===========================================================================*/
/** @brief Get POSIX file descriptor for use with select or poll.
  * Retrieves the POSIX file descriptor associated with the specified event queue.
  * This is useful for using poll or select instead of #SYSTEMITC_API_PendEvent.
  * @param[in] qhandle Pointer to the queue structure.
  * @param[out] fd File descriptor to the event queue.
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_GetFileDescriptor(
                                        const SYSTEMITC_API_QUEUE *qhandle,
                                        int *fd);

/*===========================================================================*/
/** \brief Destroy an event queue.
 * Destroys an event queue structure with a given name and frees up the system
 * resources associated with it.
 * \param[in] qhandle Pointer to the structure to be destroyed.
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 * \retval #SYSTEMITC_ERR_PARAMETER
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle);

SYSTEM_STATUS SYSTEMITC_API_PeekEvent(SYSTEMITC_API_QUEUE *qhandle, uint32_t *event);

 /** 
   * \}
   */

 /** 
   * \}
   */

#endif  /* SYSTEMITC_H */

