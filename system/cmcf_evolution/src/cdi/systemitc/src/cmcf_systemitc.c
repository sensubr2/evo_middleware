/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemitc.c
* Author           : Karuppaiya.K
* Originated       :
*
* Description      : Interface for Inter thread communication.
*
******************************************************************************/
/* ANSI includes */
#include <pthread.h>
#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <semaphore.h>
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"

#include "diag_log.h"
#include "diag_common.h"

/** \brief Name of the SYSTEMITC component */
#define SYSTEMITC_COMPONENT_NAME "SYSTEMITC"
/** \brief Version of the SYSTEMITC component */
#define SYSTEMITC_VERSION_STR "0.0"

#define SYSTEMITC_POSIX_OK              (0)
#define SYSTEMITC_POSIX_ERROR           (-1)
#define SYSTEMITC_POSIX_TIMEOUT         (0)

#define SYSTEMITC_QUEUE_NAME_PID_MASK   (0xffffffff)    /* 8 hex digits */

#define SYSTEMITC_DIAG_SEG_NAME         "CMCF_Systemitc"

#ifndef CMCF_SYSTEM_ITC_PATH
#define CMCF_SYSTEM_ITC_PATH            "/fifo"
#endif /* CMCF_SYSTEM_ITC_PATH */

#define MAX_CMCF_SYSTEMITC_EVENTQUEUE_PATH_LEN     (128)

#define SYSTEMITC_TRACE_LEVEL          ((uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                        (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                        (uint32_t)DIAG_CMN_TRACE_WARN       /*| \
                                        (uint32_t)DIAG_CMN_TRACE_INFO       | \
                                        (uint32_t)DIAG_CMN_TRACE_FN_ENTRY   | \
                                        (uint32_t)DIAG_CMN_TRACE_FN_EXIT    | \
                                        (uint32_t)DIAG_CMN_TRACE_EVENT      | \
                                        (uint32_t)DIAG_CMN_TRACE_PARAMS     | \
                                        (uint32_t)DIAG_CMN_TRACE_RETURN*/)

extern SYSTEMUTIL_THR_Mutex_t  systemitc_mutex;
static DIAG_LOG_uiSegmentId_t  f_systemitc_segment_id;
extern SYSTEMUTIL_THR_Mutex_t  systemitc_write_buffer_lock;
static uint32_t                f_systemitc_init_used = 0U;

/*
 * Internal Functions
 */
static SYSTEM_STATUS PeekEvent(SYSTEMITC_API_QUEUE *qhandle, uintptr_t *event);

/*===========================================================================*/
/**
 * \brief Returns the SYSTEMITC version string.
 * Retrieves the standard component version string, whose length cannot
 * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \param[out] pStaticVersionString null terminated version string.
 *
 * \retval #SYSTEMITC_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_GetVersionString");
    if (pStaticVersionString == NULL )
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("NULL Pointer passed - Aborting"));
        status = SYSTEMITC_ERR_PARAMETER;
    }
    else
    {
        /* Return the version string constant */
        CREATE_VERSION_STRING(SYSTEMITC_COMPONENT_NAME,__DATE__,
                              SYSTEMITC_VERSION_STR, pStaticVersionString);
        status = SYSTEMITC_OK;
    }
    return (status);
}

