/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Porting layer to POSIX and OS functions

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $


\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

#define USE_ALARM

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <errno.h>


/* project include files */
#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_port.h"
#include "ms_utils.h" /* for XBOOL_TO_STRING */
#include "thread_params.h"
#include "ms_error.h"
#ifdef USE_ALARM
#include "xtvser_common.h"
#include "alarm.h"
#endif /* USE_ALARM */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_POLLED_FDS 50 /* Max number of message queues that can be polled
			     TODO: YB: evaluate this number */

typedef struct _POLLED_FDS_ARRAY
{
    int      num_fds;       /* number of fds in the array */
    XBOOL    poll_blocked;    /* whether the poll is currently blocked */
    uint32_t fds[MAX_POLLED_FDS];          /* file descriptors array */
    int    data_to_read[MAX_POLLED_FDS]; /* whether file descriptor has
					   new data to be read. if equal to "0" no data to read if equal to X>0 there are X msgs to read */
    int      timeout;
    XBOOL    timeout_elapsed;  /* whether poll returned due to timeout */
} POLLED_FDS_ARRAY;



/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "MS_PORT_NONPOSIX");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Data structure holding a list of the polled fds (message queues) and whether
   there is new data (event occurred) to be read */
POLLED_FDS_ARRAY PolledFdsArray;

/* semaphore used to block poll until polled fds hold new data to be read */
static void *PollBlockSem = NULL;

/* semaphore used to synchronize the access to PolledFdsArray */
static void *PolledFdsSem = NULL;

/* semaphore used to ensure that "created" pipes fds are the last created thread
   handle */
static void *PipeCreationSem = XNULL;

/* last created thread handle */
static uint32_t LastCreatedThreadHandle = MS_PORT_ILLEGAL_THREAD_HANDLE;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC int UpdateReturnedEvents(struct MS_PORT_POLLFD *ufds, unsigned int nfds);

