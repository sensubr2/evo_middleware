
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements ms_port.h over posix.
                           It does not implement all functions. The rest of
                           the function need to be taken from
                           ms_port_posix_common.c.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <semaphore.h> /* for sem_t and functions */
#include <string.h> /* for memset() */
#include <stdlib.h> /* for malloc */

/* project include files */
#include "ms_xdebug.h"
#include "ms_port.h"
#include "ms_error.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "config_mgr.h"
#include "thread_params.h"
/* system include files */
#include "msm_util.h"
#include "memman_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_THREADS          110
#define MAX_RECURSIVE_MUTEX  5

#define MAX_SEMS             60

#define INVALID              -1

/* @brief config mgr variable name for thread pool name*/
#define MS_CONFIG_VAR_THREAD_POOL_NAME "TotalThreadMemoryPoolName"
/* @brief config mgr variable name for thread pool name*/
#define MS_CONFIG_VAR_THREAD_POOL_FLAGS "TotalThreadMemoryPoolFlags"
/* @brief config mgr variable name for thread chunk size*/
#define MS_CONFIG_VAR_THREAD_CHUNK_SIZE "TotalThreadMemoryChunkSize"


/* NOTE: pool name should be less then 64 characters */
#define MS_MEMORY_POOL_DEFAULT_NAME   ("MS_MEMORY_THREAD_POOL_DEFAULT")

#define	MS_MEMORY_POOL_DEFAULT_FLAGS  (0u)

#define BYTES_IN_KB                   (1024u)

#define MS_MEMORY_POOL_DEFAULT_INITIAL_SIZE    (512*BYTES_IN_KB)

#define MS_MEMORY_POOL_DEFAULT_CHUNK_SIZE (128*BYTES_IN_KB)


/** @brief Defines the maximum lenght for the pool name*/
#define MS_MEMMAN_MAX_POOL_NAME_LENGTH        64u

/* Contain the config params for a memory pool */
typedef struct MS_MEMMAN_MEMORY_POOL_PARAMS_
{
    char     *pool_name     ;
    uint32_t  flags         ;
    uint32_t  initialSize   ;
    uint32_t  chunkSize     ;

}MS_MEMMAN_MEMORY_POOL_PARAMS;


typedef struct _THREAD_INFO
{
    XBOOL     	               is_allocated;
    MS_PORT_THREAD_TYPE        thread_type;
    MS_PORT_THREAD_START_FUNC  p_start_func;
    SYSTEMUTIL_THR_Thread_t    sysutils_thread_t;
    pthread_t 	      	       pthread_handle;
    pthread_attr_t    	       pthread_attributes;
    XBOOL     	      	       has_msg_q;
    int       	      	       msg_q_read_handle;
    int       	      	       msg_q_write_handle;
} THREAD_INFO;

typedef struct _RECURSIVE_PTHREAD_MUTEX
{
    int                        referenceCount ;
    pthread_mutex_t            pthreadRecursiveMutex ;
    pthread_t                  lockOwnerThread ;
    XBOOL                      isAllocated ;

}RECURSIVE_PTHREAD_MUTEX;


typedef struct _SEM_INFO
{
    XBOOL is_allocated;
    sem_t sem;
} SEM_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "MS_PORT");

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static RECURSIVE_PTHREAD_MUTEX recursiveMutex[MAX_RECURSIVE_MUTEX];

static THREAD_INFO             ThreadsInfo[MAX_THREADS];

static SEM_INFO                SemsInfo[MAX_SEMS];

static SYSTEMUTIL_CTX_Context  CTX_Context;

/* init the mutex staticly       */
static pthread_mutex_t         Mutex = PTHREAD_MUTEX_INITIALIZER;

/* for memman                    */
static MEMMAN_API_MemoryPoolHandle *pMemPoolHndl;

/* private function declarations */
PRVFUNC  void            *ContextAllocateMemory(uint32_t size);

PRVFUNC  SYSTEM_STATUS 	  ContextFreeMemory    (void *ptr);

PRVFUNC int 		  ContextPrintMsg      (char *msg);

PRVFUNC int 		  ContextPrintErr      (char *msg);

