/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ============================================================================
  \Implementation details: Media Streamer Frontend Server module implementation.
                           

  ============================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: akatz $    $Date: 23/5/2010    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "frontend_server.h"
#include "ms_xdebug.h"
#include "watchdog.hpp"
#include "initerm.hpp"
#include "ms_utils.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FRONT_END_MAX_ARG_SIZE 2048

typedef enum _FRONTEND_CONTROL_MESSAGE_TYPE
{
    E_FRONTEND_INVALID,
    E_FRONTEND_CALL_NOW_CONTROL_MESSAGE,
    E_FRONTEND_TERM_CONTROL_MESSAGE,
    E_FRONTEND_LAST
}FRONTEND_CONTROL_MESSAGE_TYPE;

typedef struct _CALL_NOW_DATA
{
    FRONTEND_NFY_FUNC   notify_func;
    void                *p_user_data;
    unsigned int         arg_size;
}CALL_NOW_DATA;

typedef struct _CONTROL_MESSAGE
{
    FRONTEND_CONTROL_MESSAGE_TYPE tag;
    union
    {
        CALL_NOW_DATA       call_now_data;
    } data;
}CONTROL_MESSAGE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FRONTEND_SERVER_FILE_ID, "FRONTEND_SERVER");


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* file descriptors for sending messages to background thread*/
static int FrontEndServerPipeReadFd = -1;
static int FrontEndServerPipeWriteFd = -1;

/* semaphore used to protect the writings to pipes */
static void *FrontEndPipeWriteSem = XNULL;

/* semaphore used to block the thread until it's ready to work */
static void *FrontEndThreadActivationSem = XNULL;

static char ExtraParamBuffer[FRONT_END_MAX_ARG_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void *MsFrontendThread(void *arg);

PRVFUNC void SendMsgToBgThread(_in_ const CONTROL_MESSAGE  *p_request);

PRVFUNC const char* FrontEndTypeToString(_in_ FRONTEND_CONTROL_MESSAGE_TYPE nfy_type);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC MS_STATUS FRONTEND_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FRONTEND_SERVER_Init");

    XDEBUG_TRACE3_0("IN");

    MS_PORT_CreateSemaphore(&FrontEndPipeWriteSem, 1);
    /* Create this semaphore locked so we can block the thread until it's
       handle and pipes are valid */
    MS_PORT_CreateSemaphore(&FrontEndThreadActivationSem, 0); /* locked */

    /* Create the Frontend (callbacks) Thread */
    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_CLIENT_NFY),
	MsFrontendThread,
	E_MS_PORT_THREAD_TYPE_CLIENT_NFY,
	XFALSE, /* do not create msg_q. 
		   NOTE: flag IGNORED when using X_NDS_OS porting layer */
	XNULL);

    /* 
       Create pipes for sending messages to frontend thread. 
       NOTE: Pipes are created AFTER thread creation in order to support non 
       posix porting that is using the thread's message queue as the pipes 
    */
    MS_PORT_PipeCreate(&FrontEndServerPipeReadFd, &FrontEndServerPipeWriteFd);

    /* releasing this semaphore will unblock the front end thread */
    MS_PORT_ReleaseSemaphore(FrontEndThreadActivationSem);

    /* this function will block until thread is running */
    INITERM_ThreadCreated("client_nfy_thread");

    return MS_STATUS_OK;
}



/*===========================================================================*/
PUBFUNC void FRONTEND_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FRONTEND_SERVER_Term");
    CONTROL_MESSAGE msg;

    XDEBUG_TRACE1_0("IN");

    /*
      Create a server termination request and send it to the background thread
    */
    msg.tag = E_FRONTEND_TERM_CONTROL_MESSAGE;

    SendMsgToBgThread(&msg);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendMsgToBgThread(_in_ const CONTROL_MESSAGE  *p_request)
/*!<
  \Description: Send a request to the background thread, via the thread
  message queue.
  \Parameters:
  \- p_request: Pointer to the request
  \Temporal Properties: Synchronous, Long
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendMsgToBgThread");
    XDEBUG_TRACE3_0("Sending message to background thread");

    /* write to pipe */
    MS_PORT_PipeWrite(FrontEndServerPipeWriteFd,
		      (const char *)p_request,
		      sizeof(*p_request));
    return;
}



