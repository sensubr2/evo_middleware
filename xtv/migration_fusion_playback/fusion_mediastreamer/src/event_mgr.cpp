/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file is POSIX based (because of the poll()
  function), but was partially ported to work on XOS_GLUE porting layer.
  Full functionality only on POSIX.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE3 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <errno.h>
#include <string.h>

extern "C"
{
/* project include files */
#include "xporting.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "ms_error.h"
}
#include "event_mgr.hpp"
#include "initerm.hpp"
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_event_mgr_FILE_ID, "EVENTMGR");

/*****************************************************************************\
  \Variables
\*****************************************************************************/
NOTIFICATION_REQUEST  EVENTMGR::m_clientsArray[MAX_CLIENTS];
XULONG                EVENTMGR::m_lookupArray[MAX_CLIENTS+1];
int                   EVENTMGR::m_pipeReadFd;
int                   EVENTMGR::m_pipeWriteFd;
void*                 EVENTMGR::m_eventMgrUniqueIdSem;
void*                 EVENTMGR::m_eventMgrPipeWriteSem;
void*                 EVENTMGR::m_eventMgrThreadActivationSem ;
XULONG                EVENTMGR::m_counter;
uint32_t              EVENTMGR::m_backgroundThreadID;
char                  EVENTMGR::m_extraParamBuffer[EVENT_MGR_MAX_ARG_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS EVENTMGR::Init()
{
    int      i;

    /* clear the registered clients array */

    for (i=0; i<MAX_CLIENTS; i++)
    {
        m_clientsArray[i].request_handle = INVALID_REQUEST_HANDLE;
        m_clientsArray[i].fd = -1;
        m_clientsArray[i].notify_func = NULL;
        m_clientsArray[i].p_user_data = XNULL;
        m_clientsArray[i].requested_events = 0;
        m_clientsArray[i].request_timeout = XFALSE;
    }

    /*
       create the events manager semaphores
    */
    MS_PORT_CreateSemaphore(&m_eventMgrUniqueIdSem, 1);
    MS_PORT_CreateSemaphore(&m_eventMgrPipeWriteSem, 1);

    /*
       In non posix env, using message queue instead of pipe, 
       This semaphore makes sure the m_pipeReadFd and m_pipeWriteFd are already
       set to the right value (i.e. - the thread_handle) before they will be
       used 
    */
    MS_PORT_CreateSemaphore(&m_eventMgrThreadActivationSem, 0); /* created locked */
    
    /* Create the event manager's thread */
    /* created thread will block until after pipe creation */
    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_EVENT_MGR),
	EventManagerThread,
	E_MS_PORT_THREAD_TYPE_EVENT_MGR,
	XFALSE, /* do not create msg_q. 
		   NOTE: flag IGNORED when using X_NDS_OS porting layer */
	NULL);
   
    /* Set the handles counter to zero */
    m_counter = 0;

    /* 
       Create the event manger's control pipe, which is used to pass messages
       to the event manager (register, unregister or call-now request).
       NOTE: Pipe are created AFTER thread creation in order to support non 
       posix porting that is using the thread's message queue as the pipes.
    */
    MS_PORT_PipeCreate(&m_pipeReadFd, &m_pipeWriteFd);

    /* releasing semaphore to unblock the thread, now it can use the pipes */
    MS_PORT_ReleaseSemaphore(m_eventMgrThreadActivationSem);

    /* this call will block until thread is up */
    INITERM::ThreadCreated("event_mgr_thread");

    return MS_STATUS_OK;
}