PRVFUNC MS_STATUS         MS_MEMMAN_InitMemoryPool
                                              (char * defaultPoolName,
					       uint32_t defaultPoolflags,
					       uint32_t defaultPoolSize,
					       uint32_t defaultChunkSize);


PRVFUNC MS_STATUS         MS_MemmanReadConfigFileMemoryParams
                                              (MS_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
					       MS_MEMMAN_MEMORY_POOL_PARAMS *pActualValues);

PRVFUNC MS_STATUS MsPortThreadsInitThreadParam(SYSTEMUTIL_THR_Thread_t *p_sysutil_thread,
					       MS_PORT_THREAD_TYPE  thread_type); 


/*****************************************************************************\
  \Implementation
\*****************************************************************************/

PUBFUNC void MS_PORT_Recursive_Mutext_Init(void)
{
    memset(recursiveMutex, 0, sizeof(recursiveMutex));
}

/*===========================================================================*/
PRVFUNC MS_STATUS MS_Thread_Pool_Init(void)
{

    MS_STATUS msStatus  = MS_STATUS_OK;
    msStatus = MS_MEMMAN_InitMemoryPool(
	MS_MEMORY_POOL_DEFAULT_NAME,
	MS_MEMORY_POOL_DEFAULT_FLAGS,
	MS_MEMORY_POOL_DEFAULT_INITIAL_SIZE,
	MS_MEMORY_POOL_DEFAULT_CHUNK_SIZE);

    return msStatus ;

}
/*===========================================================================*/
PRVFUNC MS_STATUS MS_MEMMAN_InitMemoryPool(char * defaultPoolName,
					   uint32_t defaultPoolflags,
					   uint32_t defaultPoolSize,
					   uint32_t defaultChunkSize)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MEMMAN_InitMemoryPool ");
    char             poolNameBuffer[MS_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];
    MS_MEMMAN_MEMORY_POOL_PARAMS defualtPoolParams;
    MS_MEMMAN_MEMORY_POOL_PARAMS actualPoolParams;
    SYSTEM_STATUS    sysStatus  ;
    MS_STATUS        msStatus           = MS_STATUS_OK;

    /* initilize the actual param struct */
    actualPoolParams.flags		= 0U;
    actualPoolParams.pool_name		= poolNameBuffer;
    actualPoolParams.initialSize	= 0U;
    actualPoolParams.chunkSize		= 0U;

    /* Setting the default param struct */
    defualtPoolParams.flags		= defaultPoolflags;
    defualtPoolParams.pool_name		= defaultPoolName ;
    defualtPoolParams.initialSize	= defaultPoolSize ;
    defualtPoolParams.chunkSize		= defaultChunkSize;

    /* Read the Memory params from MS config file*/
    msStatus  = MS_MemmanReadConfigFileMemoryParams(&defualtPoolParams,
						    &actualPoolParams);

    /* create memory pool */
    if (msStatus == MS_STATUS_OK )
    {
	sysStatus =  MEMMAN_API_MemoryPoolCreateP(&pMemPoolHndl,
						 actualPoolParams.pool_name,
						 actualPoolParams.flags, /* flags, reserved for future use */
						 NULL, /* use the default memory space */
						 actualPoolParams.initialSize + 4096,
						 actualPoolParams.chunkSize,
						 MEMMAN_API_MEMORY_POOL_NO_LIMIT);
	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
	    MS_ASSERT_ZERO("Can't create thread pool ");

	}

    }
    return msStatus;
}
/*===========================================================================*/
/**
 * @brief Read the Memory pool params form the config file (VRM_CONFIG_FILENAME).
 *
 * @param configFileSectionName
 * @param pDefaultValues
 * @param pActualValues
 *
 * @return MS_STATUS_OK if request is legal, MS_STATUS_ERROR if no
===========================================================================*/


