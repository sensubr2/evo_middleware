/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-IMPL
*  File Name           : cmcf-systemitc-mock.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL system itc mock
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "systemitc_api.h"
#include "iris-impl-types.h"
#include "systemutil_thread.h"

#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_OS_MAX_EVENTQUEUE_PATH_LEN     (128)
#define IRIS_OS_QUEUE_PATH                  "."
#define IRIS_OS_POSIX_ERROR                 (-1)
#define IRIS_OS_INVALID_PEEK_EVENT          (0xFFFFFFFF)
#define IRIS_OS_POSIX_OK                    (0)
#define IRIS_OS_MAX_PAYLOAD_SIZE            (2048U)
#define IRIS_OS_POSIX_TIMEOUT               (0)


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
SYSTEMUTIL_THR_Mutex_t f_queue_create_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static SYSTEMUTIL_THR_Mutex_t f_queue_write_buffer_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static SYSTEM_STATUS PeekEvent(SYSTEMITC_API_QUEUE  *qhandle, uintptr_t *event);

/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */
SYSTEM_STATUS SYSTEMITC_API_Init(void)
{
    return SYSTEMITC_OK;
}

SYSTEM_STATUS SYSTEMITC_API_Term(void)
{
    return SYSTEMITC_OK;
}

SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue(SYSTEMITC_API_QUEUE *qhandle)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    char event_queue_name[IRIS_OS_MAX_EVENTQUEUE_PATH_LEN] = "";
    static uint32_t event_queue_index = 0U;
    int flags;
    unsigned int temp;
    int ret = 0;

    if (IRIS_SYSTEM_STATUS_IS_OK((status = SYSTEMUTIL_THR_MutexLock(&f_queue_create_lock))))
    {
        if (qhandle != NULL)
        {
            /* Queue name is like /fifo/itc_qxxxxxxxx_iyyyyyyyy xxxxxxxx is the queue handle in hex and yyyy is the index in hex */
            (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", IRIS_OS_QUEUE_PATH, qhandle, event_queue_index);

            while (((ret = mkfifo(event_queue_name, (mode_t)(S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP))) == IRIS_OS_POSIX_ERROR) &&
                    (errno == EEXIST))
            {
                event_queue_index++;
                memset(event_queue_name, 0, IRIS_OS_MAX_EVENTQUEUE_PATH_LEN);
                (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", IRIS_OS_QUEUE_PATH, qhandle, event_queue_index);
            }

            if (ret != IRIS_OS_POSIX_ERROR)
            {
                qhandle->index = event_queue_index;
                qhandle->peeked_event = IRIS_OS_INVALID_PEEK_EVENT;

                /* Allow wrap around... */
                event_queue_index++;
                qhandle->read_fd = open( event_queue_name, (int)((unsigned int)O_RDONLY | (unsigned int)O_NONBLOCK) );

                /* We need the read handle to be blocking to allow for multiple reads per message (one for id and
                   one for payload.  We opened the file in non-blocking mode because otherwise that call to open the
                   read handle would block until the write handle was opened.  Now we can safely
                   clear the O_NONBLOCK flag. */
                flags = fcntl(qhandle->read_fd, F_GETFL);

                if (flags < IRIS_OS_POSIX_OK)
                {
                    printf("Unable to get file flags on qhandle->read_fd:%i \n", qhandle->read_fd);
                    status = SYSTEMITC_NOT_OK;
                }
                else
                {

                    /*Replaced flags &= ~O_NONBLOCK with following 2 lines to comply with MISRA. */
                    temp = (((unsigned int)flags) & ~(unsigned int)O_NONBLOCK);
                    flags = (int)temp;

                    if (fcntl(qhandle->read_fd, F_SETFL, flags) == IRIS_OS_POSIX_ERROR)
                    {
                        printf("Unable to set file flags \n.");
                        status = SYSTEMITC_NOT_OK;
                    }
                    else
                    {

                        qhandle->write_fd = open( event_queue_name, (int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK) );

                        if((qhandle->read_fd != IRIS_OS_POSIX_ERROR) && (qhandle->write_fd != IRIS_OS_POSIX_ERROR))
                        {
                            status = SYSTEMITC_OK;
                        }
                        else
                        {
                            printf("failed to open %s \n", event_queue_name);
                            status = SYSTEMITC_NOT_OK;
                        }
                    }
                }
            }
            else
            {
                printf("failed to mkfifo %s \n", event_queue_name);
                status = SYSTEMITC_NOT_OK;
            }
        }
        else
        {
            printf("Null pointer parameter passed in.\n");
            status = SYSTEMITC_ERR_PARAMETER;
        }

        (void)SYSTEMUTIL_THR_MutexLock(&f_queue_create_lock);
    }
    else
    {
        printf("DAI_OS_MutexLock failed with 0x%08X \n", status);
        status = SYSTEMITC_NOT_OK;
    }

    if (IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        printf("Created event queue %s with read_fd: 0x%X write_fd: 0x%X \n",
                event_queue_name, qhandle->read_fd, qhandle->write_fd);
    }

    return(status);
}

SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    char event_queue_name[IRIS_OS_MAX_EVENTQUEUE_PATH_LEN] = "/fifo/itc_qxxxxxxxx_iyyyyyyyy";  /* xxxxxxxx is the queue handle in hex and yyyy is the index in hex. */

    if(qhandle != NULL)
    {
        memset(event_queue_name, 0, IRIS_OS_MAX_EVENTQUEUE_PATH_LEN);
        (void) sprintf(event_queue_name, "%s/itc_q%08x_i%08x", IRIS_OS_QUEUE_PATH, qhandle, qhandle->index);

        if(close(qhandle->read_fd) == IRIS_OS_POSIX_ERROR)
        {
            printf("Error closing read file descriptor.");
            status = SYSTEMITC_NOT_OK;
        }
        if(close(qhandle->write_fd) == IRIS_OS_POSIX_ERROR)
        {
            printf("Error closing write file descriptor.");
            status = SYSTEMITC_NOT_OK;
        }

        if(unlink(event_queue_name) == IRIS_OS_POSIX_ERROR)
        {
            printf("Error unlinking fifo %s.", event_queue_name);
            status = SYSTEMITC_NOT_OK;
        }
    }
    else
    {
        printf("Null pointer passed in.");
        status = SYSTEMITC_NOT_OK;
    }

    return(status);
}