/*===========================================================================*/
void EVENTMGR::RegisterEventNfyFunc(
    _in_ EVENT_MGR_NFY_FUNC   	 notify_func,
    _in_  int            	 fd,
    _in_  short            	 requested_events,
    _in_  int            	 timeout,
    _in_  void           	*p_user_data,
    _out_ XULONG         	*p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_RegisterEventNfyFunc");
    CONTROL_MESSAGE  	msg;
    XBOOL            	request_timeout;
    uint32_t            abs_timeout = 0u;
    
    

    /* sanity check for paramters */
    MS_ASSERT(notify_func != XNULL);  /* check pointer to avoid crashing */
    MS_ASSERT((timeout == -1) || (timeout > 0));
    XDEBUG_TRACE3_2("IN fd = %d, notify_func = 0x%x\n", fd, notify_func);

    /* create unique handle */
    GetUniqueHandle(p_handle);

    /* set timeout if needed. */
    if (timeout >= 0)
    {
	request_timeout = XTRUE;
	abs_timeout = MS_PORT_GetTimeInMilli() + timeout;
	XDEBUG_TRACE3_1("Timeout set to %d milli", abs_timeout);
    }
    else
    {
	request_timeout = XFALSE;
    }

    /* check if we are already on the event manager thread */
    if (MS_PORT_GetThreadID() == m_backgroundThreadID)
    {
	HandleRegister(*p_handle,
		       fd,
		       requested_events, 
		       request_timeout,
		       abs_timeout, 
		       notify_func, 
		       p_user_data);
    }
    else
    {
	/* not on the event manager thread - send a message */	
	msg.tag = E_EVENT_MGR_REGISTER_CONTROL_MESSAGE;
	msg.data.reg_data.nfy_req.request_handle = *p_handle;
	msg.data.reg_data.nfy_req.fd = fd;
	msg.data.reg_data.nfy_req.requested_events = requested_events;
	msg.data.reg_data.nfy_req.request_timeout = request_timeout;
	msg.data.reg_data.nfy_req.absolute_timeout = abs_timeout;
	msg.data.reg_data.nfy_req.notify_func = notify_func;
	msg.data.reg_data.nfy_req.p_user_data = p_user_data;	        
		
	MS_PORT_AcquireSemaphore(m_eventMgrPipeWriteSem);
	MS_PORT_PipeWrite(m_pipeWriteFd, (void*)&msg, sizeof(msg));
	MS_PORT_ReleaseSemaphore(m_eventMgrPipeWriteSem);
    }
}


/*===========================================================================*/
void EVENTMGR::UnregisterEventNfyFunc(_in_ XULONG handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_UnregisterEventMgrNfyFunc");
    CONTROL_MESSAGE msg;
 
    XDEBUG_TRACE3_1("IN handle = %d\n", handle);

    /* make sure this is a valid handle */
    MS_ASSERT(handle != 0);

    /* if valid handle - unregister */
    if (handle != 0)
    {
	/* check if we are already on the event manager thread */
	if (MS_PORT_GetThreadID() == m_backgroundThreadID)
	{
	    HandleUnregister(handle);
	}
	else
	{
	    msg.tag = E_EVENT_MGR_UNREGISTER_CONTROL_MESSAGE;
	    msg.data.unreg_data.handle = handle;
	    
	    MS_PORT_AcquireSemaphore(m_eventMgrPipeWriteSem);
	    MS_PORT_PipeWrite(m_pipeWriteFd, (void*)&msg, sizeof(msg));
	    MS_PORT_ReleaseSemaphore(m_eventMgrPipeWriteSem);
	}
    }
}
    