PRVFUNC MS_STATUS MS_MemmanReadConfigFileMemoryParams(MS_MEMMAN_MEMORY_POOL_PARAMS *pDefaultValues,
						      MS_MEMMAN_MEMORY_POOL_PARAMS *pActualValues)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MemmanReadConfigFileMemoryParams ");
    
    MS_STATUS           msStatus    = MS_STATUS_OK;
    XULONG              poolNameLength = 0 ;

    /* Get pool name */
    msStatus = CONFIG_MGR_GetValueStr(MS_CONFIG_VAR_THREAD_POOL_NAME,
				      MS_MEMMAN_MAX_POOL_NAME_LENGTH,
				      pActualValues->pool_name,
				      &poolNameLength); 

    if (MS_STATUS_OK != msStatus)
    {
	XDEBUG_TRACE1_1("Unable to read from CONFIG_MGR ,Key: %s. Using Default",
			MS_CONFIG_VAR_THREAD_POOL_NAME);

	pActualValues->pool_name = pDefaultValues->pool_name;
    }

    /* Get pool creation flags*/
    msStatus = CONFIG_MGR_GetValueUnsignedInt32(MS_CONFIG_VAR_THREAD_POOL_FLAGS,
						(XULONG *)&(pActualValues->flags)); 
   
    if (MS_STATUS_OK != msStatus)
    {
	XDEBUG_TRACE1_1("Unable to read from CONFIG_MGR ,Key: %s. Using Default",
			MS_CONFIG_VAR_THREAD_POOL_FLAGS);

	pActualValues->flags = pDefaultValues->flags;
    }

    /* Get pool chunk size*/
    msStatus = CONFIG_MGR_GetValueUnsignedInt32(MS_CONFIG_VAR_THREAD_CHUNK_SIZE,
						(XULONG*) &pActualValues->chunkSize); 
    
    if (MS_STATUS_OK != msStatus)
    {
	XDEBUG_TRACE1_1("Unable to read from CONFIG_MGR ,Key: %s. Using Default",
			MS_CONFIG_VAR_THREAD_CHUNK_SIZE);

	pActualValues->chunkSize = pDefaultValues->chunkSize;
    }
    /* Get total memory we need for all the threads in MS  */
    pActualValues->initialSize = THREAD_PARAMS_GetTotalThreadMemory();
    
    XDEBUG_TRACE1_1("Total memory needed for all ms threads is %d",pActualValues->initialSize);

    return MS_STATUS_OK;
}


/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_Init (void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("begining...");

    if( MS_Thread_Pool_Init() != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to create threads pool");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);

    }

    MS_PORT_Recursive_Mutext_Init();
    memset(ThreadsInfo, 0, sizeof(ThreadsInfo));
    memset(SemsInfo, 0, sizeof(SemsInfo));

    /* initialize sysutils threads */
    if (SYSTEMUTIL_THR_Init() != SYSTEMUTIL_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to initial sysutils_threads");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    XDEBUG_TRACE1_0("SYSTEMUTIL_THR_Init succeeded");

    if (SYSTEMUTIL_CTX_ContextCreate(&CTX_Context,
				     ContextAllocateMemory,
				     ContextFreeMemory,
				     ContextPrintMsg,
				     ContextPrintErr)
	!= SYSTEMUTIL_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to create context");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    XDEBUG_TRACE1_0("SYSTEMUTIL_CTX_ContextCreate succeeded");

XDEBUG_EXIT_POINT:
    return ms_status;
}

PUBFUNC MS_STATUS MS_PORT_GetContext (SYSTEMUTIL_CTX_Context* context)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetContext");

    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_TRACE1_0("in");

    if (NULL == context)
    {
        ms_status = MS_STATUS_ERROR;
    }
    else
    {
        *context = CTX_Context;
        ms_status = MS_STATUS_OK;
    }

    XDEBUG_TRACE1_0("out");

    return ms_status;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_Term (void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_Term");

    if (SYSTEMUTIL_THR_Term() != SYSTEMUTIL_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to terminate sysutils threads");
    }
    MEMMAN_API_MemoryPoolDestroyP(pMemPoolHndl);

    SYSTEMUTIL_CTX_ContextDestroy(CTX_Context);

    XDEBUG_TRACE1_0("SYSTEMUTIL_THR_Term succeeded");
}

/*===========================================================================*/
PUBFUNC void MS_PORT_CreateRecursiveMutex (_out_  void ** recHndl)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateRecursiveMutex");
    /*
     * search for a correct place..
     */
    int i;
    RECURSIVE_PTHREAD_MUTEX ** recMutex  = (RECURSIVE_PTHREAD_MUTEX **)recHndl;
    XDEBUG_TRACE1_0("MS_PORT_CreateRecursiveMutex");

    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_RECURSIVE_MUTEX  ; i++)
    {
	/* if not allocated */
        if (!recursiveMutex[i].isAllocated)
        {
	    XDEBUG_TRACE1_0("found empty place , createRecursiveMutex");

	    recursiveMutex[i].referenceCount = 0 ;
	    pthread_mutex_init(&recursiveMutex[i].pthreadRecursiveMutex,XNULL);
	    recursiveMutex[i].lockOwnerThread = 0 ;
	    recursiveMutex[i].isAllocated = XTRUE;
	    *recMutex = &recursiveMutex[i] ;
	    break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_RECURSIVE_MUTEX)
    {
	MS_ASSERT_ZERO("Too many recursive threads created");
    }
}

PUBFUNC void MS_PORT_DestroyRecursiveMutex (_in_ void * recHndl)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestroyRecursiveMutex");
    /*
     * search for a correct place..
     */
    int i;

    RECURSIVE_PTHREAD_MUTEX * recMutex  = (RECURSIVE_PTHREAD_MUTEX *)recHndl;

    XDEBUG_TRACE1_0("MS_PORT_DestroyRecursiveMutex");

    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_RECURSIVE_MUTEX  ; i++)
    {
	/* if not allocated */
        if (&recursiveMutex[i] == recMutex)
        {
	    recursiveMutex[i].referenceCount = 0 ;

	    recursiveMutex[i].lockOwnerThread = 0 ;

	    recursiveMutex[i].isAllocated = XFALSE ;

	    pthread_mutex_destroy (&recursiveMutex[i].pthreadRecursiveMutex);

	    break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_RECURSIVE_MUTEX)
    {
	MS_ASSERT_ZERO("mutext to destroy not found");
    }
}

