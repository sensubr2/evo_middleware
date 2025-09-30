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
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#include "asm_test_itc.h"
#include "asm_test_debug.h"
#include "asm_test_common.h"

ASM_TEST_DEFINE_LOGGING_ID

#define MAX_EVENT_QUEUE_INDEX (9999)	/* four digits */
#define QUEUE_NAME_PID_MASK (0xffffffff)	/* 8 hex digits */


SYSTEMUTIL_THR_Thread_t ExternalTestThread;
static SYSTEMITC_API_QUEUE          ExternalTestQueueHandle;
static MEMMAN_API_MemoryPoolHandle* ExtThreadMemPoolHandle;
SYSTEMUTIL_CTX_Context              ExternalTestCtx;

#define ASM_TEST_ITC_POOL_DEFAULT_NAME			("ASM_TEST_ITC_POOL")
#define	ASM_TEST_ITC_POOL_DEFAULT_FLAGS			(0U)
#define ASM_TEST_ITC_POOL_DEFAULT_INITIAL_SIZE	(32U*1024U)
#define ASM_TEST_ITC_POOL_DEFAULT_CHUNK_SIZE		(16U*1024U)

static SYSTEM_STATUS ASM_TEST_ITC_MEM_POOL_MemoryCreate(void);

static void ASM_TEST_ITC_CreateExternalTask(void);

static int ASM_EXT_TEST_CtxPrintError(char *msg);

static int ASM_EXT_TEST_CtxPrintLog(char *msg);

static void* ASM_EXT_TEST_MEM_POOL_CtxAllocMem(uint32_t size);

static SYSTEM_STATUS ASM_EXT_TEST_MEM_POOL_CtxFreeMem(void *ptr);

static void* ExternalTestMain (void *pData);

static SYSTEM_STATUS ExternalTest_EventHandler (uint32_t event, 
	const void *payload, uint32_t payloadsize);