/*===========================================================================*/
void EVENTMGR::CallNfyFunc_FromEM(
    _in_ EVENT_MGR_NFY_FUNC    	 nfy_func,
    _in_  void              	*p_user_data,
    _in_  const void           	*p_arg,
    _in_  unsigned int           arg_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_CallNfyFunc_FromEM");
    
    EVENTMGR::CallNfyFuncLogic(nfy_func,
			       p_user_data,
			       p_arg,
			       arg_size);
    
}
/*===========================================================================*/
void EVENTMGR::CallNfyFunc(
    _in_ EVENT_MGR_NFY_FUNC    	 nfy_func,
    _in_  void              	*p_user_data,
    _in_  const void           	*p_arg,
    _in_  unsigned int           arg_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_CallNfyFunc");
    
    /* we should not be calling this function from the event manager */
    /* @hack the only exception is in PDL when using the flm simulator which 
       does not have its own thread. The flm simulator works on the caller
       context which is the event manager thread and therefore the callback
       to ft_src is also on the event manager thread. In this case the following
       assert will fail. We therefore do not make the assert when using the
       flm simulator */
#ifndef MS_FLM_SIM
    MS_ASSERT(MS_PORT_GetThreadID() != m_backgroundThreadID);
#endif
    EVENTMGR::CallNfyFuncLogic(nfy_func,
			       p_user_data,
			       p_arg,
			       arg_size);
}

void EVENTMGR::CallNfyFuncLogic(
    _in_ EVENT_MGR_NFY_FUNC      nfy_func,
    _in_  void                  *p_user_data,
    _in_  const void            *p_arg,
    _in_  unsigned int           arg_size)
{
    CONTROL_MESSAGE msg;
    XULONG bytes_sent;
    XULONG bytes_to_send;
    XULONG max_bytes_at_one_send;
    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_CallNfyFuncLogic");

    XDEBUG_TRACE3_2("EVENTMGR_CallNfyFunc: thread_id=%d, arg_size=%u\n",
		    MS_PORT_GetThreadID(), arg_size);
    
    if (arg_size > EVENT_MGR_MAX_ARG_SIZE)
    {
        MS_ASSERT_ZERO("Argument size is too big");
    }
    else
    {
	msg.tag = E_EVENT_MGR_CALL_NOW_CONTROL_MESSAGE;
	msg.data.call_now_data.notify_func = nfy_func;
	msg.data.call_now_data.p_user_data = p_user_data;
	msg.data.call_now_data.arg_size = arg_size;
	
	MS_PORT_AcquireSemaphore(m_eventMgrPipeWriteSem);
	
	MS_PORT_PipeWrite(m_pipeWriteFd, (void*)&msg, sizeof(msg));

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

		MS_PORT_PipeWrite(m_pipeWriteFd,
				  ((const char*)p_arg)+bytes_sent,
				  bytes_to_send);

		bytes_sent += bytes_to_send;
	    }
	}
	MS_PORT_ReleaseSemaphore(m_eventMgrPipeWriteSem);
    }
}

/*===========================================================================*/
void EVENTMGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EVENTMGR_Term");
    CONTROL_MESSAGE msg;

    /* we should not be calling this function from the event manager context 
       in order to avoid deadlock problems */
    MS_ASSERT(MS_PORT_GetThreadID() != m_backgroundThreadID);
 
    msg.tag = E_EVENT_MGR_TERM_CONTROL_MESSAGE;
	
    MS_PORT_AcquireSemaphore(m_eventMgrPipeWriteSem);
    MS_PORT_PipeWrite(m_pipeWriteFd, (void*)&msg, sizeof(msg));
    MS_PORT_ReleaseSemaphore(m_eventMgrPipeWriteSem);
    return;
}

/*---------------------------------------------------------------------------*/
void EVENTMGR::GetUniqueHandle(XULONG *p_handle)
/*!<
  \Description: Generates a unique handle
  \Parameters: 
  \- p_handle : will store the generated handle
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    MS_PORT_AcquireSemaphore(m_eventMgrUniqueIdSem);
    if (++m_counter == 0) /* handle wrap */
    {
	++m_counter;
    }
    *p_handle = m_counter;

    MS_PORT_ReleaseSemaphore(m_eventMgrUniqueIdSem);
}