SYSTEM_STATUS SYSTEMITC_API_PostEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        uintptr_t event,
                        const void *payload,
                        size_t payloadsize )
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    static uint8_t buffer[IRIS_OS_MAX_PAYLOAD_SIZE + sizeof(payloadsize) + sizeof(event)];
    uint32_t total_size = payloadsize + sizeof(payloadsize) + sizeof(event);
    int32_t bytes_written = 0;

    printf("qhandle: 0x%x, event: %i payload: 0x%x payloadsize: %i \n",
                                             qhandle,
                                             event,
                                             payload,
                                             payloadsize);

    if(qhandle != NULL)
    {
        if(IRIS_SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_queue_write_buffer_lock)))
        {
            (void) memcpy(buffer, &event, sizeof(event));
            (void) memcpy(buffer+sizeof(event), &payloadsize, sizeof(payloadsize));

            /* Allow zero length payloads */
            if(payloadsize != 0U)
            {
                if ((payload != NULL) && (payloadsize <= IRIS_OS_MAX_PAYLOAD_SIZE))
                {
                    (void) memcpy((buffer+sizeof(event)+sizeof(payloadsize)),
                                  payload,
                                  (size_t)payloadsize);
                }
                else
                {
                    status = SYSTEMITC_ERR_PARAMETER;
                    printf("NULL payload pointer passed OR payload size not supported \n");
                }
            }

            if(IRIS_SYSTEM_STATUS_IS_OK(status))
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
                            printf("write error. errno is %d \n", errno);
                            status = SYSTEMITC_NOT_OK;
                            break;
                        }
                    }
                    total_size -= bytes_written;
                }
            }

            if(!IRIS_SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_queue_write_buffer_lock)))
            {
                printf("Unable to unlock mutex. errno= %d \n", errno);
                status = SYSTEMITC_NOT_OK;
            }
        }
        else
        {
            printf("Unable to lock mutex. errno= %d \n", errno);
            status = SYSTEMITC_NOT_OK;
        }
    }
    else
    {
        printf("NULL queue handle passed in \n");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}