/*===========================================================================*/
/**
 * \brief Initialise SYSTEMITC's interface API.
 * Initialises SYSTEMITC's interface API.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Init(void)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    char stringVersionNumber[COMPONENT_MAX_VERSION_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_Init");

    if (SYSTEMUTIL_THR_MutexLock(&systemitc_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (f_systemitc_init_used == 0U)
        {
            /* init stuff */
            if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
            {
                if (DIAG_LOG_RegisterTraceSegment(SYSTEMITC_DIAG_SEG_NAME,
                                                  (uint32_t)strlen(SYSTEMITC_DIAG_SEG_NAME),
                                                  NULL,
                                                  &f_systemitc_segment_id) == DIAG_LOG_STATUS_SUCCESS)
                {
                    if (DIAG_LOG_SetTraceSettings(f_systemitc_segment_id,
                                                  SYSTEMITC_TRACE_LEVEL) == DIAG_LOG_STATUS_SUCCESS)
                    {
                        DIAG_LOG_INFO(f_systemitc_segment_id, ("Done"));
                        status = SYSTEMITC_OK;
                        f_systemitc_init_used++;

                        /* Keep MISRA happy */

                        f_systemitc_segment_id = f_systemitc_segment_id;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(f_systemitc_segment_id, ("Failed to limit SYSTEMITC diag output to FATAL and ERROR"));
                    }
                }
            }
        }
        else
        {
            DIAG_LOG_INFO(f_systemitc_segment_id, ("Already Done"));
            f_systemitc_init_used++;
            status = SYSTEMITC_OK;
        }

        if(SYSTEM_STATUS_IS_OK(SYSTEMITC_GetVersionString(stringVersionNumber)))
        {
            DIAG_LOG_INFO(f_systemitc_segment_id,("SYSTEMITC Version String %s\n",stringVersionNumber));
        }
        else
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id,("Could not get SYSTEMITC Version String\n"));
        }

        (void )SYSTEMUTIL_THR_MutexUnlock(&systemitc_mutex);
    }
    return status;
}