/*===========================================================================*/
PUBFUNC void FRONTEND_CallNfyFunc(
    _in_ FRONTEND_NFY_FUNC    	 nfy_func,
    _in_  void              	*p_user_data,
    _in_  const void           	*p_arg,
    _in_  unsigned int           arg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("FRONTEND_CallNfyFunc");
    CONTROL_MESSAGE 	msg;
    XULONG 		bytes_sent;
    XULONG 		bytes_to_send;
    XULONG 		max_bytes_at_one_send;

    XDEBUG_TRACE2_2("FRONTEND_CallNfyFunc: thread_id=%d, arg_size=%u",
		    MS_PORT_GetThreadID(), arg_size);

    if (arg_size > FRONT_END_MAX_ARG_SIZE)
    {
        MS_ASSERT_ZERO("Argument size is too big");
    }
    else
    {
	msg.tag = E_FRONTEND_CALL_NOW_CONTROL_MESSAGE;
	msg.data.call_now_data.notify_func = nfy_func;
	msg.data.call_now_data.p_user_data = p_user_data;
	msg.data.call_now_data.arg_size = arg_size;
	
	MS_PORT_AcquireSemaphore(FrontEndPipeWriteSem);

	MS_PORT_PipeWrite(FrontEndServerPipeWriteFd, (void*)&msg, sizeof(msg));

	if (arg_size > 0)
	{
	    bytes_sent = 0;
	    max_bytes_at_one_send = MS_PORT_GetMaxOsMessageSize();

	    XDEBUG_TRACE3_2("write arg_size=%d, max_bytes_at_one_send=%d.", 
			    arg_size, 
			    max_bytes_at_one_send);

	    /* At some platforms (ucos), the max message size allowed by the OS
	       is less than the posix 4KB (e.g. ucos is 64 bytes).
	       So we need to split the args write into few messages */
	    while (bytes_sent < arg_size)
	    {
		bytes_to_send = MIN((arg_size-bytes_sent), max_bytes_at_one_send);

		MS_PORT_PipeWrite(FrontEndServerPipeWriteFd,
				  ((const char*)p_arg)+bytes_sent,
				  bytes_to_send);

		bytes_sent += bytes_to_send;
	    }
	}
	MS_PORT_ReleaseSemaphore(FrontEndPipeWriteSem);
    }
}