#ifdef USE_ALARM
PRVFUNC XSTATUS PollTimeoutCallback(_in_out_ ALARM_REL *p_timer);
#endif /* ifdef USE_ALARM */

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_Init");

    XDEBUG_TRACE1_0("MS_PORT_Init: Init was called\n");

    /* Create polling measemaphores */
    MS_PORT_CreateSemaphore(&PipeCreationSem, 1); /* created unlocked */
    MS_PORT_CreateSemaphore(&PollBlockSem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&PolledFdsSem, 0); /* created locked */

    /* init PolledFdsArray */
    memset(&PolledFdsArray, 0, sizeof(POLLED_FDS_ARRAY));
    PolledFdsArray.num_fds = 0;
    PolledFdsArray.poll_blocked = XTRUE;
    PolledFdsArray.timeout = -1;
    PolledFdsArray.timeout_elapsed = XFALSE;

    /* releasing this semaphore - PolledFdsArray is ready to be used */
    MS_PORT_ReleaseSemaphore(PolledFdsSem);

    XDEBUG_TRACE1_0("MS_PORT_Init: Init was done\n");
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
    unsigned long   queue_size = 16; /* This is supposed to be the max
					entries in the queue.
					TODO: make sure 16 is ok */


    /* queue_item_size:
       YB: on Linux/uCos XOSGlue ignores this parameter.
       In vxWorks XOSGlue is passing it to the OS so it should really
       be of the maximum size of messages we have.
       Sep 2009 - max message size in MS for PDL-only is 64. Note that
       uCos does not allow more than 64.
    */
    int             queue_item_size = MS_PORT_GetMaxOsMessageSize();
    unsigned long   x_nds_thread_handle;

    /* resolve the priority and stack size for the given thread id */
    THREAD_PARAMS_GetThreadParams(thread_type, &priority, &stack_size);

    /* locking, so no other thread could be created until a
       subsequent call to MS_PORT_PipeCreate is made */
    MS_PORT_AcquireSemaphore(PipeCreationSem);

    XDEBUG_TRACE3_1("MS_PORT_CreateThread: Creating thread: %s\n",
		    p_thread_name);

    /* Create the thread through X_NDS_OS API */
    status = X_NDS_OS_CreateProcess (
	p_thread_name,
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
    }

    /* This global variable will be used by MS_PORT_PipeCreate */
    LastCreatedThreadHandle = (uint32_t)x_nds_thread_handle;

    XDEBUG_TRACE2_2("Created thread:%s message_q_handle:%lu\n",
		    p_thread_name,
		    (uint32_t)x_nds_thread_handle);


    /* Since there are no pipes, will use message queue of the thread instead */
    XDEBUG_TRACE2_1("MS_PORT_CreateThread: now updating new pipe "
		    "(message_q_handle=%lu)\n", (uint32_t)x_nds_thread_handle);

    /* updating PolledFdsArray that there is a new "pipe" */
    MS_PORT_AcquireSemaphore(PolledFdsSem);

    /* maximum number of fds reached */
    if(PolledFdsArray.num_fds >= MAX_POLLED_FDS)
    {
	MS_ASSERT_ZERO("Failed to create pipe (queue)");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to create pipe");
    }

    XDEBUG_TRACE3_1("MS_PORT_CreateThread: num_fds is: %d\n",
		    PolledFdsArray.num_fds);

    /* assuming the only fds that will be used are for thread's pipes,
       otherwise fds might not be unique */
    PolledFdsArray.fds[PolledFdsArray.num_fds] = (uint32_t)x_nds_thread_handle;
    PolledFdsArray.data_to_read[PolledFdsArray.num_fds] = 0;
    PolledFdsArray.num_fds++;

    MS_PORT_ReleaseSemaphore(PolledFdsSem);

    XDEBUG_TRACE3_1("MS_PORT_CreateThread: new pipe's handle is: %d\n",
		    (uint32_t)x_nds_thread_handle);
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_DestructMsgQ(uint32_t msg_q_handle)
{
    return;
}

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetProcessID(void)
{
    /* return dummy process id */
    return 1;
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
    XDEBUG_TRACE3_2("MS_PORT_SendMessage: from thread_id=%d,"
		    " to thread_handle=%d\n",
		    MS_PORT_GetThreadID(),
		    thread_handle);

    status = X_NDS_OS_Send_MessageEx(thread_handle, p_msg, msg_size);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Send message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to send message");
    }
    XDEBUG_TRACE3_0("MS_PORT_SendMessage: after send\n");
    return;
}


/*===========================================================================*/
PUBFUNC void MS_PORT_GetMessage(uint32_t  thread_handle,
				void     *p_msg,
				uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetMessage");

    int status;

    XDEBUG_TRACE3_1("MS_PORT_GetMessage: thread_handle:%d\n",
		    thread_handle);

    status = X_NDS_OS_Get_MessageEx(thread_handle, p_msg, msg_size);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Get message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to get message");
    }
    XDEBUG_TRACE3_0("MS_PORT_GetMessage: after get.\n");
    return;
}

