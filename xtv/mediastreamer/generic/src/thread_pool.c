/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup thread_pool thread_pool
 * @{
 */
/**
 *
 * @file   thread_pool.c
 * @author Amiel Fisher
 * @date   Tue Jun  1 21:33:47 2010
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/thread_pool.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */

#include "thread_pool.h"
#include "ms_xdebug.h"
#include "watchdog.hpp"
#include "initerm.hpp"
#include "ms_port.h"
#include "thread_params.h"
#include "ms_utils.hpp"
#include <string.h>


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define THREAD_POOL_MAX_ARG_SIZE 512 /* defined to be small as it's allocated in this file on the stack and it should include only pointers and light data like that */

#define MAX_THREAD_BASE_NAME (30)
#define MAX_THREAD_NAME (MAX_THREAD_BASE_NAME + 3) /* 3 is for _dd (where d stands for digits). Assuming not more than 99 threads. */


/* type of msges to send to the pipe */
typedef enum _THREAD_POOL_CONTROL_MESSAGE_TYPE
{
    E_THREAD_POOL_INVALID,
    E_THREAD_POOL_CALL_NOW_CONTROL_MESSAGE,
    E_THREAD_POOL_TERM_CONTROL_MESSAGE,
    E_THREAD_POOL_LAST
}THREAD_POOL_CONTROL_MESSAGE_TYPE;

/* data of the "call now" msg type */
typedef struct _THREAD_POOL_CALL_NOW_DATA
{
    THREAD_POOL_NFY_FUNC   notify_func;
    void                  *p_user_data;
    unsigned int           arg_size;
}THREAD_POOL_CALL_NOW_DATA;

/* the controll msg to write in the pipe */
typedef struct THREAD_POOL_CONTROL_MESSAGE
{
    THREAD_POOL_CONTROL_MESSAGE_TYPE 	tag;
    const char  	*p_watchdog_op_name;
    XBOOL                enable_watchdog;
    union
    {
        THREAD_POOL_CALL_NOW_DATA       call_now_data;
    } data;
}THREAD_POOL_CONTROL_MESSAGE;

typedef struct _THREAD_POOL
{
    THREAD_POOL_TYPE            m_pool_type;
    char                        m_thread_base_name[MAX_THREAD_NAME];
    int                         m_num_threads;
    int                         m_pipe_write_fd;
    int                         m_pipe_read_fd;
    void                       *p_m_pipe_write_sem;
    void                       *p_m_pipe_read_sem;
    int                         m_active_threads;
    int                         m_op_timeout_warn;
    int                         m_op_timeout_assert;
    MS_PORT_THREAD_TYPE         m_ms_port_thread_type;
    MS_PORT_THREAD_START_FUNC   m_thread_start_func;
} THREAD_POOL;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_THREAD_POOL_FILE_ID, "THREAD_POOL");



/*****************************************************************************\
  \Forward Declerations Of Functions prototypes
\*****************************************************************************/



PRVFUNC void *NetworkPoolStartFunc(void *arg);
PRVFUNC void *NetworkErrorPoolStartFunc(void *arg);
PRVFUNC void *DecoderWriterPoolStartFunc(void *arg);
/* a thread pool to interface with the ABR-lib component */
#if defined ENABLE_ABR
PRVFUNC void *AbrWtPoolStartFunc(void *arg);
PRVFUNC void *AbrHTTPWtPoolStartFunc(void *arg);
PRVFUNC void *AbrTSPacketizationWtPoolStartFunc(void *arg);

#ifdef ENABLE_SMOOTH_STREAMING
/* a thread pool to interface with the DLI component */
PRVFUNC void *DliWtPoolStartFunc(void *arg);
#endif
#endif

/* a thread pool to interface with the DRM-lib component */
PRVFUNC void *DrmWtPoolStartFunc(void *arg);

PRVFUNC void *GeneralWtPoolStartFunc(void *arg);


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* @note WARNING: make sure that the thread base name is not bigger than MAX_THREAD_BASE_NAME !!! */

