/*
	Copyright (c) NDS Limited 2008

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/



#include <pthread.h>
#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <semaphore.h>
#include "systemitc_api.h"
#include "diag_log.h"
#define clock_gettime(x,y) 0

/* PANORAMA_ABUSE */



#define SYSTEMITC_POSIX_OK			  (0)
#define SYSTEMITC_POSIX_ERROR		   (-1)
#define SYSTEMITC_POSIX_TIMEOUT		 (0)

#define SYSTEMITC_QUEUE_NAME_PID_MASK   (0xffffffff)	/* 8 hex digits */

#define SYSTEMITC_DIAG_SEG_NAME		 "SYSITC"

#define SYSTEMITC_TRACE_LEVEL		  ((uint32_t)DIAG_CMN_TRACE_FATAL	  | \
										(uint32_t)DIAG_CMN_TRACE_ERROR	  | \
										(uint32_t)DIAG_CMN_TRACE_WARN/*	   | \
										(uint32_t)DIAG_CMN_TRACE_INFO	   | \


										(uint32_t)DIAG_CMN_TRACE_EVENT	  | \
										(uint32_t)DIAG_CMN_TRACE_PARAMS	 | \
										(uint32_t)DIAG_CMN_TRACE_RETURN*/)

static pthread_mutex_t		  f_systemitc_mutex = ((pthread_mutex_t )PTHREAD_MUTEX_INITIALIZER);
static DIAG_LOG_uiSegmentId_t   f_systemitc_segment_id;
static pthread_mutex_t		  f_systemitc_write_buffer_lock = ((pthread_mutex_t )PTHREAD_MUTEX_INITIALIZER);
static uint32_t				 f_systemitc_init_used = 0U;
extern char * SYSTEMITC_GetRootFs(void ) ;

static char fifo_root[128U];


/**  @brief Initialises SYSTEMITC's interface API
  *  @return returns SYSTEMITC_OK or SYSTEMITC_NOT_OK
  *
  *  Initialises SYSTEMITC's interface API
  */


SYSTEM_STATUS SYSTEMITC_API_Init(void)
{
	SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_Init");

	if (pthread_mutex_lock(&f_systemitc_mutex) == SYSTEMITC_POSIX_OK)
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
					snprintf(fifo_root, sizeof(fifo_root), "%s", SYSTEMITC_GetRootFs());
			}
		}
		else
		{
			DIAG_LOG_INFO(f_systemitc_segment_id, ("Already Done"));
			f_systemitc_init_used++;
			status = SYSTEMITC_OK;
		}
		(void )pthread_mutex_unlock(&f_systemitc_mutex);
	}
	return status;
}


/**  @brief Terminates SYSTEMITC's interface API
  *  @return returns SYSTEMITC_OK or SYSTEMITC_NOT_OK
  *
  *  Terminates SYSTEMITC's interface API
  */