/*---------------------------------------------------------------------------*/
PRVFUNC void *MsFrontendThread(void *arg)
/*!<
  \Description: Thread used for calling client notification functions
  \Parameters:
  \- arg  : Not used
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("MsFrontendThread");
    XBOOL       	is_running 	      = XTRUE;
    CONTROL_MESSAGE    	msg;
    int 		watchdog_handle;
    XULONG 		bytes_read 	      = 0;
    XULONG 		bytes_to_read 	      = 0;
    XULONG 		max_bytes_at_one_read = MS_PORT_GetMaxOsMessageSize();
    FRONTEND_NFY_DATA 	data;

    /* block the thread until it's handle is valid and pipes are created, 
       this semaphore is released in the FRONTEND_SERVER_Init() function */
    MS_PORT_AcquireSemaphore(FrontEndThreadActivationSem);

    XDEBUG_TRACE1_2("-MS_API- MS Frontend thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the 
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    watchdog_handle = WATCHDOG_RegisterThread(
	E_MS_PORT_THREAD_TYPE_CLIENT_NFY,
	WATCHDOG_WARN_TIME_FOR_CLIENT_NFY_OP,
	WATCHDOG_ASSERT_TIME_FOR_CLIENT_NFY_OP);
    
    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("client_nfy_thread", E_MS_PORT_THREAD_TYPE_CLIENT_NFY);
					      
    while (is_running)
    {
	MS_PORT_PipeRead(FrontEndServerPipeReadFd, &msg, sizeof(msg));

	/* notify watchdog that operation is beginning */
	WATCHDOG_BeginOp(watchdog_handle, FrontEndTypeToString(msg.tag));

        switch (msg.tag)
        {
	    case E_FRONTEND_CALL_NOW_CONTROL_MESSAGE:
		/* handle request to be callled now */
		/* Reading from pipe extra params, only if there ARE any */
		if(msg.data.call_now_data.arg_size > 0)
		{
		    bytes_read = 0;

		    XDEBUG_TRACE3_2("read arg_size=%d, max_bytes_at_one_read=%d", 
				    msg.data.call_now_data.arg_size, 
				    max_bytes_at_one_read);

		    /* At some platforms (ucos), the max message size allowed by the OS
		       is less than the posix 4KB (e.g. ucos is 64 bytes).
		       So we need to split the args write into few messages */
		    while (bytes_read < msg.data.call_now_data.arg_size)
		    {
			bytes_to_read = MIN((msg.data.call_now_data.arg_size - bytes_read),
					    max_bytes_at_one_read);

			/* copy the extra paramter sent via FRONTEND_CallNfyFunc */
			MS_PORT_PipeRead(FrontEndServerPipeReadFd,
					 ((char*)ExtraParamBuffer)+bytes_read,
					 bytes_to_read);

			bytes_read += bytes_to_read;
		    }
		}
		
		/* generate the msg */
		data.type = E_FRONTEND_NFY_TYPE_NFY_REQUESTED;
		data.data.nfy_requested_data.p_user_data = 
		    msg.data.call_now_data.p_user_data;
		data.data.nfy_requested_data.p_arg = ExtraParamBuffer;
		data.data.nfy_requested_data.arg_size = 
		    msg.data.call_now_data.arg_size;

		/* Call the client */
		msg.data.call_now_data.notify_func(data);
		break;

	    case E_FRONTEND_TERM_CONTROL_MESSAGE:
		/* time to stop the loop, and exit this thread */
		is_running = XFALSE;
		break;

	    case E_FRONTEND_INVALID:
	    case E_FRONTEND_LAST:
		MS_ASSERT_ZERO("unrecognized message tag");
		break;
	}

	/* notify watchdog that operation ended */
	WATCHDOG_EndOp(watchdog_handle);
    }

    /* deallocate all common resources */
    XDEBUG_TRACE3_0("Frontend closes PipeWriteFd");
    MS_PORT_PipeClose(FrontEndServerPipeWriteFd);
    FrontEndServerPipeWriteFd = -1;

    XDEBUG_TRACE3_0("Frontend closes PipeReadFd");
    MS_PORT_PipeClose(FrontEndServerPipeReadFd);
    FrontEndServerPipeReadFd = -1;

    MS_PORT_DestroySemaphore(FrontEndThreadActivationSem);
    FrontEndThreadActivationSem = XNULL;

    MS_PORT_DestroySemaphore(FrontEndPipeWriteSem);
    FrontEndPipeWriteSem = XNULL;
    
    XDEBUG_TRACE1_0("-MS_API- terminating thread...");
    
    INITERM_ThreadIsDown("ms_frontend_thread");
    
    XDEBUG_TRACE1_0("-MS_API- terminated");
    
    return NULL;
}


/*---------------------------------------------------------------------------*/
PRVFUNC const char* FrontEndTypeToString(_in_ FRONTEND_CONTROL_MESSAGE_TYPE nfy_type)
/*!<
  \Description: Returns a string representing the given even type
  \Parameters:
  \- type - the type to convert to string
  \Returns: a string representing the given even type
  \*---------------------------------------------------------------------------*/
{
    switch(nfy_type)
    {
	case E_FRONTEND_INVALID:
	    return "E_FRONTEND_INVALID";
	case E_FRONTEND_CALL_NOW_CONTROL_MESSAGE:
	    return "E_FRONTEND_CALL_NOW_CONTROL_MESSAGE";
	case E_FRONTEND_TERM_CONTROL_MESSAGE:
	    return "E_FRONTEND_TERM_CONTROL_MESSAGE";
	case E_FRONTEND_LAST:
	    return "E_FRONTEND_LAST";
    }
    return "Unknown nfy type";
}