static XBOOL InitDone = XFALSE;
static THREAD_POOL thread_pools[] = {

    {E_THREAD_POOL_TYPE_NETWORK,           /* THREAD_POOL_TYPE*/
     "NETWORK_THREAD",                   /* Thread name base */
     0,                                  /* initial number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_NETWORK_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_NETWORK_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_NETWORK,      /* Thread type */
     NetworkPoolStartFunc},              /* Network start function */

    {E_THREAD_POOL_TYPE_NETWORK_ERRORS,           /* THREAD_POOL_TYPE*/
     "NETWORK_ERROR_THREAD",                   /* Thread name base */
     0,                                  /* initial number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_NETWORK_ERROR_OP,   /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_NETWORK_ERROR_OP, /* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_NETWORK,      /* Thread type */
     NetworkErrorPoolStartFunc},              /* Network start function */

    {E_THREAD_POOL_TYPE_DECODER_WRITER,    /* THREAD_POOL_TYPE*/
     "DECODER_WRITER_THREAD",            /* Thread name base */
     0,                                  /* initial number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_DECODER_WRITER_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_DECODER_WRITER_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_DECODER_WRITER, /* Thread type */
     DecoderWriterPoolStartFunc},         /* Network start function */

#if defined ENABLE_ABR
    {E_THREAD_POOL_TYPE_ABR_WT,    /* THREAD_POOL_TYPE*/
     "ABR_WT_THREAD",            /* Thread name base */
     1,                                  /* Number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_ABR_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_ABR_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_ABR_WT, /* Thread type */

     AbrWtPoolStartFunc},         /* start function */
     {E_THREAD_POOL_TYPE_ABR_HTTP_WT,    /* THREAD_POOL_TYPE*/
     "ABR_HTTP_WT_THREAD",            /* Thread name base */
     1,                                  /* Number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_ABR_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_ABR_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT, /* Thread type */
     AbrHTTPWtPoolStartFunc},         /* start function */
    {E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT,    /* THREAD_POOL_TYPE*/
     "TS_PACKETIZATION_WT_THREAD",            /* Thread name base */
     1,                                  /* Number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_ABR_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_ABR_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_TS_PACKETIZATION_WT, /* Thread type */
     AbrTSPacketizationWtPoolStartFunc},         /* start function */
#ifdef ENABLE_SMOOTH_STREAMING

    {E_THREAD_POOL_TYPE_DLI_WT,          /* THREAD_POOL_TYPE*/
     "DLI_WT_THREAD",                    /* Thread name base */
     1,                                  /* Number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_DLI_OP,      /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_DLI_OP,    /* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_DLI_WT,       /* Thread type */
     DliWtPoolStartFunc},                /* Network start function */
#endif
#endif

    {E_THREAD_POOL_TYPE_GENERAL_POOL,    /* THREAD_POOL_ID*/
     "GENERAL_WT",            /* Thread name base */
     0,                                  /* initial number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_GENERAL_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_GENERAL_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_GENERAL,      /* Thread type */
     GeneralWtPoolStartFunc},             /* Network start function */
    {E_THREAD_POOL_TYPE_DRM_WT,    /* THREAD_POOL_ID*/
     "DRM_WT_THREAD",            /* Thread name base */
     0,                                  /* Number of threads in pool */
     -1,                                 /* Pipe write descriptor*/
     -1,                                 /* Pipe read descriptor*/
     0,                                  /* Pipe write semaphore */
     0,                                  /* Pipe read semaphore */
     0,                                  /* Number of active threads */
     WATCHDOG_WARN_TIME_FOR_DRM_OP,  /* Timeout for warning */
     WATCHDOG_ASSERT_TIME_FOR_DRM_OP,/* Timeout for assertion */
     E_MS_PORT_THREAD_TYPE_DRM_WT, /* Thread type */
     DrmWtPoolStartFunc},         /* Network start function */
 };


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**
 * @brief Sends a simple (short) message to a thread from a thread pool
 *
 * @param p_thread_pool The thread pool to which the message will be sent
 * @param p_message     The message
 *
 */