/*===========================================================================*/
/**
 * \brief Terminate SYSTEMITC's interface API.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Term(void)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_Term");

    if (SYSTEMUTIL_THR_MutexLock(&systemitc_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (f_systemitc_init_used > 0U)
        {
            DIAG_LOG_INFO(f_systemitc_segment_id, ("f_systemitc_init_used = %i", f_systemitc_init_used));
            f_systemitc_init_used--;

            if (f_systemitc_init_used == 0U)
            {
                DIAG_LOG_INFO(f_systemitc_segment_id, ("Terminating DIAG"));

                (void)DIAG_LOG_UnregisterTraceSegment(f_systemitc_segment_id);

                if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                {
                    status = SYSTEMITC_NOT_OK;
                }
            }
        }
        else
        {
            status = SYSTEMITC_NOT_OK;
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&systemitc_mutex);
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue (
                        SYSTEMITC_API_QUEUE *qhandle )
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    char event_queue_name[MAX_CMCF_SYSTEMITC_EVENTQUEUE_PATH_LEN] = "/fifo/itc_qxxxxxxxx_iyyyyyyyy";  /* xxxxxxxx is the queue handle in hex and yyyy is the index in hex */
    static uint32_t event_queue_index = 0U;
    int flags;
    unsigned int temp;
    int ret = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_CreateEventQueue");

    if (SYSTEMUTIL_THR_MutexLock(&systemitc_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (f_systemitc_init_used != 0U)
        {
            DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);

            DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x", qhandle));

            if (qhandle != NULL)
            {
                (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", CMCF_SYSTEM_ITC_PATH, qhandle, event_queue_index);

                while (((ret = mkfifo(event_queue_name, (mode_t)(S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP))) == SYSTEMITC_POSIX_ERROR) &&
                        (errno == EEXIST))
                {
                    event_queue_index++;
                    memset(event_queue_name, 0, MAX_CMCF_SYSTEMITC_EVENTQUEUE_PATH_LEN);
                    (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", CMCF_SYSTEM_ITC_PATH, qhandle, event_queue_index);
                }

                if (ret != SYSTEMITC_POSIX_ERROR)
                {
                    qhandle->pid = 0; /* not used */
                    qhandle->index = event_queue_index;
                    qhandle->peeked_event = SYSTEMITC_API_INVALID_PEEK_EVENT;

                    /* Allow wrap around... */
                    event_queue_index++;
                    qhandle->read_fd = open( event_queue_name, (int)((unsigned int)O_RDONLY | (unsigned int)O_NONBLOCK) );

                    /* We need the read handle to be blocking to allow for multiple reads per message (one for id and
                       one for payload.  We opened the file in non-blocking mode because otherwise that call to open the
                       read handle would block until the write handle was opened.  Now we can safely
                       clear the O_NONBLOCK flag. */
                    flags = fcntl(qhandle->read_fd, F_GETFL);

                    if (flags < SYSTEMITC_POSIX_OK)
                    {
                        DIAG_LOG_ERROR(f_systemitc_segment_id, ("Unable to get file flags on qhandle->read_fd:%i", qhandle->read_fd));
                    }
                    else
                    {

                        /*Replaced flags &= ~O_NONBLOCK with following 2 lines to comply with MISRA. */
                        temp = (((unsigned int)flags) & ~(unsigned int)O_NONBLOCK);
                        flags = (int)temp;

                        if (fcntl(qhandle->read_fd, F_SETFL, flags) == SYSTEMITC_POSIX_ERROR)
                        {
                            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Unable to set file flags."));
                        }
                        else
                        {

                            qhandle->write_fd = open( event_queue_name, (int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK) );

                            if((qhandle->read_fd != SYSTEMITC_POSIX_ERROR) && (qhandle->write_fd != SYSTEMITC_POSIX_ERROR))
                            {
                                status = SYSTEMITC_OK;
                            }
                            else
                            {
                                DIAG_LOG_ERROR(f_systemitc_segment_id, ("failed to open %s", event_queue_name));
                            }
                        }
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(f_systemitc_segment_id, ("failed to mkfifo %s", event_queue_name));
                }
            }
            else
            {
                DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null pointer parameter passed in."));
                status = SYSTEMITC_ERR_PARAMETER;
            }

            DIAG_LOG_FN_EXIT(f_systemitc_segment_id,status);
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&systemitc_mutex);
    }

    return(status);
}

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
                        size_t payloadsize )
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    static uint8_t buffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE + sizeof(payloadsize) + sizeof(event)];
    uint32_t total_size = payloadsize + sizeof(payloadsize) + sizeof(event);
    int32_t bytes_written = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PostEvent");

    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, event: %i payload: 0x%x payloadsize: %i",
                                             qhandle,
                                             event,
                                             payload,
                                             payloadsize));

    if(qhandle != NULL)
    {
        if(SYSTEMUTIL_THR_MutexLock(&systemitc_write_buffer_lock) == SYSTEMUTIL_STATUS_OK)
        {
            (void) memcpy(buffer, &event, sizeof(event));
            (void) memcpy(buffer+sizeof(event), &payloadsize, sizeof(payloadsize));

            /* Allow zero length payloads */
            if(payloadsize != 0U)
            {
                if ((payload != NULL) && (payloadsize <= SYSTEMITC_API_MAX_PAYLOAD_SIZE))
                {
                    (void) memcpy((buffer+sizeof(event)+sizeof(payloadsize)),
                                  payload,
                                  (size_t)payloadsize);
                }
                else
                {
                    status = SYSTEMITC_ERR_PARAMETER;
                    DIAG_LOG_ERROR(f_systemitc_segment_id,
                        ("NULL payload pointer passed OR payload size not supported"));
                }
            }

            if(SYSTEM_STATUS_IS_OK(status))
            {
                while (total_size > 0)
                {
                    bytes_written = write(qhandle->write_fd, &buffer[bytes_written], (size_t)total_size);

                    if (bytes_written == -1)
                    {
                        if (errno == EINTR)
                        {
                            bytes_written = 0;
                            continue;
                        }
                        else
                        {
                            DIAG_LOG_ERROR(f_systemitc_segment_id, ("write error. errno is %d", errno));
                            status = SYSTEMITC_NOT_OK;
                            break;
                        }
                    }
                    total_size -= bytes_written;
                }
            }

            if(SYSTEMUTIL_THR_MutexUnlock(&systemitc_write_buffer_lock) != SYSTEMUTIL_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_systemitc_segment_id, ("Unable to unlock mutex. errno= %d", errno));
                status = SYSTEMITC_NOT_OK;
            }
        }
        else
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Unable to lock mutex. errno= %d", errno));
            status = SYSTEMITC_NOT_OK;
        }
    }
    else
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("NULL queue handle passed in"));
        status = SYSTEMITC_ERR_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id, status);
    return(status);
}

/*===========================================================================*/
/** @brief Retrieve an event type from the event
  * queue. When an event has been posted to a queue with
  * #SYSTEMITC_API_PostEvent() the event identifier posted can
  * be retrieved with this function. Read event should then be
  * used to retrieve the payload from the event queue.
  * This function can be called multiple times and will return
  * the same event identifier unless a read event has been
  * performed, thus clearing the peeked event data.
  * @param[in] qhandle         Pointer to the queue structure.
  * @param[out] event          The tag of the event that was posted.  Can be used to differentiate between different event types.
  *
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  * @retval #SYSTEMITC_NOT_OK
  */