PUBFUNC void MS_PORT_AcquireRecursiveMutex(_in_ void *mutexHndl )
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_AcquireRecursiveMutex");

    pthread_t currentThread;
    RECURSIVE_PTHREAD_MUTEX *recMutex = (RECURSIVE_PTHREAD_MUTEX*)mutexHndl ;

    currentThread = pthread_self();

    if( pthread_equal( recMutex->lockOwnerThread, currentThread ) )
    {
	recMutex->referenceCount++;
    }
    else
    {

	pthread_mutex_lock(&recMutex->pthreadRecursiveMutex );

	XDEBUG_TRACE1_1("-----new thread %#p entered , has the mutex----" ,
			pthread_self());
	MS_ASSERT(recMutex->lockOwnerThread == 0) ;

	MS_ASSERT(recMutex->referenceCount == 0);

	recMutex->lockOwnerThread = currentThread;

	recMutex->referenceCount = 1;
    }
}


PUBFUNC void MS_PORT_ReleaseRecursiveMutex(_in_ void *mutexHndl)
{

    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseRecursiveMutex");

    RECURSIVE_PTHREAD_MUTEX *recMutex = (RECURSIVE_PTHREAD_MUTEX *)mutexHndl ;

    XDEBUG_TRACE1_0("MS_PORT_ReleaseRecursiveMutex");

    MS_ASSERT(recMutex != XNULL);
    MS_ASSERT(pthread_equal(recMutex->lockOwnerThread , pthread_self())) ;

    MS_ASSERT(recMutex->referenceCount >=1) ;

    recMutex->referenceCount -- ;

    if( recMutex->referenceCount == 0 )
    {
	XDEBUG_TRACE1_1("-----thread  %#p leaved mutex",recMutex->lockOwnerThread );
	recMutex->lockOwnerThread = 0 ;

	pthread_mutex_unlock(&recMutex->pthreadRecursiveMutex );
    }

}