PRVFUNC void SendMsgToBgThread(THREAD_POOL                  *p_thread_pool,
			       THREAD_POOL_CONTROL_MESSAGE  *p_message);


/**
 * @brief Sends an extended (with data) message to a thread from a thread pool
 *
 * @param pool_type thread pool type to switch to
 * @param p_arg     data argument to append
 * @param arg_size  data arg. size
 * @param p_msg     message to send
 *
 * @temporal asynchronous, immediate
 */
PRVFUNC void SendExtendedMsgToBgThread(_in_  THREAD_POOL_TYPE  	         pool_type,
				       _in_  void              	        *p_arg,
				       _in_  unsigned int           	 arg_size,
				       _in_ THREAD_POOL_CONTROL_MESSAGE    *p_msg);

PRVFUNC void ThreadPoolDestroy(THREAD_POOL *p_thread_pool);

PRVFUNC THREAD_POOL *FindThreadPoolByType(THREAD_POOL_TYPE pool_type);


PRVFUNC void *ThreadPoolThreadMainLoop(THREAD_POOL *p_thread_pool);

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/




/*===========================================================================*/
/**
 * @brief initializing the threads, pipes and semaphors needed for the thread pool operation
 *
 * @pre
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
PUBFUNC MS_STATUS THREAD_POOL_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_POOL_Init");

    char     thread_name[MAX_THREAD_NAME];
    int      thread_base_name_length;
    int      pool_idx;
    int      thread_idx;

    XDEBUG_TRACE3_0("IN");

    if(InitDone == XFALSE)
    {
	InitDone = XTRUE;

	for (pool_idx=0; pool_idx < (sizeof(thread_pools) / sizeof(THREAD_POOL)); pool_idx++)
	{
	    /* get number of therads in the current pool */
	    thread_pools[pool_idx].m_num_threads =
		THREAD_PARAMS_ResolveNumberOfThreadsInPool(thread_pools[pool_idx].m_pool_type);

	    /* if there we actualy need this pool that initialize it */
	    if(thread_pools[pool_idx].m_num_threads > 0)
	    {
		/* Create UNLOCKED write semaphore for the entire pool */
		MS_PORT_CreateSemaphore(&thread_pools[pool_idx].p_m_pipe_write_sem, 1);

		/* Create LOCKED read semaphore for the entire pool. The semaphore is also used for blocking the thread
		   until it's handle and pipes are valid */
		MS_PORT_CreateSemaphore(&thread_pools[pool_idx].p_m_pipe_read_sem, 0);

		/* Create the threads in the pool */
		memset(thread_name, 0x00, sizeof(thread_name));
		thread_base_name_length = strlen(thread_pools[pool_idx].m_thread_base_name);
		strncpy(thread_name, thread_pools[pool_idx].m_thread_base_name, MAX_THREAD_BASE_NAME);

		/* MS_ASSERT(thread_name[MAX_THREAD_NAME-1] == '\0'); strncpy should write zeros to rest of destination.
	       It appears not to do so on all platforms (Intel Groveland). To be checked. */

		thread_pools[pool_idx].m_active_threads = 0;

		for(thread_idx = 0; thread_idx < thread_pools[pool_idx].m_num_threads; thread_idx++)
		{
		snprintf(&thread_name[thread_base_name_length], sizeof(thread_name)-thread_base_name_length, "_%d", thread_idx);

		//had to change this since it was causing an issue with the drivers when doing sprintf from a string to itself
                /*
		  thread_name[thread_base_name_length] = 0;
		  strcat(thread_name, "_%d");
		  sprintf (thread_name, thread_name, thread_idx);
		*/
		MS_PORT_CreateThread(
		    thread_name,
		    thread_pools[pool_idx].m_thread_start_func,
		    thread_pools[pool_idx].m_ms_port_thread_type,
		    XFALSE, /* do not create msg_q. NOTE: flag IGNORED when using X_NDS_OS porting layer */
		    XNULL);

		/* this call will block until thread is up */
		INITERM_ThreadCreated(thread_name);

		/* update reference count */
		thread_pools[pool_idx].m_active_threads++;
		} /* loop over threads in pool */

		/*
		   Create pipes for sending messages to the slave threads.
		   NOTE: Pipes are created AFTER thread creation in order to support non
		   posix porting that is using the thread's message queue as the pipes
		*/
		MS_PORT_PipeCreate(&thread_pools[pool_idx].m_pipe_read_fd, &thread_pools[pool_idx].m_pipe_write_fd);

		/* releasing this semaphore will unblock the workers threads */
		MS_PORT_ReleaseSemaphore(thread_pools[pool_idx].p_m_pipe_read_sem);

		XDEBUG_TRACE1_3("Pool %s: Created pipes %d, %d",
				thread_pools[pool_idx].m_thread_base_name,
				thread_pools[pool_idx].m_pipe_read_fd,
				thread_pools[pool_idx].m_pipe_write_fd);
	    } /*if num threads in pool > 0 */
	} /* loop over pools */
    }
    else
    {
	XDEBUG_WARN1_0("Init fuction was called already, doing nothing");
    }
	return MS_STATUS_OK;
    }