/*===========================================================================*/
static SYSTEM_STATUS PeekEvent(SYSTEMITC_API_QUEUE *qhandle, uintptr_t *event)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uint32_t rd = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PeekEvent");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, event: 0x%x",
                                             qhandle,
                                             event));

    /* validate parameter */
    if((qhandle != NULL) && (event != NULL))
    {
        /* check if we have already cached event - if so return it*/
        if(qhandle->peeked_event != SYSTEMITC_API_INVALID_PEEK_EVENT)
        {
            *event = qhandle->peeked_event;
            status = SYSTEMITC_OK;
        }
        else
        {
            /* event not cached, so read, cache and return it*/
            rd = (uint32_t)read(qhandle->read_fd,
                              &(qhandle->peeked_event),
                              sizeof(qhandle->peeked_event));

            if(rd == sizeof(qhandle->peeked_event))
            {
                *event = qhandle->peeked_event;
                status = SYSTEMITC_OK;
            }
            else
            {
                DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error reading event id."));
                status = SYSTEMITC_NOT_OK;
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null parameter passed in."));
        status = SYSTEMITC_ERR_PARAMETER;
    }


    DIAG_LOG_FN_EXIT(f_systemitc_segment_id, status);

    return status;
}

/*===========================================================================*/
/** @brief Retrieve an event type from the event
  * queue. When an event has been posted to a queue with
  * #SYSTEMITC_API_PostEvent() the event identifier posted can
  * be retrieved with this function. Read event should then be
  * used to retrieve the payload from the event queue.
  * This function can be called multiple times and will return
  * the same event identifier unless a read event has been
  * performed, thus clearing the peeked event data.
  * @param[in] qhandle         Pointer to the queue structure.
  * @param[out] event          The tag of the event that was posted.  Can be used to differentiate between different event types.
  *
  * @retval #SYSTEMITC_OK
  * @retval #SYSTEMITC_ERR_PARAMETER
  * @retval #SYSTEMITC_NOT_OK
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_PeekEvent(SYSTEMITC_API_QUEUE *qhandle, uint32_t *event)
{
    return PeekEvent(qhandle,event);
}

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
                        int32_t timeout )
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    struct pollfd pollfds;
    int rv;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PendEvent");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x timeout: %i",
                                             qhandle,
                                             timeout));

    /* Since we have created the fifo, and opened it for reading and writing,
    lets wait for some data... */
    if(qhandle == NULL)
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("NULL qhandle passed"));
        status = SYSTEMITC_ERR_PARAMETER;
    }
    else
    {
        pollfds.fd = qhandle->read_fd;
        pollfds.events = POLLIN;
        pollfds.revents = 0;

        if((qhandle->read_fd != SYSTEMITC_POSIX_ERROR) && (qhandle->write_fd != SYSTEMITC_POSIX_ERROR))
        {
            rv = poll( &pollfds, 1, timeout);

            if(rv == SYSTEMITC_POSIX_TIMEOUT)
            {
                status = SYSTEMITC_TIMEOUT;
                DIAG_LOG_PARAMS(f_systemitc_segment_id, (" Timed Out"));
            }
            else if(rv == SYSTEMITC_POSIX_ERROR)
            {
                DIAG_LOG_ERROR(f_systemitc_segment_id, ("POSIX error in SYSTEMITC_API_PendEvent"));
                status = SYSTEMITC_NOT_OK;
            }
            else
            {
                status = SYSTEMITC_OK;
            }
        }
        else
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Invalid handle passed in."));
            status = SYSTEMITC_ERR_PARAMETER;
        }
    }

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id,status);
    return(status);
}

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
 * \param[out] payload Should point to a buffer of up to
 *            #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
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
                        size_t *payloadsize )
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uintptr_t pld_size = 0U;
    char payloadTooBigBuffer;
    int32_t read_size = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_ReadEvent");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, event: 0x%x payload: 0x%x payloadsize: 0x%x",
                                             qhandle,
                                             event,
                                             payload,
                                             payloadsize));


    do {

        if ((payloadsize == NULL) ||
                (payload == NULL) ||
                (event == NULL) ||
                 (qhandle == NULL))
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null parameter passed"));
            status = SYSTEMITC_ERR_PARAMETER;
            break;
        }

        /* use peek event to do the get the event id - avoid code duplication */
        status = PeekEvent(qhandle,event);

        if(status != SYSTEMITC_OK)
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Could not get event identifier."));
            break;
        }

        while (((read_size = read(qhandle->read_fd, &pld_size, sizeof(pld_size))) == SYSTEMITC_POSIX_ERROR)
                    && (errno == EINTR));

        if(read_size != sizeof(pld_size))
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error reading payload size"));
            status = SYSTEMITC_NOT_OK;
            break;
        }

        if(pld_size == 0U)
        {
            /* This is a zero payload event */
            *payloadsize = 0U;
            status = SYSTEMITC_OK;
            qhandle->peeked_event =  SYSTEMITC_API_INVALID_PEEK_EVENT;
            break;
        }

        if(pld_size <= *payloadsize)
        {

            while (((read_size = read(qhandle->read_fd, payload, (size_t)pld_size)) == SYSTEMITC_POSIX_ERROR)
                    && (errno == EINTR));

            if(read_size == pld_size)
            {
                *payloadsize = pld_size;
                status = SYSTEMITC_OK;
            }
            else
            {
                *payloadsize = 0U;
                status = SYSTEMITC_NOT_OK;
            }
        }
        else
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Payload too big for buffer provided."));
            status = SYSTEMITC_ERR_PARAMETER;

            while(pld_size)
            {
                if(read(qhandle->read_fd, &payloadTooBigBuffer, (size_t)1) != 1)
                {
                    DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error reading payload.  Queue corrupt."));
                    status = SYSTEMITC_NOT_OK;
                    break;
                }
                pld_size--;
            }
            *payloadsize = 0U;
        }

        /* reset the event - we have done all we can and if we are
        returning NOT_OK then the queue probably can't trusted anyhow
        */
        qhandle->peeked_event =  SYSTEMITC_API_INVALID_PEEK_EVENT;

    }while(0);

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id, status);
    return(status);
}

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
SYSTEM_STATUS SYSTEMITC_API_GetFileDescriptor(const SYSTEMITC_API_QUEUE *qhandle, int *fd)
{
    SYSTEM_STATUS status = SYSTEMITC_ERR_PARAMETER;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_GetFileDescriptorEx");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, fd: 0x%x",
                                             qhandle,
                                             fd));

    if((qhandle != NULL) && (fd != NULL))
    {
        *fd = qhandle->read_fd;
        status = SYSTEMITC_OK;
    }
    else
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null parameter passed in."));
    }

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id,status);
    return status;
}