/*---------------------------------------------------------------------------*/
void* EVENTMGR::EventManagerThread(_in_ void  *p_user_data)
/*!<
  \Description: The event manager thread entry point. Will continuously poll
  on events and control messages.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventManagerThread");

    int                   	num_returned_events;
    int                   	minimum_timeout;
    struct MS_PORT_POLLFD 	fds[30];
    /* TODO: remove constant */
    unsigned int          	nfds 	    = 0;
    XBOOL 			is_running  = XTRUE;    
    /*
      for the event maneger pool and loop time monitoring.
      init to current time to avoid print on the first time it chechs time Diff 
    */
    uint32_t 			time_anchor = MS_PORT_GetTimeInMilli();
    
    

    /* block the thread until m_pipeReadFd and m_pipeWriteFd are valid */
    MS_PORT_AcquireSemaphore(m_eventMgrThreadActivationSem);
    m_backgroundThreadID = MS_PORT_GetThreadID();

    XDEBUG_TRACE1_2("EventManagerThread: pid=%d thread id=%d", 
		    MS_PORT_GetProcessID(),
		    m_backgroundThreadID);

    XDEBUG_TRACE1_2("Pipes are: %d, %d\n", 
		    m_pipeReadFd, m_pipeWriteFd);

    INITERM::ThreadIsUp("event_mgr", E_MS_PORT_THREAD_TYPE_EVENT_MGR);

    while (is_running)  /* set the pollfd array and begin poll()ing */
    {
        PrepareToPoll(fds, &nfds, &minimum_timeout);

	/* will monitor the event manager loop time */
	CheckOpTime(&time_anchor,
		    MAX_OPERATION_TIME_THRESHOLD_TRACE_MSEC,
		    MAX_OPERATION_TIME_THRESHOLD_WARNING_MSEC,
		    OPERATION_NAME);
	
	XDEBUG_TRACE3_2("Polling... timeout is %d time now is %d", 
			minimum_timeout, 
			MS_PORT_GetTimeInMilli());

	
        /* will block until event, timeout or messages */	
        num_returned_events = MS_PORT_Poll(fds, nfds, minimum_timeout); 

	XDEBUG_TRACE3_2("Poll done num_returned_events=%d time now is %d", 
			num_returned_events,
			MS_PORT_GetTimeInMilli()); 


        /* to monitor poll time only if timeout is not infinity */
	if(minimum_timeout > 0)
	{
	    /* 
	       will monitor the event maneger poll time 
	       add the tolerance to minimum_timeout to act as threshold
	    */
	    CheckOpTime(&time_anchor,
			minimum_timeout + POLL_TIMEOUT_TOLERANCE_TRACE_MSEC,
			minimum_timeout + POLL_TIMEOUT_TOLERANCE_WARNING_MSEC,
			POLL_OP_NAME);
	}

	/* check if error ocurred */
        if (num_returned_events < 0)
        {
	    /* Print error except if interrupted system call error */
            if (errno != EINTR)
	    {
		/* otherwise report and raise error */
		/* TODO: Should we add MS general fatal error */
		XDEBUG_ERR1_1("ERROR in Event manager : %s", MS_PORT_ErrnumToString(errno));
		MS_ASSERT_ZERO("Poll() error occured");
		MS_ERROR_NfyFatalError(MS_STATUS_ERROR, 
				       "Poll error in event manager");
	    }
	    continue;
        }
        else /* timeout, events or new messages */
        {
    	    CheckTimeoutsAndEvents(fds, nfds, &is_running);
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/
void EVENTMGR::CheckTimeoutsAndEvents(
    struct MS_PORT_POLLFD *fds, 
    unsigned int           nfds,
    XBOOL                 *p_is_running)
/*!<
  \Description: For each registered client, check if event or timeout has occured
  If yes will call the clients notification function.
  \Parameters:     
    \- fds : The array with the results from poll system call.
    \- nfds : the number of entries in the array.
    \- p_is_running : returns wether the event should be running or not. 
                      Will only contain false if the Media Streamer is terminated
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckTimeoutsAndEvents");

    uint32_t                current_time;
    EVENTMGR_NFY_DATA       event;
    unsigned int            i, n;
    short                   events;
    
    current_time = MS_PORT_GetTimeInMilli();
    
    /* Check if this is the control message(s) pipe */
    XDEBUG_ASSERT(fds[0].fd == m_pipeReadFd);
    if ((fds[0].fd == m_pipeReadFd) && fds[0].revents) 
    {
	XDEBUG_TRACE3_0("Message on EventMgr Control queue");
	ProcessControlMessages(p_is_running);
	fds[0].revents = 0;
    }

    for (i=0; i<MAX_CLIENTS; i++)
    {	
	/* m_clientsArray is strating from index 0 */
        if ((m_clientsArray[i].request_handle != INVALID_REQUEST_HANDLE))
	{
	    /* will now search to see if any events have occured. */
            events = 0;
	    for (n=1 ; n<nfds ; ++n) /* starting from 1 as first is for m_pipeReadFd */
	    {
		if ((m_lookupArray[n] == m_clientsArray[i].request_handle) && fds[n].revents) 
		{
		    events = fds[n].revents;
		    fds[n].revents = 0;
		    break;
		}
	    }
	    
	    if (events || TIMEOUT_OCCURED(&(m_clientsArray[i]), current_time))
	    {
		event.type = E_EVENTMGR_NFY_TYPE_EVENT_OCCURED;
		event.data.event_occured_data.fd = m_clientsArray[i].fd;
                event.data.event_occured_data.events = events;
        event.data.event_occured_data.p_user_data = m_clientsArray[i].p_user_data;
		event.data.event_occured_data.handle = m_clientsArray[i].request_handle;
		m_clientsArray[i].notify_func(event);
		m_clientsArray[i].request_handle = INVALID_REQUEST_HANDLE;
	    }
	}
    }
}


/*---------------------------------------------------------------------------*/
void EVENTMGR::PrepareToPoll(
    _out_ struct MS_PORT_POLLFD *fds, 
    _out_ unsigned int 	        *p_nfds, 
    _out_ int 		        *p_minimum_timeout)
/*!<
  \Description: Prepares an fd set for the fds that should be monitored on the
  next poll. This function also find the minium timeout among all the timeouts
  requested by clients.
  \Parameters:     
    \- fds : will store the file descriptors to be monitored.
    \- p_nfds : will store the number file descriptors to be monitors.
    \- p_minimum_timeout : will store the minimum timeout among all clients.    
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    uint32_t current_time;
    int i;
    int time_diff;

    /* request to poll on the pipe used for sending */
    fds[0].fd = m_pipeReadFd;
    fds[0].events = 0;
    fds[0].events = (unsigned)MS_PORT_POLLIN | (unsigned)(int)fds[0].events;
    fds[0].revents = 0;
    *p_nfds=1;
    memset(m_lookupArray, INVALID_REQUEST_HANDLE, sizeof(m_lookupArray));

    current_time = MS_PORT_GetTimeInMilli();
    *p_minimum_timeout = -1;

    /* request to poll for all the registered clients */
    for (i=0; i<MAX_CLIENTS; i++)
    {
	/* Check if client is registered */
        if (m_clientsArray[i].request_handle != INVALID_REQUEST_HANDLE)  
        {
            /* If client requested events - add it to the pollfd set */
	    if (m_clientsArray[i].requested_events)
	    {
		fds[*p_nfds].fd = m_clientsArray[i].fd;
		fds[*p_nfds].events = m_clientsArray[i].requested_events;
		fds[*p_nfds].revents = 0;
		/* Update the lookup array. Note that the p_nfds includes the m_pipeReadFd and thus starts from 1, while it wasn't added to the m_lookupArray */
		m_lookupArray[(*p_nfds)] = m_clientsArray[i].request_handle;  
		/* increment number of pollfd structs */
		*p_nfds = *p_nfds + 1;
	    }

	    /* if client requested timeout, update minimum timeout if needed */
            if (m_clientsArray[i].request_timeout == XTRUE)
            {
                time_diff = m_clientsArray[i].absolute_timeout - current_time;
                if (time_diff < 0)
		{
                    time_diff = 0;
		}

		/* update the minimum time if it was ifinite or a higher value */
                if ((*p_minimum_timeout == -1) || (time_diff < *p_minimum_timeout))
		{
                    *p_minimum_timeout = time_diff;
		}
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
void EVENTMGR::ProcessControlMessages(XBOOL *p_is_running)
/*!<
  \Description: While there are messages in the control pipe,
  reads the messages and processes them.
  \Parameters: 
    \- p_is_running : pointer to the event manager main while loop's boolean
                      condition
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessControlMessages");

    CONTROL_MESSAGE       msg;
    EVENTMGR_NFY_DATA     data;
    struct MS_PORT_POLLFD fds;
    XULONG                bytes_read = 0;
    XULONG                bytes_to_read = 0;
    XULONG                max_bytes_at_one_read = MS_PORT_GetMaxOsMessageSize();

    /* setup the polling struct, for reading from control pipe */
    fds.fd = m_pipeReadFd;
    fds.events = MS_PORT_POLLIN;

    do
    {
	MS_PORT_PipeRead(m_pipeReadFd, (void*)&msg, sizeof(msg));
	
	switch (msg.tag)
	{
	    case E_EVENT_MGR_REGISTER_CONTROL_MESSAGE:
		HandleRegister(
		    msg.data.reg_data.nfy_req.request_handle,
		    msg.data.reg_data.nfy_req.fd,
		    msg.data.reg_data.nfy_req.requested_events,
		    msg.data.reg_data.nfy_req.request_timeout,
		    msg.data.reg_data.nfy_req.absolute_timeout,
		    msg.data.reg_data.nfy_req.notify_func,
		    msg.data.reg_data.nfy_req.p_user_data);
		break;

	    case E_EVENT_MGR_UNREGISTER_CONTROL_MESSAGE:
		HandleUnregister(msg.data.unreg_data.handle);
		break;

	    case E_EVENT_MGR_CALL_NOW_CONTROL_MESSAGE:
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

			/* copy the extra paramter sent via EVENTMGR_CallNfyFunc */
			MS_PORT_PipeRead(m_pipeReadFd,
					 ((char*)m_extraParamBuffer)+bytes_read,
					 bytes_to_read);

			bytes_read += bytes_to_read;
		    }
		}
		
		/* Call the client */
		data.type = E_EVENTMGR_NFY_TYPE_NFY_REQUESTED;
		data.data.nfy_requested_data.p_user_data = 
		    msg.data.call_now_data.p_user_data;
		data.data.nfy_requested_data.p_arg = m_extraParamBuffer;
		data.data.nfy_requested_data.arg_size = 
		    msg.data.call_now_data.arg_size;
		msg.data.call_now_data.notify_func(data);
		break;

	    case E_EVENT_MGR_TERM_CONTROL_MESSAGE:
		HandleTerm(p_is_running);
		break;
	}

	/* check if there is more information in the control pipe */
	if (*p_is_running)
	{
	    while(MS_PORT_Poll(&fds, 1, 0) < 0)
	    {
		/* if error except for interrupted sys call */
		if (errno != EINTR)
		{
		    /* report all other errors */
		    XDEBUG_ERR1_1("ERROR in Event manager : %s", MS_PORT_ErrnumToString(errno));
		    MS_ASSERT_ZERO("Poll() error occured");
		    MS_ERROR_NfyFatalError(
			MS_STATUS_ERROR, 
			"Poll error in event manager in ProcessControlMessages");
		}
	    }
	}
    }
    while(*p_is_running && fds.revents); /* continue while there is more to read from the pipe */
}

/*---------------------------------------------------------------------------*/
void EVENTMGR::HandleRegister(
    XULONG              request_handle,
    int                 fd,
    short               requested_events,
    XBOOL               request_timeout,
    unsigned int        absolute_timeout,
    EVENT_MGR_NFY_FUNC  notify_func,
    void                *p_user_data)
/*!<
  \Description: Registers a new client
  \Parameters: 
    \- request_handle : the handle of the newly regstered client.
    \- fd : The file descriptor to be monitored. has no meaning if 
       requested_events is zero.
    \- requested_events : bit mask of the requested events 
       (see MS_PORT for events definition)
    \- request_timeout : True if the client requrest a timeout
    \- absolute_timeout : The time at which 
       should be called in any case.
    \- notify_func : Pointer to GIGO data.
    \- p_user_data : pointer to user data
  \*---------------------------------------------------------------------------*/
{
    int i;

    /* handle request to register */
    for (i=0 ; i<MAX_CLIENTS ; ++i)
    {
	/* check if current entry is not in use */
	if (m_clientsArray[i].request_handle ==
	    INVALID_REQUEST_HANDLE)
	{
	    /* use this entry for the new client */
	    m_clientsArray[i].request_handle = request_handle;
	    m_clientsArray[i].fd = fd;
	    m_clientsArray[i].requested_events = requested_events;
	    m_clientsArray[i].request_timeout = request_timeout;
	    m_clientsArray[i].absolute_timeout = absolute_timeout;
	    m_clientsArray[i].notify_func = notify_func;
	    m_clientsArray[i].p_user_data = p_user_data;
	    break;
	}
    }
    /* check if all entries were in use */
    if (i==MAX_CLIENTS)
    {
	MS_ERROR_NfyFatalError(
	    MS_STATUS_NO_MEMORY, 
	    "Max clients registered to event manager");
    }

}

/*---------------------------------------------------------------------------*/
void EVENTMGR::HandleUnregister(XULONG handle)
/*!<
  \Description: Unregister the notification request with the specified handle.
  \Parameters: 
    \handle : the handle the of the request.
  \*---------------------------------------------------------------------------*/
{
    int i;
    EVENTMGR_NFY_DATA data;

    /* handle request to unregister */
    for (i=0 ; i<MAX_CLIENTS ; ++i)
    {
	/* look for the client that want to unregister */
	if (m_clientsArray[i].request_handle == handle)
	{
	    /* send a 'registartion cancelled' event */
	    data.type = E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED;
	    data.data.registration_cancel_data.handle = 
		m_clientsArray[i].request_handle;
	    data.data.registration_cancel_data.p_user_data = 
		m_clientsArray[i].p_user_data;
	    m_clientsArray[i].request_handle =
		INVALID_REQUEST_HANDLE;
	    m_clientsArray[i].notify_func(data);
	    break;
	}
    }
}

/*---------------------------------------------------------------------------*/
void EVENTMGR::HandleTerm(XBOOL *p_is_running)
/*!<
  \Description: Handles the event manager termination
  \Parameters: 
    \- p_is_running : pointer to the event manager main while loop's boolean
                      condition
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleTerm");

    /* time to stop the loop, and exit this thread */
    *p_is_running = XFALSE;

    /* deallocate all common resources */
    XDEBUG_TRACE3_0("Event Manager closes m_pipeWriteFd\n");
    MS_PORT_PipeClose(m_pipeWriteFd);
    m_pipeWriteFd = -1;
    
    XDEBUG_TRACE3_0("Event Manager closes m_pipeReadFd\n");
    MS_PORT_PipeClose(m_pipeReadFd);    
    m_pipeReadFd = -1;

    XDEBUG_TRACE3_0("Event Manager closes m_eventMgrUniqueIdSem\n");
    MS_PORT_DestroySemaphore(m_eventMgrUniqueIdSem);
    m_eventMgrUniqueIdSem = XNULL;

    XDEBUG_TRACE3_0("Event Manager closes m_eventMgrPipeWriteSem\n");
    MS_PORT_DestroySemaphore(m_eventMgrPipeWriteSem);
    m_eventMgrPipeWriteSem = XNULL;    

    XDEBUG_TRACE3_0("Event Manager closes m_eventMgrThreadActivationSem\n");
    MS_PORT_DestroySemaphore(m_eventMgrThreadActivationSem);
    m_eventMgrThreadActivationSem = XNULL;    

    INITERM::ThreadIsDown("event_mgr");

    XDEBUG_TRACE3_0("Event Manager thread exiting\n");

    return;
}