/*===========================================================================*/
/**
 * @brief Requests from the client to switch to a slave thread.
          No watchdog registered for operation
 */
PUBFUNC void THREAD_POOL_SwitchToThreadNoWatchdog(_in_ THREAD_POOL_NFY_FUNC    	 nfy_func,
						  _in_  THREAD_POOL_TYPE  	 pool_type,
						  _in_  void              	*p_user_data,
						  _in_  void              	*p_arg,
						  _in_  unsigned int           	 arg_size,
						  _in_  const char              *p_watchdog_op_name)
{
    THREAD_POOL_CONTROL_MESSAGE  msg;

    msg.tag = E_THREAD_POOL_CALL_NOW_CONTROL_MESSAGE;
    msg.p_watchdog_op_name = p_watchdog_op_name;
    msg.enable_watchdog = XFALSE;
    msg.data.call_now_data.notify_func = nfy_func;
    msg.data.call_now_data.p_user_data = p_user_data;
    msg.data.call_now_data.arg_size = arg_size;

    SendExtendedMsgToBgThread(pool_type, p_arg, arg_size, &msg);
}


/*===========================================================================*/
/**
 * @brief Requests from the client to switch to a slave thread.
          No watchdog registered for operation
 */
PUBFUNC void THREAD_POOL_SwitchToThread(_in_ THREAD_POOL_NFY_FUNC    	 nfy_func,
					_in_  THREAD_POOL_TYPE  	         pool_type,
					_in_  void              	*p_user_data,
					_in_  void              	*p_arg,
					_in_  unsigned int           	 arg_size,
					_in_  const char                *p_watchdog_op_name)
{

    XDEBUG_DEFINE_FUNC_INFO("THREAD_POOL_SwitchToThread");
    THREAD_POOL_CONTROL_MESSAGE  msg;

    msg.tag = E_THREAD_POOL_CALL_NOW_CONTROL_MESSAGE;
    msg.p_watchdog_op_name = p_watchdog_op_name;
    msg.enable_watchdog = XTRUE;
    msg.data.call_now_data.notify_func = nfy_func;
    msg.data.call_now_data.p_user_data = p_user_data;
    msg.data.call_now_data.arg_size = arg_size;

    SendExtendedMsgToBgThread(pool_type, p_arg, arg_size, &msg);
}