SYSTEM_STATUS SYSTEMITC_API_PendEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        int32_t timeout )
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    struct pollfd pollfds;
    int rv;

    printf("qhandle: 0x%x timeout: %i \n", qhandle, timeout);

    /* Since we have created the fifo, and opened it for reading and writing,
    lets wait for some data... */
    if(qhandle == NULL)
    {
        printf("NULL qhandle passed \n");
        status = SYSTEMITC_ERR_PARAMETER;
    }
    else
    {
        pollfds.fd = qhandle->read_fd;
        pollfds.events = POLLIN;
        pollfds.revents = 0;

        if((qhandle->read_fd != IRIS_OS_POSIX_ERROR) && (qhandle->write_fd != IRIS_OS_POSIX_ERROR))
        {
            rv = poll( &pollfds, 1, timeout);

            if(rv == IRIS_OS_POSIX_TIMEOUT)
            {
                status = SYSTEMITC_TIMEOUT;
            }
            else if(rv == IRIS_OS_POSIX_ERROR)
            {
                printf("POSIX error \n");
                status = SYSTEMITC_NOT_OK;
            }
            else
            {
                status = SYSTEMITC_OK;
            }
        }
        else
        {
            printf("Invalid handle passed in.\n");
            status = SYSTEMITC_ERR_PARAMETER;
        }
    }

    return(status);
}

SYSTEM_STATUS SYSTEMITC_API_ReadEvent (
                        SYSTEMITC_API_QUEUE *qhandle,
                        uintptr_t *event,
                        void *payload,
                        size_t *payloadsize )
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    size_t pld_size = 0U;
    char payloadTooBigBuffer;
    int32_t read_size = 0;

    printf("qhandle: 0x%x, event: %p payload: 0x%x payloadsize: 0x%x \n",
                                             qhandle,
                                             event,
                                             payload,
                                             payloadsize);

    do {

        if ((payloadsize == NULL) ||
                (payload == NULL) ||
                (event == NULL) ||
                 (qhandle == NULL))
        {
            printf("Null parameter passed \n");
            status = SYSTEMITC_ERR_PARAMETER;
            break;
        }

        /* use peek event to do the get the event id - avoid code duplication */
        status = PeekEvent(qhandle,event);

        if(status != SYSTEMITC_OK)
        {
            printf("Could not get event identifier \n.");
            break;
        }

        while (((read_size = read(qhandle->read_fd, &pld_size, sizeof(pld_size))) == IRIS_OS_POSIX_ERROR)
                    && (errno == EINTR));

        if(read_size != sizeof(pld_size))
        {
            printf("Error reading payload size \n");
            status = SYSTEMITC_NOT_OK;
            break;
        }

        if(pld_size == 0U)
        {
            /* This is a zero payload event */
            *payloadsize = 0U;
            status = SYSTEMITC_OK;
            qhandle->peeked_event =  IRIS_OS_INVALID_PEEK_EVENT;
            break;
        }

        if(pld_size <= *payloadsize)
        {

            while (((read_size = read(qhandle->read_fd, payload, (size_t)pld_size)) == IRIS_OS_POSIX_ERROR)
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
            printf("Payload too big for buffer provided. \n");
            status = SYSTEMITC_ERR_PARAMETER;

            while(pld_size)
            {
                if(read(qhandle->read_fd, &payloadTooBigBuffer, (size_t)1) != 1)
                {
                    printf("Error reading payload.  Queue corrupt. \n");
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
        qhandle->peeked_event =  IRIS_OS_INVALID_PEEK_EVENT;

    }while(0);

    return(status);
}

static SYSTEM_STATUS PeekEvent(SYSTEMITC_API_QUEUE  *qhandle, uintptr_t *event)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uint32_t rd = 0;

    printf("qhandle: 0x%x, event: 0x%x \n", qhandle, event);

    /* validate parameter */
    if((qhandle != NULL) && (event != NULL))
    {
        /* check if we have already cached event - if so return it*/
        if(qhandle->peeked_event != IRIS_OS_INVALID_PEEK_EVENT)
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
                printf("Error reading event id. \n");
                status = SYSTEMITC_NOT_OK;
            }
        }
    }
    else
    {
        printf("Null parameter passed in. \n");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return status;
}