/*===========================================================================*/
/** \brief Destroy an event queue. stub for evolution.
 * \param[in] qhandle Pointer to the structure to be destroyed.
 * \retval #SYSTEMITC_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    char event_queue_name[MAX_CMCF_SYSTEMITC_EVENTQUEUE_PATH_LEN] = "/fifo/itc_qxxxxxxxx_iyyyyyyyy";  /* xxxxxxxx is the queue handle in hex and yyyy is the index in hex. */

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_DeleteEventQueue");

    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
    DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x", qhandle));

    if(qhandle != NULL)
    {
        memset(event_queue_name, 0, MAX_CMCF_SYSTEMITC_EVENTQUEUE_PATH_LEN);
        (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", CMCF_SYSTEM_ITC_PATH, qhandle, qhandle->index);

        if(close(qhandle->read_fd) == SYSTEMITC_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error closing read file descriptor."));
            status = SYSTEMITC_NOT_OK;
        }
        if(close(qhandle->write_fd) == SYSTEMITC_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error closing write file descriptor."));
            status = SYSTEMITC_NOT_OK;
        }

        if(unlink(event_queue_name) == SYSTEMITC_POSIX_ERROR)
        {
            DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error unlinking fifo %s.", event_queue_name));
            status = SYSTEMITC_NOT_OK;
        }
    }
    else
    {
        DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null pointer passed in."));
        status = SYSTEMITC_ERR_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id,status);
    return(status);
}