/*===========================================================================*/
PRVFUNC void SendExtendedMsgToBgThread(_in_  THREAD_POOL_TYPE  	         pool_type,
				       _in_  void              	        *p_arg,
				       _in_  unsigned int           	 arg_size,
				       _in_ THREAD_POOL_CONTROL_MESSAGE    *p_msg)
{
    XULONG 			 bytes_sent = 0;
    XULONG 			 bytes_to_send;
    XULONG 			 max_bytes_at_one_send;
    THREAD_POOL                 *p_thread_pool;

    XDEBUG_DEFINE_FUNC_INFO("SendExtendedMsgToBgThread");

    MS_ASSERT(arg_size <= THREAD_POOL_MAX_ARG_SIZE);

    p_thread_pool = FindThreadPoolByType(pool_type);

    if(p_thread_pool->m_num_threads > 0)
    {
	MS_PORT_AcquireSemaphore(p_thread_pool->p_m_pipe_write_sem);

	MS_PORT_PipeWrite(p_thread_pool->m_pipe_write_fd,
			  (void*)p_msg, sizeof(THREAD_POOL_CONTROL_MESSAGE));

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

		MS_PORT_PipeWrite(p_thread_pool->m_pipe_write_fd,
				  ((char*)p_arg)+bytes_sent,
				  bytes_to_send);

		bytes_sent += bytes_to_send;
	    }
	}
	MS_PORT_ReleaseSemaphore(p_thread_pool->p_m_pipe_write_sem);
    }
    else
    {
	MS_ASSERT_ZERO("thread pool is empty!! check config file")
    }
}


/*===========================================================================*/
/**
 * @brief starting the termination process of all of the slave threads in the system.
 *
 * @pre
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa DeallocateCommonResources function
 */
PUBFUNC void THREAD_POOL_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("THREAD_POOL_Term");
    THREAD_POOL_CONTROL_MESSAGE msg;
    int pool_idx;

    XDEBUG_TRACE1_0("IN");

     /*
      create a thread_pool termination request and send it to the slave threads.
      this request will initiate a sequence of termination calls transfered between
      the thread_pool threads, using the requests pipe and updating the
      ActiveBgThreadsNumber counter value, such that the last active thread will
      deallocate all common resources; the pipe can not be terminated since the
      background threads may be using it.
    */
    msg.tag = E_THREAD_POOL_TERM_CONTROL_MESSAGE;

    for (pool_idx=0; pool_idx < (sizeof(thread_pools) / sizeof(THREAD_POOL)); pool_idx++)
    {
	if (thread_pools[pool_idx].m_num_threads > 0)
	{
	    XDEBUG_TRACE1_1("Sending TERM_CONTROL_MESSAGE to %s", thread_pools[pool_idx].m_thread_base_name);
	SendMsgToBgThread(&thread_pools[pool_idx], &msg);
    }
    }
    return;
}


PRVFUNC void *DecoderWriterPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_DECODER_WRITER);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}




PRVFUNC void *NetworkPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_NETWORK);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}

PRVFUNC void *NetworkErrorPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_NETWORK_ERRORS);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}

#if defined ENABLE_ABR
PRVFUNC void *AbrWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_ABR_WT);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}
PRVFUNC void *AbrHTTPWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_ABR_HTTP_WT);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}

PRVFUNC void *AbrTSPacketizationWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_TS_PACKETIZATION_WT);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}

#ifdef ENABLE_SMOOTH_STREAMING
PRVFUNC void *DliWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_DLI_WT);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}
#endif
#endif

PRVFUNC void *GeneralWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_GENERAL_POOL);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}



PRVFUNC void *DrmWtPoolStartFunc(void *arg)
{
    THREAD_POOL *p_thread_pool = FindThreadPoolByType(E_THREAD_POOL_TYPE_DRM_WT);
    return ThreadPoolThreadMainLoop(p_thread_pool);
}