/*===========================================================================*/
/*
  NOTE: If create_msg_q equals XFALSE, the p_message_q_handle is allowed to be
  a NULL pointer. IT MUST BE IGNORED
*/
PUBFUNC void MS_PORT_CreateThread (
    const char                *p_thread_name,
    MS_PORT_THREAD_START_FUNC  thread_start_func,
    MS_PORT_THREAD_TYPE        thread_type,
    XBOOL                      create_msg_q,
    uint32_t                  *p_msg_q_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateThread");
    unsigned int        i;
    MS_STATUS           ms_status = MS_STATUS_OK;

    /* find a free entry */
    pthread_mutex_lock(&Mutex);
    for (i=0; i< MAX_THREADS  ; i++)
    {
	/* if not allocated */
        if (!ThreadsInfo[i].is_allocated)
        {
            ThreadsInfo[i].is_allocated = XTRUE;
	    ThreadsInfo[i].thread_type = thread_type;
	    ThreadsInfo[i].p_start_func = thread_start_func;
            break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free slot - go to exit point on error */
    if (i == MAX_THREADS)
    {
	MS_ASSERT_ZERO("Too many threads created");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }


    /* create message queue if needed */
    if (create_msg_q)
    {
	MS_PORT_PipeCreate(&ThreadsInfo[i].msg_q_read_handle,
			   &ThreadsInfo[i].msg_q_write_handle);
	ThreadsInfo[i].has_msg_q = XTRUE;
    }

    /* initialize thread attributes from config file */
    if (MS_STATUS_OK != MsPortThreadsInitThreadParam(&ThreadsInfo[i].sysutils_thread_t,
						     thread_type))
    {
	XDEBUG_ERR1_1("failed to initialize pthread attributes  for thread %s", p_thread_name);	
	MS_ASSERT_ZERO("failed to initialize pthread attributes");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    XDEBUG_TRACE1_1("SYSTEMUTIL_THR_InitThreadParamFromConfigFile,"
		    " for thread %s succeeded", p_thread_name);

     /* if requested to create a message queue the handle to mesage queue
       is returned in the output param */
    if (create_msg_q == XTRUE)
    {
	MS_ASSERT(p_msg_q_handle != XNULL);
	*p_msg_q_handle = i;
    }
   /* createh the thread */

    if (SYSTEMUTIL_THR_Create(&ThreadsInfo[i].sysutils_thread_t,
			      p_thread_name,
			      ThreadsInfo[i].p_start_func,
			      (void*)i,
			      CTX_Context)
	!= SYSTEMUTIL_STATUS_OK)
    {
	XDEBUG_ERR1_0("failed to create thread");
	MS_ASSERT_ZERO("failed to create thread");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }
    XDEBUG_TRACE1_1("SYSTEMUTIL_THR_Create,"
		    " for thread %s succeeded", p_thread_name);

    /* if requested to create a message queue the handle to mesage queue
       is returned in the output param */
    if (create_msg_q == XTRUE)
    {
	MS_ASSERT(p_msg_q_handle != XNULL);
	*p_msg_q_handle = i;
    }

    XDEBUG_TRACE1_2("Finished creating thread:%s thread_index:%d", p_thread_name, i);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when creating thread");
    }
}



/**
 * @brief destruct message q. this method is  used
 *        when one has create a thread with a messages Q.
 *        NOTE: the thread is terminated along with
 *        the entire system and initialized with the entire system.
 *        DO NOT lower the is_allocated flag, it is used in the Term function
 *        To know which threads need to be joined.
 *
 * @param msg_q_handle
 */
PUBFUNC void MS_PORT_DestructMsgQ(uint32_t msg_q_handle)

{
    XDEBUG_DEFINE_FUNC_INFO("terminateThread");

    MS_STATUS ms_status = MS_STATUS_OK;


    /* make sure we can get a message */
    if (!ThreadsInfo[msg_q_handle].is_allocated ||
	!ThreadsInfo[msg_q_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
			   "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeClose(ThreadsInfo[msg_q_handle].msg_q_read_handle);

    MS_PORT_PipeClose(ThreadsInfo[msg_q_handle].msg_q_write_handle);

    XDEBUG_TRACE1_1("destructed message queue for thread %s",
		    MS_PORT_GetThreadName(
			ThreadsInfo[msg_q_handle].thread_type));

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when closing a thread");
    }
}


/*===========================================================================*/
PUBFUNC uint32_t MS_PORT_GetThreadID(void)
{
    return (uint32_t)(int)pthread_self();
}

/*===========================================================================*/
PUBFUNC void MS_PORT_SendMessage (uint32_t  thread_handle,
				  void     *p_msg,
				  uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_SendMessage");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure we can send a message */
    if (!ThreadsInfo[thread_handle].is_allocated ||
	!ThreadsInfo[thread_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
		      "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeWrite(ThreadsInfo[thread_handle].msg_q_write_handle,
		      p_msg,
		      msg_size);

    XDEBUG_TRACE3_1("sent message to thread %s",
		    MS_PORT_GetThreadName(
			ThreadsInfo[thread_handle].thread_type));


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when sending a message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_GetMessage(uint32_t  thread_handle,
				void     *p_msg,
				uint32_t  msg_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_GetMessage");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure we can get a message */
    if (!ThreadsInfo[thread_handle].is_allocated ||
	!ThreadsInfo[thread_handle].has_msg_q)
    {
	MS_ASSERT_ZERO("Thread is either not allocated or was not created "
		      "with a message queue");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    MS_PORT_PipeRead(ThreadsInfo[thread_handle].msg_q_read_handle,
		      p_msg,
		      msg_size);

    XDEBUG_TRACE3_1("got message for thread %s",
		    MS_PORT_GetThreadName(
			ThreadsInfo[thread_handle].thread_type));


XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status, "Fatal error when getting a message");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_CreateSemaphore (void **sem_handle,
				      int  init_val)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_CreateSemaphore");

    unsigned int i;
    MS_STATUS ms_status = MS_STATUS_OK;

    pthread_mutex_lock(&Mutex);
    for (i=0; i<MAX_SEMS ; i++)
    {
	/* if not allocated */
        if (!SemsInfo[i].is_allocated)
        {
	    SemsInfo[i].is_allocated = XTRUE;
            break;
        }
    }
    pthread_mutex_unlock(&Mutex);

    /* make sure we found a free semaphore */
    if (i == MAX_SEMS)
    {
	MS_ASSERT_ZERO("Too many semaphore created");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    if (sem_init(&SemsInfo[i].sem, 0, init_val) != 0)
    {
	MS_ASSERT_ZERO("Failed to initalize semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    *sem_handle = (void*)i;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}
/*===========================================================================*/
PUBFUNC void MS_PORT_DestroySemaphore (void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_DestroySemaphore");

    unsigned int i = (unsigned int)sem_handle;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to destroy unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* destroy the semaphore */
    if (sem_destroy(&SemsInfo[i].sem) != 0)
    {
	MS_ASSERT_ZERO("failed to destroy the semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    /* deallocate */
    SemsInfo[i].is_allocated = XFALSE;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}

/*===========================================================================*/
PUBFUNC void MS_PORT_AcquireSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_RequestSemaphore");

    unsigned int i = (unsigned int)sem_handle;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    sem_wait(&SemsInfo[i].sem);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
}


/*===========================================================================*/
PUBFUNC MS_STATUS MS_PORT_AcquireSemaphoreWithTimeout(void *sem_handle,const struct timespec *ts)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_RequestSemaphoreWithTimeout");


    unsigned int i = (unsigned int)sem_handle;

    MS_STATUS ms_status = MS_STATUS_OK;



    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    if(sem_timedwait(&SemsInfo[i].sem, ts) == -1)
    {
	MS_ASSERT_ZERO("semaphore timed out");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);

    }
XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "Fatal error when creating semaphore");
    }
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void MS_PORT_ReleaseSemaphore(void *sem_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_ReleaseSemaphore");

    unsigned int i = (unsigned int)sem_handle;
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure the semaphore was allocated */
    if (!SemsInfo[i].is_allocated)
    {
	MS_ASSERT_ZERO("Trying to acquire unallocated semaphore");
	XERR_RAISE(ms_status, MS_STATUS_OS_ERROR);
    }

    sem_post(&SemsInfo[i].sem);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	MS_ERROR_NfyFatalError(ms_status,
			       "time out when waiting on semaphore.");
    }
}


/*===========================================================================*/
PUBFUNC void MS_PORT_JoinThreads(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_JoinThreads");
    int i;
    void *status ;
    /* iterate over threads and join all allocated ones. */
    pthread_mutex_lock(&Mutex);

    for ( i=0  ;i < MAX_THREADS ; i++)
    {
	/* if  allocated */
        if (ThreadsInfo[i].is_allocated)
        {

	    /* join all threads in order to free their memory */
	    if (SYSTEMUTIL_THR_Join( &ThreadsInfo[i].sysutils_thread_t, &status)
		!= SYSTEMUTIL_STATUS_OK)
	    {
		XDEBUG_ERR1_1("falied to join thread %s",
			    MS_PORT_GetThreadName(
				ThreadsInfo[i].thread_type));

		MS_ASSERT_ZERO("Failed to join thread");
	    }
	    XDEBUG_TRACE1_1("joined thread %s",
			    MS_PORT_GetThreadName(
				ThreadsInfo[i].thread_type));
	}
    }
    pthread_mutex_unlock(&Mutex);
}

/**
 * @brief Initializes thread parameters from system util and 
 * from config file
 *
 * @param p_sysutil_thread pointer to the thread param structure 
 * @param p_thread_name the thread name
 *
 * @return MS_STAUTS_OK if and only if operation was successful. 
 */

PRVFUNC MS_STATUS MsPortThreadsInitThreadParam(SYSTEMUTIL_THR_Thread_t *p_sysutil_thread,
					       MS_PORT_THREAD_TYPE  thread_type)
{
    XDEBUG_DEFINE_FUNC_INFO("MsPortThreadsInitThreadParam") ;
    MS_STATUS status = MS_STATUS_OK ;
    /*
      Initialize thread params (sets all kinds of flags), 
      and reads the stack size and priority of the thread from the config file.
     */
    if (SYSTEMUTIL_THR_InitThreadParam(p_sysutil_thread)
	!= SYSTEMUTIL_STATUS_OK) 
    {
	XERR_RAISE(status, MS_STATUS_OK); 
    }
    /*get thread stack size and priority  */
    THREAD_PARAMS_GetThreadParams(thread_type,
				  (int*)&(p_sysutil_thread->prio),
				  (XULONG*)&(p_sysutil_thread->stacksize));
    
XDEBUG_EXIT_POINT:
    return status; 
}

/**
 * @brief memory allocation function, to be used by the sysutils context
 *
 * @param size size of memory to allocate
 *
 * @return
 */
PRVFUNC  void 		*ContextAllocateMemory(uint32_t size)
{
    XDEBUG_DEFINE_FUNC_INFO("ContextAllocateMemory");
    void	    *ptr;

    ptr  = MEMMAN_API_AllocStaticAlignP(pMemPoolHndl , (int32_t)size, 8);

    if (ptr == NULL)
    {
	XDEBUG_TRACE1_1("request to allocate %d bytes failed", size);
    }

    return ptr;
}

/**
 * @brief memory freeing function, to be used by the sysutils context
 *
 * @param ptr pointer to memory to be freed.
 *
 * @return
 */
PRVFUNC  SYSTEM_STATUS 	 ContextFreeMemory(void *ptr)
{
    XDEBUG_DEFINE_FUNC_INFO("ContextFreeMemory");
    SYSTEM_STATUS	 sysStatus;

    XDEBUG_TRACE1_1("freeing ptr %p", ptr);

    sysStatus = MEMMAN_API_FreeStaticP(pMemPoolHndl, ptr);
    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
	XDEBUG_ERR1_0("Failed to release memory");
    }

    return 0;
}

/**
 * @brief debug print function, to be used by the sysutils context
 *
 * @param msg message to print
 *
 * @return
 */
PRVFUNC int 		 ContextPrintMsg(char *msg)
{
    XDEBUG_DEFINE_FUNC_INFO("ContextPrintMsg");
    XDEBUG_TRACE1_1("msg = %s", msg);
    return 0;
}

/**
 * @brief debug error print function, to be used by the sysutils context
 *
 * @param msg message to print
 *
 * @return
 */
PRVFUNC int 		 ContextPrintErr(char *msg)
{
    XDEBUG_DEFINE_FUNC_INFO("ContextPrintErr");
    XDEBUG_TRACE1_1("msg = %s", msg);
    return 0;
}