SYSTEM_STATUS SYSTEMITC_API_Term(void)
{
	SYSTEM_STATUS status = SYSTEMITC_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_Term");

	if (pthread_mutex_lock(&f_systemitc_mutex) == SYSTEMITC_POSIX_OK)
	{
		if (f_systemitc_init_used > 0U)
		{
			DIAG_LOG_INFO(f_systemitc_segment_id, ("f_systemitc_init_used = %i", f_systemitc_init_used));
			f_systemitc_init_used--;

			if (f_systemitc_init_used == 0U)
			{
				DIAG_LOG_INFO(f_systemitc_segment_id, ("Terminating DIAG"));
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
		(void)pthread_mutex_unlock(&f_systemitc_mutex);
	}

	return status;
}




/** Create an event queue.

Initialises an event queue structure with a given name.
@param[out] qhandle		 Pointer to the structure to be used to access the queue.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue(SYSTEMITC_API_QUEUE *qhandle)
{
	SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
	char event_queue_name[256];  /* xxxxxxxx is the PID in hex and yyyy is the index in decimal. */
	static uint32_t event_queue_index = 0U;
	int flags;
	unsigned int temp;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_CreateEventQueue");

	if (pthread_mutex_lock(&f_systemitc_mutex) == SYSTEMITC_POSIX_OK)
	{
		if (f_systemitc_init_used != 0U)
		{
            DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);

			DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x", qhandle));

			(void) snprintf(event_queue_name, 256,  "%s/nds/fifo/itc_p%08x_q%08x", fifo_root, ((uint32_t)getpid() & SYSTEMITC_QUEUE_NAME_PID_MASK), event_queue_index);
			/* PANORAMA_ABUSE was: (void) snprintf(event_queue_name, 256,  "%s/itc_p%08x_q%08x", PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_ROOTFS)->ds.string, ((uint32_t)getpid() & SYSTEMITC_QUEUE_NAME_PID_MASK), event_queue_index);*/

			if (qhandle != NULL)
			{
				if (mkfifo(event_queue_name, (mode_t)S_IRWXU) != SYSTEMITC_POSIX_ERROR)
				{
					qhandle->pid = (uint32_t)getpid();
					qhandle->index = event_queue_index;

					/* Allow wrap around... */
					event_queue_index++;
					/* iOS 5.0.1 seems to have a bug with fcntl(SETFL); it does not
					 * allow the application to set the flags. Was working on iOS 4.3.3.
					 * Workaround: open in BLOCKING but in READ-WRITE to allow successful open
					 * of the pipe.
					 */
					qhandle->read_fd = open( event_queue_name, (int)((unsigned int)O_RDWR) );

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
		(void)pthread_mutex_unlock(&f_systemitc_mutex);
	}

	return(status);
}


/** Post an event to an event queue.

Posts an event to an event queue and returns immediately.  The event can be
retrieved from the event queue with SYSTEMITC_API_ReadEvent().
@param[in] qhandle	 Pointer to a queue structure.
@param[in] event	   The event tag.  Reappears as the event parameter to SYSTEMITC_API_ReadEvent().
@param[in] payload	 The payload of the event.
@param[in] payloadsize The length of the payload in bytes.  Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS SYSTEMITC_API_PostEvent(const SYSTEMITC_API_QUEUE *qhandle, uint32_t event, const void *payload, uint32_t payloadsize)
{

	SYSTEM_STATUS status = SYSTEMITC_OK;
	static uint8_t buffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE + sizeof(payloadsize) + sizeof(event)];
	uint32_t total_size = payloadsize + sizeof(payloadsize) + sizeof(event);

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PostEvent");

    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
	DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, event: %i payload: 0x%x payloadsize: %i",
											 qhandle,
											 event,
											 payload,
											 payloadsize));

	if(qhandle != NULL)
	{
		if(pthread_mutex_lock(&f_systemitc_write_buffer_lock) == SYSTEMITC_POSIX_OK)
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
				if( (uint32_t)write(qhandle->write_fd, buffer, (size_t)total_size) != total_size)
				{
					DIAG_LOG_ERROR(f_systemitc_segment_id, ("write error. errno is %d", errno));
					status = SYSTEMITC_NOT_OK;
				}
			}

			if(pthread_mutex_unlock(&f_systemitc_write_buffer_lock) == SYSTEMITC_POSIX_ERROR)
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


/** Wait for an event to be posted onto an event queue

Waits until an event appears on the event queue or an optional timeout occurs.
@param[in] qhandle Pointer to a queue structure.
@param[in] timeout The length of time in milliseconds to wait before timing out.  Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
@return SYSTEMITC_OK if a message is found in the queue, SYSTEMITC_API_TIMEOUT on timeout, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS SYSTEMITC_API_PendEvent(const SYSTEMITC_API_QUEUE *qhandle, int32_t timeout)
{
	SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
	struct pollfd pollfds;
	int rv;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PendEvent");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
	DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x timeout: %i",
											 qhandle,
											 timeout));

	pollfds.fd = qhandle->read_fd;
	pollfds.events = POLLIN;
	pollfds.revents = 0;

	/* Since we have created the fifo, and opened it for reading and writing,
	lets wait for some data... */
	if((qhandle != NULL) && (qhandle->read_fd != SYSTEMITC_POSIX_ERROR) && (qhandle->write_fd != SYSTEMITC_POSIX_ERROR))
	{
		rv = poll( &pollfds, 1, (int)timeout);

		if(rv == SYSTEMITC_POSIX_TIMEOUT)
		{
			status = SYSTEMITC_TIMEOUT;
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

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id,status);
	return(status);
}


/*
When an event has been posted to a queue with SYSTEMITC_API_PostEvent() the event identifier posted
and the attached payload can be retrieved with this function.
@param[in] qhandle		 Pointer to the queue structure.
@param[out] event		  The tag of the event that was posted.  Can be used to differentiate between different event types.
@param[out] payload		Should point to a buffer of up to #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
@param[in,out] payloadsize Input the maximum length of the payload; if the message is longer than the specified length it will be
						   discarded.  Returns the actual length of the payload.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS SYSTEMITC_API_ReadEvent(SYSTEMITC_API_QUEUE *qhandle, uint32_t *event, void *payload, uint32_t *payloadsize)
{
	SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
	uint32_t pld_size = 0U;
	char payloadTooBigBuffer;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_ReadEvent");
    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
	DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x, event: 0x%x payload: 0x%x payloadsize: 0x%x",
											 qhandle,
											 event,
											 payload,
											 payloadsize));

	if((qhandle != NULL) &&
	   (event != NULL) &&
	   (payloadsize != NULL))
	{
		if((uint32_t)read(qhandle->read_fd, event, sizeof(*event)) == sizeof(*event))
		{
			if((uint32_t)read(qhandle->read_fd, &pld_size, sizeof(pld_size)) == sizeof(pld_size))
			{
				if(pld_size != 0U)
				{
					if(payload != NULL)
					{
						if(pld_size <= *payloadsize)
						{
							if((uint32_t)read(qhandle->read_fd, payload, (size_t)pld_size) == pld_size)
							{
								*payloadsize = pld_size;
								status = SYSTEMITC_OK;
							}
						}
						else
						{
							DIAG_LOG_ERROR(f_systemitc_segment_id, ("Payload too big for buffer provided."));
							while(pld_size)
							{
								if(read(qhandle->read_fd, &payloadTooBigBuffer, (size_t)1) != 1)
								{
									DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error reading payload.  Queue corrupt."));
									break;
								}
								pld_size--;
							}
							*payloadsize = 0U;
							status = SYSTEMITC_ERR_PARAMETER;
						}
					}
					else
					{
						DIAG_LOG_ERROR(f_systemitc_segment_id, ("NULL parameter for payload"));
						status = SYSTEMITC_ERR_PARAMETER;
					}
				}
				else
				{
					/* This is a zero payload event */
					*payloadsize = 0U;
					status = SYSTEMITC_OK;
				}
			}
		}
		else
		{
			DIAG_LOG_ERROR(f_systemitc_segment_id, ("Error reading payload."));
		}
	}
	else
	{
		DIAG_LOG_ERROR(f_systemitc_segment_id, ("Null parameter passed in."));
		status = SYSTEMITC_ERR_PARAMETER;
	}

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id, status);
	return(status);
}