THREAD_POOL *FindThreadPoolByType(THREAD_POOL_TYPE pool_type)
{


    int   pool_idx;
    THREAD_POOL *p_ret_pool = NULL;
    XDEBUG_DEFINE_FUNC_INFO("FindThreadPoolByType");

    for (pool_idx=0; pool_idx < (sizeof(thread_pools) / sizeof(THREAD_POOL)); pool_idx++)
    {
	if(thread_pools[pool_idx].m_pool_type == pool_type)
	{
	    p_ret_pool = &thread_pools[pool_idx];
	    break;
	}
    }
    MS_ASSERT(p_ret_pool != NULL);
    return p_ret_pool;
}

PRVFUNC void SendMsgToBgThread(THREAD_POOL                  *p_thread_pool,
			       THREAD_POOL_CONTROL_MESSAGE  *p_message)
{
    XDEBUG_DEFINE_FUNC_INFO("SendMsgToBgThread");
    XDEBUG_TRACE3_0("Sending message to background thread");


    MS_PORT_AcquireSemaphore(p_thread_pool->p_m_pipe_write_sem);

    /* write to pipe */
    MS_PORT_PipeWrite(p_thread_pool->m_pipe_write_fd,
		      (char *)p_message,
		      sizeof(*p_message));

    MS_PORT_ReleaseSemaphore(p_thread_pool->p_m_pipe_write_sem);
    return;
}


PRVFUNC void *ThreadPoolThreadMainLoop(THREAD_POOL              *p_thread_pool)
{
    XBOOL       		is_running 	      = XTRUE;
    THREAD_POOL_CONTROL_MESSAGE msg;
    int 			watchdog_handle       =-1;
    XULONG 			bytes_read 	      = 0u;
    XULONG 			bytes_to_read 	      = 0u;
    XULONG 			max_bytes_at_one_read = MS_PORT_GetMaxOsMessageSize();
    THREAD_POOL_NFY_DATA 	data;

        XDEBUG_DEFINE_FUNC_INFO("ThreadPoolThreadMainLoop");

    /* buffer to read data from the pipe.
       this buffer is being used by the client on this thread only
       so it can be on the stack */
    char arg_buffer[THREAD_POOL_MAX_ARG_SIZE];

    XDEBUG_TRACE1_3("Started thread from pool [%s] pid [%d] thread id [%d]",
		    p_thread_pool->m_thread_base_name,
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    if (p_thread_pool->m_op_timeout_warn >= 0)
    {
	watchdog_handle = WATCHDOG_RegisterThread(
	    p_thread_pool->m_ms_port_thread_type,
	    p_thread_pool->m_op_timeout_warn,
	    p_thread_pool->m_op_timeout_assert);
    }

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp(p_thread_pool->m_thread_base_name,
		       E_MS_PORT_THREAD_TYPE_CLIENT_NFY);

    while (is_running)
    {
        /* this semaphore has 2 roles:
	   1) lock the thread until the init process in THREAD_POOL_Init is done
	   2) only one thread can read from the pipe in a fiven moment
	   (when the read is done the thread releases the semaphore and going to execute the
	   client task, in this time the other slave threads are listenning to the pip) */

	MS_PORT_AcquireSemaphore(p_thread_pool->p_m_pipe_read_sem);

	MS_PORT_PipeRead(p_thread_pool->m_pipe_read_fd, &msg, sizeof(msg));

        switch (msg.tag)
        {
	    case E_THREAD_POOL_CALL_NOW_CONTROL_MESSAGE:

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

			if ((bytes_read >= 0) && (bytes_read <= THREAD_POOL_MAX_ARG_SIZE) && (bytes_to_read <= THREAD_POOL_MAX_ARG_SIZE) && ((THREAD_POOL_MAX_ARG_SIZE - bytes_read) >= bytes_to_read))
			{
			/* copy the extra paramter sent via THREAD_POOL_CallNfyFunc */
			MS_PORT_PipeRead(p_thread_pool->m_pipe_read_fd,
					 arg_buffer + bytes_read,
					 bytes_to_read);

			bytes_read += bytes_to_read;
		    }
			else
			{
			    /* This an expected edge case */
			    XDEBUG_ERR1_3("Can't read the message, arg_buffer is too small. bytes_read=%d, bytes_to_read=%d, sizeof(arg_buffer)=%d",
					  bytes_read, bytes_to_read, sizeof(arg_buffer));
			    break;
			}
		    }
		}

		/* read from pipe is done, releasing the semaphore,
		   now the other threads can read */
		MS_PORT_ReleaseSemaphore(p_thread_pool->p_m_pipe_read_sem);

		/* generate the msg */
		data.type = E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED;
		data.nfy_requested_data.p_user_data =
		    msg.data.call_now_data.p_user_data;

		data.nfy_requested_data.p_arg = arg_buffer;

		data.nfy_requested_data.arg_size =
		    msg.data.call_now_data.arg_size;

		/* report begin of operation to watchdog */
		if ((p_thread_pool->m_op_timeout_warn >= 0)
		    && (msg.enable_watchdog == XTRUE))
		{
		    WATCHDOG_BeginOp(watchdog_handle,msg.p_watchdog_op_name);
		}

		/* Call the client */
		msg.data.call_now_data.notify_func(data);

		/* report end of operation to watchdog */
		if ((p_thread_pool->m_op_timeout_warn >= 0)
		    && (msg.enable_watchdog == XTRUE))
		{
		    WATCHDOG_EndOp(watchdog_handle);
		}
		break;

	    case E_THREAD_POOL_TERM_CONTROL_MESSAGE:

		XDEBUG_TRACE1_3("Thread pool [%s] pid [%d] thread id [%d] received E_THREAD_POOL_TERM_CONTROL_MESSAGE",
				p_thread_pool->m_thread_base_name,
				MS_PORT_GetProcessID(),
				MS_PORT_GetThreadID());

		MS_PORT_ReleaseSemaphore(p_thread_pool->p_m_pipe_read_sem);

		/* time to stop the loop, and exit this thread */
		is_running = XFALSE;

		/* decrease reference count */
		p_thread_pool->m_active_threads--;

		if(p_thread_pool->m_active_threads > 0) /* forward to next thread */
		{
		    SendMsgToBgThread(p_thread_pool, &msg);
		}
		else /* last one */
		{
		    ThreadPoolDestroy(p_thread_pool);
		}

		INITERM_ThreadIsDown(p_thread_pool->m_thread_base_name);

		break;

	    default:
		MS_PORT_ReleaseSemaphore(p_thread_pool->p_m_pipe_read_sem);
		MS_ASSERT_ZERO("unrecognized message tag");
		break;
	}
    }

    return NULL;
}

