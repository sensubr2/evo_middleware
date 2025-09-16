
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements ms_port.h over XNDS OS porting layer.
                           It does not implement all functions. The rest of
                           the function can be taken from
                           ms_port_posix_common.c for example.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <fcntl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <unistd.h> /* for usleep */
#include <limits.h> /* INT_MAX */

/* project include files */
#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_port.h"
#include "ms_error.h"
#include "thread_params.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* make maximum 10 retries to send a message */
#define MAX_SEND_MESSAGE_RETRIES 10

/* make the delay between retries of send message - to 50 milliseconds */
#define DELAY_BETWEEN_SEND_MESSAGE_RETRIES 50*1000

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "MS_PORT");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_Init (void)
{
	return MS_STATUS_OK;
}


/*===========================================================================*/
/*
  NOTE: If create_msg_q equals XFALSE, the p_message_q_handle is allowed to be
  a NULL pointer. IT MUST BE IGNORED
*/
PUBFUNC void MS_PORT_CreateThread (const char                *p_thread_name,
				   MS_PORT_THREAD_START_FUNC  thread_start_func,
				   MS_PORT_THREAD_TYPE        thread_type,
				   XBOOL                      create_msg_q,
				   uint32_t                  *p_msg_q_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateThread");

    int             status;
    int             priority;
    unsigned long   stack_size;
    unsigned long   queue_size = 32; /* This is supposed to be the max
					entries in the queue.
					In MOR we saw that 16 was not big
					enough and in some cases we could
					not send a message to the CDI server
				     */
    int             queue_item_size = 0; /* YB: over uCos, XOSGlue ignores
					  this value */
    unsigned long   x_nds_thread_handle;
    
    /* resolve the priority and stack size for the given thread id */
    THREAD_PARAMS_GetThreadParams(thread_type, &priority, &stack_size);

    /* Create the thread through X_NDS_OS API */
    status = X_NDS_OS_CreateProcess (
	(void*)p_thread_name,
	(void *)thread_start_func,
	priority,
	stack_size,
	queue_size,
	queue_item_size,
	&x_nds_thread_handle);

    /* if error - raise fatal error in MS */
    if(status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to create thread");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to create thread");
    }

    /* NOTE: over X_NDS_OS porting layer a message q is always created,
       if create_msg_q flag==XTRUE the output parameter is ignored */
    if (create_msg_q == XTRUE)
    {
	MS_ASSERT(p_msg_q_handle != XNULL);
	*p_msg_q_handle = (uint32_t)x_nds_thread_handle;

	XDEBUG_TRACE3_2("Created thread:%s message q handle:%d",
			p_thread_name,
			*p_msg_q_handle);
    }
    else
    {
	XDEBUG_TRACE3_1("Created thread:%s  message q not requested",
			p_thread_name);
    }

}
/*========================================================================== */
PUBFUNC void MS_PORT_DestructMsgQ(uint32_t msg_q_handle)

{
}
/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetThreadID(void)
{
    return (uint32_t)X_NDS_OS_Get_Task_Handle();
}

/*===========================================================================*/
PUBFUNC void MS_PORT_SendMessage (uint32_t  thread_handle,
				  void     *p_msg,
				  uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_SendMessage");

    int status;
    int num_retries = MAX_SEND_MESSAGE_RETRIES;

    /* make sure that msg_size can be safely casted to a signed int */
    MS_ASSERT(msg_size <= INT_MAX);

    /* send the message */
    status = X_NDS_OS_Send_MessageEx(thread_handle, p_msg, (int)msg_size);

    /* if we failed, continue for retrying until max retries */
    while ((status != X_NDS_OS_STATUS_OK) && (num_retries > 0))
    {
	/* wait a bit for the message queue to empty */
	usleep(DELAY_BETWEEN_SEND_MESSAGE_RETRIES);

	/* retry */
 	XDEBUG_ERR1_2("Failed to send message - retrying for the %d time "
		      "out of %d times",
		      MAX_SEND_MESSAGE_RETRIES - num_retries + 1,
		      MAX_SEND_MESSAGE_RETRIES);
	--num_retries;
	status = X_NDS_OS_Send_MessageEx(thread_handle, p_msg, (int)msg_size);
    }

    /* if we failed - raise assert and raise fatal error */
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Send message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to send message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_GetMessage(uint32_t  thread_handle,
				void     *p_msg,
				uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetMessage");

    int status;

    /* make sure it's safe to cast to an int */
    MS_ASSERT(msg_size <= INT_MAX);

    status = X_NDS_OS_Get_MessageEx(thread_handle, p_msg, (int)msg_size);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Send message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to send message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_CreateSemaphore (void **sem_handle,
				      int  init_val)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateSemaphore");

    int status;

    status = X_NDS_OS_CreateSemaphore(sem_handle, init_val);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to create semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to create semaphore");
    }

}
/*===========================================================================*/
PUBFUNC void MS_PORT_DestroySemaphore (void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestroySemaphore");
    int status = X_NDS_OS_DestroySemaphore(sem_handle);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to destroy semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to destroy semaphore");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_AcquireSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_RequestSemaphore");

    if (X_NDS_OS_RequestSemaphore(sem_handle)
	!= X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to request semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to request semaphore");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_ReleaseSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseSemaphore");

    if (X_NDS_OS_ReleaseSemaphore(sem_handle)
	!= X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to release semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to request semaphore");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_JoinThreads(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_JoinThreads");
    XDEBUG_WARN2_0("this function does noting in ms_port_xnds.c");
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_Term(void)
{
    /* not needed in this implementation of MS_PORT */
    return;
}
