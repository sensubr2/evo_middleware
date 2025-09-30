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

#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include "atm_test_itc.h"
#include "atm_test_debug.h"

#define MAX_EVENT_QUEUE_INDEX (9999)	/* four digits */
#define QUEUE_NAME_PID_MASK (0xffffffff)	/* 8 hex digits */

ATM_TEST_DEFINE_LOGGING_ID

/** Create an event queue.

Initialises an event queue structure with a given name.
@param[out] qhandle         Pointer to the structure to be used to access the queue.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_CreateEventQueue(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, char *event_queue_name)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_CreateEventQueue)
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    int flags;
	int fifo_stat;

    if(qhandle != NULL)
    {
		fifo_stat = mkfifo(event_queue_name, S_IRWXU);

        if(fifo_stat != -1 || errno == EEXIST)
        {
            qhandle->read_fd = open( event_queue_name, O_RDONLY | O_NONBLOCK );

			/* We need the read handle to be blocking to allow for multiple reads per message (one for id and
			   one for payload.  We opened the file in non-blocking mode because otherwise that call to open the
			   read handle would block until the write handle was opened.  Now we can safely
			   clear the O_NONBLOCK flag. */
            flags = fcntl(qhandle->read_fd, F_GETFL);
            if (flags < 0)
            {
                ATM_TEST_LOG_ERROR_0("Unable to get file flags");
                return SYSTEMITC_NOT_OK;
            }
			flags &= ~O_NONBLOCK;
            if (fcntl(qhandle->read_fd, F_SETFL, flags) == -1)
            {
				ATM_TEST_LOG_ERROR_0("Unable to set file flags");
                return SYSTEMITC_NOT_OK;
            }

            qhandle->write_fd = open( event_queue_name, O_WRONLY | O_NONBLOCK );

            if((qhandle->read_fd != -1) && (qhandle->write_fd != -1))
            {
                if(pthread_mutex_init(&qhandle->write_mutex, NULL) != -1)
                {
                    status = SYSTEMITC_OK;
                }
            }
        }
    }
    else
    {
        ATM_TEST_LOG_ERROR_0("Null pointer parameter passed in");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}