/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetTimeInMilli(void)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetTimeInMilli");

    XULONG cur_time_in_ms;

    /* CQ613674: If X_NDS_OS_Get_Time_In_Ticks() is multiplied by 1000, it
       may exceed max-long and wrap-around. */
    cur_time_in_ms =
	X_NDS_OS_Get_Time_In_Ticks() * (1000 / X_NDS_OS_Time_Tick_Per_Sec());
    XDEBUG_TRACE3_3("current time %ld, ticks %ld, ticks per sec %d",
		    cur_time_in_ms,
		    X_NDS_OS_Get_Time_In_Ticks(),
		    X_NDS_OS_Time_Tick_Per_Sec());
    return (uint32_t) cur_time_in_ms;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeCreate(_out_ int *p_read_fd,
				_out_ int *p_write_fd)
{
    /* Pipe creation MUST BE DONE after thread creation, as the "pipe"
       is the message queue of the thread.
       concurent access to LastCreatedThreadHandle is protected
       by PipeCreationSem.
    */
    /* Shali : if using the macro and not using its function, warning is generated
       by PC-lint */
    /*XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeCreate");*/

    *p_read_fd = LastCreatedThreadHandle;
    *p_write_fd = LastCreatedThreadHandle;

    MS_PORT_ReleaseSemaphore(PipeCreationSem);
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeClose(_in_ int fd)
{
    /* currently leaving pipe open, as the message queue of the thread
       is anyhow open.
    */
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeRead(_in_  int       read_fd,
			      _in_  void     *p_buffer,
			      _in_  uint32_t  number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_PipeRead");

    int status;
    XBOOL fd_found = XFALSE; /* whether the write_fd was found in the array */
    int i; /* iterating over all the fds (message queues) in the system */


    /* sanity check as nucleus get stuck on too large messages */
    if(number_of_bytes > 272) /* hacky: 272 is defined in xp_nucleus.c */
    {
	XDEBUG_TRACE3_1("READING FROM PIPE MESSAGE LARGER THAN ALLOWED: %d",
			number_of_bytes);
    }

    XDEBUG_TRACE3_2("MS_PORT_PipeRead: reading from pipe %d, bytes=%d.\n", read_fd, number_of_bytes);
    /* the fd used is in fact the thread handle */
    status = X_NDS_OS_Get_MessageEx(read_fd, p_buffer, number_of_bytes);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Get message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to get message");
    }

    /* updating PolledFdsArray that there is no new data to read anymore */
    MS_PORT_AcquireSemaphore(PolledFdsSem);

    XDEBUG_TRACE3_2("updating PolledFdsArray (pipe %d) "
		    "(num_fds=%d)\n", read_fd, PolledFdsArray.num_fds);

    for(i = 0; i < PolledFdsArray.num_fds; ++i)
    {
	if(PolledFdsArray.fds[i] == read_fd)
	{
            /*decreasing the number of msgs to read by 1)*/
	    PolledFdsArray.data_to_read[i] -= 1;
            MS_ASSERT(PolledFdsArray.data_to_read[i] >= 0);
	    fd_found = XTRUE; /* extra sanity check - not really needed*/
	    XDEBUG_TRACE3_2("pipe %d found in PolledFdsArray "
			    "(PolledFdsArray[%d])\n", read_fd, i);
	}
    }

    MS_PORT_ReleaseSemaphore(PolledFdsSem);
    if(fd_found == XFALSE)
    {
	MS_ASSERT_ZERO("Polling mechanism failed to find this pipe");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to read message");
    }

    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_PipeWrite(_in_  int    		 write_fd,
			       _in_  const  void   	*p_buffer,
			       _in_  uint32_t 		 number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_Port_Pipewrite");

    int status;
    XBOOL fd_found = XFALSE; /* whether the write_fd was found in the array */
    int i; /* iterating over all the fds (message queues) in the system */

    XDEBUG_TRACE3_2("MS_PORT_Pipewrite: before sem: writing to pipe %d (num_bytes=%lu)\n",
		    write_fd, number_of_bytes);
    /* updating PolledFdsArray that there is a new data to read */
    MS_PORT_AcquireSemaphore(PolledFdsSem);

    XDEBUG_TRACE3_2("MS_PORT_Pipewrite: after sem: writing to pipe %d (num_bytes=%lu)\n",
		    write_fd, number_of_bytes);

    /* sanity check as nucleus get stuck on too large messages */
    if(number_of_bytes > 272) /* hacky: 272 is defined in xp_nucleus.c */
    {
	XDEBUG_TRACE3_1("WRITING TO PIPE MESSAGE LARGER THAN ALLOWED: %d",
			number_of_bytes);
    }

    /* the fd used is in fact the thread handle */
    status = X_NDS_OS_Send_MessageEx(write_fd, (void*)p_buffer, number_of_bytes);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Send message failed");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to send message");
    }

    XDEBUG_TRACE3_2("MS_Port_Pipewrite: (pipe %d) data was written, bytes=%d.\n",
		    write_fd, number_of_bytes);

    XDEBUG_TRACE3_2("MS_Port_Pipewrite: (pipe %d) updating PolledFdsArray "
		    "(num_fds=%d)\n", write_fd, PolledFdsArray.num_fds);

    for(i = 0; i < PolledFdsArray.num_fds; ++i)
    {
	if(PolledFdsArray.fds[i] == write_fd)
	{
            /*increasing the num of msgs to read in this specific pipe by 1*/
	    PolledFdsArray.data_to_read[i] += 1;
	    fd_found = XTRUE; /* extra sanity check - not really needed*/
	    XDEBUG_TRACE3_2("MS_Port_Pipewrite: pipe %d found in PolledFdsArray "
			    "(PolledFdsArray[%d])\n", write_fd, i);

	    /* Release blocking semaphore to wake the blocked poll thread */
	    if(PolledFdsArray.poll_blocked == XTRUE)
	    {
		/*Poll is not blocked any mor (we're going to release the sem)*/
		PolledFdsArray.poll_blocked = XFALSE;
		XDEBUG_TRACE3_0("MS_Port_Pipewrite: releasing semaphore.\n");
		MS_PORT_ReleaseSemaphore(PolledFdsSem);
		XDEBUG_TRACE3_0("MS_Port_Pipewrite: waking up poll.\n");
		MS_PORT_ReleaseSemaphore(PollBlockSem);
	    }
	    else
	    {
		/* no need to wake up the polling thread - not currently locked */
		XDEBUG_TRACE3_0("MS_Port_Pipewrite: not waking up poll, "
				"poll not blocked.\n");
		MS_PORT_ReleaseSemaphore(PolledFdsSem);
	    }
	    break;
	}
    }


    if(fd_found == XFALSE)
    {
	MS_ASSERT_ZERO("Polling mechanism failed to find this pipe");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR, "failed to send message");
    }

    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_SetOption(_in_ XLONG handle, _in_ XLONG flags)
{
       XDEBUG_DEFINE_FUNC_INFO("MS_PORT_SetOption");

/*     XLONG current_flags; */
/*     MS_STATUS status = MS_STATUS_OK; */

/*     if ( (current_flags = fcntl(handle, F_GETFL, 0)) < 0) */
/*     { */
/* 	XERR_RAISE(status, MS_STATUS_OS_ERROR); */
/*     } */
/*     current_flags |= flags; */
/*     if (fcntl(handle, F_SETFL, current_flags) < 0) */
/*     { */
/* 	XERR_RAISE(status, MS_STATUS_OS_ERROR); */
/*     } */
/* XDEBUG_EXIT_POINT: */
/*     if (status != MS_STATUS_OK) */
/*     { */
/* 	MS_ERROR_NfyFatalError(status, */
/* 			       "filed to set option on file descriptor"); */
/*     } */

    MS_ASSERT_ZERO("Not implemented on this platform");
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_MemSync(_in_ void *start, _in_ XULONG length)
{
    /*XDEBUG_DEFINE_FUNC_INFO("MS_PORT_MemSync");*/

    /* TODO: uncomment these lines, when we're convinced that msync is
       harmless.
       Also check if the MS_SYNC flag doesn't pose a problem to our 'super
       fast' event manager thread */
/*     if (msync(start, (size_t)length, MS_SYNC) != 0) */
/*     { */
/* 	XDEBUG_ERR1_3("msync start = %p, length = %lu, returned error %s", */
/* 		      start, length, MS_PORT_ErrnumToString(errno)); */
/* 	XERR_RAISE(status, MS_STATUS_OS_ERROR); */
/*     } */
/* XDEBUG_EXIT_POINT: */
/*     if (status != MS_STATUS_OK) */
/*     { */
/* 	MS_ERROR_NfyFatalError(ms_status, */
/* 			       "filed to sync memroy"); */
/*     } */
    return;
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

#ifdef X_NDS_OS_SUPPORT_DESTORY_SEM
    int status = X_NDS_OS_DestroySemaphore(sem_handle);
    if (status != X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to destroy semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to destroy semaphore");
    }
#else
    MS_ASSERT_ZERO(
	"Destory semaphore is not supported in the X_NDS_OS API");
#endif
}

/*===========================================================================*/
PUBFUNC void MS_PORT_AcquireSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_AcquireSemaphore");

    XDEBUG_TRACE3_1("MS_PORT_AcquireSemaphore: acquiring %x\n", (char*)sem_handle);
    if (X_NDS_OS_RequestSemaphore(sem_handle)
	!= X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to request semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to request semaphore");
    }
    XDEBUG_TRACE3_1("MS_PORT_AcquireSemaphore: acquired %x\n", (char*)sem_handle);
    return;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_ReleaseSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseSemaphore");

    XDEBUG_TRACE3_1("MS_PORT_ReleaseSemaphore: releasing %x\n", (char*)sem_handle);

    if (X_NDS_OS_ReleaseSemaphore(sem_handle)
	!= X_NDS_OS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to release semaphore");
	MS_ERROR_NfyFatalError(MS_STATUS_OS_ERROR,
			       "failed to request semaphore");
    }
    XDEBUG_TRACE3_1("MS_PORT_ReleaseSemaphore: released %x\n", (char*)sem_handle);
    return;
}