/** Create an event queue.

Initialises an event queue structure with a given name.
@param[out] qhandle         Pointer to the structure to be used to access the queue.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_CreateEventQueue(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, char *event_queue_name)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    int flags;
	int stat;
	DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_CreateEventQueue");


    if(qhandle != NULL)
    {
		stat = mkfifo(event_queue_name, S_IRWXU);

        if(stat != -1 || errno == EEXIST)
        {
            qhandle->read_fd = open( event_queue_name, O_RDONLY | O_NONBLOCK );

			/* We need the read handle to be blocking to allow for multiple reads per message (one for id and
			   one for payload.  We opened the file in non-blocking mode because otherwise that call to open the
			   read handle would block until the write handle was opened.  Now we can safely
			   clear the O_NONBLOCK flag. */
            flags = fcntl(qhandle->read_fd, F_GETFL);
            if (flags < 0)
            {
                ASM_TEST_LOG_ERROR_0("Unable to get file flags");
                return SYSTEMITC_NOT_OK;
            }
			flags &= ~O_NONBLOCK;
            if (fcntl(qhandle->read_fd, F_SETFL, flags) == -1)
            {
            	ASM_TEST_LOG_ERROR_0("Unable to set file flags");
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
        ASM_TEST_LOG_ERROR_0("Null pointer parameter passed in.");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/** Post an event to an event queue.

Posts an event to an event queue and returns immediately.  The event can be
retrieved from the event queue with ASM_TEST_SYSTEMITC_API_ReadEvent().
@param[in] qhandle     Pointer to a queue structure.
@param[in] event       The event tag.  Reappears as the event parameter to ASM_TEST_SYSTEMITC_API_ReadEvent().
@param[in] payload     The payload of the event.
@param[in] payloadsize The length of the payload in bytes.  Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t event, void *payload, uint32_t payloadsize)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_PostEvent");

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
                        ASM_TEST_LOG_LOW_REPORT_1("Posted event[%u]", event);
                    }
                    else
                    {
                        ASM_TEST_LOG_ERROR_1("write error errno is %d", errno);
                    }
                }
                else
                {
                    status = SYSTEMITC_OK;
                }
            }
            else
            {
                ASM_TEST_LOG_ERROR_1("write error errno is %d", errno);
            }
        }
        else
        {
            ASM_TEST_LOG_ERROR_1("write error errno is %d", errno);
        }

        pthread_mutex_unlock(&qhandle->write_mutex);
    }
    else
    {
        ASM_TEST_LOG_ERROR_0("Null pointer parameter passed in or payload too big.");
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
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_PendEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, int32_t timeout)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    struct pollfd pollfds;
    int rv;
	DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_PendEvent");

    pollfds.fd = qhandle->read_fd;
    pollfds.events = POLLIN;
    pollfds.revents = 0;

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
            status = SYSTEMITC_TIMEOUT;
        }
        else if(rv == -1)
        {
            ASM_TEST_LOG_ERROR_0("POSIX error in ASM_TEST_SYSTEMITC_API_PendEvent");
            status = SYSTEMITC_NOT_OK;
        }
        else
        {
            status = SYSTEMITC_OK;
        }
    }
    else
    {
    	ASM_TEST_LOG_ERROR_0("Invalid handle passed in.");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/*
When an event has been posted to a queue with ASM_TEST_SYSTEMITC_API_PostEvent() the event identifier posted
and the attached payload can be retrieved with this function.
@param[in] qhandle         Pointer to the queue structure.
@param[out] event          The tag of the event that was posted.  Can be used to differentiate between different event types.
@param[out] payload        Should point to a buffer of up to #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
@param[in,out] payloadsize Input the maximum length of the payload; if the message is longer than the specified length it will be
                           discarded.  Returns the actual length of the payload.
@return SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
*/
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_ReadEvent(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, uint32_t *event, void *payload, uint32_t *payloadsize)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uint32_t pld_size;
    uint32_t max_payload_size = *payloadsize;
    char payloadTooBigBuffer;
	DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_ReadEvent");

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
                        ASM_TEST_LOG_ERROR_3("Payload too big for buffer provided. Got event: %u, pld_size: %u, max_size: %u", 
                          *event, pld_size, max_payload_size);
                        while(pld_size)
                        {
                        	if(read(qhandle->read_fd, &payloadTooBigBuffer, 1) != 1)
                        	{
                                ASM_TEST_LOG_ERROR_0("Error reading payload.  Queue corrupt.");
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
        	ASM_TEST_LOG_ERROR_1("Error reading payload. Got event: %u", *event);
        }
    }
    else
    {
    	ASM_TEST_LOG_ERROR_0("Null parameter passed in.");
        status = SYSTEMITC_ERR_PARAMETER;
    }

    return(status);
}


/** Get POSIX file descriptor for use with select or poll

Retrieves the POSIX file descriptor associated with the specified event queue.  This is useful for using poll or select
instead of ASM_TEST_SYSTEMITC_API_PendEvent.
@param[in] qhandle Pointer to the queue structure.
@param[out] fd File descriptor to the event queue.
@return SYSTEMITC_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_GetFileDescriptor(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle, int *fd)
{
	SYSTEM_STATUS status = SYSTEMITC_ERR_PARAMETER;
	DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_GetFileDescriptor");

    if(qhandle != NULL && fd != NULL)
    {
		*fd = qhandle->read_fd;
		status = SYSTEMITC_OK;
    }
    else
    {
    	ASM_TEST_LOG_ERROR_0("Null parameter passed in.");
    }

    return status;
}

/** Destroy an event queue.

Destroys an event queue structure with a given name and frees up the system
resources associated with it.
@param[in] qhandle Pointer to the structure to be destroyed.
@return SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
*/
SYSTEM_STATUS ASM_TEST_SYSTEMITC_API_DeleteEventQueue(ASM_TEST_SYSTEMITC_API_QUEUE *qhandle)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
	DIAG_DECLARE_FUNCTION("ASM_TEST_SYSTEMITC_API_DeleteEventQueue");

	if(qhandle != NULL)
	{
	    if(close(qhandle->read_fd) == -1)
	    {
	    	ASM_TEST_LOG_ERROR_0("Error closing read file descriptor.");
	        status = SYSTEMITC_NOT_OK;
	    }
	    if(close(qhandle->write_fd) == -1)
	    {
	    	ASM_TEST_LOG_ERROR_0("Error closing write file descriptor.");
	        status = SYSTEMITC_NOT_OK;
	    }
	    if(pthread_mutex_destroy(&qhandle->write_mutex) == -1)
	    {
	    	ASM_TEST_LOG_ERROR_0("Error destroying mutex.");
	        status = SYSTEMITC_NOT_OK;
	    }
	}
	else
	{
		ASM_TEST_LOG_ERROR_0("Null pointer passed in.");
	  	status = SYSTEMITC_ERR_PARAMETER;
	}
    return(status);
}