/** Get POSIX file descriptor for use with select or poll

Retrieves the POSIX file descriptor associated with the specified event queue.  This is useful for using poll or select
instead of SYSTEMITC_API_PendEvent.
@param[in] qhandle Pointer to the queue structure.
@param[out] fd File descriptor to the event queue.
@return SYSTEMITC_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS SYSTEMITC_API_GetFileDescriptor(const SYSTEMITC_API_QUEUE *qhandle, int *fd)
{
	SYSTEM_STATUS status = SYSTEMITC_ERR_PARAMETER;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_GetFileDescriptor");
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

/** Destroy an event queue.

Destroys an event queue structure with a given name and frees up the system
resources associated with it.
@param[in] qhandle Pointer to the structure to be destroyed.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle)
{
	SYSTEM_STATUS status = SYSTEMITC_OK;
	char event_queue_name[] = "/fifo/itc_pxxxxxxxx_qyyyyyyyy";  /* xxxxxxxx is the PID in hex and yyyy is the index in hex. */
    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_DeleteEventQueue");

    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
	DIAG_LOG_PARAMS(f_systemitc_segment_id, ("qhandle: 0x%x", qhandle));

	if(qhandle != NULL)
	{
		(void) sprintf(event_queue_name, "/fifo/itc_p%08x_q%08x", (qhandle->pid & SYSTEMITC_QUEUE_NAME_PID_MASK), qhandle->index);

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


/** @brief Returns the SYSTEMITC version string
  * @param[out] pStaticVersionString null terminated version string
  * @return returns SYSTEMITC_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString)
{
    DIAG_DECLARE_FUNCTION("SYSTEMITC_GetVersionString");

    DIAG_LOG_FN_ENTRY(f_systemitc_segment_id);
	DIAG_LOG_PARAMS(f_systemitc_segment_id, ("pStaticVersionString: 0x%x", pStaticVersionString));

	CREATE_VERSION_STRING("SYSTEMITC", "15th Oct 2007", "1", pStaticVersionString);

    DIAG_LOG_FN_EXIT(f_systemitc_segment_id,SYSTEMITC_OK);

	return SYSTEMITC_OK;
}