/*===========================================================================*/
PUBFUNC int MS_PORT_Poll(struct MS_PORT_POLLFD *ufds,
			 unsigned int nfds,
			 int timeout)
{
    /* NOTE: this implementation deals only with message queues.
       it does NOT support: sockets, cdi devices, POLLPRI

       this implementation also assumes that only one thread is using it.
       i.e. it holds only one fds array + one poll semaphore + timeout.

       the fds array is never modified, as it only includes the list of
       "fds" generated on thread creation.
       The timeout, though, can change.
    */
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_Poll");

    int num_returned_events = 0; /* num of fds whose revents are non zero */
    int i;

#ifdef USE_ALARM
    static ALARM_REL    poll_timer;
    XSTATUS             alarm_status;
#endif /* ifdef USE_ALARM */

    XDEBUG_TRACE3_3("MS_PORT_Poll: nfds is %d, fd=%d, timeout is %d\n",
		    nfds,
		    ufds[0].fd,
		    timeout);

    /* Initialize the revents bitmask with 0. This seems to be automatically
       done by the linux kernel, so we'll simulate it here. */
    for (i=0; i<nfds; i++)
    {
	ufds[i].revents = 0;
    }

    /* going to look at PolledFds data */
    MS_PORT_AcquireSemaphore(PolledFdsSem);

    /* cancel timer, if running from previous poll requests */
    if (PolledFdsArray.timeout > 0)
    {
	XDEBUG_TRACE3_2("ALARM: gotta cancel current timer of %d, %d",
			PolledFdsArray.timeout, poll_timer.milli);
#ifdef USE_ALARM
	/* validate we have a running request */
	MS_ASSERT(poll_timer.milli == PolledFdsArray.timeout);

	alarm_status = ALARM_ClearREL(&poll_timer);
	poll_timer.milli = -1;
	MS_ASSERT(alarm_status == XSTATUS_OK);
#endif /* ifdef USE_ALARM */
	PolledFdsArray.timeout = -1;
    }

    /* checking if there is data to be read. */
    num_returned_events = UpdateReturnedEvents(ufds, nfds);

    /* no events - go wait, unless there is timeout of 0 msec. */
    if (num_returned_events == 0 && timeout != 0)
    {
	/* nothing to be read yet */
	XDEBUG_TRACE3_0("MS_PORT_Poll: nothing to be read yet. "
			"Going to sleep.\n");

	/* blocking until there will be something to read */
       PolledFdsArray.poll_blocked = XTRUE;

	/* set poll timeout, if required. */
	if (timeout > 0)
	{
	    /* save new timer value */
	    PolledFdsArray.timeout = timeout;
#ifdef USE_ALARM
	    /* set timer using ALARM */
	    poll_timer.milli        = timeout;
	    poll_timer.repeat       = XFALSE;
	    poll_timer.timer_proc   = PollTimeoutCallback;
	    poll_timer.userdata     = 0;

	    alarm_status = ALARM_SetREL(&poll_timer);
	    MS_ASSERT(alarm_status == XSTATUS_OK);
	    XDEBUG_TRACE3_1("ALARM: set timer to %d", poll_timer.milli);
#else
	    MS_ASSERT_ZERO("timers not supported");
#endif /* ifdef USE_ALARM */
	}

	/* releasing sem, so PolledFdsArray could be updated */
	MS_PORT_ReleaseSemaphore(PolledFdsSem);

	/* will wait until another thread has written data to a
	   polled message queue, or till timeout elapsed  */
	MS_PORT_AcquireSemaphore(PollBlockSem);

	XDEBUG_TRACE3_0("MS_PORT_Poll: Woke up.\n");

	/* acquire sem, to update PolledFdsArray */
	MS_PORT_AcquireSemaphore(PolledFdsSem);

	/* checking if there is data to be read */
	num_returned_events = UpdateReturnedEvents(ufds, nfds);

	if (num_returned_events == 0 && (!PolledFdsArray.timeout_elapsed))
	{
	    XDEBUG_ERR1_3("MS_PORT_Poll num_returned_events=%d, timeout_elapsed=%d, "
			  "PolledFdsArray.timeout=%d.",
			  num_returned_events,
			  PolledFdsArray.timeout_elapsed,
			  PolledFdsArray.timeout);
	    MS_ASSERT_ZERO("MS_PORT_Poll was awaken when no events occurred");
	}

	/* reset timeout */
	PolledFdsArray.timeout_elapsed = XFALSE;
    }

    MS_PORT_ReleaseSemaphore(PolledFdsSem);

    return num_returned_events;
}