/** Post an event to an event queue.

Posts an event to an event queue and returns immediately.  The event can be
retrieved from the event queue with ATM_TEST_SYSTEMITC_API_ReadEvent().
@param[in] qhandle     Pointer to a queue structure.
@param[in] event       The event tag.  Reappears as the event parameter to ATM_TEST_SYSTEMITC_API_ReadEvent().
@param[in] payload     The payload of the event.
@param[in] payloadsize The length of the payload in bytes.  Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_PostEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t event, void *payload, uint32_t payloadsize)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_PostEvent)

    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;

    ATM_TEST_LOG_REPORT_1("Enter, qhandle:0x%x", qhandle);

    if((qhandle != NULL) && (payloadsize <= SYSTEMITC_API_MAX_PAYLOAD_SIZE))
    {
        /* lock the semaphore so we only get complete messages in the fifo. */
        pthread_mutex_lock(&qhandle->write_mutex);

        if(write(qhandle->write_fd, &event, sizeof(event)) == sizeof(event))
        {
            if(write(qhandle->write_fd, &payloadsize, sizeof(payloadsize)) == sizeof(payloadsize))
            {
                if(payloadsize!=0)
                {
                    if((uint32_t)write(qhandle->write_fd, payload, payloadsize) == payloadsize)
                    {
                        status = SYSTEMITC_OK;
                    }
                    else
                    {
                        ATM_TEST_LOG_ERROR_1("write error errno is %d", errno);
                    }
                }
                else
                {
                    status = SYSTEMITC_OK;
                }
            }
            else
            {
               ATM_TEST_LOG_ERROR_1("write error errno is %d", errno);
            }
        }
        else
        {
           ATM_TEST_LOG_ERROR_1("write error errno is %d", errno);
        }

        pthread_mutex_unlock(&qhandle->write_mutex);
    }
    else
    {
		ATM_TEST_LOG_ERROR_0("Null pointer parameter passed in or payload too big");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/** Wait for an event to be posted onto an event queue

Waits until an event appears on the event queue or an optional timeout occurs.
@param[in] qhandle Pointer to a queue structure.
@param[in] timeout The length of time in milliseconds to wait before timing out.  Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
@return SYSTEMITC_OK if a message is found in the queue, SYSTEMITC_API_TIMEOUT on timeout, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_PendEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, int32_t timeout)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_PendEvent)
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    struct pollfd pollfds;
    int rv;

    pollfds.fd = qhandle->read_fd;
    pollfds.events = POLLIN;
    pollfds.revents = 0;

    ATM_TEST_LOG_REPORT_1("Enter, qhandle:0x%x", qhandle);    

    /* Since we have created the fifo, and opened it for reading and writing,
    lets wait for some data... */
    if((qhandle != NULL) && (qhandle->read_fd != -1) && (qhandle->write_fd != -1))
    {
        while (1) {
			rv = poll( &pollfds, 1, timeout);
            if (rv != -1 || errno != EINTR) {
				break;
			}
		}

        if(rv == 0)
        {
			ATM_TEST_LOG_ERROR_1("Timeout occured:[%d]", timeout);
            status = SYSTEMITC_TIMEOUT;
        }
        else if(rv == -1)
        {
            ATM_TEST_LOG_ERROR_0("POSIX error in ATM_TEST_SYSTEMITC_API_PendEvent");
            status = SYSTEMITC_NOT_OK;
        }
        else
        {
            status = SYSTEMITC_OK;
        }
    }
    else
    {
    	ATM_TEST_LOG_ERROR_0("Invalid handle passed in.");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/*
When an event has been posted to a queue with ATM_TEST_SYSTEMITC_API_PostEvent() the event identifier posted
and the attached payload can be retrieved with this function.
@param[in] qhandle         Pointer to the queue structure.
@param[out] event          The tag of the event that was posted.  Can be used to differentiate between different event types.
@param[out] payload        Should point to a buffer of up to #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
@param[in,out] payloadsize Input the maximum length of the payload; if the message is longer than the specified length it will be
                           discarded.  Returns the actual length of the payload.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_ReadEvent(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t *event, void *payload, uint32_t *payloadsize)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_ReadEvent)
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uint32_t pld_size;
    uint32_t max_payload_size = *payloadsize;
    char payloadTooBigBuffer;

    if((qhandle != NULL) &&
       (event != NULL) &&
       (payloadsize != NULL) &&
       (payload != NULL))
    {
        if(read(qhandle->read_fd, event, sizeof(*event)) == sizeof(*event))
        {
            if(read(qhandle->read_fd, &pld_size, sizeof(pld_size)) == sizeof(pld_size))
            {
                *payloadsize = pld_size;
                if(pld_size != 0)
                {
                    if(pld_size <= max_payload_size)
                    {
                        if((uint32_t)read(qhandle->read_fd, payload, pld_size) == pld_size)
                        {
                            status = SYSTEMITC_OK;
                        }
                    }
                    else
                    {
                        ATM_TEST_LOG_ERROR_3("Payload too big for buffer provided. Got event: %u, pld_size: %u, max_size: %u\n", 
						*event, 
						pld_size, 
						max_payload_size);
						
                        while(pld_size)
                        {
                        	if(read(qhandle->read_fd, &payloadTooBigBuffer, 1) != 1)
                        	{
                                ATM_TEST_LOG_ERROR_0("Error reading payload. Queue corrupt");
								break;
                        	}
                        	pld_size--;
                        }
                        status = SYSTEMITC_ERR_PARAMETER;
                    }
                }
                else
                {
                    status = SYSTEMITC_OK;
                }
            }
        }
        else
        {
        	ATM_TEST_LOG_ERROR_1("Error reading payload. Got event: %u\n", *event);
        }
    }
    else
    {
    	ATM_TEST_LOG_ERROR_0("Null parameter passed in");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/** Get POSIX file descriptor for use with select or poll

Retrieves the POSIX file descriptor associated with the specified event queue.  This is useful for using poll or select
instead of ATM_TEST_SYSTEMITC_API_PendEvent.
@param[in] qhandle Pointer to the queue structure.
@param[out] fd File descriptor to the event queue.
@return SYSTEMITC_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_GetFileDescriptor(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle, int *fd)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_GetFileDescriptor)
	SYSTEM_STATUS status = SYSTEMITC_ERR_PARAMETER;

    if(qhandle != NULL && fd != NULL)
    {
		*fd = qhandle->read_fd;
		status = SYSTEMITC_OK;
    }
    else
    {
    	ATM_TEST_LOG_ERROR_0("Null parameter passed in");
    }

    return status;
}

/** Destroy an event queue.

Destroys an event queue structure with a given name and frees up the system
resources associated with it.
@param[in] qhandle Pointer to the structure to be destroyed.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ATM_TEST_SYSTEMITC_API_DeleteEventQueue(ATM_TEST_SYSTEMITC_API_QUEUE *qhandle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_SYSTEMITC_API_DeleteEventQueue)
    SYSTEM_STATUS status = SYSTEMITC_OK;

	if(qhandle != NULL)
	{
	    if(close(qhandle->read_fd) == -1)
	    {
	    	ATM_TEST_LOG_ERROR_0("Error closing read file descriptor");
	        status = SYSTEMITC_NOT_OK;
	    }
	    if(close(qhandle->write_fd) == -1)
	    {
	    	ATM_TEST_LOG_ERROR_0("Error closing write file descriptor");
	        status = SYSTEMITC_NOT_OK;
	    }
	    if(pthread_mutex_destroy(&qhandle->write_mutex) == -1)
	    {
	    	ATM_TEST_LOG_ERROR_0("Error destroying mutex");
	        status = SYSTEMITC_NOT_OK;
	    }
	}
	else
	{
		ATM_TEST_LOG_ERROR_0("Null pointer passed in");
	  	status = SYSTEMITC_ERR_PARAMETER;
	}
    return(status);
}