PRVFUNC void ThreadPoolDestroy(THREAD_POOL *p_thread_pool)
{
    XDEBUG_DEFINE_FUNC_INFO("ThreadPoolDestroy");

    XDEBUG_TRACE1_1("Destroying pool %s", p_thread_pool->m_thread_base_name);

    XDEBUG_TRACE1_1("Closing pipe read fd %d", p_thread_pool->m_pipe_read_fd);
    MS_PORT_PipeClose(p_thread_pool->m_pipe_read_fd);
    p_thread_pool->m_pipe_read_fd = -1;

    XDEBUG_TRACE1_1("Closing pipe write fd %d", p_thread_pool->m_pipe_write_fd);
    MS_PORT_PipeClose(p_thread_pool->m_pipe_write_fd);
    p_thread_pool->m_pipe_write_fd = -1;

    XDEBUG_TRACE1_1("Destroying semaphore 0x%p", p_thread_pool->p_m_pipe_read_sem);
    MS_PORT_DestroySemaphore(p_thread_pool->p_m_pipe_read_sem);
    p_thread_pool->p_m_pipe_read_sem = XNULL;

    XDEBUG_TRACE1_1("Destroying semaphore 0x%p", p_thread_pool->p_m_pipe_write_sem);
    MS_PORT_DestroySemaphore(p_thread_pool->p_m_pipe_write_sem);
    p_thread_pool->p_m_pipe_write_sem = XNULL;

    return;
}