/** 
 * @brief this function will check the time diff from the given p_start_time to current time
 *        and will print out a warning message if the given warning threshold exceeded or a 
 *        trace message if the given trace_thrashold will exceeded.
 *        the function assumes that  (trace_threshold <= warning_threshold)
 * 
 * @param p_start_time a pointer to the var holds the start time of the operation
 * @param trace_threshold if this threshold exceeds a trace message will be printed (milisec)
 * @param warning_threshold if this threshold exceeds a warning message will be printed (milisec)
 * @param op_name a pointer to a string holds the name of the operation for the print outs
 * 
 * @temporal synchronous, immediate 
 */
void EVENTMGR::CheckOpTime(uint32_t* p_start_time,
			 uint32_t trace_threshold,
			 uint32_t warning_threshold,
			 const char *op_name)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CheckOpTime");
    uint32_t time_diff = 0;
    
    /* get the current time */
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    
    /* calculate the time diff from start_time to current_time */
    time_diff = MSUTILS::CalcualateTimeDiff(*p_start_time,current_time);
    
    /* check time diff for warning print */
    if(time_diff > warning_threshold)
    {
	XDEBUG_ERR2_5("-MS_WATCHDOG- event manager %s time exceeded threshold, "
		       "start time = %u,"
		       "end time   = %u," 
		       "time diff  = %u, "
		       "threshold  = %u",
		       op_name,
		       *p_start_time,
		       current_time,
		       time_diff,
		       warning_threshold);
    }
    /* check time diff for trace print */
    else if (time_diff > trace_threshold)
    {
	XDEBUG_WARN2_5("-MS_WATCHDOG- event manager %s time exceeded threshold, "
			"start time = %u,"
			"end time   = %u," 
			"time diff  = %u, "
			"threshold  = %u",
			op_name,
			*p_start_time,
			current_time,
			time_diff,
			trace_threshold);
    }
    else
    {
	/* time diff didn't exceed the warning threshold or the given trace_thrashold. no error or warning needed. */
    }
    /* save current time for next check start time*/
    *p_start_time = current_time;
}


/*************************************************************************/
/********************* C functions inplementation ************************/
/*************************************************************************/

extern "C"{
PUBFUNC void EVENTMGR_RegisterEventNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC   nfy_func,
    _in_  int               fd,
    _in_  short             requested_events,
    _in_  int               timeout,
    _in_  void              *p_user_data,
    _out_ XULONG            *p_handle)
{
    EVENTMGR::RegisterEventNfyFunc(nfy_func,
				   fd,
				   requested_events,
				   timeout,
				   p_user_data,
				   p_handle);
}

PUBFUNC void EVENTMGR_UnregisterEventNfyFunc(_in_ XULONG handle)
{
    EVENTMGR::UnregisterEventNfyFunc(handle);
}


PUBFUNC void EVENTMGR_CallNfyFunc(
    _in_  EVENT_MGR_NFY_FUNC        nfy_func,
    _in_  void                      *p_user_data,
    _in_  void                      *p_arg, 
    _in_  unsigned int               arg_size)
{
    EVENTMGR::CallNfyFunc(nfy_func,
			  p_user_data,
			  p_arg,
			  arg_size);
}


}