void ASM_TEST_ITC_InitExternalTask(void)
{
	DIAG_DECLARE_FUNCTION("ASM_TEST_ITC_InitExternalTask");

	ASM_TEST_TRY(MEMMAN_API_Init());

	ASM_TEST_TRY(SYSTEMITC_API_Init());
	
	ASM_TEST_TRY(SYSTEMUTIL_THR_Init());

	ASM_TEST_TRY(ASM_TEST_ITC_MEM_POOL_MemoryCreate());

	ASM_TEST_ITC_CreateExternalTask();
}

void ASM_TEST_ITC_TermExternalTask(void)
{
	void * pExtThreadReturn;

	ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SHUTDOWN_REQUESTED, NULL, 0);

	(void)SYSTEMUTIL_THR_Join(&ExternalTestThread, &pExtThreadReturn);

	(void)SYSTEMUTIL_CTX_ContextDestroy(ExternalTestCtx); 

	(void)SYSTEMUTIL_THR_Term();

	(void)SYSTEMITC_API_DeleteEventQueue(&ExternalTestQueueHandle);

	(void)SYSTEMITC_API_Term();

	(void)MEMMAN_API_MemoryPoolDestroyP(ExtThreadMemPoolHandle);

	(void)MEMMAN_API_Term();
}

static SYSTEM_STATUS ASM_TEST_ITC_MEM_POOL_MemoryCreate(void)
{
	SYSTEM_STATUS			stat = ASM_COMMON_STATUS_OK;
	uint32_t				initialSize = ASM_TEST_ITC_POOL_DEFAULT_INITIAL_SIZE;
	uint32_t				chunkSize = ASM_TEST_ITC_POOL_DEFAULT_CHUNK_SIZE;
	uint32_t				string_length = 0U;
	uint32_t				flags = ASM_TEST_ITC_POOL_DEFAULT_FLAGS;
	char					mempool_name_buffer[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("ASM_TEST_ITC_MEM_POOL_MemoryCreate");

	memset(mempool_name_buffer, 0, (size_t)MEMMAN_API_MAX_POOL_NAME_LEN); 
	(void)strncpy((char*)mempool_name_buffer, ASM_TEST_ITC_POOL_DEFAULT_NAME, MEMMAN_API_MAX_POOL_NAME_LEN-1U);

	stat = MEMMAN_API_MemoryPoolCreateP(&ExtThreadMemPoolHandle, mempool_name_buffer, flags, NULL,
		initialSize, chunkSize, MEMMAN_API_MEMORY_POOL_NO_LIMIT);

	return stat;
}

static void ASM_TEST_ITC_CreateExternalTask(void)
{
	DIAG_DECLARE_FUNCTION("ASM_TEST_ITC_CreateExternalTask");

	ASM_TEST_TRY(SYSTEMITC_API_CreateEventQueue(&ExternalTestQueueHandle));

	ASM_TEST_TRY(SYSTEMUTIL_THR_InitThreadParam(&ExternalTestThread));
    ASM_TEST_TRY(SYSTEMUTIL_THR_SetPriority(&ExternalTestThread,5U));
    ASM_TEST_TRY(SYSTEMUTIL_THR_SetStackSize(&ExternalTestThread,16384U));
	ASM_TEST_TRY(SYSTEMUTIL_THR_SetDetachState(&ExternalTestThread, SYSTEMUTIL_THR_STATE_JOINABLE));
	ASM_TEST_TRY(SYSTEMUTIL_CTX_ContextCreate(&ExternalTestCtx,
                                       (SYSTEMUTIL_CTX_AllocMemFunc) ASM_EXT_TEST_MEM_POOL_CtxAllocMem,
                                       (SYSTEMUTIL_CTX_FreeMemFunc)  ASM_EXT_TEST_MEM_POOL_CtxFreeMem,
                                       (SYSTEMUTIL_CTX_PrintMsgFunc) ASM_EXT_TEST_CtxPrintLog,
                                       (SYSTEMUTIL_CTX_PrintErrFunc) ASM_EXT_TEST_CtxPrintError));

	ASM_TEST_TRY(SYSTEMUTIL_THR_Create (&ExternalTestThread, "ExtThreadName", ExternalTestMain, NULL, ExternalTestCtx));

}
/*===========================================================================*/
SYSTEM_STATUS ASM_TEST_ITC_PostMessage(uint32_t event, 
							  const void *payload, 
							  uint32_t payloadsize)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_TEST_ITC_PostMessage");

	stat = SYSTEMITC_API_PostEvent(&ExternalTestQueueHandle, event, payload, payloadsize);

	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ExternalTest_EventHandler (uint32_t event, 
												const void *payload, 
												uint32_t payloadsize)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ExternalTest_EventHandler");

	switch(event)
	{
	case E_EXTERNAL_TEST_THREAD_SFM_RULES_SIGNALLING:
	case E_EXTERNAL_TEST_THREAD_SFM_SPLICE_SIGNALLING:
	case E_EXTERNAL_TEST_THREAD_SFM_SUSPEND_REQUEST:
	case E_EXTERNAL_TEST_THREAD_SFM_CANCEL_REQUESTS:
	case E_EXTERNAL_TEST_THREAD_SFM_DESTROY_REQUEST:
		SFM_TEST_ReceiveMessage(event, payload, payloadsize);
		break;
	}

	return (stat);
}