/*===========================================================================*/
PUBFUNC int MS_PORT_Fsync(int fd)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_Fsync");
    /* currently is used only for stdout, when MS is printing debug */
    MS_ASSERT_ZERO("no implementation of fsync for non posix OS");
    return -1;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
PUBFUNC char *MS_PORT_ErrnumToString(int errnum)
{
    /* KTAL: @todo is it sys call supported in all non-posix platforms ?
       i.e. Foxtel HPK, MOR HDI, etc. */
    return strerror(errnum);
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*===========================================================================*/
PUBFUNC void MS_PORT_JoinThreads(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_JoinThreads");
    XDEBUG_WARN2_0("this function does noting in ms_port_nonposix.c");
    return;
}

/*===========================================================================*/
PUBFUNC unsigned long MS_PORT_GetPageSize(void)
{
    /* KTAL: return 1, since on non-posix platforms there is no
       memsync, so we want this value not to effect any alignment
       calculation */
    return (unsigned long)1;
}

/*===========================================================================*/
PUBFUNC XULONG MS_PORT_GetMaxOsMessageSize(void)
{
    /* HDI ucos platform allows up to 64 bytes message size.
       The value returned here should be the min between all non-posix
       platforms. */
    return (XULONG)64;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_Term(void)
{
    /* destructing semaphores */
    MS_PORT_DestroySemaphore(PolledFdsSem);

    MS_PORT_DestroySemaphore(PollBlockSem);

    return;
}

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* iterate over the Polled File Descriptors Array and search for fds that were
   polled and on whom there is new data to read. Update their "revent"
   accordingly, and return their number.

   SYNCHRONIZATION: This function should be called under lock (PolledFdsSem)
*/

PRVFUNC int UpdateReturnedEvents(struct MS_PORT_POLLFD *ufds, unsigned int nfds)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateReturnedEvents");

    int i; /* iterating over all the fds (message queues) in the system */
    int j; /* iterating over the fds that are being polled */
    int num_events_occurred = 0; /* num of fds whose revents are non zero */

    XDEBUG_TRACE3_2("UpdateReturnedEvents: in. nfds=%d, PolledFdsArray.num_fds=%d\n",
		    nfds, PolledFdsArray.num_fds);

    /* looking for fd in which there is data to read */
    for(i = 0; i < PolledFdsArray.num_fds; ++i)
    {
	XDEBUG_TRACE3_2("UpdateReturnedEvents: checking if data to read on fd %d: num of msgs to read is %d\n",
			PolledFdsArray.fds[i],
			PolledFdsArray.data_to_read[i]);

	if(PolledFdsArray.data_to_read[i] > 0)
	{
	    XDEBUG_TRACE3_1("UpdateReturnedEvents: data to read on fd %d!\n",
			    PolledFdsArray.fds[i]);
	    /* checking if this fd is being polled */
	    for(j = 0; j < (int)nfds; ++j)
	    {
		XDEBUG_TRACE3_1("UpdateReturnedEvents: checking if data "
				"to read on fd %d was polled\n", ufds[j].fd);

		if(ufds[j].fd == PolledFdsArray.fds[i])
		{
		    /* fd in which there is data to read
		       was being polled: update ufds structure */
		    XDEBUG_TRACE3_1("UpdateReturnedEvents: data to read "
				    "on fd %d was polled!!!\n", ufds[j].fd);

		    if(ufds[j].events == MS_PORT_POLLIN)
		    {
			ufds[j].revents = MS_PORT_POLLIN;
		    }
		    else /* NOT SUPPORTING events others than POLLIN */
		    {
			ufds[j].revents = MS_PORT_POLLERR;
			MS_ASSERT_ZERO("UpdateReturnedEvents: events other than POLLIN "
					   "are not supported");
		    }
		    num_events_occurred++;

		    break;
		}
	    }
	}
    }

    XDEBUG_TRACE3_1("UpdateReturnedEvents: num_events_occurred is %d.\n", num_events_occurred);
    return num_events_occurred;
}

#ifdef USE_ALARM
/*
  receive the poll timeout and release the semaphore the poll
  is waiting on, to make it return.
*/
PRVFUNC XSTATUS PollTimeoutCallback(_in_out_ ALARM_REL *p_timer)
{
    XDEBUG_DEFINE_FUNC_INFO("PollTimeoutCallback");

    XDEBUG_TRACE3_0("POLL TIMEOUT!!!");

    /* updating PolledFdsArray with the new data to read  - mark the timeout */
    MS_PORT_AcquireSemaphore(PolledFdsSem);

    XDEBUG_TRACE3_1("PollTimeoutCallback: num_fds=%d\n", PolledFdsArray.num_fds);

    /* mark that poll returned due to timeout */
    PolledFdsArray.timeout_elapsed = XTRUE;

    /* reset timeout. This indicates no ALARM request. */
    PolledFdsArray.timeout = -1;
    p_timer->milli = -1;

    /* Release blocking semaphore to wake the blocked poll thread */
    if(PolledFdsArray.poll_blocked == XTRUE)
    {
	PolledFdsArray.poll_blocked = XFALSE;
	XDEBUG_TRACE3_0("PollTimeoutCallback: releasing semaphore.\n");
	MS_PORT_ReleaseSemaphore(PolledFdsSem);
	XDEBUG_TRACE3_0("PollTimeoutCallback: waking up poll.\n");
	MS_PORT_ReleaseSemaphore(PollBlockSem);
    }
    else
    {
	/* no need to wake up the polling thread - not currently locked */
	XDEBUG_TRACE3_0("PollTimeoutCallback: not waking up poll, "
			"poll not blocked.\n");
	MS_PORT_ReleaseSemaphore(PolledFdsSem);
	/* however, timeout is not expected to occur unless a poll with timeout
	   is running, so warn (except for edge case?) */
	XDEBUG_WARN1_0("timeout occured while no poll blocked.");
    }

    return XSTATUS_OK;
}

#endif /* ifdef USE_ALARM */