/*---------------------------------------------------------------------------*/
static void* ExternalTestMain (void *pData)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	uint32_t event = 0U;
	uint32_t payload [(SYSTEMITC_API_MAX_PAYLOAD_SIZE/sizeof(uint32_t)) + 1u];  
	uint32_t payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
	bool bShutdownRequested = false;

	DIAG_DECLARE_FUNCTION("ExternalTestMain");

	while (bShutdownRequested == false)
	{
		stat = SYSTEMITC_API_PendEvent(&ExternalTestQueueHandle, SYSTEMITC_API_PEND_FOREVER);

		if (SYSTEMITC_OK != stat)
		{
			ASM_TEST_LOG_FATAL_1 ("ASMLIB Pend on event failed return status 0x%x",stat);
		}
		else
		{
			payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
			stat = SYSTEMITC_API_ReadEvent(&ExternalTestQueueHandle, &event, (void*)payload, &payload_size);
			if (SYSTEMITC_OK == stat)
			{
				if((uint32_t)E_EXTERNAL_TEST_THREAD_SHUTDOWN_REQUESTED == event)
				{
					bShutdownRequested = true;
				}
				else
				{
					stat = ExternalTest_EventHandler(event, payload, payload_size);
				}
			}
			else
			{
				ASM_TEST_LOG_FATAL_1 ("ExternalTestMain Read event failed return status 0x%x", stat);
			}
		}
	}
	
	return (NULL);
}

/*---------------------------------------------------------------------------*/
static int ASM_EXT_TEST_CtxPrintError(char *msg)
{
  DIAG_DECLARE_FUNCTION("ASM_EXT_TEST_CtxPrintError");

  ASM_TEST_LOG_ERROR_1 ("%s",msg);
  return 0;
}

/*---------------------------------------------------------------------------*/
static int ASM_EXT_TEST_CtxPrintLog(char *msg)
{
  DIAG_DECLARE_FUNCTION("ASM_EXT_TEST_CtxPrintLog");

  ASM_TEST_LOG_LOW_REPORT_1 ("%s",msg);
  return 0;
}

static void* ASM_EXT_TEST_MEM_POOL_CtxAllocMem(uint32_t size)
{
	return MEMMAN_API_AllocStaticP(ExtThreadMemPoolHandle, size);
}

static SYSTEM_STATUS ASM_EXT_TEST_MEM_POOL_CtxFreeMem(void *ptr)
{
	return MEMMAN_API_FreeStaticP(ExtThreadMemPoolHandle, ptr);
}



